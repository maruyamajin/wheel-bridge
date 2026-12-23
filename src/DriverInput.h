#pragma once

#include "WheelMapping.h"
#include <cstddef>

namespace wb {

// Button 0..63 belongs to the wheel itself (including a G920's stick).
// An accessory can only claim neutral if a gear is mapped to that device.
struct HPattern {
    static constexpr int sequential = -2, neutral = -1;
    int last = neutral;
    uint64_t lastAt = 0;
    bool active = true;
    // How long the last gear is kept after its button lets go. Passing from
    // one gate to the next takes 0.15-0.4 s; keeping the gear that long goes
    // straight 2 -> 3 instead of 2 -> N -> 3 (the game's shift animation and
    // the cabin stick were caught in neutral). Left in neutral, it is N after this.
    uint64_t holdMs = 60;

    template <std::size_t N>
    int sample(uint64_t now, const int (&binding)[8], uint64_t wheel,
               const uint64_t (&buttons)[N], const bool (&online)[N], bool paddle) {
        int gear = neutral;
        bool mapped = false;
        for (int i = 0; i < 8; ++i) {
            const int b = binding[i];
            if (b < 0) continue;
            const auto device = static_cast<std::size_t>(b / 64);
            if (device > N || (device && !online[device - 1])) continue;
            mapped = true;
            const uint64_t down = device ? buttons[device - 1] : wheel;
            if ((down >> (b % 64)) & 1) gear = i;
        }
        if (!mapped) {
            *this = {};
            return sequential;
        }
        // A paddle takes over until a new gear contact, even if the
        // previous contact is still held or in its 60 ms debounce window.
        if (paddle) active = false;
        else if (gear >= 0 && gear != last) active = true;
        if (gear >= 0) {
            last = gear;
            lastAt = now;
        } else if (now - lastAt >= holdMs) {
            last = neutral;
        }
        return active ? last : sequential;
    }
};

// Time actual movement through the configured bite zone. The old fixed
// 15% crossing can occur while the engine is still disconnected.
struct ClutchRelease {
    uint64_t disconnectedAt = 0;
    double bite = 0, travel = 0;
    bool armed = false;

    bool dumpStalls(uint64_t now, double pedal, double newBite, double newTravel,
                    double speed, double throttle) {
        if (bite != newBite || travel != newTravel) {
            armed = false;
            bite = newBite;
            travel = newTravel;
        }
        if (pedal >= bite) {
            disconnectedAt = now;
            armed = true;
            return false;
        }
        if (!armed) return false;
        // Switch mode has no engagement curve. Require a substantial
        // release beyond the switch to distinguish slow takeoffs.
        if (travel == 0 ? pedal > 0.3 * bite : clutchCoupling(pedal, bite, travel) < 0.85)
            return false;
        armed = false;
        return clutchDumpStalls(static_cast<double>(now - disconnectedAt), speed, throttle);
    }
};

// Analog handbrake (0.9.2): the game's handbrake is on or off, so a lever's
// pull sets how much of the time it is held, in 100 ms periods. Under the
// dead zone it is off; from `full` percent on it stays on.
inline bool handbrakePulse(double pulledPct, uint64_t now, double deadPct = 5.0, double fullPct = 85.0) {
    if (!(pulledPct > deadPct)) return false;
    if (pulledPct >= fullPct) return true;
    const double duty = (pulledPct - deadPct) / (fullPct - deadPct);
    constexpr uint64_t kPeriodMs = 100;
    return static_cast<double>(now % kPeriodMs) < duty * kPeriodMs;
}

} // namespace wb
