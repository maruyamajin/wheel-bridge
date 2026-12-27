#pragma once

// A gear without the clutch (Clutch to shift on, H-pattern): out of gear the
// engine turns freely, and the next gear slides in when the revs are close to
// what that gear needs at this road speed. Otherwise it grinds. Idea from
// ikt's Manual Transmission for GTA V; this is Wheel Bridge's own code.
// Pure logic, tested in tests/test_rev_match.cpp.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace wb {

class RevMatch {
    // Engine rad/s for each m/s of road speed at a ratio of 1: the axle and
    // the tyres, the same in every gear.
    struct Known { uint32_t session; float perSpeed; };
    static_assert(std::atomic<Known>::is_always_lock_free, "physics callback must not block");
    std::atomic<Known> known_{Known{0, 0}};
    std::atomic<uint64_t> at_{0};

public:
    static constexpr double kWindow = 0.10;      // of the redline, each way: about 700 rpm
    static constexpr double kMinSpeed = 4.0;     // m/s; below it the car needs its clutch

    // A gear drives the wheels. A spinning tyre reads far too high, so the
    // value follows lower readings faster and hardly follows those.
    void learn(uint32_t session, uint64_t now, double ratio, double speed, double engine, double top) {
        const uint64_t before = at_.exchange(now, std::memory_order_relaxed);
        ratio = std::fabs(ratio); speed = std::fabs(speed);
        if (!(ratio > 0) || !(top > 0) || !(speed >= 5.0) || !(engine >= 0.2 * top) || !(engine < 0.97 * top)) return;
        const double seen = engine / ratio / speed;
        if (!std::isfinite(seen) || !(seen > 0)) return;
        const Known k = known_.load(std::memory_order_relaxed);
        if (k.session != session || !(k.perSpeed > 0)) { known_.store({session, static_cast<float>(seen)}, std::memory_order_relaxed); return; }
        const double dt = now > before && now - before < 200 ? (now - before) / 1000.0 : 0.0;
        const double off = seen / k.perSpeed - 1.0;
        const double rate = off < 0 ? 0.30 : off < 0.15 ? 0.10 : 0.02;       // per second
        known_.store({session, static_cast<float>(k.perSpeed * (1.0 + std::clamp(off, -rate * dt, rate * dt)))}, std::memory_order_relaxed);
    }

    // The engine speed a gear needs at this road speed (rad/s), 0 when not known.
    double needed(uint32_t session, double ratio, double speed) const {
        const Known k = known_.load(std::memory_order_relaxed);
        const double want = k.session == session ? k.perSpeed * std::fabs(ratio) * std::fabs(speed) : 0.0;
        return std::isfinite(want) ? want : 0.0;
    }

    bool fits(uint32_t session, double ratio, double speed, double engine, double top) const {
        const double want = needed(session, ratio, speed);
        return want > 0 && top > 0 && std::fabs(speed) >= kMinSpeed && want <= top && std::fabs(engine - want) <= kWindow * top;
    }
};

}  // namespace wb
