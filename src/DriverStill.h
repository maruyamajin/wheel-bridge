#pragma once

// The driver held still: every bone keeps the pose it had at one good moment, so
// none of the game's own driver animation is left, and what is worn (a watch)
// stays where the game put it. The pose code writes and reads here for each bone;
// the script decides when. Pure logic, tested in tests/test_driver_still.cpp.

#include <atomic>
#include <cmath>
#include <cstdint>

namespace wb::still {

constexpr int kBones = 1600, kParts = 40, kRecord = 0x50;
constexpr int kValues = 10;                          // turn (4), place (3), size (3)
constexpr int kAt[kValues] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 10};   // where they are in the game's local pose
enum Mode { Off, Watch, Hold };

class Body {
    struct Part { std::atomic<uintptr_t> at{0}; std::atomic<uint32_t> n{0}, first{0}; } part_[kParts];
    std::atomic<int> parts_{0}, mode_{Off};
    std::atomic<float> live_[kBones][kValues]{};
    std::atomic<bool> seen_[kBones]{}, kept_[kBones]{};
    float before_[kBones][kValues]{}, keep_[kBones][kValues]{};
    bool beforeOk_[kBones]{};
    int bones_ = 0, mainBones_ = 0;
    bool have_ = false;
    uintptr_t keptAt_[kParts]{}; uint32_t keptN_[kParts]{}; int keptParts_ = 0; bool keptOnce_ = false;

    int find(uintptr_t r) const {
        for (int p = 0, n = parts_.load(std::memory_order_acquire); p < n; ++p) {
            const uintptr_t at = part_[p].at.load(std::memory_order_relaxed);
            const uint32_t count = part_[p].n.load(std::memory_order_relaxed);
            if (r < at || r >= at + static_cast<uintptr_t>(count) * kRecord) continue;
            if ((r - at) % kRecord) return -1;
            const int i = static_cast<int>(part_[p].first.load(std::memory_order_relaxed) + (r - at) / kRecord);
            return i < kBones ? i : -1;
        }
        return -1;
    }
    bool sample(int i, float (&v)[kValues]) const {
        if (!seen_[i].load(std::memory_order_acquire)) return false;
        for (int k = 0; k < kValues; ++k) { v[k] = live_[i][k].load(std::memory_order_relaxed); if (!std::isfinite(v[k])) return false; }
        return std::fabs(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3] - 1) < 0.02f;
    }

public:
    // ---- the script
    void clear() {
        mode_.store(Off, std::memory_order_release); parts_.store(0, std::memory_order_release);
        have_ = false; bones_ = 0;
        for (auto& x : seen_) x.store(false, std::memory_order_relaxed);
        for (auto& x : beforeOk_) x = false;
    }
    // The skeleton's lists of bone records. The first is the body itself.
    void begin(const uintptr_t* at, const uint32_t* n, int parts) {
        clear();
        int first = 0, used = 0;
        for (int p = 0; p < parts && used < kParts; ++p) {
            part_[used].at.store(at[p]); part_[used].n.store(n[p]); part_[used].first.store(static_cast<uint32_t>(first));
            if (!used) mainBones_ = static_cast<int>(n[p]);
            first += static_cast<int>(n[p]); ++used;
        }
        bones_ = first < kBones ? first : kBones;
        parts_.store(used, std::memory_order_release);
        mode_.store(Watch, std::memory_order_release);
    }
    bool same(const uintptr_t* at, const uint32_t* n, int parts) const {
        if (parts_.load() != (parts < kParts ? parts : kParts)) return false;
        for (int p = 0; p < parts_.load(); ++p) if (part_[p].at.load() != at[p] || part_[p].n.load() != n[p]) return false;
        return true;
    }
    // The same body in the same kind of car again: the pose kept before.
    bool resume() {
        if (have_ || !keptOnce_ || !parts_.load() || !same(keptAt_, keptN_, keptParts_)) return have_;
        return have_ = true;
    }
    // Once per script tick while the pose is a good one: the second in a row that
    // agrees with the first is kept (a bone read while it was being written, or a
    // body on the move, doesn't get in). Returns whether there is a pose now.
    bool take() {
        if (have_) return true;
        bool ok = bones_ > 0;
        int main = 0;
        for (int i = 0; i < bones_; ++i) {
            float v[kValues];
            const bool good = sample(i, v);
            if (good && i < mainBones_) {
                ++main;
                float dot = 0, moved = 0;
                for (int k = 0; k < 4; ++k) dot += v[k] * before_[i][k];
                for (int k = 4; k < 7; ++k) moved = std::fmax(moved, std::fabs(v[k] - before_[i][k]));
                ok = ok && beforeOk_[i] && std::fabs(dot) > 0.998f && moved < 0.01f;
            }
            for (int k = 0; k < kValues; ++k) before_[i][k] = good ? v[k] : 0;
            beforeOk_[i] = good;
        }
        if (!ok || main < 20) return false;
        for (int i = 0; i < bones_; ++i) {
            for (int k = 0; k < kValues; ++k) keep_[i][k] = before_[i][k];
            kept_[i].store(beforeOk_[i], std::memory_order_release);
        }
        keptParts_ = parts_.load();
        for (int p = 0; p < keptParts_; ++p) { keptAt_[p] = part_[p].at.load(); keptN_[p] = part_[p].n.load(); }
        keptOnce_ = true;
        return have_ = true;
    }
    void again() { for (auto& x : beforeOk_) x = false; }      // the moment wasn't good after all
    bool have() const { return have_; }
    void hold(bool on) { if (parts_.load()) mode_.store(on && have_ ? Hold : Watch, std::memory_order_release); }
    bool holding() const { return mode_.load(std::memory_order_relaxed) == Hold; }
    bool on() const { return mode_.load(std::memory_order_acquire) != Off; }

    // ---- the pose code, our driver's bones only
    void bone(uintptr_t record, float* out) {
        const int mode = mode_.load(std::memory_order_acquire);
        if (mode == Off) return;
        const int i = find(record);
        if (i < 0) return;
        if (mode == Hold) {
            if (kept_[i].load(std::memory_order_acquire)) for (int k = 0; k < kValues; ++k) out[kAt[k]] = keep_[i][k];
            return;
        }
        for (int k = 0; k < kValues; ++k) live_[i][k].store(out[kAt[k]], std::memory_order_relaxed);
        seen_[i].store(true, std::memory_order_release);
    }
};

// Both hands on the wheel, one each side: told in the driver's frame (right, forward, up).
struct Point { double x = 0, y = 0, z = 0; };
inline bool handsOnWheel(Point hub, Point left, Point right) {
    auto off = [&](Point p) { return std::sqrt((p.x - hub.x) * (p.x - hub.x) + (p.y - hub.y) * (p.y - hub.y) + (p.z - hub.z) * (p.z - hub.z)); };
    const double l = off(left), r = off(right);
    return l > 0.10 && l < 0.33 && r > 0.10 && r < 0.33 && left.x < hub.x - 0.05 && right.x > hub.x + 0.05 && std::fabs(left.z - right.z) < 0.12;
}

}  // namespace wb::still
