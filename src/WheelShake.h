#pragma once
// The wheel in the car fights like yours does. It turns 1:1 with the real one, but hands hold
// the real rim: what they feel hardly moves it, so on the screen it looked calm. Here a light
// rim on a spring gets the same forces the real wheel gets, and what it does is added to the
// picture (degrees). Only the picture: nothing here goes to the steering or the force feedback.
#include <algorithm>
#include <cmath>

namespace wb::shake {
struct Wave { double size = 0, hz = 0; };      // 0..1 of full force
struct In {
    double force = 0;      // the steering force now, -1..1, + turns the wheel right
    Wave road, engine, jolt;
    double use = 0;        // the front tyres: 1 = all the grip there is
    double speed = 0;      // m/s
};
constexpr double kMost = 7.0;      // degrees

class Rim {
public:
    double step(double dt, const In& in, double amount) {
        if (!(dt > 0)) return deg_;
        if (dt > 0.25 || !(amount > 0) || !std::isfinite(in.force)) { *this = {}; return 0; }
        // The steady pull is held by the hands; only what changes is seen.
        slow_ += (in.force - slow_) * (1 - std::exp(-dt / 0.12));
        const double x = in.force - slow_;
        low_ += (x - low_) * (1 - std::exp(-dt / 0.015));
        fine_ += (std::fabs(x - low_) - fine_) * (1 - std::exp(-dt / 0.08));
        // Fine shaking is too fast for a screen with 60 pictures a second: shown as
        // strong as it is, but no faster than the eye can follow.
        double tyre = std::clamp((in.use - 0.75) / 0.4, 0.0, 1.0);
        tyre *= tyre * (3 - 2 * tyre) * std::clamp(in.speed / 8, 0.0, 1.0) * std::clamp(std::fabs(in.force) * 2, 0.3, 1.0) * 0.20;
        const double road = std::max(0.0, in.road.size), jolt = std::max(0.0, in.jolt.size), engine = 0.3 * std::max(0.0, in.engine.size);
        const double all = road + jolt + engine + fine_ + tyre;
        double hz = 11;
        if (all > 1e-6) hz = (road * in.road.hz + jolt * in.jolt.hz + engine * in.engine.hz + fine_ * 12 + tyre * 9) / all;
        hz_ += (std::clamp(hz, 6.0, 12.0) - hz_) * (1 - std::exp(-dt / 0.1));
        phase_ += dt * hz_ * 6.283185307;
        if (phase_ > 6283.185307) phase_ -= 6283.185307;      // (1000 turns: all three sines come round)
        const double wave = 0.62 * std::sin(phase_) + 0.28 * std::sin(phase_ * 1.618 + 1) + 0.22 * std::sin(phase_ * 0.413 + 2);
        const double want = (7 * low_ + 3.2 * std::pow(std::min(all, 1.5), 0.75) * wave) * amount;
        // The rim itself: 14 Hz, rings a little.
        constexpr double w = 14 * 6.283185307;
        const int n = std::max(1, int(std::ceil(dt / 0.002)));
        for (int k = 0; k < n; ++k) {
            const double h = dt / n;
            speed_ += ((want - deg_) * w * w - 2 * 0.45 * w * speed_) * h;
            deg_ += speed_ * h;
        }
        if (std::fabs(deg_) > kMost) { deg_ = std::copysign(kMost, deg_); speed_ = 0; }
        return deg_;
    }
private:
    double slow_ = 0, low_ = 0, fine_ = 0, hz_ = 10, phase_ = 0, deg_ = 0, speed_ = 0;
};
}  // namespace wb::shake
