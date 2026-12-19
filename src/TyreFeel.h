#pragma once

// Tyre force feedback (0.9): the steering feel from the game's own tyre
// values, read from the car object each tick (offsets in docs/research/TYRES.md,
// game build 1.0.2.1). Pure logic, no game calls, so it can be tested and
// replayed against recordings.
//
// Wheels: 0 front left, 1 front right, 2 rear left, 3 rear right.
// Forces and loads in newtons, wheel speeds in rad/s.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb {
namespace tyre {

// Where the values live, from the car object (build 1.0.2.1).
constexpr int kForceOff = 0x30;       // lateral force at +0, longitudinal at +4, then the next wheel
constexpr int kForceStride = 0x10;
constexpr int kLoadOff = 0x368;       // vertical load
constexpr int kLoadStride = 0x28;
constexpr int kRoadOff = 0x6DC;       // road speed at the wheel; its own rotation at +4
constexpr int kWheelStride = 0x70;

struct Sample {
    double lat[4] = {}, lon[4] = {}, load[4] = {}, road[4] = {}, spin[4] = {};
};

inline bool finite(double v) { return std::isfinite(v); }

// Values a car could have: loads that add up to a car's weight (300 kg to
// 8 t), no wheel far below zero, forces within reason. Anything else means
// the object is not a car (or this build keeps them elsewhere).
// Car tyres on the ground: the values look like a car's, and at least three
// wheels carry weight (a bike, or a car on two wheels, is left to the estimates).
inline bool plausible(const Sample& s) {
    double total = 0.0;
    int loaded = 0;
    for (int w = 0; w < 4; ++w) {
        if (!finite(s.lat[w]) || !finite(s.lon[w]) || !finite(s.load[w]) || !finite(s.road[w]) || !finite(s.spin[w]))
            return false;
        if (s.load[w] < -500.0 || s.load[w] > 60000.0) return false;
        if (std::fabs(s.lat[w]) > 150000.0 || std::fabs(s.lon[w]) > 150000.0) return false;
        if (std::fabs(s.road[w]) > 2000.0 || std::fabs(s.spin[w]) > 3000.0) return false;
        total += s.load[w];
        if (s.load[w] > 200.0) ++loaded;
    }
    return total > 3000.0 && total < 80000.0 && loaded >= 3;
}

// Every value a number and in range, but no weight on the tyres: in the air.
inline bool unloaded(const Sample& s) {
    for (int w = 0; w < 4; ++w) {
        if (!finite(s.lat[w]) || !finite(s.lon[w]) || !finite(s.load[w]) || !finite(s.road[w]) || !finite(s.spin[w]))
            return false;
        if (std::fabs(s.load[w]) > 300.0 || std::fabs(s.road[w]) > 2000.0 || std::fabs(s.spin[w]) > 3000.0) return false;
    }
    return true;
}

// Slip ratio of one wheel: below 0 locking (-1 locked), above 0 spinning.
// Only meaningful while the wheel rolls over the road.
inline double slipRatio(double road, double spin) {
    const double r = std::fabs(road);
    if (r < 2.0) return 0.0;
    return (std::fabs(spin) - r) / r;
}

inline double smoothstep(double a, double b, double x) {
    const double t = std::clamp((x - a) / (b - a), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

struct Feel {
    double load = 0.0;      // cornering weight 0..1 (replaces the estimate from yaw)
    double grip = 1.0;      // overall weight factor (weight transfer, lock-up lightness)
    double lock = 0.0;      // front lock-up 0..1
    double spin = 0.0;      // wheelspin 0..1
    double spinCue = 0.0;   // the rumble for it: full as the tyres break loose, gone 0.7 s later
    double frontUse = 0.0;  // how much of the front tyres' grip is in use, 0..1+
    double use[4] = {};     // each tyre's grip in use, 0..1+ (for the telemetry)
    double mu = 0.0;        // the grip learned for this car
};

// One car's tyres over time: learns its grip (mu) and the front load at
// rest, and turns each sample into the feel.
// The grip a car reaches grows with speed (downforce, measured: the Elegy
// ~1.2 below 60 km/h, ~1.4 around 100, ~1.56 at 118), so it is learned in
// three speed bands; a band not learned yet uses the slower ones'.
constexpr int kBands = 3;
inline int speedBand(double speedMs) {
    const double kmh = std::fabs(speedMs) * 3.6;
    return kmh < 60.0 ? 0 : (kmh < 110.0 ? 1 : 2);
}

struct Model {
    static constexpr double kStartMu = 1.15;  // a typical road car until this one is known
    double muBand[kBands] = {kStartMu, kStartMu, kStartMu};   // learned upward, per band
    double mu = kStartMu;         // the grip that applies now (this speed band)
    // Learning: a filter fed only with samples a peak can be read from
    // (rolling, fronts neither locked nor spinning, no gap); it starts over
    // after anything else, and must run 0.3 s before it may raise mu.
    double learn = 0.0;           // the fronts' |force| / load, smoothed (0.25 s)
    double learnFor = 0.0;        // seconds of eligible samples in a row
    double offFor = 0.0;          // seconds of a break in them (up to 0.15 s is forgiven)
    int lastBand = -1;
    // The fronts' share of the car's load at rest. A share, not newtons: a
    // landing or downforce loads all four wheels together and leaves it, while
    // braking really moves it forward. (An absolute rest load, fed at the
    // game's 60 Hz, was pushed off by load spikes and held the wheel 25%
    // light for 40 s: Elegy, 2026-12-20 05:15.)
    double restShare = 0.0;
    double spinFor = 0.0;         // seconds the tyres have been spinning
    bool started = false;

    // A new car: starts from what was learned for its model before
    // (per band; 0 = unknown, silly values ignored).
    void reset(const double* known = nullptr) {
        *this = Model{};
        if (known)
            for (int b = 0; b < kBands; ++b)
                if (known[b] >= 0.8 && known[b] <= 2.2) muBand[b] = known[b];
        mu = muAt(0);
    }
    void reset(double knownMu) {   // one value for every band
        const double k[kBands] = {knownMu, knownMu, knownMu};
        reset(k);
    }
    // The grip for a band: never below the slower bands' (grip grows with speed).
    double muAt(int band) const {
        double m = muBand[0];
        for (int b = 1; b <= band && b < kBands; ++b) m = std::max(m, muBand[b]);
        return m;
    }

    // limitLight: how much lighter the wheel gets as the fronts reach their
    // grip (0..1). speedMs: the car's speed.
    Feel step(const Sample& s, double dt, double speedMs, double limitLight) {
        Feel f;
        const double fz0 = std::max(s.load[0], 1.0), fz1 = std::max(s.load[1], 1.0);
        const double frontFz = fz0 + fz1;
        double totalFz = 0.0, sumLat = 0.0, sumLon = 0.0;
        for (int w = 0; w < 4; ++w) { totalFz += std::max(s.load[w], 0.0); sumLat += s.lat[w]; sumLon += s.lon[w]; }
        const double h0 = std::hypot(s.lat[0], s.lon[0]), h1 = std::hypot(s.lat[1], s.lon[1]);
        const bool moving = std::fabs(speedMs) > 3.0;
        const double k0 = slipRatio(s.road[0], s.spin[0]), k1 = slipRatio(s.road[1], s.spin[1]);
        const int band = speedBand(speedMs);
        if (band != lastBand) { learnFor = 0.0; lastBand = band; }   // each band learns on its own

        // The sideways grip this car's front tyres reach: learned only while
        // cornering (the sideways force well above the forward / back one),
        // rolling (a locked or spinning tyre slides: that is not its peak).
        // A launch or a stop loads them along the car and moves weight off or
        // onto them: an AWD launch showed 1.9x the front load forward, which
        // is no cornering grip (Elegy, 2026-12-20).
        // Also settled: the fronts carrying about their weight at rest (a
        // launch turning out of a junction read 1.86x a front load the launch
        // had briefly taken off them), for half a second.
        const double latF = std::fabs(s.lat[0] + s.lat[1]), lonF = std::fabs(s.lon[0] + s.lon[1]);
        const double raw = latF / frontFz;
        const double share = totalFz > 0.0 ? frontFz / totalFz : 0.0;
        const double settled = restShare > 0.0 ? share / restShare : 0.0;
        const bool eligible = moving && started && dt > 0.0 && dt < 0.3 && latF > 2.0 * lonF &&
                              settled > 0.85 && settled < 1.15 &&
                              std::fabs(k0) < 0.1 && std::fabs(k1) < 0.1;
        if (!eligible) {
            // A flicker (the game's values at 60 Hz) is forgiven; a real
            // break (over 0.15 s, or a gap in the samples) starts over.
            offFor += (dt > 0.0 && dt < 0.3) ? dt : 1.0;
            if (offFor > 0.15) learnFor = 0.0;
        } else {
            offFor = 0.0;
            if (learnFor <= 0.0) learn = raw;
            else learn += (raw - learn) * (1.0 - std::exp(-dt / 0.25));
            learnFor += dt;
            if (learnFor >= 0.5 && learn > muAt(band)) muBand[band] = std::min(learn, 2.2);
        }
        mu = muAt(band);

        // The fronts' share at rest (no big forces): the reference for weight transfer.
        const bool calm = std::fabs(sumLat) < 0.08 * totalFz && std::fabs(sumLon) < 0.08 * totalFz;
        if (share > 0.2 && share < 0.8) {
            if (!started || restShare <= 0.0) restShare = share;
            else if (calm) restShare += (share - restShare) * ((dt > 0.0 && dt < 0.5) ? 1.0 - std::exp(-dt / 3.0) : 0.0);
        }
        started = true;

        // Cornering weight: the fronts' sideways force against their grip,
        // full at 80% of it; past that it falls off as they reach the limit
        // (the aligning force drops before the grip does).
        const double xLat = std::fabs(s.lat[0] + s.lat[1]) / (mu * frontFz);
        f.frontUse = (h0 + h1) / (mu * frontFz);
        const double rise = std::clamp(xLat / 0.8, 0.0, 1.0);
        f.load = rise * (1.0 - std::clamp(limitLight, 0.0, 1.0) * smoothstep(0.8, 1.0, f.frontUse));

        // Locked fronts give nothing: the wheel goes light. Only a wheel on
        // the ground counts: one lifted off a kerb stops or spins freely
        // without meaning anything (Codex audit, 0.8).
        constexpr double kOnGround = 300.0;   // N
        double frontSlip = 0.0;
        for (int w = 0; w < 2; ++w)
            if (s.load[w] > kOnGround) frontSlip = std::min(frontSlip, w == 0 ? k0 : k1);
        f.lock = moving ? smoothstep(0.1, 0.4, -frontSlip) : 0.0;
        // Wheelspin: any wheel on the ground turning faster than the road (or a burnout).
        double spin = 0.0;
        for (int w = 0; w < 4; ++w) {
            if (s.load[w] <= kOnGround) continue;
            const double r = std::fabs(s.road[w]);
            const double k = r >= 2.0 ? (std::fabs(s.spin[w]) - r) / r : (std::fabs(s.spin[w]) > 12.0 ? 1.0 : 0.0);
            spin = std::max(spin, k);
        }
        f.spin = smoothstep(0.1, 0.5, spin);
        // The rumble marks the tyres breaking loose, then lets go: held
        // wheelspin (a burnout, a drift) is not buzzed the whole time.
        if (f.spin > 0.2) spinFor += (dt > 0.0 && dt < 0.5) ? dt : 0.0;
        else spinFor = 0.0;
        f.spinCue = f.spin * std::exp(-std::max(0.0, spinFor - 0.3) / 0.25);

        // Weight transfer: braking loads the fronts and the wheel gets heavier.
        const double transfer = restShare > 0.0 && share > 0.0 ? std::sqrt(share / restShare) : 1.0;
        f.grip = std::clamp(transfer, 0.75, 1.3) * (1.0 - 0.6 * f.lock);

        for (int w = 0; w < 4; ++w)
            f.use[w] = std::hypot(s.lat[w], s.lon[w]) / (mu * std::max(s.load[w], 1.0));
        f.mu = mu;
        return f;
    }
};

// Switching between the tyre feel and the estimates: the tyre values count
// only while fresh (lock-up and wheelspin cues stop at once without them),
// and the weight crosses over in about 0.15 s either way, so losing the
// data (a jump, a glitch) or getting it back never steps the wheel.
struct Blend {
    double mix = 0.0;   // 0 the estimates, 1 the tyres
    // live: this tick has a good sample. dt: seconds since the last call.
    double step(bool live, double dt) {
        if (dt > 1.0) mix = 0.0;   // a long gap (paused, a new seat): ease in again
        const double a = (dt > 0.0 && dt <= 1.0) ? 1.0 - std::exp(-dt / 0.15) : 0.0;
        mix += ((live ? 1.0 : 0.0) - mix) * a;
        return mix;
    }
    static double mixValue(double estimate, double tyre, double mix) { return estimate + (tyre - estimate) * mix; }
};

}  // namespace tyre
}  // namespace wb
