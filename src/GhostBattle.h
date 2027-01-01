#pragma once
// A race against the ghost from a start of its own: the black screen while the car is taken
// there, three seconds of countdown, and the start itself, standing or at the ghost's speed.
// And what goes with it: when two cars may touch, and where something is on the screen.
// Logic only, without the game (ReplayGhost.inl has that).
#include <algorithm>
#include <cmath>

#include "Camera.h"

namespace wb::battle {
using cam::Vec;

enum Start { kStanding, kRolling, kMyself, kStarts };
constexpr const char* kStartNames[kStarts] = {"Standing", "Rolling", "Drive there myself"};

class Stage {
public:
    enum Phase { kOff, kClosing, kPlacing, kCounting, kPushing };
    static constexpr double kFade = 0.25, kCount = 3, kPush = 0.4, kHoldLeast = 0.5, kHoldMost = 20;
    struct Now {
        double dark = 0;
        bool put = false;          // this tick: to the start with it
        bool hold = false;         // it is kept there
        bool go = false;           // this tick: the race begins
        bool push = false;         // it is carried along at the ghost's speed
        bool beep = false;         // a new number, or go
        bool gaveUp = false;       // this tick: the road never came
        int number = 0;            // 3, 2, 1; 0: none
    };
    Phase phase = kOff;
    bool on() const { return phase != kOff; }
    void begin(bool rolling) { *this = {}; phase = kClosing; rolling_ = rolling; }
    void stop() { *this = {}; }
    // real: seconds. ready: the road is there, and the ghost.
    Now step(double real, bool ready) {
        Now n;
        real = std::clamp(real, 0.0, 0.25);
        t_ += real;
        switch (phase) {
            case kOff: break;
            case kClosing:
                n.dark = std::min(1.0, t_ / kFade);
                if (t_ >= kFade + 0.05) { phase = kPlacing; t_ = 0; n.put = n.hold = true; n.dark = 1; }
                break;
            case kPlacing:
                n.hold = true; n.dark = 1;
                if (t_ > kHoldMost && !ready) { phase = kOff; n.gaveUp = true; break; }
                if (t_ < kHoldLeast || !ready) break;
                phase = kCounting; t_ = 0; said_ = 0;
                break;
            case kCounting: {
                n.hold = true;
                n.dark = std::max(0.0, 1 - t_ / kFade);
                if (t_ >= kCount) { n.go = n.beep = true; n.hold = false; n.push = rolling_; phase = rolling_ ? kPushing : kOff; t_ = 0; break; }
                n.number = std::clamp(static_cast<int>(std::ceil(kCount - t_ - 1e-9)), 1, 3);
                n.beep = n.number != said_;
                said_ = n.number;
                break;
            }
            case kPushing:
                n.push = t_ < kPush;
                if (!n.push) phase = kOff;
                break;
        }
        return n;
    }

private:
    double t_ = 0;
    int said_ = 0;
    bool rolling_ = false;
};

// Two cars may touch once there is air between them, and not while one is deep inside the
// other (at the start, or when the ghost comes back over you): the game would throw yours away.
class Contact {
public:
    static constexpr double kClear = 0.3, kDeep = 0.7, kHigh = 1.3;
    // at: your car from the ghost, in the ghost's own axes (x right, y ahead). yaw: how far it is
    // turned against it. side, front: half of a car.
    static double air(const Vec& at, double yaw, double side, double front) {
        const double c = std::fabs(std::cos(yaw)), s = std::fabs(std::sin(yaw));
        return std::max({std::fabs(at.x) - side - (c * side + s * front), std::fabs(at.y) - front - (c * front + s * side), std::fabs(at.z) - kHigh});
    }
    bool step(double air) { on = on ? air > -kDeep : air > kClear; return on; }
    bool on = false;
};

// Where a point of the world is in the picture. angles: the camera's, degrees (pitch, roll, yaw).
struct Spot { bool seen = false; double x = 0.5, y = 0.5; int side = 1; double away = 0; };      // side: -1 left, 1 right of where you look
inline Spot spotOf(const Vec& p, const Vec& eye, const Vec& angles, double fov, double aspect) {
    constexpr double k = 3.14159265358979 / 180;
    const double cx = std::cos(angles.x * k), sx = std::sin(angles.x * k), cy = std::cos(angles.y * k), sy = std::sin(angles.y * k), cz = std::cos(angles.z * k), sz = std::sin(angles.z * k);
    const Vec right{cz * cy - sz * sx * sy, sz * cy + cz * sx * sy, -cx * sy}, ahead{-sz * cx, cz * cx, sx}, up{cz * sy + sz * sx * cy, sz * sy - cz * sx * cy, cx * cy};
    const Vec d = p - eye;
    auto on = [&](const Vec& a) { return d.x * a.x + d.y * a.y + d.z * a.z; };
    const double r = on(right), f = on(ahead), u = on(up), t = std::tan(std::clamp(fov, 1.0, 170.0) * k / 2);
    Spot s;
    s.away = cam::length(d);
    s.side = r < 0 ? -1 : 1;
    if (f > 0.1) {
        s.x = 0.5 + r / f / t / std::max(0.1, aspect) / 2;
        s.y = 0.5 - u / f / t / 2;
        s.seen = s.x > 0.04 && s.x < 0.96 && s.y > 0.04 && s.y < 0.96;
    }
    return s;
}
}  // namespace wb::battle
