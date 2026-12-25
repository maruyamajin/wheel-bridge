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
// The map is shared by all slots, accessed only by the wheel thread.
// Some levers (an Arduino, for one) send nothing until they move. Until then
// DirectInput gives the middle of the range, which is no reading at all: the axis
// counts as released, and its first real value tells which end is rest.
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
        key = id; store = &rests; learned = known;
        for (std::size_t i = 0; i < N; ++i) silent[i] = middle(first[i]);
    }

    Reading sample(std::size_t axis, long raw, double span, double threshold, uint64_t now) {
        if (silent[axis]) {
            if (middle(raw)) return {0.0, false};
            silent[axis] = false;
            if (!learned || middle(rest[axis])) {
                // Near an end: the lever just left it. Otherwise it does rest in the middle.
                constexpr long kMax = 65535, kNear = kMax / 4;
                if (raw <= kNear) rest[axis] = 0;
                else if (raw >= kMax - kNear) rest[axis] = kMax;
                if (key != Device{}) (*store)[key][axis] = rest[axis];
            }
        }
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
    static bool middle(long v) { return v == 32767 || v == 32768; }
    std::array<bool, N> silent{};
    Device key{};
    Rests* store = nullptr;
    bool learned = false;
    Axes rest{};
    std::array<bool, N> armed{};
    std::array<uint64_t, N> releasedAt{};
};

} // namespace wb
