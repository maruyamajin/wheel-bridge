#pragma once

#include <cstdint>
#include <cstdlib>

namespace wb {

inline bool smoothG920(uint16_t vid, uint16_t pid, bool enabled) {
    return enabled && vid == 0x046D && pid == 0xC262;
}

// Keep the short DirectInput expiry even when the program stops servicing
// effects. The G920 experiment changes command cadence only, never gain.
constexpr uint32_t effectLifeMs = 300;
constexpr uint32_t g920UpdateMs = 16;
struct G920Schedule {
    uint64_t renewedAt = 0, movedAt = 0;
    long reference = 0;

    bool renew(uint64_t now, long steering, bool running, uint64_t springSentAt) {
        if (!running) {
            renewedAt = movedAt = now;
            reference = steering;
            return true;
        }
        if (std::labs(steering - reference) >= 24) {
            movedAt = now;
            reference = steering;
        }
        // Prefer the next quiet moment. With continuous movement start
        // renewing at 224 ms, leaving time for the next poll and driver.
        if (now - springSentAt < g920UpdateMs) return false;
        const uint64_t interval = now - movedAt >= 64 ? 160 : 224;
        if (now - renewedAt < interval) return false;
        renewedAt = now;
        return true;
    }
};

} // namespace wb
