#include "SimFeel.h"
#include <cassert>
#include <cstdio>
using namespace wb::sim;
int main() {
    // Rack: turning right (pos up) gives a force down; at rest none.
    { Rack r; double f = 0; for (int i = 0; i < 200; ++i) f = r.step(i * 0.002, 0.004, 1.0, 0.0);
      assert(f < -0.08 && f > -0.13);
      Rack s; for (int i = 0; i < 200; ++i) f = s.step(0.3, 0.004, 1.0, 1.0);
      assert(std::fabs(f) < 1e-6);
      assert(r.step(NAN, 0.004, 1, 1) == 0); }
    // Scrub: nothing under the limit, a buzz past it at speed, none parked.
    { Scrub s; double m = 0; for (int i = 0; i < 500; ++i) m = std::max(m, std::fabs(s.step(0.8, 20, 0.004, 1)));
      assert(m < 1e-9);
      Scrub t; m = 0; for (int i = 0; i < 500; ++i) m = std::max(m, std::fabs(t.step(1.2, 20, 0.004, 1)));
      assert(m > 0.05 && m <= 0.10001);
      Scrub u; m = 0; for (int i = 0; i < 500; ++i) m = std::max(m, std::fabs(u.step(1.2, 1, 0.004, 1)));
      assert(m < 1e-9); }
    // Transfer: braking hard is heavier, accelerating lighter.
    { Transfer t; double k = 1; for (int i = 0; i < 100; ++i) k = t.step(30 - i * 0.08, 0.01, 1.0);
      assert(k > 1.3 && k <= 1.451);
      Transfer u; for (int i = 0; i < 100; ++i) k = u.step(10 + i * 0.04, 0.01, 1.0);
      assert(k < 0.9 && k >= 0.69); }
    // Engine braking: off throttle in 2nd at high revs, not on the throttle, not in neutral.
    { assert(engineBrake(0, 1, 2, 0.8, 20, 1) > 0.15);
      assert(engineBrake(0.5, 1, 2, 0.8, 20, 1) == 0);
      assert(engineBrake(0, 1, -1, 0.8, 20, 1) == 0);
      assert(engineBrake(0, 1, 6, 0.8, 20, 1) < engineBrake(0, 1, 2, 0.8, 20, 1));
      assert(engineBrake(0, 0, 2, 0.8, 20, 1) == 0); }
    // Clutch: a dump takes time to bite; pressing the pedal is instant.
    { ClutchLag c; c.out = 0; double o = c.step(1, 0.8, 0.01, 1);
      assert(o > 0 && o < 0.2);
      for (int i = 0; i < 200; ++i) o = c.step(1, 0.8, 0.01, 1);
      assert(o > 0.99);
      assert(c.step(0.1, 0.8, 0.01, 1) == 0.1);
      ClutchLag off; off.out = 0; assert(off.step(1, 0.8, 0.01, 0) == 1); }
    // Wet roads: dry is unchanged, wet is lighter, aquaplaning only at speed.
    { assert(wetFactor(0, 40, 1, 1) == 1.0);
      assert(wetFactor(1, 10, 1, 1) < 0.85 && wetFactor(1, 10, 1, 1) > 0.8);
      double lo = 1; for (int i = 0; i < 1000; ++i) lo = std::min(lo, wetFactor(1, 40, i * 0.05, 1));
      assert(lo < 0.5 && lo >= 0.3);
      assert(wetFactor(1, 40, 1, 0) == 1.0); }
    std::puts("sim: all tests passed");
}
