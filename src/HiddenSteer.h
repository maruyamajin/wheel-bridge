#pragma once
// The game's hidden steering help, and undoing it. The car's own steering angle
// says one thing, the front wheels another: measured 2026-12-26 on one car, the
// wheels turn 20 to 40% less than asked, and toward where the car slides
// (wheels = 0.7 x asked + 0.2 x slide angle). Found by Martin (MT6); measured
// and undone here our own way: nothing in the game is changed, the missing
// steering is added to what we send. Pure logic, tested in test_hidden_steer.cpp.
#include "WheelMapping.h"
#include <algorithm>
#include <cmath>

namespace wb::hidden {
constexpr int kWheelAngle = 0xD94;     // in a wheel object: its steering angle, rad, + right
constexpr double kCurve = 1.2;         // the game: steering = control ^ 1.2 (CAR-OBJECT.md)

// Is that really the wheel's angle, in this car and game? It has to go the car's
// way, by a believable amount, while the car isn't sliding.
struct Check {
    int good = 0, bad = 0;
    void see(double carDeg, double wheelDeg, double slideDeg, double speed) {
        if (std::fabs(carDeg) < 4 || std::fabs(slideDeg) > 2.5 || speed < 4) return;
        const double k = wheelDeg / carDeg;
        if (k > 0.25 && k < 1.25) good = std::min(good + 1, 1000); else ++bad;
        if (good > 40 && bad > 0 && good % 40 == 0) --bad;
    }
    bool trusted() const { return good >= 15 && bad * 5 < good; }
    bool refused() const { return bad >= 40 && bad * 2 > good; }
};

// The steering to add, in the game's own steering input (-1..1, + right).
struct Undo {
    double add = 0;
    void reset() { add = 0; }
    void step(double carDeg, double wheelDeg, double forwardMs, double amount, double dt) {
        dt = std::clamp(dt, 0.0, 0.1);
        const double fade = std::clamp((std::fabs(forwardMs) - 2.0) / 3.0, 0.0, 1.0);
        const double want = std::clamp((carDeg - wheelDeg) / gameFrontLock(forwardMs), -0.7, 0.7) * std::clamp(amount, 0.0, 1.0) * fade;
        add += (want - add) * (1 - std::exp(-dt / 0.07));
    }
    // A control value (-1..1, no dead zone) with it added.
    double apply(double control) const {
        const double in = std::copysign(std::pow(std::min(1.0, std::fabs(control)), kCurve), control);
        const double out = std::clamp(in + add, -1.0, 1.0);
        return std::copysign(std::pow(std::fabs(out), 1.0 / kCurve), out);
    }
};
}  // namespace wb::hidden
