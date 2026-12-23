#include "SuspFeel.h"
#include <cassert>
#include <cstdio>
using namespace wb::suspfeel;
static unsigned mat[4] = {174, 174, 174, 174}, off[4] = {0, 0, 0, 0};
static void settle(Feel& f, double* d, double& t, int n, double speed = 10) {
    for (int i = 0; i < n; ++i) { t += 0.033; f.step(d, mat, off, speed, t, true); }
}
int main() {
    double t = 1.0;
    {   // Ordinary driving noise (0.3 m/s between the fronts): nothing fires.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        d[0] = .16; t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.kick == 0 && f.thump == 0);
    }
    {   // Left-front kerb (1.2 m/s): rim kicks left, no thump.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        d[0] = .19; t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.kick < -.2 && f.kick >= -.5 && f.thump == 0);
    }
    {   // Right-front: the opposite kick.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        d[1] = .19; t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.kick > .2 && f.thump == 0);
    }
    {   // Both fronts together: a central thump, no kick.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        d[0] = d[1] = .19; t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.thump > .25 && f.kick == 0);
    }
    {   // Rear hits: vibration only.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        for (int i = 0; i < 10; ++i) { d[2] = d[3] = (i % 2) ? .17 : .15; t += .033; f.step(d, mat, off, 10, t, true);
            assert(f.kick == 0 && f.thump == 0); }
        assert(f.rear > .3);
    }
    {   // A rear wheel striking a kerb: a rear hit (a jolt), never a kick on the rim.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        d[3] = .19; t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.rearHit > .1 && f.kick == 0 && f.thump == 0);
        settle(f, d, t, 3);
        assert(f.rearHit == 0);
    }
    {   // Crest: lighter, then back.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        d[0] = d[1] = .11; t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.light < .85 && f.light >= .6 && f.kick == 0 && f.thump == 0);
        settle(f, d, t, 30);
        assert(f.light > .98);
    }
    {   // Texture: small quick movements, no kicks; fades on a smooth road.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        for (int i = 0; i < 30; ++i) { d[0] = .15 + ((i % 2) ? .006 : 0); d[1] = .15 + ((i % 2) ? 0 : .006);
            t += .033; f.step(d, mat, off, 10, t, true); assert(f.thump == 0 && f.kick == 0); }
        assert(f.texture > .3);
        settle(f, d, t, 30);
        assert(f.texture < .05);
    }
    {   // Bottoming out on the front-right: thump and a kick to the right.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        d[1] = .26; d[0] = .24; t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.thump > .4 && f.kick > 0);
        // Staying there: no second thump.
        t += .033; f.step(d, mat, off, 10, t, true);
        assert(f.thump == 0);
    }
    {   // Landing on the front-left first: harder kick to the left than on the road.
        Feel a, b; double d[4] = {.15, .15, .15, .15}, e[4] = {.15, .15, .15, .15};
        settle(a, d, t, 3); double t2 = t; settle(b, e, t2, 3);
        t += .033; a.step(d, mat, off, 10, t, true, true);   // touched down
        d[0] = .19; e[0] = .19; t += .033; t2 = t;
        a.step(d, mat, off, 10, t, true); b.step(e, mat, off, 10, t2, true);
        assert(a.kick < b.kick && a.kick < -.3);
    }
    {   // Surfaces: a rough off-road number learns "loose", a smooth one "soft".
        Feel f; double d[4] = {.15, .15, .15, .15};
        unsigned m21[4] = {21, 21, 21, 21}, m23[4] = {23, 23, 23, 23}, on[4] = {1, 1, 1, 1};
        bool learned = false;
        for (int i = 0; i < 80; ++i) { d[0] = .15 + ((i % 2) ? .008 : 0); d[1] = .15 + ((i % 2) ? 0 : .008);
            t += .033; f.step(d, m21, on, 8, t, true); learned |= f.learned; }
        assert(learned && f.surfaces.of(21, true) == Surface::Loose);
        assert(f.surf[int(Surface::Loose)] > .9);
        for (int i = 0; i < 80; ++i) { t += .033; f.step(d, m23, on, 8, t, true); }
        assert(f.surfaces.of(23, true) == Surface::Soft);
        // Tarmac with the usual small motion: smooth; unknown off-road: soft.
        Feel g; double e[4] = {.15, .15, .15, .15};
        for (int i = 0; i < 80; ++i) { e[0] = .15 + ((i % 2) ? .001 : 0); t += .033; g.step(e, mat, off, 15, t, true); }
        assert(g.surfaces.of(174, false) == Surface::Smooth && g.surfaces.of(999, true) == Surface::Soft);
        // Slow (under 3 m/s): no learning.
        Feel h; for (int i = 0; i < 80; ++i) { t += .033; h.step(e, m21, on, 1, t, true); }
        assert(h.surfaces.stats.empty());
        // A new car keeps what it learned.
        f.newCar(); assert(f.surfaces.of(21, true) == Surface::Loose);
    }
    {   // Not ok: nothing fires.
        Feel f; double d[4] = {.15, .15, .15, .15};
        settle(f, d, t, 3);
        t += .033; f.step(d, mat, off, 10, t, false);
        assert(f.kick == 0 && f.thump == 0 && !f.have);
    }
    std::puts("suspension feel: all tests passed");
}
