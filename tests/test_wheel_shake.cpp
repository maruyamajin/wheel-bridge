// The in-car wheel's shake: calm when the real one is, strong when it is, never the steady pull.
#include "WheelShake.h"
#include <cassert>
#include <cstdio>
using namespace wb::shake;
template <class F> static double most(double seconds, double dt, F f, double amount = 1, double from = 0.5, double* mean = nullptr) {
    Rim r; double top = 0, sum = 0; int n = 0;
    for (double t = 0; t < seconds; t += dt) { const double d = r.step(dt, f(t), amount); assert(std::isfinite(d) && std::fabs(d) <= kMost); if (t > from) { top = std::max(top, std::fabs(d)); sum += d; ++n; } }
    if (mean) *mean = sum / n;
    return top;
}
int main() {
    for (double dt : {0.001, 0.004, 0.008, 0.016}) {
        In calm; calm.speed = 30;
        assert(most(2, dt, [&](double) { return calm; }) == 0);
        // A long corner with grip left: the pull is strong but steady, so the wheel stays still.
        assert(most(3, dt, [&](double) { In i = calm; i.force = .7; i.use = .6; return i; }, 1, 1.5) < .01);
        // Steering in quickly: hardly any wrong turn.
        const double turnIn = most(3, dt, [&](double t) { In i = calm; i.force = std::clamp(t - 1, 0.0, .7); return i; });
        // At the limit it trembles, and more over it.
        const double limit = most(3, dt, [&](double) { In i = calm; i.force = .6; i.use = 1; return i; }), over = most(3, dt, [&](double) { In i = calm; i.force = .6; i.use = 1.2; return i; });
        const auto road = [&](double m, double hz) { double mean; const double d = most(3, dt, [&](double) { In i = calm; i.road = {m, hz}; return i; }, 1, .5, &mean); assert(std::fabs(mean) < .15); return d; };
        const double fine = road(.05, 45), rough = road(.3, 18), abs = road(.5, 14);
        const double idle = most(3, dt, [&](double) { In i; i.engine = {.04, 25}; return i; });
        // A kerb: kicked its way first, then it settles.
        Rim r; double peak = 0, end = 9; for (double t = 0; t < 1.5; t += dt) { In i = calm; if (t > .5) i.force = .5 * std::exp(-(t - .5) / .11); end = r.step(dt, i, 1); if (std::fabs(end) > std::fabs(peak)) peak = end; }
        std::printf("dt %.0f ms: turn-in %.2f, limit %.2f, over %.2f, fine road %.2f, rough %.2f, ABS %.2f, idle %.2f, kerb %.2f deg\n", dt * 1000, turnIn, limit, over, fine, rough, abs, idle, peak);
        assert(turnIn < 1.3 && limit > .5 && over > limit && over < 2 && fine > .15 && fine < .8 && rough > 2 * fine && abs > rough && idle < .25 && peak > 1.5 && peak < 5 && std::fabs(end) < .05);
        const double half = most(3, dt, [&](double) { In i = calm; i.road = {.3, 18}; return i; }, .5); assert(std::fabs(half / rough - .5) < .05);
        assert(most(1, dt, [&](double t) { In i = calm; i.force = t < .7 ? 1 : -1; i.jolt = {1, 10}; i.road = {1, 20}; return i; }, 2) <= kMost);
    }
    assert(most(1, .004, [](double) { In i; i.road = {1, 20}; return i; }, 0) == 0);
    Rim r; In i; i.road = {1, 20}; for (int k = 0; k < 200; ++k) r.step(.004, i, 1); assert(r.step(1, i, 1) == 0);      // after a pause it starts from rest
    std::printf("wheel shake ok\n");
}
