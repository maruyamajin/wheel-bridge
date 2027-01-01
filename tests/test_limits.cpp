// Force limits: soft clipping, vibration headroom, the steering-lock endstop.
#include "FfbLimits.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace wb;

static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

int main() {
    {   // Held at full lock by the driver (issue #12): eased, then back.
        LockGuard g; uint64_t t = 1000; bool wrong = false;
        auto run = [&](double pos, int ms) { for (int i = 0; i < ms; i += 10, t += 10) wrong |= g.step(t, pos, true, 3000); };
        run(0.2, 500); assert(near(g.scale(t), 1.0));
        run(1.0, 2900); assert(!g.resting && near(g.scale(t), 1.0));
        run(1.0, 1000); assert(g.resting && near(g.scale(t), LockGuard::kRest, 1e-6));
        run(1.0, 20000); assert(!wrong && g.resting);
        run(0.8, 20); assert(!g.resting && g.scale(t) < 0.5);
        run(0.3, 1100); assert(near(g.scale(t), 1.0));
        for (double side : {1.0, -1.0}) for (int ms : {2900, 3100, 10000}) {      // both ways: just short of it, just past it, long
            LockGuard h; t += 5000; bool bad = false;
            auto hold = [&](double pos, int n) { for (int i = 0; i < n; i += 10, t += 10) bad |= h.step(t, pos, true, 3000); };
            hold(0.1 * side, 300); hold(side, ms); assert(h.resting == (ms > 3000));
            hold(0.6 * side, 1200); assert(!bad && !h.off && !h.resting && near(h.scale(t), 1.0));
        }
        for (int i = 0; i < 20; ++i) { run(1.0, 5000); run(0.0, 400); run(-1.0, 5000); run(0.1, 300); }   // turning round all day
        assert(!wrong && !g.off);
        // A force the wrong way: out of the lock by hand, back in it at once.
        LockGuard b; t = 1000; wrong = false; int rounds = 0;
        auto bad = [&](double pos, int ms) { for (int i = 0; i < ms && !wrong; i += 10, t += 10) wrong |= b.step(t, pos, true, 3000); };
        for (; rounds < 10 && !wrong; ++rounds) { bad(1.0, 3200); bad(0.8, 400); }
        assert(wrong && rounds <= 5);
        b.off = true; assert(b.scale(t) == 0.0 && !b.step(t + 10, 1.0, true, 3000));
        b.reset(); assert(!b.off && near(b.scale(t), 1.0));
    }
    // Below the knee: unchanged, both signs.
    for (double f : {0.0, 0.3, -0.5, 0.79, -0.79}) assert(near(softClip(f, 0.8), f));
    // Above: bends toward the ceiling, never reaches it, keeps growing.
    double last = 0.8;
    for (double f = 0.81; f < 3.0; f += 0.01) {
        const double o = softClip(f, 0.8);
        assert(o > last - 1e-12 && o < 1.0);
        assert(near(softClip(-f, 0.8), -o));
        last = o;
    }
    // No kink at the knee: the slope just above is still about 1.
    assert(std::fabs((softClip(0.8001, 0.8) - softClip(0.8, 0.8)) / 0.0001 - 1.0) < 0.01);
    // A full request lands between knee and ceiling (about 0.95).
    assert(softClip(1.0, 0.8) > 0.94 && softClip(1.0, 0.8) < 0.96);
    // A lower ceiling (vibration headroom) scales the knee with it.
    assert(near(softClip(0.5, 0.8, 0.7), 0.5));
    assert(softClip(0.9, 0.8, 0.7) < 0.7);
    // Knee 0: everything bends (tanh), never past the ceiling.
    assert(softClip(10.0, 0.0) < 1.0 && softClip(0.1, 0.0) < 0.1);

    // Headroom: up to 30 % kept free for vibration.
    assert(near(vibrationCeiling(0.0), 1.0));
    assert(near(vibrationCeiling(0.2), 0.8));
    assert(near(vibrationCeiling(0.9), 0.7));

    // Lock point: gain 1 or less -> the wheel's own end (no endstop).
    assert(near(lockFraction(1.0), 1.0) && near(lockFraction(0.8), 1.0));
    assert(near(lockFraction(2.0), 0.5));
    // 900 deg wheel, gain 1.3: lock at 346 deg from center.
    assert(std::fabs(lockFraction(1.3) * 450.0 - 346.15) < 0.1);

    // Endstop: nothing inside the lock, firms up over the ramp, full beyond.
    const double lock = 0.5, ramp = 6.0 / 450.0;
    assert(endstopForce(0.49, lock, ramp, 0.6) == 0.0);
    assert(endstopForce(-0.49, lock, ramp, 0.6) == 0.0);
    const double mid = endstopForce(0.5 + ramp / 2, lock, ramp, 0.6);
    assert(mid < 0.0 && near(mid, -0.3, 1e-9));                       // halfway: half (smoothstep)
    assert(near(endstopForce(0.9, lock, ramp, 0.6), -0.6));           // pushes back toward center
    assert(near(endstopForce(-0.9, lock, ramp, 0.6), 0.6));
    // Same direction convention as centering: negative for a wheel turned positive.
    // No lock inside the wheel's range, or zero strength: nothing.
    assert(endstopForce(0.99, 1.0, ramp, 0.6) == 0.0);
    assert(endstopForce(0.99, 0.5, ramp, 0.0) == 0.0);
    // Continuous: no jump at the lock point.
    assert(std::fabs(endstopForce(0.5 + 1e-6, lock, ramp, 1.0)) < 1e-6);

    // The lock glides: a jump in the target is followed, not stepped.
    LockGlide g;
    assert(near(g.step(0.8, 0.004), 0.8));                 // first value taken as is
    double v = 0;
    for (int i = 0; i < 25; ++i) v = g.step(0.5, 0.004);   // 0.1 s toward a narrower lock
    assert(v < 0.8 && v > 0.6);
    for (int i = 0; i < 500; ++i) v = g.step(0.5, 0.004);  // 2 s: there
    assert(std::fabs(v - 0.5) < 1e-3);
    // Widening is quicker than narrowing.
    LockGlide a, b;
    a.step(0.5, 0.004); b.step(0.8, 0.004);
    double wide = 0, narrow = 0;
    for (int i = 0; i < 25; ++i) { wide = a.step(0.8, 0.004); narrow = b.step(0.5, 0.004); }
    assert((wide - 0.5) > (0.8 - narrow));
    // A long gap (pause) takes the new value at once.
    assert(near(g.step(0.9, 5.0), 0.9));

    std::puts("limits: all tests passed");
    return 0;
}
