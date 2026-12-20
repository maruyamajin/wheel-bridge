// Suspension feel (0.9): what each wheel's suspension does, through the rim.
// From the suspension research (docs/SUSPENSION.md): each wheel's travel
// follows that wheel's load (r 0.84-0.94); the order is front-left,
// front-right, rear-left, rear-right. Travel: metres, more = compressed.
//
// Six effects, kept apart because they are different physics:
//  - one front wheel hit (FL or FR): a kick turning the rim toward that side
//    (the difference in how fast the two fronts compress);
//  - both fronts hit together: a central thump, no direction (the common part);
//  - the rears: a softer chassis vibration, never a pull on the rim;
//  - the fronts extending fast (cresting, unloading): the steering goes light;
//  - many small movements: road texture (the quick part of the motion, with
//    body roll and pitch taken out);
//  - the game's off-road flag under the fronts: a coarse rumble.
// Pure logic, tested in tests/test_susp_feel.cpp.
#pragma once
#include <algorithm>
#include <cmath>

namespace wb::suspfeel {

struct Feel {
    double prev[4]{}, slowV[4]{}, lastT = 0;
    bool have = false;
    // Outputs, refreshed by each step.
    double kick = 0;      // directional kick, + = rim to the right, |0..0.5|
    double thump = 0;     // central thump strength 0..0.5 (0 = none this step)
    double rear = 0;      // rear chassis vibration level 0..1 (smoothed)
    double light = 1;     // steering weight scale 0.6..1 (fronts extending)
    double texture = 0;   // road texture level 0..1 (smoothed)
    double offroad = 0;   // fronts off the road 0..1 (smoothed)

    void reset() { *this = Feel{}; }

    void step(const double depth[4], const unsigned offroadFlag[4], double t, bool ok) {
        kick = 0; thump = 0;
        if (!ok || !std::isfinite(t)) {
            have = false;
            rear *= 0.8; texture *= 0.8; offroad *= 0.9;
            light += (1 - light) * 0.3;
            return;
        }
        const double dt = t - lastT;
        if (!have || !(dt > 0.002 && dt < 0.1)) {
            for (int i = 0; i < 4; ++i) { prev[i] = depth[i]; slowV[i] = 0; }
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
        }
        lastT = t;
        // Under 0.15 m/s is the body moving; a kerb is 0.5-2 m/s.
        const double diff = v[0] - v[1];
        const double common = 0.5 * (v[0] + v[1]);
        // One side: directional kick. Front-left faster -> rim to the left.
        const double over = std::max(0.0, std::fabs(diff) - 0.15);
        kick = -std::copysign(std::min(0.5, over * 0.35), diff);
        // Both together (compressing): a central thump.
        const double both = std::min(v[0], v[1]);          // what both share
        if (both > 0.2) thump = std::min(0.5, (both - 0.2) * 0.35);
        // Rears: vibration only.
        const double r = std::min(1.0, std::max(0.0, 0.5 * (std::fabs(quick[2]) + std::fabs(quick[3])) - 0.05) * 0.8);
        rear += (r - rear) * std::min(1.0, dt / (r > rear ? 0.03 : 0.15));
        // Fronts extending fast: lighter, back over about 0.2 s.
        const double ext = std::max(0.0, -common - 0.2);
        const double l = 1.0 - std::min(0.4, ext * 0.4);
        light += (l - light) * std::min(1.0, dt / (l < light ? 0.02 : 0.2));
        // Texture: the small quick motion of the fronts (big hits are kicks and thumps).
        const double q = 0.5 * (std::min(std::fabs(quick[0]), 0.3) + std::min(std::fabs(quick[1]), 0.3));
        const double tx = std::min(1.0, std::max(0.0, q - 0.015) * 10.0);
        texture += (tx - texture) * std::min(1.0, dt / 0.15);
        const double front = 0.5 * ((offroadFlag[0] ? 1.0 : 0.0) + (offroadFlag[1] ? 1.0 : 0.0));
        offroad += (front - offroad) * std::min(1.0, dt / 0.25);
    }
};

}  // namespace wb::suspfeel
