// Suspension feel (0.9): what each wheel's suspension does, through the rim.
// From the suspension research (docs/SUSPENSION.md) and its first drives
// (2026-12-21): each wheel's travel follows that wheel's load (r 0.84-0.94),
// braking compresses wheels 0 and 1 and a right turn wheels 0 and 2, so the
// order is front-left, front-right, rear-left, rear-right.
//
// A kerb or a pothole under one front wheel shoves that wheel back, and the
// rim turns toward it: the difference in how fast the two fronts compress,
// as a short kick. Off-road (the game's own flag per wheel) under the fronts
// adds a coarse rumble. Pure logic, tested in tests/test_susp_feel.cpp.
#pragma once
#include <algorithm>
#include <cmath>

namespace wb::suspfeel {

struct Feel {
    double prev[4]{}, lastT = 0, offroad = 0;
    bool have = false;
    // A kick to add to the steering, + = toward the right; 0 when none.
    double kick = 0;
    // One sample: travel in metres (more = compressed), off-road flags.
    void step(const double depth[4], const unsigned offroadFlag[4], double t, bool ok) {
        kick = 0;
        if (!ok || !std::isfinite(t)) { have = false; offroad *= 0.9; return; }
        const double dt = t - lastT;
        if (!have || !(dt > 0.002 && dt < 0.1)) {
            for (int i = 0; i < 4; ++i) prev[i] = depth[i];
            lastT = t; have = true; return;
        }
        double v[4];
        for (int i = 0; i < 4; ++i) { v[i] = (depth[i] - prev[i]) / dt; prev[i] = depth[i]; }
        lastT = t;
        // Front-left compressing faster than front-right: the rim goes left.
        const double diff = v[0] - v[1];
        // Under 0.15 m/s is the body rolling and pitching; a kerb is 0.5-2 m/s.
        const double over = std::max(0.0, std::fabs(diff) - 0.15);
        kick = -std::copysign(std::min(0.5, over * 0.35), diff);
        const double front = 0.5 * ((offroadFlag[0] ? 1.0 : 0.0) + (offroadFlag[1] ? 1.0 : 0.0));
        offroad += (front - offroad) * std::min(1.0, dt / 0.25);
    }
};

}  // namespace wb::suspfeel
