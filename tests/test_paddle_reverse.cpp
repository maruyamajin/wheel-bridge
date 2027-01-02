// An automatic car's R and D on the paddles, and the triggers they give.
#undef NDEBUG
#include "GameCar.h"
#include <cassert>
#include <cstdio>
int main() {
    using namespace wb::gamecar;
    PaddleReverse p;
    assert(!p.reverse() && !p.step(true, false, false, 0) && p.step(false, true, false, 0) && p.reverse());
    assert(!p.step(true, false, false, 8) && p.reverse());         // not on the move, either way
    assert(!p.step(true, false, false, -8) && p.reverse());
    assert(p.step(true, false, false, 0.5) && !p.reverse());
    assert(p.step(false, false, true, 0) && p.reverse() && p.step(false, false, true, 0) && !p.reverse());
    p.step(false, true, false, 0); p.reset(); assert(!p.reverse());
    auto is = [](Triggers t, double r, double l, bool h) { return t.right == r && t.left == l && t.hold == h; };
    assert(is(gearTriggers(false, .7, 0, true, false), .7, 0, false));    // D: gas drives off
    assert(is(gearTriggers(true, .7, 0, true, false), 0, .7, false));     // R: gas reverses
    assert(is(gearTriggers(false, 0, .8, false, false), 0, .8, false));   // rolling forward: brakes
    assert(is(gearTriggers(false, 0, .8, true, false), 0, 0, true));      // stopped: holds, never reverses
    assert(is(gearTriggers(true, 0, .8, false, true), .8, 0, false));     // rolling back in R: brakes
    assert(is(gearTriggers(true, 0, .8, true, false), 0, 0, true));       // stopped in R: never drives forward
    assert(is(gearTriggers(true, 0, .8, false, false), 0, .8, false));    // R picked while still rolling forward
    std::puts("paddle reverse: all tests passed");
}
