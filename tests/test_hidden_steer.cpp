#include "../src/HiddenSteer.h"
#include <cstdio>
#include <vector>
using namespace wb;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)
// The game as measured: the car's angle follows the control at 90 deg/s; the wheels get 0.7 of it and 0.2 of the slide.
static double settle(double control, double slide, double v, double amount, double tick, int lag, double& ripple) {
    hidden::Undo u; double car = 0; std::vector<double> seen{0}; double lo = 99, hi = -99, wheels = 0;
    for (int i = 0; i < int(3 / tick); ++i) {
        const double c = u.apply(control), in = std::copysign(std::pow(std::fabs(c), 1.2), c), goal = in * gameFrontLock(v);
        car += std::clamp(goal - car, -90 * tick, 90 * tick); wheels = 0.7 * car + 0.2 * slide;
        seen.push_back(car); const double was = seen[seen.size() > size_t(lag + 1) ? seen.size() - 1 - lag : 0];
        u.step(was, 0.7 * was + 0.2 * slide, v, amount, tick);
        if (i > 2 / tick) { lo = std::min(lo, wheels); hi = std::max(hi, wheels); }
    }
    ripple = hi - lo; return wheels;
}
int main() {
    double r = 0;
    for (double tick : {1 / 25.0, 1 / 60.0}) for (int lag : {0, 2}) for (double v : {10.0, 25.0, 50.0}) for (double c : {0.0, 0.25, -0.5}) for (double slide : {0.0, 12.0, -20.0}) {
        const double want = std::copysign(std::pow(std::fabs(c), 1.2), c) * gameFrontLock(v);
        CHECK(std::fabs(settle(c, slide, v, 0, tick, lag, r) - (0.7 * want + 0.2 * slide)) < 0.05);     // off: the game's own
        const double got = settle(c, slide, v, 1, tick, lag, r); const double top = 0.7 * gameFrontLock(v);
        if (std::fabs(want - 0.2 * slide) < top * 0.95) { if (std::fabs(got - want) > 0.4) std::printf("v %.0f c %.2f slide %.0f: %.2f want %.2f\n", v, c, slide, got, want); CHECK(std::fabs(got - want) < 0.4); }   // on: where you steer
        CHECK(r < 0.3);
    }
    hidden::Undo u; for (int i = 0; i < 50; ++i) u.step(20, 5, 0, 1, 0.03); CHECK(u.add == 0);           // parked: nothing
    CHECK(std::fabs(u.apply(0.3) - 0.3) < 1e-9 && u.apply(0) == 0 && u.apply(-1) == -1);
    hidden::Check k; for (int i = 0; i < 20; ++i) k.see(10, 7, 0, 15); CHECK(k.trusted() && !k.refused());
    hidden::Check b; for (int i = 0; i < 60; ++i) b.see(10, i % 2 ? -7 : 60, 0, 15); CHECK(!b.trusted() && b.refused());
    hidden::Check n; for (int i = 0; i < 60; ++i) n.see(10, 0, 10, 15); CHECK(!n.trusted() && !n.refused());  // sliding: says nothing
    if (!fails) std::puts("ok hidden steering");
    return fails != 0;
}
