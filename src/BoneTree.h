#pragma once
// Which bone hangs from which, in a skeleton the game holds. Where it writes that
// isn't known, so it is found from pairs that are: a hand hangs from its forearm,
// a finger bone from the one before it. Only a place that is right for every pair
// counts. Reads only, through the memory reader; tested in tests/test_bone_tree.cpp.
#include "WheelLink.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace wb::tree {
struct Part { uint64_t object = 0, records = 0; uint32_t count = 0; };   // the part, its bone records (0x50 bytes each)
constexpr uint32_t kRecord = 0x50, kObject = 0x70;
struct Found { uint64_t at = 0; uint32_t stride = 0, bytes = 0; explicit operator bool() const { return stride != 0; } };

// `pairs`: (bone, its parent), numbers within this part.
inline Found find(const link::Mem& m, const Part& p, const std::vector<std::pair<int, int>>& pairs) {
    if (pairs.size() < 6 || !p.count || p.count > 4096) return {};
    auto right = [&](uint64_t at, uint32_t stride, uint32_t bytes) {
        for (const auto& x : pairs) {
            uint32_t v = 0;
            if (!m.get(at + static_cast<uint64_t>(stride) * static_cast<uint32_t>(x.first), &v, bytes) || v != static_cast<uint32_t>(x.second)) return false;
        }
        return true;
    };
    for (uint32_t off = 0x30; off + 2 <= kRecord; off += 2)                     // in the records themselves
        for (uint32_t bytes : {4u, 2u}) if (off + bytes <= kRecord && off % bytes == 0 && right(p.records + off, kRecord, bytes)) return {p.records + off, kRecord, bytes};
    uint8_t object[kObject];
    if (!m.get(p.object, object, sizeof(object))) return {};
    for (uint32_t k = 0; k + 8 <= kObject; k += 8) {                             // or in a list the part points at
        uint64_t q;
        std::memcpy(&q, object + k, 8);
        if (!link::plausiblePtr(q) || q == p.records) continue;
        for (uint32_t stride : {2u, 4u, 6u, 8u, 10u, 12u, 16u, 20u, 24u, 32u, 48u, 64u})
            for (uint32_t in = 0; in + 2 <= stride; in += 2)
                for (uint32_t bytes : {4u, 2u}) if (in + bytes <= stride && in % bytes == 0 && right(q + in, stride, bytes)) return {q + in, stride, bytes};
    }
    return {};
}
// Every bone's parent within the part (-1: none, or not a sensible number).
inline std::vector<int> parents(const link::Mem& m, const Part& p, const Found& f) {
    std::vector<int> v(p.count, -1);
    if (f) for (uint32_t i = 0; i < p.count; ++i) {
        uint32_t x = 0;
        if (m.get(f.at + static_cast<uint64_t>(f.stride) * i, &x, f.bytes) && x < p.count && x != i) v[i] = static_cast<int>(x);
    }
    return v;
}
// The first of `stops` going up from a bone (its position in the list), -1 when none is met.
inline int upTo(const std::vector<int>& parent, int bone, const std::vector<int>& stops) {
    for (int n = 0, i = parent[static_cast<size_t>(bone)]; i >= 0 && n < 64; ++n, i = parent[static_cast<size_t>(i)])
        for (size_t k = 0; k < stops.size(); ++k) if (stops[k] == i) return static_cast<int>(k);
    return -1;
}
}  // namespace wb::tree
