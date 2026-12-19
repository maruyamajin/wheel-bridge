#pragma once

// Road feel (0.9): the car's vertical motion, sampled on its own clock.
//
// The vertical speed used to be read only when the car's heading changed (or
// every 50 ms): on a straight a one-frame kerb hit could fall between two
// readings, or be spread over 50 ms and miss the bump threshold (Codex
// handoff: 0 of 60 one-frame pulses caught at a fixed heading, 60 of 60 when
// turning). Here a sample is taken whenever the game's physics has produced a
// new vertical speed, timed with the high-resolution clock, whatever the
// heading does. Pure logic, tested in tests/test_road.cpp.

#include <algorithm>
#include <cmath>

namespace wb {
namespace road {

struct VerticalSampler {
    double lastT = 0.0;
    float lastVz = 0.0f;
    bool have = false;
    double bounce = 0.0;   // |change of vertical speed| per 60 Hz step, smoothed over ~0.25 s

    struct Out {
        bool sample = false;   // a new physics reading this call
        double accel = 0.0;    // vertical acceleration over it (m/s^2)
        double dt = 0.0;
    };

    void reset() { *this = VerticalSampler{}; }

    // t: seconds (high resolution); vz: vertical speed (m/s); valid: a good
    // reading. Call every script tick; frames where the physics has not moved
    // (the same vz) wait, up to 50 ms.
    Out step(double t, float vz, bool valid) {
        Out o;
        if (!valid || !std::isfinite(vz)) { have = false; return o; }    // lost: start over, no spike after
        if (!have) { have = true; lastT = t; lastVz = vz; return o; }
        const double dt = t - lastT;
        if (dt < 0.004) return o;                                          // too close to time (or the same instant)
        if (dt > 0.5) { lastT = t; lastVz = vz; bounce = 0.0; return o; } // a long gap (pause, loading): start over
        if (vz == lastVz && dt < 0.05) return o;                           // no new physics yet
        o.sample = true;
        o.dt = dt;
        // A change seen across a long frame (30 FPS: 33 ms) counts as one
        // 60 Hz step's worth, like the bounce below: otherwise a kerb hit
        // the physics made in one step reads at half its size at 30 FPS and
        // misses the bump threshold. At 60 Hz and faster it is the real rate.
        o.accel = (vz - lastVz) / std::min(dt, 1.0 / 60.0);
        bounce += (std::fabs(vz - lastVz) * std::min(1.0, 0.0167 / dt) - bounce) * (1.0 - std::exp(-dt / 0.25));
        lastT = t;
        lastVz = vz;
        return o;
    }
};

}  // namespace road
}  // namespace wb
