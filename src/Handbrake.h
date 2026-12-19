// Wheel Bridge contributors, GPL-3.0-or-later. See LICENSE.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>

namespace wb {

// The first sample on a new device still establishes rest. On reconnection
// the lever might be pulled, so reuse its original rest and wait for release.
// The map is shared by all slots, accessed only by the wheel thread on open.
template <std::size_t N>
struct Handbrake {
    using Device = std::array<unsigned char, 16>; // DirectInput instance GUID
    using Axes = std::array<long, N>;
    using Rests = std::map<Device, Axes>;
    struct Reading { double percent; bool active; };

    void connect(Rests& rests, const Device& id, const Axes& first) {
        bool known = false;
        rest = first;
        if (id != Device{}) {
            const auto result = rests.try_emplace(id, first);
            known = !result.second;
            rest = result.first->second;
        }
        armed.fill(!known);
        releasedAt.fill(0);
    }

    Reading sample(std::size_t axis, long raw, double span, double threshold, uint64_t now) {
        const double moved = std::fabs(static_cast<double>(raw) - rest[axis]) / span * 100.0;
        if (!armed[axis]) {
            // Below the minimum configurable activation threshold (5%).
            // A single transient reading at rest cannot arm the lever.
            if (moved > 4.0) releasedAt[axis] = 0;
            else if (!releasedAt[axis]) releasedAt[axis] = now;
            else if (now - releasedAt[axis] >= 60) armed[axis] = true;
        }
        return {moved, armed[axis] && moved >= threshold};
    }

private:
    Axes rest{};
    std::array<bool, N> armed{};
    std::array<uint64_t, N> releasedAt{};
};

} // namespace wb
