// PadGears.h: shifting with a controller.
#undef NDEBUG
#include "PadGears.h"
#include <cassert>
#include <cstdio>
using namespace wb::padgears;
int main() {
    const uint64_t R1 = 1ull << 5, L1 = 1ull << 4, touch = 1ull << 13;
    { Buttons b; assert(b.step(touch | R1, 0) == 0);                       // held when it starts
      assert(b.step(0, 0) == 0 && b.step(R1, 0) == 0 && b.step(0, 0) == 0);  // R1 alone is the game's
      assert(b.step(touch, 0) == 0 && b.step(touch | R1, 0) == 1 && b.step(touch | R1, 0) == 0 && b.step(touch, 0) == 0 && b.step(touch | L1, 0) == -1);
      assert(b.step(0, 0) == 0 && b.step(touch | L1 | R1, 0) == 0); }
    { Buttons b; b.step(0, 1); assert(b.step(R1, 1) == 1 && b.step(0, 1) == 0 && b.step(L1, 1) == -1 && b.step(L1, 2) == 0 && b.step(L1 | 1, 2) == -1); }
    { Buttons b; b.step(0, 3); assert(b.step(1ull << 33, 3) == 1 && b.step(0, 5) == 0 && b.step(~0ull, 5) == 0); }

    // The game's gears: 0 reverse, 1..6 forward.
    const float ratio[] = {-3.5f, 3.5f, 2.5f, 1.93f, 1.53f, 1.21f, 1.0f};
    In in; in.first = 1; in.highest = 6; in.reverse = 0; in.ratios = ratio; in.top = 860; in.engine = 500; in.engaged = 3; in.speed = 25;
    Out o = step(-1, 0, in); assert(o.held == 3 && o.shown == 3);           // goes on in the gear it is in
    o = step(3, 1, in); assert(o.held == 4 && !o.refused);
    o = step(6, 1, in); assert(o.held == 6); o = step(1, -1, in); assert(o.held == 1);
    in.engine = 850; in.engaged = 3; o = step(3, -1, in); assert(o.held == 3 && o.refused);      // would over-rev
    in.engine = 500; o = step(3, -1, in); assert(o.held == 2 && !o.refused);
    in.highest = 4; o = step(6, 0, in); assert(o.held == 3); in.highest = 6;                       // a mission's cap: back to what is engaged
    // Stopped on the brake in 4th: 1st, and then the game's own reverse shows as R.
    in.engaged = 4; in.speed = 0.1; in.brake = 1; o = step(4, 0, in); assert(o.held == 1);
    in.engaged = 0; o = step(1, 0, in); assert(o.held == 1 && o.shown == 0);
    o = step(1, 1, in); assert(o.held == 1);                                                         // (still on the brake)
    in.brake = 0; in.gas = 1; o = step(1, 0, in); assert(o.held == 1 && o.shown == 0); in.engaged = 1; assert(step(1, 0, in).shown == 1);
    in.reverse = -1; in.first = 0; in.engaged = 0; assert(step(-1, 0, in).shown == 1);
    std::puts("pad gears ok");
}
