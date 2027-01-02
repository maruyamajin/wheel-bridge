#include "DamageFeel.h"
#include <cassert>
#include <cstdio>
using namespace wb::damage;
int main() {
    {   // A knock (3 m/s) does nothing.
        Feel f; assert(!f.impact(-3, 0) && !f.any() && f.pull(20) == 0);
    }
    {   // Hit hard from the right at the front: the front-right bends, the wheel pulls right.
        Feel f; assert(f.impact(-12, -3));
        assert(f.lastCorner == FR && f.bend[FR] > f.bend[FL] && f.bend[FR] > 0.3);
        assert(f.pull(25) > 0.05 && f.pull(25) > f.pull(3) && f.pull(3) > 0);
        assert(f.wobble(25) > 0.01 && f.wobble(1) == 0);
    }
    {   // From the left at the front: pulls left.
        Feel f; f.impact(12, -3); assert(f.lastCorner == FL && f.pull(25) < -0.05);
    }
    {   // A rear-end hit bends the rear: no pull on the steering.
        Feel f; f.impact(0.5, 10); assert(f.lastCorner == RL || f.lastCorner == RR);
        assert(std::fabs(f.pull(25)) < 1e-9 && f.wobble(25) == 0);
    }
    {   // Straight into a wall: both fronts, no pull either way, but a wobble.
        Feel f; f.impact(0, -15); assert(std::fabs(f.bend[FL] - f.bend[FR]) < 1e-9 && std::fabs(f.pull(25)) < 1e-9 && f.wobble(25) > 0);
    }
    {   // A burst front-left tyre pulls left; capped; repair resets.
        Feel f; f.burst[FL] = true; assert(f.pull(25) < -0.25 && f.pull(25) >= -0.45);
        for (int i = 0; i < 10; ++i) f.impact(-20, -5);
        assert(f.bend[FR] <= 1.0 && f.pull(30) <= 0.45);
        f.reset(); assert(!f.any());
    }
    {   // Parked with a burst tyre and a bent corner: nothing turns the rim. It comes in as the car rolls.
        Feel f; f.burst[FR] = true; f.impact(-20, -5); assert(f.pull(0) == 0 && f.pull(0.4) == 0 && f.pull(-0.3) == 0 && f.wobble(0) == 0 && f.pull(NAN) == 0);
        double was = 0; for (double v = 0; v <= 25; v += 0.1) { const double p = f.pull(v); assert(p >= was - 1e-9 && p - was < 0.02); was = p; }
        assert(was > 0.3);
    }
    assert(std::fabs(Feel::wobbleHz(20.7) - 10.0) < 0.1);
    std::puts("damage feel: knocks, corners, pull, wobble, bursts and repair passed");
}
