#pragma once

// A car's full-throttle torque curve, learned from the game's own engine
// readings while you drive, and the best moment to shift up that follows from
// it and the gear ratios. Pure maths, no game calls (tests/test_torque_curve.cpp).
//
// At full throttle the game's torque depends on engine speed alone (a car's
// readings at one speed agree within about 1%), and on boost in a turbo car,
// whose curve is therefore only taken on full boost.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace wb {

class TorqueCurve {
public:
    static constexpr int kBins = 53;             // 2% of the redline each, 0 to 106%
    static constexpr double kStep = 0.02;
    static constexpr int kEnough = 3;            // readings before a step counts
    void reset() { *this = TorqueCurve{}; }

    // One full-throttle reading: engine speed as a part of the redline, torque
    // as a part of the rated torque.
    void add(double revs, double torque) {
        if (!std::isfinite(revs) || !std::isfinite(torque) || revs < 0.05 || torque <= 0 || torque > 5) return;
        const int b = static_cast<int>(revs / kStep);
        if (b >= kBins) return;
        // The plain average first, then slowly follows (a repaired or damaged engine).
        const double k = std::max(0.05, 1.0 / (n_[b] + 1));
        t_[b] += (torque - t_[b]) * k;
        if (n_[b] < 1000) ++n_[b];
    }
    // Torque at an engine speed, between the learned steps; -1 where not known
    // (gaps of up to two steps are bridged).
    double at(double revs) const {
        const double x = revs / kStep - 0.5;
        const int i = static_cast<int>(std::floor(x));
        int lo = i, hi = i + 1;
        while (lo >= 0 && i - lo < 2 && !known(lo)) --lo;
        while (hi < kBins && hi - i - 1 < 2 && !known(hi)) ++hi;
        if (!known(lo) || !known(hi)) {
            const int near1 = static_cast<int>(revs / kStep);
            return known(near1) ? t_[near1] : -1.0;
        }
        return t_[lo] + (t_[hi] - t_[lo]) * (x - lo) / (hi - lo);
    }
    bool known(int bin) const { return bin >= 0 && bin < kBins && n_[bin] >= kEnough; }
    double step(int bin) const { return known(bin) ? t_[bin] : -1.0; }
    static double middle(int bin) { return (bin + 0.5) * kStep; }
    int learned() const { int k = 0; for (int b = 0; b < kBins; ++b) k += known(b); return k; }

    // Where torque and power are highest, as engine speed (part of the redline); 0 = nothing learned.
    double peakTorqueAt() const { return peak([](double t, double) { return t; }); }
    double peakPowerAt() const { return peak([](double t, double w) { return t * w; }); }

    // "476,512,..." in thousandths, 0 = not known. load() refuses anything else.
    std::string save() const {
        std::string s;
        for (int b = 0; b < kBins; ++b) {
            char x[16];
            std::snprintf(x, sizeof(x), b ? ",%ld" : "%ld", known(b) ? std::lround(t_[b] * 1000) : 0L);
            s += x;
        }
        return s;
    }
    bool load(const std::string& s) {
        TorqueCurve c;
        const char* p = s.c_str();
        for (int b = 0; b < kBins; ++b) {
            char* end = nullptr;
            const long v = std::strtol(p, &end, 10);
            if (end == p || v < 0 || v > 5000 || *end != (b + 1 < kBins ? ',' : '\0')) return false;
            if (v) { c.t_[b] = v / 1000.0; c.n_[b] = 20; }
            p = end + 1;
        }
        *this = c;
        return true;
    }

private:
    template <class F> double peak(F f) const {
        double best = 0, where = 0;
        for (int b = 0; b < kBins; ++b)
            if (known(b)) if (const double v = f(t_[b], middle(b)); v > best) { best = v; where = middle(b); }
        return where;
    }
    double t_[kBins] = {};
    int n_[kBins] = {};
};

// The engine speed (part of the redline) from which the next gear pulls harder
// than this one. `drop`: next gear's ratio / this one's, so the revs fall to
// drop x revs and the wheels get drop x the engine's torque. 0 = not enough
// learned yet. kLastShift when staying in gear is best all the way up.
constexpr double kLastShift = 0.97;
inline double bestUpshift(const TorqueCurve& c, double drop) {
    if (!(drop > 0.2) || !(drop < 0.999)) return 0.0;
    double from = 0.0, top = kLastShift;
    while (top > 0.88 && c.at(top) < 0) top -= 0.005;    // never revved to the end: from as far as it went
    for (double w = top; w >= 0.5; w -= 0.005) {
        const double now = c.at(w), next = c.at(w * drop);
        if (now < 0 || next < 0) return from;            // nothing known further down (or at all)
        if (now >= next * drop) return from > 0 ? from : top == kLastShift ? kLastShift : 0.0;   // better still, higher up?
        from = w;
    }
    return from;
}

// A light should come on a moment early: `rate` is how fast the revs climb
// (part of the redline per second).
inline double shiftLightAt(double best, double rate) {
    return best > 0 ? best - std::clamp(rate * 0.2, 0.0, 0.07) : 0.0;
}

}  // namespace wb
