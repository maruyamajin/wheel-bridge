#pragma once
// The driver's hands and feet (cabin animation): where they should be, and how
// the arm or leg bends to get there. Pure math, tested in
// tests/test_driver_pose.cpp. DriverPose.inl reads the bones and sets them.
//
// Hands hold the rim and turn with it a little way. On a big turn one hand at a
// time lets go, moves back along the rim and takes hold again. When the wheel
// spins fast (a drift correcting itself) both open and let it run through.
#include "CabinWheel.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb::driver {
using cabin::Quat;

struct V { double x = 0, y = 0, z = 0; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, double k) { return {a.x * k, a.y * k, a.z * k}; }
inline double dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double len(V a) { return std::sqrt(dot(a, a)); }
inline V unit(V a) { const double l = len(a); return l > 1e-9 ? a * (1 / l) : V{0, 0, 1}; }
inline V turn(const Quat& q, V v) {
    const V u{q.x, q.y, q.z}, t = cross(u, v) * 2.0;
    return v + t * q.w + cross(u, t);
}
inline Quat about(V axis, double deg) { const V a = unit(axis); return cabin::axisAngle(a.x, a.y, a.z, deg * 3.14159265358979 / 180.0); }
// The shortest turn that takes direction a to b.
inline Quat between(V a, V b) {
    a = unit(a); b = unit(b);
    const double d = dot(a, b);
    if (d < -0.99999) { V n = cross(a, std::fabs(a.x) < 0.8 ? V{1, 0, 0} : V{0, 1, 0}); return about(n, 180); }
    const V c = cross(a, b);
    return cabin::normalized({c.x, c.y, c.z, 1 + d});
}
inline Quat blend(const Quat& a, Quat b, double k) {
    if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = {-b.x, -b.y, -b.z, -b.w};
    return cabin::normalized({a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k, a.w + (b.w - a.w) * k});
}
inline double degreesApart(const Quat& a, const Quat& b) {
    const double d = std::fabs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return 2 * std::acos(std::min(1.0, d)) * 180 / 3.14159265358979;
}
// A rotation from its three axes (columns: where x, y and z point).
inline Quat fromAxes(V x, V y, V z) {
    const double t = x.x + y.y + z.z;
    Quat q;
    if (t > 0) { const double s = std::sqrt(t + 1) * 2; q = {(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, s / 4}; }
    else if (x.x > y.y && x.x > z.z) { const double s = std::sqrt(1 + x.x - y.y - z.z) * 2; q = {s / 4, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s}; }
    else if (y.y > z.z) { const double s = std::sqrt(1 + y.y - x.x - z.z) * 2; q = {(y.x + x.y) / s, s / 4, (z.y + y.z) / s, (z.x - x.z) / s}; }
    else { const double s = std::sqrt(1 + z.z - x.x - y.y) * 2; q = {(z.x + x.z) / s, (z.y + y.z) / s, s / 4, (x.y - y.x) / s}; }
    return cabin::normalized(q);
}

// A limb: upper bone, lower bone, hand or foot. Local poses as the animation has
// them; `parent` and `root` (the shoulder or hip) in the frame of the target.
struct Limb {
    Quat parent;
    V root;
    Quat q[3];
    V lower, end;             // the lower bone's and the end's place in their parents
    struct World { Quat r[3]; V mid, tip; };
    World world() const {
        World w;
        w.r[0] = cabin::mul(parent, q[0]);
        w.mid = root + turn(w.r[0], lower);
        w.r[1] = cabin::mul(w.r[0], q[1]);
        w.tip = w.mid + turn(w.r[1], end);
        w.r[2] = cabin::mul(w.r[1], q[2]);
        return w;
    }
};
// New local poses that put the end at `to`, turned as `facing` (null: it keeps
// its angle to the lower bone). The elbow or knee stays on the side it was, or
// goes toward `bend`. Most of a hand's roll is the forearm's, as in a real arm:
// a wrist hardly twists.
constexpr double kForearmRoll = 0.65;
inline double rollAbout(const Quat& q, V axis) {   // degrees of a turn that go round this axis
    const double d = dot({q.x, q.y, q.z}, unit(axis));
    double a = 2 * std::atan2(d, q.w) * 180 / 3.14159265358979;
    if (a > 180) a -= 360;
    if (a < -180) a += 360;
    return a;
}
inline void reach(const Limb& limb, V to, const Quat* facing, Quat (&out)[3], const V* bend = nullptr, double* roll = nullptr) {
    const Limb::World w = limb.world();
    const double a = len(limb.lower), b = len(limb.end);
    V line = to - limb.root;
    const double away = len(line), d = std::clamp(away, std::fabs(a - b) + 0.01, (a + b) * 0.998);
    line = unit(line);
    const V tip = limb.root + line * d;
    const Quat swing = between(w.tip - limb.root, line);
    V side = bend ? *bend : turn(swing, w.mid - limb.root);
    side = side - line * dot(side, line);
    if (len(side) < 0.005) side = cross(line, std::fabs(line.z) < 0.9 ? V{0, 0, 1} : V{1, 0, 0});
    side = unit(side);
    const double along = (a * a + d * d - b * b) / (2 * d), up = std::sqrt(std::max(0.0, a * a - along * along));
    const V mid = limb.root + line * along + side * up;
    Quat r0 = cabin::mul(swing, w.r[0]);
    r0 = cabin::normalized(cabin::mul(between(turn(r0, limb.lower), mid - limb.root), r0));
    Quat r1 = cabin::mul(r0, limb.q[1]);
    r1 = cabin::normalized(cabin::mul(between(turn(r1, limb.end), tip - mid), r1));
    if (facing && bend) {
        const Quat off = cabin::mul(cabin::mul(cabin::conj(r1), *facing), cabin::conj(limb.q[2]));
        double a = rollAbout(off, limb.end);
        if (roll) { a += 360 * std::round((*roll - a) / 360); *roll = a; }     // no jump past half a turn
        r1 = cabin::normalized(cabin::mul(r1, about(limb.end, kForearmRoll * a)));
    }
    out[0] = cabin::normalized(cabin::mul(cabin::conj(limb.parent), r0));
    out[1] = cabin::normalized(cabin::mul(cabin::conj(r0), r1));
    out[2] = facing ? cabin::normalized(cabin::mul(cabin::conj(r1), *facing)) : limb.q[2];
}

inline double ease(double k) { k = std::clamp(k, 0.0, 1.0); return k * k * (3 - 2 * k); }
inline double toward(double v, double to, double step) { return v < to ? std::min(to, v + step) : std::max(to, v - step); }

// One hand on the rim. angle: how far round from its resting place, degrees;
// lift: 0 on the rim, 1 fully open and off it.
struct Hand {
    enum State { kHold, kMove, kLoose } state = kHold;
    double angle = 0, lift = 0, grip = 0;      // grip: the wheel's angle when this hand sits at rest
    double from = 0, to = 0, t = 0;
};
struct Grip {
    Hand hand[2];
    double last = 0, rate = 0, still = 0, fast = 0;
    bool started = false;
    static constexpr double kMoveS = 0.30, kApart = 95;   // of the 180 degrees between them, 85 stay

    void reset() { *this = Grip{}; }
    // wheel: the real wheel, degrees. limit: how far a hand goes with it.
    // held[i]: that hand is busy elsewhere (the gear stick) and takes hold again after.
    void step(double wheel, double limit, double dt, const bool (&busy)[2]) {
        dt = std::clamp(dt, 0.0, 0.1);
        if (!started) { started = true; last = wheel; for (Hand& h : hand) h.grip = wheel - std::clamp(wheel, -limit * 0.5, limit * 0.5); }
        if (dt > 0) rate += ((wheel - last) / dt - rate) * (1 - std::exp(-dt / 0.05));
        last = wheel;
        fast = std::fabs(rate) > 700 ? fast + dt : 0;
        still = std::fabs(rate) < 60 ? still + dt : 0;
        for (int i = 0; i < 2; ++i) {
            Hand& h = hand[i];
            Hand& other = hand[1 - i];
            const bool otherOff = other.state == Hand::kMove || busy[1 - i];
            if (busy[i]) { h.state = Hand::kHold; h.angle = toward(h.angle, 0, 400 * dt); h.lift = toward(h.lift, 0, dt / 0.12); h.grip = wheel - h.angle; continue; }
            if (h.state != Hand::kLoose && fast > 0.06) { h.state = Hand::kLoose; }
            if (h.state == Hand::kLoose) {
                h.lift = toward(h.lift, 1, dt / 0.10);
                h.angle = toward(h.angle, 0, 500 * dt);
                if (std::fabs(rate) < 300) { h.state = Hand::kMove; h.from = h.angle; h.to = 0; h.t = 0.5; }
                continue;
            }
            if (h.state == Hand::kHold) {
                h.lift = toward(h.lift, 0, dt / 0.12);
                const double want = wheel - h.grip;
                if (std::fabs(want) > limit && !otherOff) {
                    h.state = Hand::kMove; h.t = 0; h.from = std::clamp(want, -limit, limit);
                    h.to = want > 0 ? -limit * 0.45 : limit * 0.45;       // back past its place, ready to pull again,
                    h.to = std::clamp(h.to, other.angle - kApart, other.angle + kApart);   // but never onto the other hand
                } else if (still > 0.45 && std::fabs(wheel) < limit && std::fabs(want - wheel) > 20 && !otherOff) {
                    h.state = Hand::kMove; h.t = 0; h.from = want; h.to = std::clamp(wheel, -limit * 0.8, limit * 0.8);   // the wheel is back: so are the hands
                } else {
                    h.angle = std::clamp(want, -limit, limit);            // waiting its turn: the rim slides through
                    if (std::fabs(want) > limit) h.grip = wheel - h.angle;
                    continue;
                }
            }
            h.t = std::min(1.0, h.t + dt / kMoveS);
            h.angle = h.from + (h.to - h.from) * ease(h.t);
            h.lift = std::max(toward(h.lift, 0, dt / 0.12), std::sin(3.14159265358979 * h.t));
            if (h.t >= 1) { h.state = Hand::kHold; h.grip = wheel - h.angle; }
        }
    }
};

// The steering wheel: its hub, the way the real wheel's degrees turn, the way
// to the driver, the way up on its face, and the size of the rim.
struct Rim { V hub, axis, back, up; double radius = 0.18; };
inline V rimUp(V back, V up) { return unit(up - back * dot(up, back)); }

// A hand's shape, from where its finger bones start: which way they point, which
// way the thumb is and which way the palm faces, all in the hand's own frame.
struct Shape { V dir, across, palm; double size = 0; bool left = true; bool ok() const { return size > 0.05 && size < 0.16; } };
inline Shape shapeOf(V index, V middle, V little, bool left) {
    Shape h;
    h.left = left;
    h.size = len(middle);
    h.dir = unit(middle);
    const V a = index - little;
    h.across = unit(a - h.dir * dot(a, h.dir));
    h.palm = cross(h.dir, h.across) * (left ? 1.0 : -1.0);
    return h;
}
// The hand turned so its fingers point along `dir` and its thumb side along `thumb`.
inline Quat pointed(const Shape& h, V dir, V thumb) {
    dir = unit(dir);
    thumb = unit(thumb - dir * dot(thumb, dir));
    return cabin::normalized(cabin::mul(fromAxes(dir, thumb, cross(dir, thumb)), cabin::conj(fromAxes(h.dir, h.across, cross(h.dir, h.across)))));
}
// A hand holding the rim at quarter to three, gone `deg` round with it and
// `lift` (0..1) open: off the rim toward the driver. `at` is the wrist.
inline V rimGrip(const Shape& h) { return h.dir * (h.size * 0.88) + h.palm * 0.030; }   // where the rim lies in the hand
inline void holdRim(const Rim& r, const Shape& h, double deg, double lift, V& at, Quat& facing, V* touch = nullptr) {
    const V right = cross(r.up, r.back);                       // the driver's right (looking at the wheel)
    const double tilt = 8 * 3.14159265358979 / 180;
    const V out = right * ((h.left ? -1.0 : 1.0) * std::cos(tilt)) + r.up * std::sin(tilt);
    const V along = unit(r.up - out * dot(r.up, out));
    // Fingers reach round the far side of the rim, the palm on its outside.
    const Quat rest = pointed(h, r.back * -0.88 + along * 0.32 - out * 0.12, along);
    const Quat round = about(r.axis, deg);
    const V spoke = turn(round, out);
    facing = cabin::normalized(cabin::mul(about(r.axis, deg * 0.85), rest));   // the wrist gives a little
    const V on = r.hub + spoke * r.radius + r.back * (0.045 * lift) + spoke * (0.020 * lift);
    if (touch) *touch = on;
    at = on - turn(facing, rimGrip(h));
}
// The whole arm for a hand on something. `rest` is how the hand would like to sit
// (its turn), `touch` where its `grip` point has to be. The elbow comes up behind
// the hand as far as an arm does, hanging down and out otherwise, and a wrist
// bends 35 degrees; past that the hand gives way, turning on the spot it holds.
constexpr double kWristBends = 35, kHandGives = 45;
inline double wristBend(const Limb& l, const Quat (&q)[3], V dir) {
    Limb x = l;
    for (int i = 0; i < 3; ++i) x.q[i] = q[i];
    const auto w = x.world();
    return std::acos(std::clamp(dot(unit(w.tip - w.mid), turn(w.r[2], dir)), -1.0, 1.0)) * 180 / 3.14159265358979;
}
inline void armTo(const Limb& limb, const Shape& h, V touch, V grip, const Quat& rest, V hang, Quat (&q)[3], double* roll) {
    Quat facing = rest;
    for (int k = 0; k < 4; ++k) {
        const V dir = turn(facing, h.dir), at = touch - turn(facing, grip);
        const V bend = unit(dir * -0.75 + hang);
        double keep = roll ? *roll : 0;
        reach(limb, at, &facing, q, &bend, &keep);
        Limb x = limb;
        for (int i = 0; i < 3; ++i) x.q[i] = q[i];
        const auto w = x.world();
        const V fore = unit(w.tip - w.mid);
        const double angle = std::acos(std::clamp(dot(fore, dir), -1.0, 1.0)) * 180 / 3.14159265358979;
        const double given = degreesApart(facing, rest);
        if (k == 3 || angle < kWristBends + 0.5 || given > kHandGives - 0.5) { if (roll) *roll = keep; return; }
        const V axis = cross(dir, fore);
        if (len(axis) < 1e-6) { if (roll) *roll = keep; return; }
        facing = cabin::normalized(cabin::mul(about(axis, std::min(angle - kWristBends, kHandGives - given)), facing));
    }
}

// A hand on top of the gear stick's knob.
inline void holdKnob(const Shape& h, V knob, V fwd, V right, V up, V& at, Quat& facing) {
    facing = pointed(h, fwd * 0.90 - up * 0.32, right * (h.left ? 1.0 : -1.0));
    at = knob - turn(facing, h.dir * (h.size * 0.80) + h.palm * 0.035);
}
// A finger as the animation has it: each bone's own turn and its place in the one
// before. This game's fingers start with a bone inside the palm (2.5 cm from the
// wrist, 2026-12-26), so the knuckle is the first bone at least 5 cm out.
struct Finger {
    Quat q[4];
    V at[4];
    int bones = 4, knuckle = 0;
    V place(int j) const {                                     // where bone j starts, in the hand's frame
        V p = at[0]; Quat r = q[0];
        for (int i = 1; i <= j; ++i) { p = p + turn(r, at[i]); r = cabin::mul(r, q[i]); }
        return p;
    }
    void find() { knuckle = 0; while (knuckle + 2 < bones && len(place(knuckle)) < 0.05) ++knuckle; }
    // Curled `first` degrees at the knuckle and `second` in all at the next joint,
    // from any pose: new turns for bones knuckle and knuckle + 1.
    void curl(const Shape& h, double first, double second, Quat& out0, Quat& out1) const {
        const V hinge = cross(h.dir, h.palm);                  // turns the fingers into the palm
        Quat before;
        for (int i = 0; i < knuckle; ++i) before = cabin::mul(before, q[i]);
        const V next0 = at[knuckle + 1], next1 = knuckle + 2 < bones ? at[knuckle + 2] : next0;
        const Quat r = cabin::mul(before, q[knuckle]);
        const Quat r0 = cabin::normalized(cabin::mul(between(turn(r, next0), turn(about(hinge, first), h.dir)), r));
        const Quat was = cabin::mul(r0, q[knuckle + 1]);
        const Quat r1 = cabin::normalized(cabin::mul(between(turn(was, next1), turn(about(hinge, second), h.dir)), was));
        out0 = cabin::normalized(cabin::mul(cabin::conj(before), r0));
        out1 = cabin::normalized(cabin::mul(cabin::conj(r0), r1));
    }
};

// The thumb along the rim, its end closing over it: turns for its second and
// third bones, whatever pose it had.
inline void thumbOver(const Finger& t, const Shape& h, double open, Quat& out1, Quat& out2) {
    const V first = unit(h.across * 0.80 + h.dir * 0.40 + h.palm * (0.40 - 0.35 * open)), last = unit(h.across * 0.70 + h.dir * 0.25 + h.palm * (0.70 - 0.60 * open));
    const Quat r = cabin::mul(t.q[0], t.q[1]);
    const Quat r1 = cabin::normalized(cabin::mul(between(turn(r, t.at[2]), first), r));
    const Quat was = cabin::mul(r1, t.q[2]);
    const Quat r2 = cabin::normalized(cabin::mul(between(turn(was, t.bones > 3 ? t.at[3] : t.at[2]), last), was));
    out1 = cabin::normalized(cabin::mul(cabin::conj(t.q[0]), r1));
    out2 = cabin::normalized(cabin::mul(cabin::conj(r1), r2));
}

// The feet, from the pedals: how far to move (right, forward, up in metres) and
// how far the toes go down (degrees).
struct Foot { V move; double pitch = 0; };
struct Feet {
    double onBrake = 0, onClutch = 0;
    Foot right, left;
    void step(double gas, double brake, double clutch, double dt) {
        dt = std::clamp(dt, 0.0, 0.1);
        onBrake = toward(onBrake, brake > 0.03 && brake >= gas * 0.5 ? 1 : gas > 0.03 || brake < 0.01 ? 0 : onBrake, dt / 0.13);
        onClutch = toward(onClutch, clutch > 0.03 ? 1 : 0, dt / 0.13);
        const double b = ease(onBrake), c = ease(onClutch), hop = std::sin(3.14159265358979 * b);
        const double press = gas * (1 - b) + brake * b;
        right.move = {-0.105 * b, 0.010 * press - 0.015 * hop, 0.020 * hop + 0.012 * b};
        right.pitch = 13.0 * press - 5.0 * hop;
        left.move = {0.05 * c, 0.02 * c + 0.055 * clutch, 0.015 * c};
        left.pitch = 12.0 * clutch;
    }
};

// The game's tag for a bone name (as GET_PED_BONE_INDEX takes it).
inline int boneTag(const char* name) {
    uint32_t h = 0;
    for (; *name; ++name) {
        const uint32_t ch = static_cast<uint8_t>(*name >= 'a' && *name <= 'z' ? *name - 32 : *name);
        h = (h << 4) + ch;
        const uint32_t g = h & 0xF0000000u;
        if (g) h ^= g >> 24;
        h &= ~g;
    }
    return static_cast<int>(h % 0xFE8F + 0x170);
}
}  // namespace wb::driver
