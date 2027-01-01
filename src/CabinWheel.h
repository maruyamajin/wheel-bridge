// The cabin's steering wheel turned 1:1 with the real wheel (0.9). The game
// builds every skeleton's local poses each frame through one function (the
// one ViceHook's pedBoneRotationSet uses: see PoseProbe.h); for the car's
// steering-wheel bone the game's own pose is replaced by its pose at rest
// turned by the real wheel's angle. Which axis the wheel turns about, and
// which way, is learned from the game's own animation: at rest with the wheel
// centred, then the turn it shows when the wheel is turned. Pure math, tested
// in tests/test_cabin_wheel.cpp.
#pragma once
#include <cstdint>
#include <cmath>

namespace wb::cabin {

struct Quat { double x = 0, y = 0, z = 0, w = 1; };
inline Quat mul(const Quat& a, const Quat& b) {   // a then b in a's frame (as ViceHook's pose code)
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat conj(const Quat& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Quat axisAngle(double ax, double ay, double az, double rad) {
    const double s = std::sin(rad / 2);
    return {ax * s, ay * s, az * s, std::cos(rad / 2)};
}
// Hands that never let go can't follow a wheel of 900 degrees: as far as 100 the one in the car
// turns exactly as yours, from there less and less, to 135 or so (past that the arms would meet). Smooth, and never standing still.
inline double raceTurn(double deg) {
    constexpr double kTrue = 100, kMore = 40;
    const double x = std::fabs(deg) - kTrue;
    return x <= 0 ? deg : std::copysign(kTrue + kMore * x / (x + kMore), deg);
}
inline Quat normalized(Quat q) {
    const double n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (!(n > 1e-9)) return {};
    return {q.x / n, q.y / n, q.z / n, q.w / n};
}

// Learns the wheel from the game's own animation of it: the line it turns about,
// then which way and where its middle is from how its turn goes with the real
// wheel over many poses. (One pose isn't enough: the game's wheel lags, and coming
// back to the middle it once looked like turning the other way.)
struct Learner {
    Quat rest;
    double ax = 0, ay = 0, az = 0;   // the turn axis in the bone's frame, + = the real wheel turned +
    bool haveRest = false, haveAxis = false;
    // For the log: the most the real wheel was turned (fraction of its lock),
    // and the most the game's own pose turned from the first one while it was.
    double maxSteer = 0, maxGameTurnDeg = 0;

    // One game pose of the bone. `steer`: the real wheel, -1..1 of its lock.
    void observe(const Quat& game, double steer) {
        const Quat q = normalized(game);
        maxSteer = std::max(maxSteer, std::fabs(steer));
        if (ready()) return;
        if (!seen_) { first_ = q; seen_ = true; }
        Quat rel = mul(conj(first_), q);
        if (rel.w < 0) rel = {-rel.x, -rel.y, -rel.z, -rel.w};
        const double s = std::sqrt(rel.x * rel.x + rel.y * rel.y + rel.z * rel.z);
        const double deg = 2.0 * std::atan2(s, rel.w) * kDeg;
        maxGameTurnDeg = std::max(maxGameTurnDeg, deg);
        if (!line_) {
            if (deg < 8.0) return;
            lx_ = rel.x / s; ly_ = rel.y / s; lz_ = rel.z / s;
            line_ = true;
        }
        const double y = 2.0 * std::atan2(rel.x * lx_ + rel.y * ly_ + rel.z * lz_, rel.w) * kDeg;
        // Old poses fade out, so a bad start is forgotten.
        const double keep = 1.0 - 1.0 / 600.0;
        n_ = n_ * keep + 1; sx_ = sx_ * keep + steer; sy_ = sy_ * keep + y;
        sxx_ = sxx_ * keep + steer * steer; sxy_ = sxy_ * keep + steer * y; syy_ = syy_ * keep + y * y;
        if (n_ < 90) return;
        const double mx = sx_ / n_, my = sy_ / n_, vx = sxx_ / n_ - mx * mx, vy = syy_ / n_ - my * my, c = sxy_ / n_ - mx * my;
        if (vx < 0.08 * 0.08 || vy < 4.0 || std::fabs(c) < 0.8 * std::sqrt(vx * vy)) return;   // turned enough, and clearly together
        const double k = c > 0 ? 1.0 : -1.0, middle = my - c / vx * mx;
        ax = lx_ * k; ay = ly_ * k; az = lz_ * k;
        rest = normalized(mul(first_, axisAngle(lx_, ly_, lz_, middle / kDeg)));
        haveRest = haveAxis = true;
    }
    bool ready() const { return haveRest && haveAxis; }
    // The pose for the real wheel at `deg` degrees (+ the way learned).
    Quat pose(double deg) const { return mul(rest, axisAngle(ax, ay, az, deg / kDeg)); }
private:
    static constexpr double kDeg = 57.29577951308232;
    Quat first_;
    bool seen_ = false, line_ = false;
    double lx_ = 0, ly_ = 0, lz_ = 0, n_ = 0, sx_ = 0, sy_ = 0, sxx_ = 0, sxy_ = 0, syy_ = 0;
};

// The wheel at rest, without what it was turned about its own axis when it was
// learned: the game's wheel can still be off centre while the real one is
// straight (24 degrees once). A bigger turn is the bone's own, and is kept.
inline Quat straight(const Quat& rest, double ax, double ay, double az) {
    const double d = rest.x * ax + rest.y * ay + rest.z * az;
    const Quat spin = normalized({ax * d, ay * d, az * d, rest.w});
    if (2 * std::atan2(std::fabs(d), std::fabs(rest.w)) > 50 * 3.14159265358979 / 180) return rest;
    return normalized(mul(rest, conj(spin)));
}

// A car never driven before, until its wheel is learned: every car seen so far
// turns its wheel bone about the bone's own y axis, from the pose the skeleton has.
// Only used once the game itself is seen turning it that way.
struct Guess {
    Quat rest;
    bool on = false;
    int fits = 0;
    bool observe(const Quat& game) {
        if (!on) return false;
        const Quat r = mul(conj(rest), normalized(game));
        fits = std::fabs(r.x) < 0.02 && std::fabs(r.z) < 0.02 ? fits + 1 : 0;
        return fits >= 30;
    }
    Learner wheel() const { Learner l; l.rest = rest; l.ay = 1; l.haveRest = l.haveAxis = true; return l; }
};

// Holds still: a place that has stayed within `near` of where it was for `ms`.
struct Settle {
    double x = 0, y = 0, z = 0, ax = 0, ay = 0, az = 0;   // the average, and where it started
    int n = 0;
    uint64_t since = 0;
    bool step(double px, double py, double pz, uint64_t now, uint64_t ms, double nearBy) {
        const double dx = px - ax, dy = py - ay, dz = pz - az;
        if (!n || dx * dx + dy * dy + dz * dz > nearBy * nearBy) { *this = {}; ax = px; ay = py; az = pz; since = now; }
        ++n;
        x += (px - x) / n; y += (py - y) / n; z += (pz - z) / n;
        return n >= 8 && now - since >= ms;
    }
};

// Where an H-pattern stick sits for a gear: column (-1 left .. +1 right,
// reverse beyond) and row (+1 forward, -1 back, 0 neutral). `gear`: -1 N,
// 0 R, 1.. forward gears; `gears`: how many forward gears the car has.
struct StickSpot { double col = 0, row = 0; };
inline StickSpot stickSpot(int gear, int gears) {
    if (gear < 0) return {};
    if (gear == 0) return gears >= 6 ? StickSpot{1.5, -1} : StickSpot{1, -1};   // R: right and back
    const int g = gear > 7 ? 7 : gear;
    const double col = (g - 1) / 2 - 1.0;                                       // 1-2 left, 3-4 middle, 5-6 right, 7 beyond
    return {col, (g % 2) ? 1.0 : -1.0};
}

// Which bone is the gear stick, by where it is (metres in the car: right, ahead, up).
// A bone at the car's origin is its root or a part hung on it: posing one moves
// the whole car apart (Futo), so those are never taken.
struct Spot { double x = 0, y = 0, z = 0; };
inline bool atOrigin(const Spot& s) { return s.x * s.x + s.y * s.y + s.z * s.z < 0.04 * 0.04; }
// Where to look and how far round it. With the steering wheel found: on the middle line,
// 5 cm behind the wheel and 26 cm below it (Elegy and Futo are both within 8 cm of that).
struct StickSearch {
    Spot guess;
    double reach = 0.27;
    static StickSearch fromEye(const Spot& eye) { return {{0.0, eye.y + 0.30, eye.z - 0.45}, 0.27}; }
    static StickSearch fromWheel(const Spot& wheel) { return {{0.0, wheel.y - 0.05, wheel.z - 0.26}, 0.15}; }
    double off(const Spot& s) const {
        const double dx = s.x - guess.x, dy = s.y - guess.y, dz = s.z - guess.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }
    bool takes(const Spot& s) const { return !atOrigin(s) && off(s) < reach; }
};

}  // namespace wb::cabin
