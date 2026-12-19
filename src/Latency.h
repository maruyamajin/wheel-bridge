#pragma once

#include <cmath>

namespace wb {

// In reverse, RT may be the brake. Time only unambiguous forward throttle
// sent to a known player gearbox. Never infer latency from pedal travel.
inline bool canTimeThrottle(int gear, double brake, bool linked, bool blocked) {
    return gear > 0 && brake >= 0 && brake <= 0.02 && linked && !blocked;
}

struct LatencyPress {
    double restSince = -1, rampSince = -1;

    // The wheel may report several intermediate values on the way to
    // 10%. Preserve a qualified rest during that short ramp, but don't
    // count a long hold at 5% or let ramp time finish a short rest.
    bool crossedTen(double nowMs, double throttle) {
        if (!std::isfinite(throttle)) {
            *this = {};
            return false;
        }
        if (throttle < 0.03) {
            if (rampSince >= 0 || restSince < 0) restSince = nowMs;
            rampSince = -1;
            return false;
        }
        if (rampSince < 0) rampSince = nowMs;
        if (restSince < 0 || rampSince - restSince < 300 || nowMs - rampSince > 150) {
            *this = {};
            return false;
        }
        if (throttle < 0.10) return false;
        *this = {};
        return true;
    }
};

inline bool validLatency(double first, double half) {
    return first >= 0 && first < 500 && half >= 0 && half < 500;
}

} // namespace wb
