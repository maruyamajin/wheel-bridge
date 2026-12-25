#pragma once
// ABS and traction control from the game's own wheel speeds (TyreFeel.h). Pure
// logic, tested against a simulated wheel (tests/test_slip_control.cpp).
//
// In this game a tyre keeps gaining force the more it slips: there is no peak
// (drive logs: 0.74 of the load at 17% slip, 0.95 at 35%, 1.05 at 120%). So
// neither can brake or launch harder than your foot. What a slipping tyre does
// lose is its hold sideways, so both allow a lot of slip in a straight line and
// little while you steer or corner.
#include "TyreFeel.h"
#include <algorithm>
#include <cmath>

namespace wb::slip {

enum Level { kOff = 0, kSport = 1, kStreet = 2 };
struct Limits { double straight, turning; };
inline Limits absLimits(int level) { return level == kSport ? Limits{0.55, 0.28} : Limits{0.40, 0.18}; }
inline Limits tcLimits(int level) { return level == kSport ? Limits{0.45, 0.25} : Limits{0.25, 0.12}; }

struct Now { double lock = 0, spin = 0, turn = 0; };   // slip 0.. of the worse axle; turn 0..1

// Each axle counts by the load on its wheels, so an inside wheel in the air
// doesn't cut the pedal. steer: the game's steering input, -1..1.
inline Now measure(const tyre::Sample& s, double steer) {
    Now n;
    double lat = 0, total = 0;
    for (int axle = 0; axle < 2; ++axle) {
        double lock = 0, spin = 0, load = 0;
        for (int w = axle * 2; w < axle * 2 + 2; ++w) {
            const double l = std::max(0.0, s.load[w]);
            const double road = std::fabs(s.road[w]), turnSpeed = std::fabs(s.spin[w]);
            if (road > 6.0) lock += l * std::clamp((road - turnSpeed) / road, 0.0, 1.0);
            spin += l * std::clamp((turnSpeed - road) / std::max(road, 12.0), 0.0, 5.0);   // 12 rad/s: about 15 km/h
            lat += s.lat[w];
            load += l;
        }
        if (load > 500.0) { n.lock = std::max(n.lock, lock / load); n.spin = std::max(n.spin, spin / load); }
        total += load;
    }
    const double g = total > 1000.0 ? std::fabs(lat) / total : 0.0;
    n.turn = std::max(tyre::smoothstep(0.10, 0.45, g), tyre::smoothstep(0.05, 0.30, std::fabs(steer)));
    return n;
}

// How much of the pedal gets through. Stepped once per new reading (25 to 60 a
// second): a cut in proportion to how far over the limit, then back up.
struct Cap {
    double cap = 1.0;
    bool active = false;
    void reset() { cap = 1.0; active = false; }
    double step(double slip, double turn, Limits lim, double pedal, double dt) {
        dt = std::clamp(dt, 0.0, 0.1);
        const double limit = lim.straight + (lim.turning - lim.straight) * std::clamp(turn, 0.0, 1.0);
        const double x = slip / limit;
        if (x > 1.0) {
            cap = std::min(cap, std::max(pedal, 0.08));
            cap *= std::max(0.55, 1.0 - 9.0 * std::min(x - 1.0, 1.5) * dt);
        } else {
            cap += (1.0 - x) * 2.5 * dt + (pedal <= cap ? 1.5 * dt : 0.0);
        }
        cap = std::clamp(cap, 0.08, 1.0);
        active = pedal > cap + 0.02;
        return cap;
    }
    double apply(double pedal) const { return std::min(pedal, cap); }
};

}  // namespace wb::slip
