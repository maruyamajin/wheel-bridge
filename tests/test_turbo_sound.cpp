#undef NDEBUG
#include "TurboSound.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace wb;
static double loud(TurboSynth& s, double seconds, double* pitch = nullptr) {
    std::vector<float> v(static_cast<size_t>(44100 * seconds)); s.render(v.data(), static_cast<int>(v.size()));
    double e = 0; int cross = 0;
    for (size_t i = 0; i < v.size(); ++i) {
        assert(std::isfinite(v[i]) && std::fabs(v[i]) < 1);
        e += v[i] * v[i]; if (i && (v[i] > 0) != (v[i - 1] > 0)) ++cross;
    }
    if (pitch) *pitch = cross / 2.0 / seconds;
    return std::sqrt(e / v.size());
}
int main() {
    TurboSynth s; assert(s.silent() && loud(s, 0.2) < 1e-6);
    s.set(-0.9, 0.5, 1); assert(loud(s, 1) < 0.002);                       // off boost: nothing
    double low = 0, high = 0;
    s.set(0.3, 0.4, 1); loud(s, 0.5); const double a = loud(s, 0.5, &low);
    s.set(1.0, 0.9, 1); loud(s, 0.5); const double b = loud(s, 0.5, &high);
    assert(a > 0.005 && b > 2 * a && high > low + 800);                    // louder and higher with boost
    s.set(1.0, 0.9, 0.2); loud(s, 0.3); assert(loud(s, 0.3) < 0.25 * b);   // volume
    s.set(-1, 0.4, 1); loud(s, 1); const double quiet = loud(s, 0.2);
    s.blowOff(1); const double blow = loud(s, 0.2); assert(blow > 0.05 && blow > 20 * quiet);
    loud(s, 1); assert(loud(s, 0.2) < 0.002);                              // and it dies out
    s.set(1, 1, 0); loud(s, 0.5); assert(s.silent());

    BlowOff v; auto run = [&](int n, double gas, double boost) { double r = 0; for (int i = 0; i < n; ++i) r = std::max(r, v.step(0.03, gas, boost)); return r; };
    assert(run(50, 1, 1) == 0);
    assert(run(3, 0, 1) == 0 && run(5, 1, 1) == 0);                        // the rev limiter: throttle shut, boost stays
    assert(v.step(0.03, 0, 0.55) > 0.8 && run(30, 0, -1) == 0);            // lift on boost: once
    assert(run(60, 1, 0.2) == 0 && run(20, 0, -1) == 0);                   // barely any boost: no blow-off
    run(30, 1, 0.8); assert(run(3, 1, 0.3) == 0);                          // still on the gas
    {   // Held at the rev limit with the foot down, as recorded: throttle shut, the game's boost gone.
        HeldBoost h; BlowOff b; double low = 9, blown = 0;
        auto go = [&](int n, double pedal, double thr, double boost, double revs, int gear) { double x = 0; for (int i = 0; i < n; ++i) { x = h.step(0.025, pedal, thr, boost, revs, gear); low = std::min(low, x); blown = std::max(blown, b.step(0.025, h.letGo() ? 0 : thr, x)); } return x; };
        go(40, 1, 1, 1, 0.9, 2); low = 9;
        for (int k = 0; k < 20; ++k) { go(4, 1, 0, -0.5, 0.985, 2); go(3, 1, 0, -0.9, 0.93, 2); go(4, 1, 0.9, -0.1, 0.99, 2); }
        assert(low > 0.99 && blown == 0);
        assert(go(4, 0, 0, -0.9, 0.95, 2) < -0.8 && blown > 0.8);          // the foot lifts: it goes, with a blow-off
        blown = 0; go(60, 1, 1, 1, 0.98, 2); go(4, 1, 0, 0.2, 0.98, 2); assert(blown == 0);
        go(3, 1, 0, -0.5, 0.97, 3); assert(blown > 0.8);                   // an upshift: the blow-off too
        blown = 0; go(60, 1, 1, 1, 0.98, 3); go(20, 1, 0, -0.8, 0.98, 3); go(1, 1, 0.9, -0.5, 0.7, 4); assert(blown > 0.8);   // straight off the limit
        assert(go(3, 1, 1, 0.1, 0.6, 4) == 0.1);                           // below the limit: the game's own
        assert(go(40, 0.6, 0.6, -0.4, 0.98, 4) < 0.05);                    // half gas at the limit makes no pressure
    }
    std::puts("turbo_sound ok");
}
