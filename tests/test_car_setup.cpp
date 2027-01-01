#ifdef NDEBUG
#undef NDEBUG
#endif
#include "CarSetup.h"
#include <cassert>
#include <cstdio>
using namespace wb::setup;
static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }
int main() {
    Stock s;                                                       // a banshee, as ViceHook read it
    const double v[5] = {0.45, 0.58, 0.5, 1.0, 0.7};
    for (int i = 0; i < 5; ++i) { s.v[i] = v[i]; s.have[i] = plausible(i, v[i]); assert(s.have[i]); }
    const double r[] = {0, 2.36, 1.44, 1.1, 0.86, 0.69, 0.58};
    s.gears = 6; for (int g = 1; g <= 6; ++g) s.ratio[g] = r[g];
    assert(gearsPlausible(s));
    double none[kRows]{}, out[kMaxGears + 1]{};
    assert(isStock(none));
    for (int i = 0; i < 5; ++i) assert(target(s, i, 0) == s.v[i]);            // stock is exactly stock
    gearTargets(s, none, out); for (int g = 1; g <= 6; ++g) assert(out[g] == s.ratio[g]);
    assert(near(target(s, kBrakes, 20), 0.54) && near(target(s, kHandbrake, 100), 1.0) && near(target(s, kBalance, -10), 0.48));
    assert(near(target(s, kGrip, -500), 0.7) && near(target(s, kGrip, 500), 1.15) && target(s, kGrip, NAN) == 1.0);   // never past the limits
    double lng[kRows]{}; lng[kGear1 + 1] = 20;                     // a longer second gear: lower ratio, the others stay
    gearTargets(s, lng, out); assert(near(out[2], 1.2) && out[1] == 2.36 && out[3] == 1.1 && !isStock(lng));
    double all[kRows]{}; all[kAllGears] = 10; gearTargets(s, all, out); for (int g = 1; g <= 6; ++g) assert(near(out[g], r[g] / 1.1));
    // The order is kept whatever is asked, at every corner of the sliders.
    for (int mask = 0; mask < 128; ++mask) {
        double c[kRows]{}; for (int k = 0; k < 7; ++k) c[kAllGears + k] = mask & (1 << k) ? 30 : -30;
        gearTargets(s, c, out); for (int g = 1; g <= 6; ++g) assert(out[g] > 0.05 && out[g] < 50 && (g == 1 || out[g] < out[g - 1]));
    }
    Stock odd = s; odd.ratio[3] = 1.5; assert(!gearsPlausible(odd)); odd = s; odd.ratio[2] = NAN; assert(!gearsPlausible(odd)); odd.gears = 0; assert(!gearsPlausible(odd));
    assert(!plausible(kBalance, 1.2) && !plausible(kBrakes, 0) && !plausible(kGrip, NAN));
    std::puts("car setup: all tests passed");
}
