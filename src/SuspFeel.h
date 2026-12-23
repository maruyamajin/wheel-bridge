// Suspension feel (0.9): what each wheel's suspension does, through the rim.
// From the suspension research (docs/SUSPENSION.md): each wheel's travel
// follows that wheel's load (r 0.84-0.94); the order is front-left,
// front-right, rear-left, rear-right. Travel: metres, more = compressed.
// Thresholds from two recorded drives (2026-12-21, ~26 samples/s): in
// ordinary driving the two fronts' speeds differ by up to 0.3 m/s (97th
// percentile); kerbs reach 1.5-2 m/s. The quick part of the motion averages
// 0.04 m/s on tarmac, 0.06-0.17 off-road and 0.25 on the roughest ground.
//
// Effects, kept apart because they are different physics:
//  - one front wheel hit (FL or FR): a kick turning the rim toward that side;
//  - both fronts together: a central thump, no direction;
//  - the rears: a softer chassis vibration, never a pull on the rim;
//  - the fronts extending fast (cresting): the steering goes light;
//  - small quick movements: road texture;
//  - bottoming out (a wheel reaching the end of its travel hard): a hard
//    thump, toward that side for a front wheel;
//  - landings: the first wheels down after a jump hit harder, from their side;
//  - the surface: each surface number learns how rough it is and whether the
//    game calls it off-road, then gets a feel of its own (Surfaces below).
// Pure logic, tested in tests/test_susp_feel.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace wb::suspfeel {

enum class Surface { Unknown, Smooth, RoughRoad, Soft, Loose };

inline const wchar_t* surfaceName(Surface s) {
    switch (s) {
        case Surface::Smooth: return L"smooth road";
        case Surface::RoughRoad: return L"rough road (cobbles, broken tarmac): chatter";
        case Surface::Soft: return L"soft off-road (grass, sand): wobble, lighter steering";
        case Surface::Loose: return L"loose off-road (gravel, dirt): crunch";
        default: return L"learning";
    }
}

// Each surface number learns from the car driving on it: how rough the front
// suspension's quick motion is there (above 3 m/s) and the game's off-road flag.
struct Surfaces {
    struct Stat { double rough = 0; unsigned n = 0, off = 0; Surface cls = Surface::Unknown; };
    std::unordered_map<unsigned, Stat> stats;
    static constexpr unsigned kLearn = 50;   // about 2 s on it
    // Returns true when this surface has just been classified (for the log).
    bool observe(unsigned material, bool offroad, double quick) {
        auto& s = stats[material];
        ++s.n; if (offroad) ++s.off;
        s.rough += (quick - s.rough) * (s.n < kLearn ? 1.0 / s.n : 0.02);
        const Surface before = s.cls;
        if (s.n >= kLearn) s.cls = classify(s);
        return before == Surface::Unknown && s.cls != Surface::Unknown;
    }
    static Surface classify(const Stat& s) {
        const bool off = s.off * 2 > s.n;
        if (!off) return s.rough < 0.07 ? Surface::Smooth : Surface::RoughRoad;
        return s.rough < 0.11 ? Surface::Soft : Surface::Loose;
    }
    Surface of(unsigned material, bool offroad) const {
        const auto it = stats.find(material);
        if (it != stats.end() && it->second.cls != Surface::Unknown) return it->second.cls;
        return offroad ? Surface::Soft : Surface::Smooth;   // until learned: the game's flag
    }
};

struct Feel {
    double prev[4]{}, slowV[4]{}, lastT = 0, landedAt = -1;
    bool have = false, bottomed[4]{};
    double travel = 0.265;   // the deepest travel seen on this car (end stop)
    Surfaces surfaces;
    unsigned learnedMaterial = 0;  // set when a surface was just classified
    bool learned = false;
    // Outputs, refreshed by each step.
    double kick = 0;      // directional kick, + = rim to the right, |0..0.8|
    double thump = 0;     // central thump strength 0..0.8 (0 = none this step)
    double rear = 0;      // rear chassis vibration level 0..1 (smoothed)
    double rearHit = 0;   // a rear wheel striking a kerb or bump this step 0..0.6 (felt as a jolt, no pull)
    double light = 1;     // steering weight scale 0.6..1 (fronts extending)
    double texture = 0;   // road texture level 0..1 (smoothed)
    double surf[5]{};     // how much of the front is on each Surface, 0..1 (smoothed)

    void newCar() { const auto keep = surfaces; *this = Feel{}; surfaces = keep; }

    void step(const double depth[4], const unsigned material[4], const unsigned offroadFlag[4],
              double speed, double t, bool ok, bool landed = false) {
        kick = 0; thump = 0; rearHit = 0; learned = false;
        if (!ok || !std::isfinite(t)) {
            have = false;
            rear *= 0.8; texture *= 0.8;
            for (double& s : surf) s *= 0.9;
            light += (1 - light) * 0.3;
            return;
        }
        if (landed) landedAt = t;
        const double dt = t - lastT;
        if (!have || !(dt > 0.002 && dt < 0.1)) {
            for (int i = 0; i < 4; ++i) { prev[i] = depth[i]; slowV[i] = 0; bottomed[i] = false; }
            lastT = t; have = true; return;
        }
        double v[4], quick[4];
        const double aSlow = std::min(1.0, dt / 0.25);
        for (int i = 0; i < 4; ++i) {
            v[i] = (depth[i] - prev[i]) / dt;
            prev[i] = depth[i];
            if (!std::isfinite(v[i])) v[i] = 0;
            v[i] = std::clamp(v[i], -4.0, 4.0);
            quick[i] = v[i] - slowV[i];          // body roll and pitch taken out
            slowV[i] += (v[i] - slowV[i]) * aSlow;
            if (depth[i] > travel && depth[i] < 0.6) travel = depth[i];
        }
        lastT = t;
        // Just landed: the first wheels down hit harder (0.4 s).
        const bool landing = landedAt >= 0 && t - landedAt < 0.4;
        const double gain = landing ? 1.6 : 1.0, cap = landing ? 0.8 : 0.5;
        const double diff = v[0] - v[1];
        const double common = 0.5 * (v[0] + v[1]);
        // One side: directional kick. Front-left faster -> rim to the left.
        const double over = std::max(0.0, std::fabs(diff) - (landing ? 0.25 : 0.4));
        kick = -std::copysign(std::min(cap, over * 0.35 * gain), diff);
        // Both together (compressing): a central thump.
        const double both = std::min(v[0], v[1]);
        if (both > 0.25) thump = std::min(cap, (both - 0.25) * 0.35 * gain);
        // Bottoming out: a wheel reaching its end stop fast.
        const double stop = std::max(0.2, travel * 0.94);
        for (int i = 0; i < 4; ++i) {
            const bool at = depth[i] >= stop;
            if (at && !bottomed[i] && v[i] > 0.3) {
                const double b = std::min(0.8, 0.25 + v[i] * 0.2) * (i < 2 ? 1.0 : 0.6);
                thump = std::max(thump, b);
                if (i < 2) kick += (i == 0 ? -1.0 : 1.0) * b * 0.5;   // toward that side
            }
            bottomed[i] = depth[i] >= stop - 0.01 && (bottomed[i] || at);
        }
        kick = std::clamp(kick, -0.8, 0.8);
        // Rears: a strike is a jolt through the car (never a pull on the rim)...
        const double rv = std::max(quick[2], quick[3]);
        rearHit = rv > 0.45 ? std::min(0.6, (rv - 0.45) * 0.35 * gain) : 0.0;
        // ...and vibration.
        const double r = std::min(1.0, std::max(0.0, 0.5 * (std::fabs(quick[2]) + std::fabs(quick[3])) - 0.06) * 3.0);
        rear += (r - rear) * std::min(1.0, dt / (r > rear ? 0.03 : 0.15));
        // Fronts extending fast: lighter, back over about 0.2 s.
        const double ext = std::max(0.0, -common - 0.25);
        const double l = 1.0 - std::min(0.4, ext * 0.4);
        light += (l - light) * std::min(1.0, dt / (l < light ? 0.02 : 0.2));
        // Texture: the small quick motion of the fronts (big hits are kicks and thumps).
        const double q0 = std::min(std::fabs(quick[0]), 0.4), q1 = std::min(std::fabs(quick[1]), 0.4);
        const double tx = std::min(1.0, std::max(0.0, 0.5 * (q0 + q1) - 0.06) * 6.0);
        texture += (tx - texture) * std::min(1.0, dt / 0.15);
        // Surfaces: learn above 3 m/s, then feel what the fronts are on.
        double on[5]{};
        for (int i = 0; i < 2; ++i) {
            if (speed > 3.0 && surfaces.observe(material[i], offroadFlag[i] != 0, i ? q1 : q0)) {
                learned = true; learnedMaterial = material[i];
            }
            on[static_cast<int>(surfaces.of(material[i], offroadFlag[i] != 0))] += 0.5;
        }
        for (int k = 0; k < 5; ++k) surf[k] += (on[k] - surf[k]) * std::min(1.0, dt / 0.2);
    }
};

}  // namespace wb::suspfeel
