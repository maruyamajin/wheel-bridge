#include "SuspFeel.h"
#include <cassert>
#include <cstdio>
using namespace wb::suspfeel;
int main() {
    Feel f;
    double d[4] = {0.15, 0.15, 0.15, 0.15};
    unsigned off[4] = {0, 0, 0, 0};
    f.step(d, off, 1.0, true);
    assert(f.kick == 0);
    // Body roll: both sides slowly, no kick.
    d[0] = 0.152; d[2] = 0.152; f.step(d, off, 1.033, true);
    assert(f.kick == 0);
    // A kerb under the front-left: 4 cm in a frame. The rim goes left.
    d[0] = 0.192; f.step(d, off, 1.066, true);
    assert(f.kick < -0.3 && f.kick >= -0.5);
    // Front-right: the rim goes right.
    d[0] = 0.192; d[1] = 0.19; f.step(d, off, 1.099, true);
    assert(f.kick > 0.3);
    // Off-road under both fronts builds up the rumble level.
    off[0] = off[1] = 1;
    for (int i = 0; i < 20; ++i) f.step(d, off, 1.1 + i * 0.033, true);
    assert(f.offroad > 0.9);
    // Not ok: no kick, and it starts afresh.
    f.step(d, off, 2.0, false);
    assert(f.kick == 0 && !f.have);
    std::puts("suspension feel: all tests passed");
}
