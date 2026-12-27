#pragma once

// Quick shifts. The game changes gear in three steps, seen in 295 recorded
// shifts: its clutch opens (about 0.05 s), a timer counts up to a time set per
// car (0.08 s in quick cars, 0.35 s in slow ones), then the gear changes and
// the clutch closes (about 0.1 s). With manual gears the driver's hand and foot
// already took that time. So the wait is skipped, and with the clutch pedal
// down the game's own clutch is not waited for either.
// Pure logic, tested in tests/test_quick_shift.cpp.

#include <cmath>

namespace wb {

constexpr float kShiftWaited = 1.0f;      // seconds on the timer: longer than any car's wait

// Before the game's gearbox update. timer, clutch: the gearbox's own fields;
// target: where its clutch is going (0 open, 1 closed). Returns whether a wait was skipped.
inline bool quickShift(int engaged, int wanted, float& timer, float& clutch, float target, bool pedalDown) {
    if (!std::isfinite(timer) || !(timer >= 0.0f && timer < 60.0f) ||
        !(clutch >= 0.0f && clutch <= 1.0f) || !(target == 0.0f || target == 1.0f)) return false;   // not what we know: hands off
    if (engaged == wanted) {
        if (pedalDown && target == 1.0f) clutch = 1.0f;       // the pedal keeps the drive open
        return false;
    }
    if (pedalDown && target == 0.0f) clutch = 0.0f;
    if (timer >= kShiftWaited) return false;
    timer = kShiftWaited;
    return true;
}

}  // namespace wb
