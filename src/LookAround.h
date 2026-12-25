#pragma once
// Looking around from the wheel: held buttons, or the wheel's own D-pad, turn
// the view left, right or back, and it returns when they are let go. Pure
// logic, tested. Yaw is positive to the left, as in Camera.h.
#include <algorithm>
#include <cmath>

namespace wb::look {

enum DpadMode { kDpadOff = 0, kDpadGame = 1, kDpadLook = 2 };

struct Held {
    int side = 0;        // +1 left, -1 right, 0 neither (or both)
    bool back = false;
    bool any() const { return side != 0 || back; }
};

// The D-pad's angle (hundredths of a degree, 0 up, clockwise; low word 0xFFFF
// centred). Down with a side looks back over that shoulder. Up is a press of its
// own (first person on / off), so its diagonals only look to the side.
inline Held fromHat(unsigned long pov) {
    Held h;
    if ((pov & 0xFFFF) == 0xFFFF) return h;
    if (pov >= 3000 && pov <= 15000) h.side = -1;
    else if (pov >= 21000 && pov <= 33000) h.side = 1;
    h.back = pov >= 12000 && pov <= 24000;
    return h;
}
inline bool hatUp(unsigned long pov) {
    return (pov & 0xFFFF) != 0xFFFF && (pov >= 34000 || pov <= 2000);
}

// Where to look, in degrees. `now` picks the shorter way round to straight back.
inline double target(Held h, double angle, double now) {
    if (h.back) return h.side ? h.side * std::max(135.0, angle) : (now < -1.0 ? -180.0 : 180.0);
    return h.side * angle;
}

// Turning the view there: quick, without a jump. dt in seconds.
inline double ease(double now, double to, double dt) {
    if (!(dt > 0)) return now;
    const double v = now + (to - now) * (1.0 - std::exp(-std::min(dt, 0.2) / 0.07));
    return std::fabs(to - v) < 0.05 ? to : v;
}

} // namespace wb::look
