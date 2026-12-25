#pragma once

// True tyre steering: the pull on the rim from the forces on the two front
// tyres as the game has them, instead of a centring spring. Pure logic, tested
// with a simulated car and rim (tests/test_true_steer.cpp).
//
// What it is made of (positive = turns the rim right):
//  - Aligning: each front tyre's sideways force acts a little behind the axis
//    it steers about, so it turns the wheels toward where they travel. That
//    distance (the trail) shrinks as the tyre nears its limit, before the force
//    itself stops growing: the rim goes light just before the front slides. In
//    a slide the same force turns the rim into opposite lock.
//  - Drive and brake force act outside that axis: a difference between left and
//    right tugs the rim (split grip, a wheel on grass), and driven front wheels
//    pull to one side under power.
//  - Parked, the tyres twist before they slide on the ground, and spring back.
//
// Measured in the game (docs/research/TYRES.md): the front force grows by 0.13
// of the load per degree of slip, up to about 6 degrees, and then stays flat.
//
// The readings come some 35 times a second and are already old. Used as they
// are, they would shake a free rim. So between them the force follows the rim
// itself: `wantDeg`, the front wheel angle the rim asks for now.

#include <algorithm>
#include <cmath>

namespace wb {
namespace steer {

struct Front {                    // one reading; 0 left, 1 right
    double lat[2] = {}, lon[2] = {}, load[2] = {};   // N, lat + pushes right, lon + pushes forward
    double wheelDeg = 0;          // the front wheels then, + right
    double mu = 1.15;             // where these tyres level off (Limit)
    double restLoad = 0;          // both front tyres' load at rest
};

struct Settings {
    double limitLight = 0.5;      // how light the rim goes at the limit, 0..1
    double pull = 0.5;            // torque steer and brake pull, 0..1
    double catches = 0.35;        // Counter-steer pull, 0..1: how hard it turns into a slide
};

// How far the tail is out, 0..1: how much more the rear tyres slip than the front
// ones, so neither a tight corner at walking pace nor the front washing wide is
// one. vRight, vForward in m/s, yaw in rad/s to the left, the front wheels in
// degrees, + right.
inline double tailOut(double vRight, double vForward, double yawLeft, double wheelDeg) {
    if (!(vForward > 3.0) || !std::isfinite(wheelDeg)) return 0.0;
    const double rear = std::fabs(std::atan2(vRight + yawLeft * 1.35, vForward)) * 57.29578;
    const double front = std::fabs(wheelDeg - std::atan2(vRight - yawLeft * 1.25, vForward) * 57.29578);
    const double t = rear < 6.0 ? 0.0 : std::clamp((rear - 0.8 * front - 2.0) / 8.0, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t) * std::clamp((vForward - 3.0) / 3.0, 0.0, 1.0);
}

constexpr double kStiffness = 0.13;   // force per load and degree of slip

// The aligning pull of a tyre using `u` (0..1) of its grip, 1 at its strongest.
inline double aligning(double u, double limitLight) {
    const double a = 0.6 * (1.0 - std::clamp(limitLight, 0.0, 1.0)), b = 1.2 - a;   // steady trail, and the part that goes
    auto f = [&](double x) { return x * (a + b * (1.0 - x * x)); };
    const double top = std::min(1.0, std::sqrt((a + b) / (3.0 * b)));
    return f(std::clamp(u, 0.0, 1.0)) / f(top);
}

// Where the front tyres level off: their sideways force per load once they slip
// 8 degrees or more. Learned while sliding, both up and down, around three
// speeds (downforce: an Elegy levels off at 1.15 up to 110 km/h and near 1.95
// above). The highest force ever seen, which the other tyre feel learns, reads
// landings and bumps as grip, and the rim would never go light.
class Limit {
public:
    void reset() { *this = Limit{}; }
    double at(double speedMs) const {
        const double v = std::fabs(speedMs) * 3.6;
        if (v <= 45) return mu_[0];
        if (v <= 90) return mu_[0] + (mu_[1] - mu_[0]) * (v - 45) / 45;
        return mu_[1] + (mu_[2] - mu_[1]) * std::min(1.0, (v - 90) / 50);
    }
    // One reading, seconds after the last. slipDeg: the front wheels against
    // where the front of the car travels, + when they point right of it.
    void step(const Front& f, double slipDeg, double speedMs, double dt) {
        const double load = f.load[0] + f.load[1], side = f.lat[0] + f.lat[1], along = std::fabs(f.lon[0] + f.lon[1]);
        if (!(dt > 0) || dt > 0.3 || !std::isfinite(slipDeg) || !std::isfinite(side) || !(load > 0.4 * f.restLoad) || load > 2.5 * f.restLoad ||
            speedMs < 6 || along > 0.35 * load || side * slipDeg <= 0) return;
        const double use = std::fabs(side) / load, slip = std::fabs(slipDeg), v = speedMs * 3.6;
        double& m = mu_[v < 67 ? 0 : v < 115 ? 1 : 2];
        if (slip > 8 && slip < 45) m += (std::clamp(use, 0.5, 2.6) - m) * (1.0 - std::exp(-dt / 0.8));
        else if (use > m && slip > 2) m += (std::min(use, 2.6) - m) * (1.0 - std::exp(-dt / 1.5));
    }
private:
    double mu_[3] = {1.15, 1.15, 1.8};
};

class TyreTorque {
public:
    void reset() { *this = TyreTorque{}; }
    // Every pass of the wheel thread: the latest reading, the front wheel angle
    // the rim asks for, seconds since the last pass. About -1.4..1.4; 1 is the
    // strongest pull at the load the car has at rest.
    //
    // `tail` (tailOut): in a slide the front tyres are past their peak all the
    // time, and the lightness that warns of the front washing wide would leave the
    // rim dead just when it should run to opposite lock (a drive on 2026-12-26: 0.1
    // to 0.3 of the full pull). Then the steady trail counts in full, as with a
    // drift car's extra caster, and Counter-steer pull adds to it. Which way it
    // turns is still only the tyres' own force.
    double step(const Front& r, double wantDeg, double dt, const Settings& s, double tail = 0.0) {
        if (!valid(r) || !std::isfinite(wantDeg)) return 0.0;
        tail_ += (std::clamp(tail, 0.0, 1.0) - tail_) * (dt > 0 && dt < 0.3 ? 1.0 - std::exp(-dt / (tail > tail_ ? 0.06 : 0.25)) : 1.0);
        const double light = s.limitLight * (1.0 - tail_), gain = 1.0 + 2.0 * std::clamp(s.catches, 0.0, 1.0) * tail_;
        const double k = started_ && dt > 0 && dt < 0.3 ? 1.0 - std::exp(-dt / kSmooth) : 1.0;
        started_ = true;
        angle_ += (r.wheelDeg - angle_) * k;
        double align = 0, lonDiff = 0, lonSum = 0;
        for (int w = 0; w < 2; ++w) {
            lat_[w] += (r.lat[w] - lat_[w]) * k;
            lon_[w] += (r.lon[w] - lon_[w]) * k;
            load_[w] += (std::max(r.load[w], 0.0) - load_[w]) * k;
            if (load_[w] < 150.0) continue;                      // off the ground: this tyre gives nothing
            const double most = r.mu * load_[w];
            const double was = std::min(1.0, std::fabs(lat_[w]) / most);
            // Since that reading the rim has moved on: a tyre with grip left answers it.
            const double moved = std::clamp(wantDeg - angle_, -4.0, 4.0);
            const double now = std::clamp(lat_[w] + kStiffness * load_[w] * (1.0 - was * was) * moved, -most, most);
            // Driving and braking use up the same grip.
            const double side = std::fabs(now) / most, along = std::min(1.0, std::fabs(lon_[w]) / most);
            const double used = std::min(1.0, std::hypot(side, along));
            const double pull = used > 1e-6 ? aligning(used, light) * side / used : 0.0;
            align -= (now > 0 ? 1.0 : -1.0) * pull * load_[w] / r.restLoad;
        }
        lonDiff = (lon_[0] - lon_[1]) / r.restLoad;
        lonSum = std::max(0.0, lon_[0] + lon_[1]) / r.restLoad;
        const double tug = std::clamp(s.pull, 0.0, 1.0) * std::clamp(3.0 * lonDiff + 0.30 * lonSum, -0.6, 0.6);
        return std::clamp(align * gain, -1.6 - tail_, 1.6 + tail_) + tug * (1.0 - 0.7 * tail_);
    }
private:
    static constexpr double kSmooth = 0.025;
    static bool valid(const Front& r) {
        bool ok = std::isfinite(r.wheelDeg) && r.restLoad > 500 && r.restLoad < 60000 && r.mu > 0.3 && r.mu < 4;
        for (int w = 0; w < 2; ++w) ok = ok && std::isfinite(r.lat[w]) && std::isfinite(r.lon[w]) && std::isfinite(r.load[w]);
        return ok;
    }
    double lat_[2] = {}, lon_[2] = {}, load_[2] = {}, angle_ = 0, tail_ = 0;
    bool started_ = false;
};

// What a real steering has besides the tyres: damping, and a faint return of its
// own. Without them a rim nobody holds and the car's own sway feed each other at
// speed (tests/test_true_steer.cpp, with the stability measured in the game's
// cars). Little at town speeds, so the rim still runs freely into a slide.
class Settle {
public:
    double step(double rimDeg, double speedMs, double dt) {
        if (!started_ || !(dt > 0) || dt > 0.3) { was_ = rimDeg; rate_ = 0; started_ = true; return 0.0; }
        rate_ += ((rimDeg - was_) / dt - rate_) * (1.0 - std::exp(-dt / 0.012));
        was_ = rimDeg;
        const double v = std::clamp((std::fabs(speedMs) - 14.0) / 20.0, 0.0, 1.0);        // 50 to 120 km/h
        const double back = std::clamp((std::fabs(speedMs) - 25.0) / 15.0, 0.0, 1.0);     // 90 to 145 km/h
        const double k = 0.0006 + 0.0016 * v + 0.0012 * std::clamp((std::fabs(speedMs) - 42.0) / 20.0, 0.0, 1.0);
        return -0.6 * std::tanh(k * rate_ / 0.6) - 0.10 * back * std::tanh(rimDeg / 60.0);
    }
private:
    double was_ = 0, rate_ = 0;
    bool started_ = false;
};

// Parked: turning the rim first twists the tyres (they push back more and
// more), then they slide and hold that much. Let go and they spring back.
// Rolling untwists them within a tyre's length or so. -1..1.
class ParkedTwist {
public:
    void reset() { twist_ = 0; started_ = false; }
    double step(double wantDeg, double speedMs, double dt) {
        if (!std::isfinite(wantDeg)) return 0.0;
        if (!started_) { was_ = wantDeg; started_ = true; }
        twist_ = std::clamp(twist_ + wantDeg - was_, -kGive, kGive);
        was_ = wantDeg;
        if (dt > 0 && dt < 0.3) twist_ *= std::exp(-std::fabs(speedMs) * dt / 0.4);
        const double x = twist_ / kGive;
        return -x * (1.5 - 0.5 * x * x);                         // stiff at first, then giving way
    }
private:
    static constexpr double kGive = 4.0;                         // degrees of the front wheels
    double twist_ = 0, was_ = 0;
    bool started_ = false;
};

// A rim that starts to swing by itself is caught: quick, wide reversals one
// after another take the pull down, and it comes back once the rim is calm.
class ShakeGuard {
public:
    // Rim angle in degrees. Returns what to multiply the pull by, 0.35..1.
    double step(double rimDeg, double dt) {
        if (!(dt > 0) || dt > 0.3) { turn_ = far_ = rimDeg; return gain_; }
        since_ += dt;
        if (up_ ? rimDeg > far_ : rimDeg < far_) far_ = rimDeg;
        else if (std::fabs(rimDeg - far_) > kSwing) {            // turned round by a clear amount
            const bool quick = since_ < 0.22 && std::fabs(far_ - turn_) > kSwing;
            count_ = quick ? count_ + 1 : 0;
            turn_ = far_; far_ = rimDeg; up_ = !up_; since_ = 0;
        }
        if (since_ > 0.4) count_ = 0;
        const bool shaking = count_ >= 4;
        tripped = tripped || shaking;
        gain_ += ((shaking ? 0.35 : 1.0) - gain_) * (1.0 - std::exp(-dt / (shaking ? 0.05 : 1.5)));
        return gain_;
    }
    bool tripped = false;                                        // it has caught one (for the log)
private:
    static constexpr double kSwing = 4.0;
    double turn_ = 0, far_ = 0, since_ = 0, gain_ = 1;
    int count_ = 0;
    bool up_ = true;
};

}  // namespace steer
}  // namespace wb
