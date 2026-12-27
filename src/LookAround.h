#pragma once
// Looking around while driving: held buttons, the wheel's own D-pad or a
// controller's right stick turn the view, and it is back the moment they are let
// go. Pure logic, tested. Yaw is positive to the left, as in Camera.h.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb::look {

enum DpadMode { kDpadOff = 0, kDpadGame = 1, kDpadLook = 2 };

struct Held {
    int side = 0;        // +1 left, -1 right, 0 neither (or both)
    bool back = false;
    bool front = false;  // with a side: half way to it (10-11 or 1-2 o'clock)
    bool any() const { return side != 0 || back; }
};

// The D-pad's angle (hundredths of a degree, 0 up, clockwise; low word 0xFFFF
// centred). Up with a side looks half way, down with a side back over that
// shoulder. Up alone is a press of its own (UpTap).
inline Held fromHat(unsigned long pov) {
    Held h;
    if ((pov & 0xFFFF) == 0xFFFF) return h;
    if (pov >= 3000 && pov <= 15000) h.side = -1;
    else if (pov >= 21000 && pov <= 33000) h.side = 1;
    h.back = pov >= 12000 && pov <= 24000;
    h.front = h.side && (pov <= 6000 || pov >= 30000);
    return h;
}
inline bool hatUp(unsigned long pov) {
    return (pov & 0xFFFF) != 0xFFFF && (pov >= 34000 || pov <= 2000);
}
// Up on the D-pad, tapped: seen when it is let go, and only if it was up alone all
// the time, so rolling over up on the way to a corner does nothing.
class UpTap {
public:
    bool step(unsigned long pov, uint64_t now) {                 // true for a moment, like a short press
        if ((pov & 0xFFFF) == 0xFFFF) {
            if (since_ && alone_ && now - since_ < 700) until_ = now + 80;
            since_ = 0; alone_ = true;
        } else {
            if (!since_) since_ = now ? now : 1;
            if (!hatUp(pov)) alone_ = false;
        }
        return now < until_;
    }
private:
    uint64_t since_ = 0, until_ = 0; bool alone_ = true;
};

// Where to look, in degrees. `now` picks the shorter way round to straight back.
inline double target(Held h, double angle, double now) {
    if (h.back) return h.side ? h.side * std::max(135.0, angle) : (now < -1.0 ? -180.0 : 180.0);
    if (h.side && h.front) return h.side * std::min(45.0, angle * 0.65);
    return h.side * angle;
}

// A controller's right stick (x right +, y up +, -1..1): the view goes where it
// points. Fine near the middle, far round at the edge.
struct Gaze { double yaw = 0, pitch = 0; };
inline bool stickHeld(double x, double y) { return std::hypot(x, y) > 0.14; }
inline Gaze fromStick(double x, double y) {
    const double r = std::hypot(x, y);
    if (!stickHeld(x, y)) return {};
    const double g = std::pow(std::min(1.0, (r - 0.14) / 0.82), 1.4) / r;
    return {-std::clamp(x * g, -1.0, 1.0) * 150.0, std::clamp(y * g, -1.0, 1.0) * 35.0};
}

// The view travels in glides the game itself draws, each a set time long. A new
// look doesn't wait for a slow one (the head's own swing) to end.
struct Glides {
    Gaze sent;                   // the look the last glide went to
    uint64_t at = 0; double ms = 0;
    struct Next { bool go = false, quick = false; double ms = 0; Gaze look; };
    Next next(Gaze want, bool looking, bool stick, uint64_t now, double usual, double early) const {
        Next n;
        const double dy = want.yaw - sent.yaw, dp = want.pitch - sent.pitch;
        const bool changed = std::fabs(dy) > 0.3 || std::fabs(dp) > 0.3;
        n.quick = changed || looking;
        n.look = {sent.yaw + std::clamp(dy, -110.0, 110.0), want.pitch};          // round to the back in two: always the same way
        n.ms = !n.quick ? usual : stick ? 70.0 : looking ? 130.0 : 100.0;
        n.go = !at || double(now - at) + early >= ms || (changed && ms > 150.0);
        return n;
    }
    void went(const Next& n, uint64_t now) { sent = n.look; at = now; ms = n.ms; }
    void reset() { *this = Glides{}; }
};

// Turning the view there without glides: quick, without a jump; quicker still
// back to the road. dt in seconds.
inline double ease(double now, double to, double dt) {
    if (!(dt > 0)) return now;
    const double v = now + (to - now) * (1.0 - std::exp(-std::min(dt, 0.2) / (std::fabs(to) < std::fabs(now) ? 0.035 : 0.055)));
    return std::fabs(to - v) < 0.05 ? to : v;
}

} // namespace wb::look
