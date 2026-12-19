#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>

namespace wb {

// One road-speed reference per driver session. While the clutch is open,
// engine RPM can drop to idle even though the wheels are still turning at
// the same speed. Keep the ratio-independent reference through neutral.
class HDownshift {
    struct Reference {
        uint32_t session;
        float shaftPerSpeed; // engine rad/s divided by gear ratio and road speed
    };
    static_assert(std::atomic<Reference>::is_always_lock_free, "physics callback must not block");
    std::atomic<Reference> reference{Reference{0, 0}};

public:
    // Called for forward gears only. target == -1 records the last coupled
    // reading as the stick moves out of gear. A replacement gearbox in the
    // same car can still use that reference with its own target ratio.
    bool refuse(uint32_t session, int held, int engaged, int target, bool coupled,
                const float* ratios, double speed, double engine, double top, double limit) {
        if (!ratios || !(top > 0) || !std::isfinite(top)) return false;
        speed = std::fabs(speed);
        const double from = std::fabs(ratios[engaged]);
        const bool valid = from > 0 && std::isfinite(from) && std::isfinite(engine) && engine > 0;
        // At low speed a slipping clutch or idle control dominates the RPM.
        // Avoid learning an absurdly high ratio from a near-stationary car.
        if (coupled && valid && speed >= 5.0 && engine >= 0.20 * top) {
            reference.store({session, static_cast<float>(engine / from / speed)}, std::memory_order_relaxed);
        }
        if (target < 0 || (target >= held && target >= engaged)) return false;
        // At a stop, free revving with an open clutch is not road RPM.
        if (!coupled && speed < 0.4) return false;
        const double to = std::fabs(ratios[target]);
        if (!(to > 0) || !std::isfinite(to)) return false;

        const Reference ref = reference.load(std::memory_order_relaxed);
        if (!coupled && ref.session == session && ref.shaftPerSpeed > 0 && std::isfinite(ref.shaftPerSpeed))
            return speed * ref.shaftPerSpeed * to > top * limit;

        // First shift before a coupled sample: use the original RPM test.
        // Keep a rejected projection while waiting, so the next neutral
        // update cannot defeat the refusal merely by dropping to idle.
        if (!valid || engine * to / from <= top * limit) return false;
        if (speed >= 5.0)
            reference.store({session, static_cast<float>(engine / from / speed)}, std::memory_order_relaxed);
        return true;
    }
};

} // namespace wb
