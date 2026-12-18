// Wheel Bridge contributors, GPL-3.0-or-later. See LICENSE.
#pragma once

#include <array>
#include <cstdint>
#include <cstdlib>

namespace wb {

using PedalAxes = std::array<long, 8>;

struct PedalBinding {
    int axis = -1;
    long rest = 0, full = 0;
};

// Learn one independent axis at a time. A release must be observed on
// successive device samples. Rendering an old sample twice never advances it.
struct PedalLearn {
    enum Phase { Off, Press, Release, Retry, Review };
    Phase phase = Off;
    int step = 0;  // throttle, brake, clutch
    std::array<PedalBinding, 3> binding{};
    PedalAxes rest{};
    int steering = -1;
    unsigned session = 0;
    uint64_t started = 0, released = 0;

    static constexpr long trigger = 13000;   // ~20% of DirectInput travel
    static constexpr long tolerance = 3200;
    static constexpr uint64_t settleMs = 150;

    bool atRest(const PedalAxes& axes) const {
        for (int i = 0; i < static_cast<int>(axes.size()); ++i)
            if (i != steering && std::labs(axes[i] - rest[i]) > tolerance) return false;
        return true;
    }

    void sample(const PedalAxes& axes, uint64_t at) {
        if (phase == Off || phase == Review) return;
        PedalBinding& b = binding[step];
        for (int i = 0; i < static_cast<int>(axes.size()) && phase != Retry; ++i) {
            if (i == steering || std::labs(axes[i] - rest[i]) < trigger) continue;
            bool duplicate = false;
            for (int prev = 0; prev < step; ++prev) duplicate |= binding[prev].axis == i;
            if (duplicate || (b.axis >= 0 && b.axis != i)) {
                b = {};
                phase = Retry;
                released = 0;
                break;
            }
            if (phase == Press) {
                b = {i, rest[i], axes[i]};
                phase = Release;
            }
            if (std::labs(axes[i] - b.rest) > std::labs(b.full - b.rest)) b.full = axes[i];
        }
        if (phase == Press || !atRest(axes)) { released = 0; return; }
        if (!released) released = at;
        if (at < released || at - released < settleMs) return;
        if (phase == Release) ++step;
        phase = step == 3 ? Review : Press;
        released = 0;
        started = at;
    }
};

}  // namespace wb
