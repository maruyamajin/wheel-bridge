#pragma once
// The engine speeds at which the game's own automatic changes gear, for every
// gear of the car. The gearbox part holds them beside the ratios, reverse first
// (read in 88 car models: always below the limiter's end, always above the
// speed it shifts down at). Until a car's torque curve is learned they tell the
// shift light when to come on. Pure, no game calls (tests/test_shift_points.cpp).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb::shifts {

// In the gearbox part (build 1.0.2.1).
constexpr int kRatiosAt = 0x38, kCountAt = 0x40, kUpAt = 0x48, kUpCountAt = 0x50, kDownAt = 0x58;
constexpr int kMost = 13;
constexpr double kEnd = 0.985;       // of the redline: a light that waits for the limiter itself comes too late

struct Points {
    int gears = 0;                   // forward; 0 = not read, or it isn't understood
    double up[kMost] = {}, down[kMost] = {};   // part of the redline, by gear 1..gears (up: not in the last)
    double light(int gear) const { return gear >= 1 && gear < gears ? std::min(up[gear], kEnd) : 0.0; }
};

// count: with reverse. The speeds in rad/s. Everything must fit or nothing is used.
inline Points read(uint32_t count, uint32_t upCount, const float* ratio, const float* up, const float* down, double redline) {
    Points p;
    if (!ratio || !up || !down || count < 3 || count > kMost || upCount != count || !std::isfinite(redline) || redline < 100) return p;
    if (!(ratio[0] < 0)) return p;
    const int gears = static_cast<int>(count) - 1;
    for (int g = 1; g <= gears; ++g) {
        if (!std::isfinite(ratio[g]) || !(ratio[g] > 0.05f) || (g > 1 && !(ratio[g] < ratio[g - 1]))) return p;
        if (g == gears) break;
        const double u = up[g] / redline, d = down[g] / redline;
        if (!std::isfinite(u) || !std::isfinite(d) || u < 0.4 || u > 1.1 || d < 0.05 || d >= u) return p;
        p.up[g] = u; p.down[g] = d;
    }
    p.gears = gears;
    return p;
}

}  // namespace wb::shifts
