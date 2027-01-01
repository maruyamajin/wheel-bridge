#pragma once
// How old the car's values are when the wheel gets its force, measured instead
// of guessed: the time between two fresh readings from the game, the age of the
// reading when a force goes out, and how often the force met its limit.
// It ends where the force is handed to Windows: what the wheel's own electronics
// and motor add isn't in it. Pure, no game calls (tests/test_force_age.cpp).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace wb {

// Counts times in steps of half a millisecond up to 250 ms. No memory is asked
// for while it runs, so the force loop can use it.
class Spread {
public:
    static constexpr double kStep = 0.5;
    static constexpr int kBins = 500;
    void add(double ms) {
        if (!std::isfinite(ms) || ms < 0) return;
        ++bin_[static_cast<size_t>(std::min<double>(ms / kStep, kBins))];
        ++n_; worst_ = std::max(worst_, ms);
    }
    // The time that this part of all readings stays within (0.5 = the median).
    // Never more than the worst one.
    double at(double part) const {
        if (!n_) return 0;
        const double want = std::clamp(part, 0.0, 1.0) * n_;
        uint64_t sum = 0;
        for (int i = 0; i <= kBins; ++i) { sum += bin_[static_cast<size_t>(i)]; if (sum >= want && sum) return i == kBins ? worst_ : std::min((i + 1) * kStep, worst_); }
        return worst_;
    }
    double worst() const { return worst_; }
    uint32_t count() const { return n_; }
    void reset() { *this = Spread{}; }
private:
    std::array<uint32_t, kBins + 1> bin_{};
    uint32_t n_ = 0;
    double worst_ = 0;
};

// The force loop's side. One reading is used for several forces; `fresh` counts
// how many different ones there were.
struct ForceAge {
    Spread age, loop;
    uint32_t sends = 0, fresh = 0, clipped = 0;
    double reading = -1, sent = -1;
    // All in milliseconds of one clock: now, and when the reading was taken.
    void step(double now, double taken, bool clip) {
        if (!std::isfinite(now) || !std::isfinite(taken) || taken > now) return;
        if (sent >= 0 && now > sent && now - sent < 250) loop.add(now - sent);
        sent = now;
        age.add(now - taken);
        if (taken != reading) { reading = taken; ++fresh; }
        ++sends; clipped += clip;
    }
    void pause() { sent = -1; }                 // parked, in a menu: no gap to count
    void reset() { *this = ForceAge{}; }
};

}  // namespace wb
