#pragma once
// Centering sent as a plain (constant) force instead of the wheel's own spring.
// Wheel Bridge pulls the rim by moving the centre point of that spring; Simagic
// bases ignore the centre point, so all that was left there was a weak pull to the
// middle, whatever was set. Pure logic, tested; WheelBridge.cpp sends it.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb::direct {

// Bases known to ignore a spring's centre point (github.com/JacKeTUs/simagic-ff, README).
inline bool ignoresSpringCentre(unsigned vid, unsigned pid) { return vid == 0x3670 ? pid >= 0x0500 && pid <= 0x050F : vid == 0x0483 && pid == 0x0522; }

// Where the rim will be when the force reaches it. A spring in the base answers at
// once; a force sent from here comes some 10 ms late, which makes a rim swing
// further and further. Looking that far ahead takes the swing out again.
class Lead {
public:
    double step(double pos, double dt, double ahead = 0.030) {          // same unit in and out; dt, ahead in seconds
        if (!have_ || dt > 0.1) { have_ = true; at_ = pos; v_ = 0; return pos; }
        t_ += dt;
        if (t_ < 0.003) return pos + v_ * ahead;                          // several calls for one report
        const double v = (pos - at_) / t_;
        v_ += (v - v_) * (1 - std::exp(-t_ / 0.006));
        at_ = pos; t_ = 0;
        return pos + v_ * ahead;
    }
    void reset() { *this = Lead{}; }
private:
    bool have_ = false; double at_ = 0, v_ = 0, t_ = 0;
};

// Which way a positive force turns the rim: nudged one way and the other while the
// car stands and the rim is left alone. Small at first, a little more if nothing moves.
class Check {
public:
    enum Result { kWaiting, kRunning, kPlus, kMinus, kNothing };         // kNothing: no answer; it tries again later
    struct Out { Result result = kWaiting; double force = 0; };
    static constexpr double kFirst = 0.05, kMost = 0.40;
    Out step(uint64_t now, double deg, bool quiet) {                       // quiet: parked, in the seat, nothing else going on
        if (now - vAt_ >= 20) { v_ = vAt_ && now - vAt_ < 100 ? (deg - vDeg_) * 1000.0 / double(now - vAt_) : 0; vAt_ = now; vDeg_ = deg; }
        if (!phase_) {
            if (!quiet || std::fabs(deg - rest_) > 0.7) { rest_ = deg; since_ = now; return {}; }
            if (now - since_ < 700 || now < again_) return {};
            level_ = kFirst; start_ = deg; begin(1, now, deg);
        }
        if (!quiet || std::fabs(deg - start_) > 60) { phase_ = 0; again_ = now + 4000; rest_ = deg; since_ = now; return {}; }
        const uint64_t t = now - at_;
        // How far this nudge turned it, beyond the speed it already had. Enough: let go at once.
        const double by = deg - from_ - v0_ * double(t) / 1000.0;
        const bool enough = t >= kPush || std::fabs(by) > 2;
        if (phase_ == 1) { if (!enough) return {kRunning, level_}; a_ = by; begin(2, now, deg); return {kRunning, 0}; }
        if (phase_ == 2) { if (t < kRest) return {kRunning, 0}; begin(3, now, deg); return {kRunning, -level_}; }
        if (phase_ == 3) { if (!enough) return {kRunning, -level_}; b_ = by; begin(4, now, deg); return {kRunning, 0}; }
        if (t < kRest) return {kRunning, 0};
        const double turn = (a_ - b_) / 2;
        // Both nudges must agree: a hand on the rim or a rolling car turns it one way only.
        if (std::fabs(turn) > 0.8 && a_ * b_ < 0 && std::min(std::fabs(a_), std::fabs(b_)) > 0.3 * std::fabs(turn)) { phase_ = 0; moved = turn; return {turn > 0 ? kPlus : kMinus, 0}; }
        level_ *= 1.6;
        if (level_ > kMost) { phase_ = 0; again_ = now + 15000; rest_ = deg; since_ = now; return {kNothing, 0}; }
        begin(1, now, deg);
        return {kRunning, 0};
    }
    double moved = 0;                                                     // degrees, for the log
private:
    static constexpr uint64_t kPush = 130, kRest = 280;
    int phase_ = 0; double v_ = 0, vDeg_ = 0, v0_ = 0, start_ = 0; uint64_t vAt_ = 0, at_ = 0, since_ = 0, again_ = 0; double level_ = 0, from_ = 0, rest_ = 1e9, a_ = 0, b_ = 0;
    void begin(int p, uint64_t now, double deg) { phase_ = p; at_ = now; from_ = deg; v0_ = v_; }
};

} // namespace wb::direct
