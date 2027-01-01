#pragma once
// Damage you can feel (0.9.2). A hard hit bends the corner it lands on: a bent
// front corner pulls the steering toward its side and makes the wheel wobble
// with speed, like a car with a knocked-out alignment or a bent wheel. A burst
// front tyre pulls hard toward its side. Everything resets when the car is
// repaired (body health back up) or you change car.
//
// The game gives no per-corner damage, so the corner comes from the hit
// itself: the sudden change in the car's own velocity. Hit from the right,
// the car is shoved left; hit at the front, it loses forward speed.
// Pure math, tested in tests/test_damage_feel.cpp. Signs: + = rim to the right.
#include <algorithm>
#include <cmath>

namespace wb::damage {

enum Corner { FL, FR, RL, RR };

struct Feel {
    double bend[4]{};          // 0..1 per corner
    bool burst[4]{};
    int lastCorner = -1;
    double lastAmount = 0;

    void reset() { *this = {}; }

    // A sudden change of the car's velocity in its own frame (m/s): x right,
    // y forward. Below 4 m/s it's a knock, not damage.
    bool impact(double dvx, double dvy) {
        if (!std::isfinite(dvx) || !std::isfinite(dvy)) return false;
        const double dv = std::hypot(dvx, dvy);
        if (dv < 4.0) return false;
        const double amount = std::clamp((dv - 4.0) / 14.0, 0.0, 1.0);
        // Pushed left (dvx < 0): the hit came from the right.
        const bool right = dvx < 0;
        // Lost forward speed (dvy < 0): the hit was at the front.
        const bool front = dvy < 0 || std::fabs(dvy) < 0.3 * std::fabs(dvx);
        const int c = front ? (right ? FR : FL) : (right ? RR : RL);
        // A straight-on hit spreads over both corners of that end.
        const double side = std::fabs(dvx) / (std::fabs(dvx) + std::fabs(dvy) + 1e-9);
        const double share = 0.5 + 0.5 * side;
        const int other = c ^ 1;               // FL<->FR, RL<->RR
        bend[c] = std::min(1.0, bend[c] + amount * share);
        bend[other] = std::min(1.0, bend[other] + amount * (1.0 - share));
        lastCorner = c; lastAmount = amount;
        return true;
    }

    // The steady pull (-1..1, + = right) at this speed (m/s): grows with
    // speed like a bad alignment, a little even when slow. None while the car stands:
    // it is the rolling that pulls, and a parked rim has nothing to hold it, so it
    // used to turn itself to full lock.
    double pull(double speed) const {
        if (!std::isfinite(speed)) return 0;
        const double s = std::clamp(std::fabs(speed) / 20.0, 0.0, 1.0);
        const double r = std::clamp((std::fabs(speed) - 0.5) / 3.5, 0.0, 1.0), rolling = r * r * (3.0 - 2.0 * r);
        double p = 0.22 * (bend[FR] - bend[FL]) * (0.35 + 0.65 * s);
        if (burst[FR] != burst[FL]) p += (burst[FR] ? 0.30 : -0.30) * (0.4 + 0.6 * s);
        return std::clamp(p, -0.45, 0.45) * rolling;
    }
    // The bent wheel's wobble: amplitude (0..0.12) and its frequency (Hz),
    // once per turn of the wheel.
    double wobble(double speed) const {
        const double b = std::max(bend[FL], bend[FR]);
        const double s = std::clamp((std::fabs(speed) - 3.0) / 25.0, 0.0, 1.0);
        const double burstRough = (burst[FL] || burst[FR]) ? 0.04 * s : 0.0;
        return std::min(0.12, 0.08 * b * s + burstRough);
    }
    static double wobbleHz(double speed) { return std::fabs(speed) / (2.0 * 3.14159265358979 * 0.33); }
    bool any() const { for (int i = 0; i < 4; ++i) if (bend[i] > 0.01 || burst[i]) return true; return false; }
};

inline const char* cornerName(int c) {
    switch (c) { case FL: return "front-left"; case FR: return "front-right"; case RL: return "rear-left"; case RR: return "rear-right"; }
    return "";
}

}  // namespace wb::damage
