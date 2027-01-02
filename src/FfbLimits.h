// Force limits for Wheel Bridge: soft clipping and an endstop at the car's
// steering lock. Pure math, no Windows, so it is tested on any platform.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb {

// Soft clipping: forces up to the knee pass unchanged; above it they bend
// smoothly toward the ceiling instead of hitting a flat limit, so a strong
// corner still builds a little and the rim never goes dead at the top.
// `force` is signed (-..+), `knee` 0..1 is where bending starts as a share
// of the ceiling, `ceiling` 0..1 is the most it ever gives. The slope is 1
// at the knee (no kink) and the curve never reaches the ceiling.
inline double softClip(double force, double knee, double ceiling = 1.0) {
    ceiling = std::clamp(ceiling, 0.05, 1.0);
    knee = std::clamp(knee, 0.0, 0.99);
    const double start = knee * ceiling;
    const double mag = std::fabs(force);
    if (!(mag > start)) return force;
    const double room = ceiling - start;
    const double bent = start + room * std::tanh((mag - start) / room);
    return std::copysign(bent, force);
}

// Room the steering force leaves for vibrations (road, kerbs, ABS, engine):
// the wheel adds them on top, so a spring already at full force would cut
// off half of every shake. At most 30 % of the force is kept free.
inline double vibrationCeiling(double vibration) {
    return 1.0 - std::clamp(vibration, 0.0, 0.3);
}

// Where the game's steering runs out: the wheel position (fraction of half
// the rotation) at which the stick reaches full lock for this steering
// gain. 1 or more means the wheel's own end comes first (no endstop).
inline double lockFraction(double gain) {
    if (!(gain > 0.01)) return 1.0;
    return std::min(1.0, 1.0 / gain);
}

// Endstop: past the car's steering lock, turning further does nothing, so
// the rim pushes back like a steering rack at its end. `pos` is the wheel
// position (-1..1 of half the rotation, any side), `lock` the lockFraction,
// `ramp` the travel (same units) over which it firms up to `strength`
// (0..1). Returns the force toward center, with the sign convention of
// centeringForce (negative for a wheel turned to the positive side).
inline double endstopForce(double pos, double lock, double ramp, double strength) {
    if (!(lock < 0.98) || !(strength > 0.0)) return 0.0;
    const double past = std::fabs(pos) - lock;
    if (!(past > 0.0)) return 0.0;
    const double r = std::max(ramp, 1e-3);
    const double t = std::clamp(past / r, 0.0, 1.0);
    const double f = std::clamp(strength, 0.0, 1.0) * t * t * (3.0 - 2.0 * t);
    return pos > 0.0 ? -f : f;
}

// The lock point follows the steering gain as speed changes it, gliding
// (time constant `tau` seconds) so the end never jumps under the hands.
// Widening (slowing down) follows twice as fast as narrowing.
struct LockGlide {
    double value = 1.0;
    bool started = false;
    double step(double target, double dt, double tau = 0.3) {
        if (!started || !(dt >= 0.0) || dt > 1.0) { value = target; started = true; return value; }
        const double t = target > value ? tau * 0.5 : tau;
        value += (target - value) * (1.0 - std::exp(-dt / t));
        return value;
    }
};

// The rim held at its full lock against the centering force. Nearly always
// that is the driver turning out of a tight spot, so the force only eases to
// kRest and is back a second after the rim leaves the lock (issue #12: it used
// to stay off until the game was restarted). A force that pushes the wrong way
// looks different: the rim falls back into the same lock again and again.
struct LockGuard {
    static constexpr double kAt = 0.965, kLeft = 0.93, kMiddle = 0.5, kRest = 0.35;
    static constexpr int kStrikes = 3;
    bool resting = false, off = false;
    int strikes = 0;
    void reset() { *this = LockGuard{}; }
    // pos: the rim, -1..1. pulling: the centering force is noticeable and no
    // slide wants this lock. holdMs: how long at the lock before it eases.
    // True once the rim fell back kStrikes times: the force is wrong.
    bool step(uint64_t now, double pos, bool pulling, uint64_t holdMs) {
        if (off) return false;
        const double mag = std::fabs(pos);
        const int at = pos < 0 ? -1 : 1;
        if (mag < kMiddle || (!resting && leftAt && now - leftAt > 1500 && mag < kLeft)) strikes = 0;
        if (resting) {
            if (mag < kLeft) { resting = false; leftAt = now; side = lastSide; since = 0; }
            return false;
        }
        if (mag < kAt || !pulling) { since = 0; return false; }
        if (!since) { since = now; back = leftAt && side == at && now - leftAt < 1500; }
        if (now - since < holdMs) return false;
        resting = true; restAt = now; lastSide = at; since = 0;
        strikes = back ? strikes + 1 : 0;
        return strikes >= kStrikes;
    }
    // What is left of the centering force.
    double scale(uint64_t now) const {
        if (off) return 0.0;
        if (resting) return 1.0 - (1.0 - kRest) * std::min(1.0, static_cast<double>(now - restAt) / 300.0);
        if (!leftAt) return 1.0;
        return kRest + (1.0 - kRest) * std::min(1.0, static_cast<double>(now - leftAt) / 1000.0);
    }
private:
    uint64_t since = 0, restAt = 0, leftAt = 0;
    int side = 0, lastSide = 0;
    bool back = false;
};

}  // namespace wb
