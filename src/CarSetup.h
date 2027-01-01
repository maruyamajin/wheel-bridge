// Car setup: brakes, handbrake, grip and gears of your own car, as changes from its
// stock values. Pure logic, tested; CarSetup.inl reads and sets them in the game.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb::setup {

enum Row { kBrakes, kBalance, kHandbrake, kGrip, kSpin, kAllGears, kGear1, kGear2, kGear3, kGear4, kGear5, kGear6, kRows };
struct Limits { double lo, hi, step; };
// Percent from stock; the balance in points of the whole (+ = more at the front).
constexpr Limits kLimits[kRows] = {
    {-50, 50, 5}, {-20, 20, 1}, {-50, 100, 5}, {-30, 15, 5}, {-50, 100, 5}, {-30, 30, 1},
    {-30, 30, 1}, {-30, 30, 1}, {-30, 30, 1}, {-30, 30, 1}, {-30, 30, 1}, {-30, 30, 1}};
constexpr int kMaxGears = 12;

// ViceHook's names for the values (vehicleHandlingGet / Set).
constexpr uint32_t kFields[5] = {0x16AA4AD2u, 0xDE308644u, 0x69876089u, 0x6FAD1258u, 0x320358FFu};
constexpr uint32_t kGearCount = 0xF74439D3u;
constexpr uint32_t gearField(int gear) { return 0x1A356EF1u + static_cast<uint32_t>(gear); }

// The car as it came. What couldn't be read is never written.
struct Stock {
    bool have[5]{};
    double v[5]{};
    int gears = 0;                       // forward gears, 0 = not understood
    double ratio[kMaxGears + 1]{};       // 1..gears
};
inline bool plausible(int field, double v) {
    if (!std::isfinite(v)) return false;
    return field == kBalance ? v > 0.02 && v < 0.98 : v > 0.001 && v < 10;
}
// Each forward gear is longer than the one before it, or it isn't a gearbox we know.
inline bool gearsPlausible(const Stock& s) {
    if (s.gears < 1 || s.gears > kMaxGears) return false;
    for (int g = 1; g <= s.gears; ++g) {
        if (!std::isfinite(s.ratio[g]) || s.ratio[g] <= 0.05 || s.ratio[g] >= 50) return false;
        if (g > 1 && s.ratio[g] >= s.ratio[g - 1]) return false;
    }
    return true;
}

inline double clampRow(int row, double v) { return std::isfinite(v) ? std::clamp(v, kLimits[row].lo, kLimits[row].hi) : 0.0; }
inline bool isStock(const double (&v)[kRows]) { for (double x : v) if (x != 0) return false; return true; }

// The value to set for one of the five; stock stays exactly stock.
inline double target(const Stock& s, int field, double change) {
    change = clampRow(field, change);
    if (change == 0) return s.v[field];
    if (field == kBalance) return std::clamp(s.v[field] + change / 100.0, 0.05, 0.95);
    return std::clamp(s.v[field] * (1.0 + change / 100.0), 0.005, 9.9);
}
// The ratios: + is a longer gear (more speed in it, less pull). The order of the gears
// is kept: a gear never gets as short as the one below it. Gears past the sixth
// follow "All gears" alone.
inline void gearTargets(const Stock& s, const double (&v)[kRows], double (&out)[kMaxGears + 1]) {
    const double all = 1.0 + clampRow(kAllGears, v[kAllGears]) / 100.0;
    for (int g = 1; g <= s.gears; ++g) {
        const double own = g <= 6 ? 1.0 + clampRow(kGear1 + g - 1, v[kGear1 + g - 1]) / 100.0 : 1.0;
        out[g] = all == 1.0 && own == 1.0 ? s.ratio[g] : s.ratio[g] / (all * own);
        if (g > 1 && out[g] > out[g - 1] * 0.97) out[g] = out[g - 1] * 0.97;
    }
}

}  // namespace wb::setup
