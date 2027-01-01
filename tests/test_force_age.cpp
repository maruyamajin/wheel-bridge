#include "ForceAge.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace wb;
static bool near(double a, double b, double e) { return std::fabs(a - b) <= e; }
int main() {
    {   Spread s; assert(s.at(0.5) == 0 && s.count() == 0);
        for (int i = 1; i <= 100; ++i) s.add(i);
        assert(near(s.at(0.5), 50, 0.6) && near(s.at(0.95), 95, 0.6) && near(s.at(0.99), 99, 0.6) && s.worst() == 100);
        s.add(-1); s.add(NAN); s.add(std::numeric_limits<double>::infinity()); assert(s.count() == 100);
        s.add(4000); assert(s.worst() == 4000 && s.at(1.0) == 4000);
        s.reset(); assert(!s.count() && s.worst() == 0);
    }
    {   // The game at 30 a second, the force at 250: each reading is used 8 times and is half a frame old on average.
        ForceAge f; const double game = 33;
        for (int i = 1; i <= 2500; ++i) { const double now = i * 4.0; f.step(now, std::floor(now / game) * game, i % 10 == 0); }
        assert(f.sends == 2500 && near(f.fresh, 303, 2) && f.clipped == 250);
        assert(near(f.age.at(0.5), game / 2, 2.5) && f.age.worst() < game + 0.1 && near(f.loop.at(0.5), 4, 0.6));
        // Parked for a minute: no gap. A reading from the future is left out.
        f.pause(); f.step(70000, 69990, false); assert(f.loop.worst() < 10);
        const uint32_t n = f.sends; f.step(70004, 70010, false); f.step(NAN, 1, false); assert(f.sends == n);
    }
    std::puts("force age: median, 95 and 99 percent, worst, repeated readings, pauses and bad values passed");
}
