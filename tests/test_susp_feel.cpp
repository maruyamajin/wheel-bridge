#include "SuspFeel.h"
#include <cassert>
#include <cstdio>
using namespace wb::suspfeel;
static void settle(Feel& f, double* d, unsigned* off, double& t, int n) {
    for (int i = 0; i < n; ++i) { t += 0.033; f.step(d, off, t, true); }
}
int main() {
    unsigned off[4] = {0, 0, 0, 0};
    double t = 1.0;
    {   // Body roll: one side slowly, no kick, no thump.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, off, t, 3);
        d[0] = .152; d[2] = .152; t += .033; f.step(d, off, t, true);
        assert(f.kick == 0 && f.thump == 0);
    }
    {   // Left-front kerb: rim kicks left, no thump.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, off, t, 3);
        d[0] = .192; t += .033; f.step(d, off, t, true);
        assert(f.kick < -.3 && f.kick >= -.5 && f.thump == 0);
    }
    {   // Right-front: the opposite kick.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, off, t, 3);
        d[1] = .192; t += .033; f.step(d, off, t, true);
        assert(f.kick > .3 && f.thump == 0);
    }
    {   // Both fronts together: a central thump, no kick.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, off, t, 3);
        d[0] = d[1] = .19; t += .033; f.step(d, off, t, true);
        assert(f.thump > .3 && f.kick == 0);
    }
    {   // Rear hits: vibration only, no kick or thump.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, off, t, 3);
        for (int i = 0; i < 10; ++i) { d[2] = d[3] = (i % 2) ? .17 : .15; t += .033; f.step(d, off, t, true);
            assert(f.kick == 0 && f.thump == 0); }
        assert(f.rear > .3);
    }
    {   // Fronts extending fast (a crest): lighter, then back.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, off, t, 3);
        d[0] = d[1] = .11; t += .033; f.step(d, off, t, true);
        assert(f.light < .8 && f.light >= .6 && f.kick == 0 && f.thump == 0);
        settle(f, d, off, t, 30);
        assert(f.light > .98);
    }
    {   // Small quick movements: texture, but no kicks or thumps.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, off, t, 3);
        for (int i = 0; i < 30; ++i) { d[0] = .15 + ((i % 2) ? .002 : 0); d[1] = .15 + ((i % 2) ? 0 : .002);
            t += .033; f.step(d, off, t, true); assert(f.thump == 0 && f.kick == 0); }
        assert(f.texture > .3);
        // Smooth road: texture fades.
        settle(f, d, off, t, 30);
        assert(f.texture < .05);
    }
    {   // Off-road flag under the fronts.
        Feel f; double d[4] = {.15, .15, .15, .15};
        off[0] = off[1] = 1; settle(f, d, off, t, 20);
        assert(f.offroad > .9);
        off[0] = off[1] = 0;
        // Not ok: nothing fires, starts afresh.
        t += .033; f.step(d, off, t, false);
        assert(f.kick == 0 && f.thump == 0 && !f.have);
    }
    std::puts("suspension feel: all tests passed");
}
