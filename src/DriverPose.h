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
    double foreRoll = 0.65;   // how much of a hand's roll the forearm bone takes (0 with twist bones: they spread it)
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
// goes toward `bend`. A hand's roll is spread along the forearm, as in a real arm:
// a wrist hardly twists.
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
        r1 = cabin::normalized(cabin::mul(r1, about(limb.end, limb.foreRoll * a)));
    }
    out[0] = cabin::normalized(cabin::mul(cabin::conj(limb.parent), r0));
    out[1] = cabin::normalized(cabin::mul(cabin::conj(r0), r1));
    out[2] = facing ? cabin::normalized(cabin::mul(cabin::conj(r1), *facing)) : limb.q[2];
}

// The small bones along an arm that carry its twist and its muscles, and what is
// worn there (a watch). `rest`: the bone's own pose in the skeleton; t: how far
// along the arm bone it sits, 0..1. The arm's own pose decides theirs.
inline double twistOf(const Quat& now, const Quat& rest, V axis) { return rollAbout(cabin::mul(now, cabin::conj(rest)), axis); }
inline Quat foreHelper(const Quat& rest, double t, const Quat& hand, const Quat& handRest, V axis) {
    const Quat off = cabin::normalized(cabin::mul(hand, cabin::conj(handRest)));          // what the wrist does, in the forearm's frame
    const double roll = rollAbout(off, axis);
    const Quat bend = cabin::mul(cabin::conj(about(axis, roll)), off);
    t = std::clamp(t, 0.0, 1.0);
    Quat q = about(axis, roll * t);
    if (t > 0.9) q = cabin::mul(q, blend({}, bend, 0.5));                                  // at the wrist: half its bend too
    return cabin::normalized(cabin::mul(q, rest));
}
inline Quat upperHelper(const Quat& rest, double t, const Quat& upper, const Quat& upperRest, V axis) {
    const double roll = rollAbout(cabin::mul(cabin::conj(upperRest), upper), axis);
    return cabin::normalized(cabin::mul(about(axis, -roll * (1 - std::clamp(t, 0.0, 1.0))), rest));
}

// Something worn that the game carries along with its own arm (a watch): where it
// sits on the bone it is worn on, learned from the game's own pose, then put back
// on that bone as we pose it. All in the frame of the body.
struct Spot { Quat q; V at; };
inline Spot on(const Spot& bone, const Spot& local) { return {cabin::normalized(cabin::mul(bone.q, local.q)), bone.at + turn(bone.q, local.at)}; }
inline Spot off(const Spot& bone, const Spot& world) { return {cabin::normalized(cabin::mul(cabin::conj(bone.q), world.q)), turn(cabin::conj(bone.q), world.at - bone.at)}; }
struct Worn {
    Spot local;
    int n = 0, odd = 0;
    // One look at the game's own pose. It must sit in one place on the bone.
    void see(const Spot& bone, const Spot& thing) {
        const Spot now = off(bone, thing);
        if (n && (len(now.at - local.at) > 0.02 || degreesApart(now.q, local.q) > 25)) { if (++odd > 20) { n = 0; odd = 0; } return; }
        n = std::min(n + 1, 40);
        local.at = local.at + (now.at - local.at) * (1.0 / n);
        local.q = n == 1 ? now.q : blend(local.q, now.q, 1.0 / n);
    }
    bool ok() const { return n >= 15 && len(local.at) < 0.13; }
};

inline double ease(double k) { k = std::clamp(k, 0.0, 1.0); return k * k * (3 - 2 * k); }
inline double toward(double v, double to, double step) { return v < to ? std::min(to, v + step) : std::max(to, v - step); }

// Slow away, slow in, no jerk at either end.
inline double glide(double k) { k = std::clamp(k, 0.0, 1.0); return k * k * k * (10 + k * (6 * k - 15)); }

// One hand on the rim. angle: how far round from its resting place, degrees;
// lift: 0 on the rim, 1 clear of it; open: 0 fingers closed round it, 1 open.
struct Hand {
    enum State { kHold, kMove, kLoose } state = kHold;
    double angle = 0, lift = 0, open = 0, grip = 0;      // grip: the wheel's angle when this hand sits at rest
    double from = 0, to = 0, t = 0, held = 1, takes = 0.4;
};
struct Grip {
    Hand hand[2];
    double last = 0, rate = 0, still = 0, fast = 0;
    bool started = false;
    static constexpr double kOpens = 0.62;      // a moving hand is half open, not spread
    static constexpr double kStretch = 25;     // how far past the limit an arm still goes
    static constexpr double kApart = 95;        // of the 180 degrees between them, 85 stay

    void reset() { *this = Grip{}; }
    // A race car's short steering: both hands stay where they hold it, whatever the wheel does.
    void fixed(double wheel, double dt) {
        dt = std::clamp(dt, 0.0, 0.1);
        if (!started) { started = true; last = wheel; for (Hand& h : hand) h.angle = wheel; }
        if (dt > 0) rate += ((wheel - last) / dt - rate) * (1 - std::exp(-dt / 0.05));
        for (Hand& h : hand) {
            const double off = (h.angle - last) * std::exp(-dt / 0.10);      // (from where it was when this was switched on)
            h.state = Hand::kHold; h.held = 1; h.grip = 0;
            h.angle = wheel + (std::fabs(off) < 0.01 ? 0 : off);
            h.lift = toward(h.lift, 0, dt / 0.12); h.open = toward(h.open, 0, dt / 0.16);
        }
        last = wheel; fast = still = 0;
    }
    // wheel: the real wheel, degrees. limit: how far a hand goes with it.
    // busy[i]: that hand is elsewhere (the gear stick) and takes hold again after.
    void step(double wheel, double limit, double dt, const bool (&busy)[2]) {
        dt = std::clamp(dt, 0.0, 0.1);
        if (!started) { started = true; last = wheel; for (Hand& h : hand) h.grip = wheel - std::clamp(wheel, -limit * 0.5, limit * 0.5); }
        if (dt > 0) rate += ((wheel - last) / dt - rate) * (1 - std::exp(-dt / 0.05));
        last = wheel;
        fast = std::fabs(rate) > 520 ? fast + dt : 0;
        still = std::fabs(rate) < 60 ? still + dt : 0;
        auto start = [&](Hand& h, double from, double to) {
            h.state = Hand::kMove; h.t = 0; h.from = from; h.to = to;
            // A longer way takes longer; a quick wheel hurries it.
            h.takes = std::clamp(0.40 + std::fabs(to - from) / 600.0 - std::fabs(rate) / 5000.0, 0.34, 0.62);
        };
        for (int i = 0; i < 2; ++i) {
            Hand& h = hand[i];
            Hand& other = hand[1 - i];
            const bool otherOff = other.state == Hand::kMove || busy[1 - i];
            if (busy[i]) { h.state = Hand::kHold; h.held = 0; h.angle = toward(h.angle, 0, 400 * dt); h.lift = toward(h.lift, 0, dt / 0.15); h.open = toward(h.open, 0, dt / 0.15); h.grip = wheel - h.angle; continue; }
            if (h.state != Hand::kLoose && fast > 0.07) h.state = Hand::kLoose;
            if (h.state == Hand::kLoose) {
                // The wheel runs through loose hands that stay round it.
                h.open = toward(h.open, 0.55, dt / 0.12);
                h.lift = toward(h.lift, 0.12, dt / 0.12);
                h.angle += (0 - h.angle) * (1 - std::exp(-dt / 0.16));
                if (std::fabs(rate) < 260) { h.state = Hand::kHold; h.held = 0; h.grip = wheel - h.angle; }
                continue;
            }
            if (h.state == Hand::kHold) {
                h.held += dt;
                h.lift = toward(h.lift, 0, dt / 0.12);
                h.open = toward(h.open, 0, dt / 0.16);
                const double want = wheel - h.grip;
                // Let go only when it has to: the wheel still going that way at the
                // limit, or well past it. On its way back the hand just goes with it.
                const double over = std::fabs(want) - limit;
                const double soon = rate * want > 0 ? over + std::fabs(rate) * 0.15 : over;
                if (((over > 0 && soon > kStretch) || over > kStretch - 0.01) && !otherOff && h.held > 0.35) {
                    // Back past its place, ready to pull again, but never onto the other hand.
                    double to = want > 0 ? -limit * 0.45 : limit * 0.45;
                    to = std::clamp(to, other.angle - kApart, other.angle + kApart);
                    start(h, std::clamp(want, -limit - kStretch, limit + kStretch), to);
                } else if (still > 0.5 && std::fabs(wheel) < limit && std::fabs(want - wheel) > 20 && !otherOff) {
                    start(h, std::clamp(want, -limit, limit), std::clamp(wheel, -limit * 0.8, limit * 0.8));   // the wheel is back: so are the hands
                } else {
                    h.angle = std::clamp(want, -limit - kStretch, limit + kStretch);      // waiting its turn: the rim slides through
                    if (over > kStretch) h.grip = wheel - h.angle;
                    continue;
                }
            }
            // Fingers open, then the hand goes, then they close.
            h.t = std::min(1.0, h.t + dt / h.takes);
            const double way = glide((h.t - 0.14) / 0.72);
            h.angle = h.from + (h.to - h.from) * way;
            h.open = std::max(toward(h.open, 0, dt / 0.1), kOpens * ease(std::min(h.t / 0.22, (1.0 - h.t) / 0.26)));
            h.lift = std::max(toward(h.lift, 0, dt / 0.1), 0.60 * ease(std::min((h.t - 0.06) / 0.30, (0.94 - h.t) / 0.30)));
            if (h.t >= 1) { h.state = Hand::kHold; h.held = 0; h.open = h.lift = 0; h.grip = wheel - h.angle; }
        }
    }
};

// The steering wheel: its hub, the way the real wheel's degrees turn, the way
// to the driver, the way up on its face, and the size of the rim.
struct Rim { V hub, axis, back, up; double radius = 0.18; };
// A steering column points at the driver, not to the side: under half a degree in the
// cars measured, 4.9 in a Futo whose body was being tilted meanwhile.
inline bool columnStraight(V axis, V right) { return std::fabs(dot(axis, right)) < 0.06; }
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
    const V on = r.hub + spoke * r.radius + r.back * (0.050 * lift) + spoke * (0.022 * lift);
    if (touch) *touch = on;
    at = on - turn(facing, rimGrip(h));
}
// The whole arm for a hand on something. `rest` is how the hand would like to sit
// (its turn), `touch` where its `grip` point has to be. The elbow comes up behind
// the hand as far as an arm does, hanging down and out otherwise, and a wrist
// bends 24 degrees; past that the hand gives way, turning on the spot it holds.
// Round a rim (`tube`: the way it runs there) the whole hand rolls first, as a real
// one does: that costs the grip nothing. Only then does it give in other ways.
constexpr double kWristBends = 24, kHandGives = 45, kRolls = 55, kGivesOnRim = 26;
inline double wristBend(const Limb& l, const Quat (&q)[3], V dir) {
    Limb x = l;
    for (int i = 0; i < 3; ++i) x.q[i] = q[i];
    const auto w = x.world();
    return std::acos(std::clamp(dot(unit(w.tip - w.mid), turn(w.r[2], dir)), -1.0, 1.0)) * 180 / 3.14159265358979;
}
inline void armTo(const Limb& limb, const Shape& h, V touch, V grip, const Quat& rest, V hang, Quat (&q)[3], double* roll, const V* tube = nullptr) {
    Quat facing = rest;
    double rolled = 0, given = 0;
    const V along = tube ? unit(*tube) : V{};
    for (int k = 0; k < 10; ++k) {
        const V dir = turn(facing, h.dir), at = touch - turn(facing, grip);
        const V bend = unit(dir * -0.75 + hang);
        double keep = roll ? *roll : 0;
        reach(limb, at, &facing, q, &bend, &keep);
        Limb x = limb;
        for (int i = 0; i < 3; ++i) x.q[i] = q[i];
        const auto w = x.world();
        const V fore = unit(w.tip - w.mid);
        const double angle = std::acos(std::clamp(dot(fore, dir), -1.0, 1.0)) * 180 / 3.14159265358979, need = angle - kWristBends;
        const V axis = cross(dir, fore);
        const double c = tube ? dot(unit(axis), along) : 0;
        const double r = std::clamp(rolled + need * c, -kRolls, kRolls) - rolled;
        const double g = std::min(need * std::sqrt(std::max(0.0, 1 - c * c)), (tube ? kGivesOnRim : kHandGives) - given);
        if (k == 9 || need < 0.5 || len(axis) < 1e-6 || (std::fabs(r) < 0.3 && g < 0.3)) { if (roll) *roll = keep; return; }
        const V across = unit(axis) - along * c;
        if (g > 0.01 && len(across) > 1e-3) { facing = cabin::normalized(cabin::mul(about(across, g), facing)); given += g; }
        if (std::fabs(r) > 0.01) { facing = cabin::normalized(cabin::mul(about(along, r), facing)); rolled += r; }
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
    // Each bone from the knuckle out pointed `bend[j]` degrees from straight into
    // the palm, from any pose: its new turns.
    void curl(const Shape& h, const double (&bend)[3], Quat (&out)[4]) const {
        const V hinge = cross(h.dir, h.palm);
        Quat before;
        for (int i = 0; i < 4; ++i) out[i] = q[i];
        for (int i = 0; i < knuckle; ++i) before = cabin::mul(before, q[i]);
        for (int j = 0; knuckle + j < bones && j < 3; ++j) {
            const int b = knuckle + j;
            const V next = b + 1 < bones ? at[b + 1] : at[b];                               // the last bone runs on as the one before it
            const Quat r = cabin::mul(before, q[b]);
            const Quat to = cabin::normalized(cabin::mul(between(turn(r, next), turn(about(hinge, bend[j]), h.dir)), r));
            out[b] = cabin::normalized(cabin::mul(cabin::conj(before), to));
            before = to;
        }
    }
    // The thumb over the near side of the rim: up along it and across, its end
    // bent over. open 0..1: lifted off, beside the hand.
    void over(const Shape& h, double open, Quat (&out)[4]) const {
        const V closed[3] = {h.dir * 0.62 + h.across * 0.62 + h.palm * 0.34, h.dir * 0.26 + h.across * 0.72 + h.palm * 0.62, h.dir * 0.34 + h.across * 0.42 + h.palm * 0.84};
        const V away[3] = {h.dir * 0.70 + h.across * 0.56 + h.palm * 0.26, h.dir * 0.60 + h.across * 0.56 + h.palm * 0.46, h.dir * 0.66 + h.across * 0.32 + h.palm * 0.62};   // relaxed, bent in
        Quat before;
        for (int i = 0; i < 4; ++i) out[i] = q[i];
        for (int b = 0; b < bones && b < 3; ++b) {
            const V next = b + 1 < bones ? at[b + 1] : at[b];
            const Quat r = cabin::mul(before, q[b]);
            const V aim = unit(unit(closed[b]) * (1 - open) + unit(away[b]) * open);
            Quat to = cabin::normalized(cabin::mul(between(turn(r, next), aim), r));
            if (b == 0) to = blend(r, to, 0.7);                                              // its root gives less: it is in the flesh of the hand
            out[b] = cabin::normalized(cabin::mul(cabin::conj(before), to));
            before = to;
        }
    }
};
// How far each joint of finger f (0 index .. 3 little) bends round a rim, and
// round the gear stick's knob: the little finger closes most.
inline void fingerBends(int f, double open, double knob, double (&bend)[3]) {
    const double rim[3] = {56.0 + 3 * f, 130.0 + 5 * f, 178.0 + 7 * f}, loose[3] = {22.0 + 4 * f, 48.0 + 6 * f, 66.0 + 7 * f}, ball[3] = {34.0 + 3 * f, 76.0 + 4 * f, 104.0 + 4 * f};
    for (int j = 0; j < 3; ++j) { bend[j] = rim[j] + (loose[j] - rim[j]) * open; bend[j] += (ball[j] - bend[j]) * knob; }
}

// Shift paddles, for a car with no gear stick: the right hand's first fingers reach
// for theirs and pull it on an upshift, the left hand's on a downshift. The hand
// itself stays on the rim.
struct Paddles {
    double t[2] = {1, 1};
    int gear = -1;                       // the last gear it was in (0 reverse); neutral in between doesn't count
    static constexpr double kTakes = 0.32;
    void step(int now, bool use, double dt) {
        for (double& x : t) x = std::min(1.0, x + std::clamp(dt, 0.0, 0.1) / kTakes);
        if (now < 0 || now == gear) return;
        if (use && gear >= 0) t[now > gear ? 1 : 0] = 0;
        gear = now;
    }
    // How far finger f (0 index) of a hand is stretched out: quickly there, then pulled back.
    double out(int hand, int f) const {
        const double x = t[hand];
        return f > 1 || x >= 1 ? 0 : (f ? 0.75 : 1.0) * (x < 0.3 ? ease(x / 0.3) : 1 - ease((x - 0.3) / 0.7));
    }
};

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
