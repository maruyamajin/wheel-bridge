#include "../src/SlipControl.h"
#include <cstdio>
#include <vector>
using namespace wb;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)
// The game's tyre from the drive logs: force / load against slip.
static double mu(double s) {
    static const double X[] = {0, .025, .05, .07, .09, .11, .135, .175, .225, .275, .35, .45, .62, .87, 1.25, 2.2};
    static const double Y[] = {0, .20, .36, .44, .51, .56, .64, .74, .87, .92, .95, .98, 1.0, 1.03, 1.05, 1.07};
    const double a = std::fabs(s); double y = Y[15];
    for (int i = 1; i < 16; ++i) if (a < X[i]) { y = Y[i-1] + (Y[i]-Y[i-1]) * (a-X[i-1]) / (X[i]-X[i-1]); break; }
    return s < 0 ? -y : y;
}
struct Result { double worst, late, dist, end, ripple; bool active; };
static Result run(bool brake, int level, double turn, double pedal, double v0, double seconds, double tick, int lag) {
    double v = v0, w = v0 / 0.33, t = 0, dist = 0, worst = 0, late = 0, lo = 9, hi = 0; int n = 0; bool active = false;
    slip::Cap c; std::vector<slip::Now> q; double next = 0, sent = pedal;
    const double load = 3700, inertia = 1.6;
    for (; t < seconds && !(brake && v < 3); t += 0.001) {
        const double road = v / 0.33, s = (w - road) / std::max(road, 1.0), f = mu(s) * load;
        const double torque = brake ? -(w > 0 ? sent * 1900 : 0) : sent * 1900;
        w = std::max(0.0, w + (torque - f * 0.33) / inertia * 0.001);
        v = std::max(0.0, v + f / 370.0 * 0.001); dist += v * 0.001;
        if (t >= next) {
            next += tick;
            tyre::Sample sm; for (int i = 0; i < 4; ++i) { sm.load[i] = load; sm.road[i] = road; sm.spin[i] = w; }
            slip::Now now = slip::measure(sm, 0); q.push_back(now);
            const slip::Now& seen = q[q.size() > size_t(lag) ? q.size() - 1 - lag : 0];
            if (level) { c.step(brake ? seen.lock : seen.spin, turn, brake ? slip::absLimits(level) : slip::tcLimits(level), pedal, tick); sent = c.apply(pedal); active |= c.active; }
            const double x = brake ? now.lock : now.spin; worst = std::max(worst, x);
            if (t > 0.7) { late += x; ++n; lo = std::min(lo, x); hi = std::max(hi, x); }
        }
    }
    return {worst, n ? late / n : 0, dist, v, hi - lo, active};
}
int main() {
    for (double tick : {1 / 25.0, 1 / 60.0}) for (int lag : {0, 1}) {
        const Result free = run(true, 0, 0, 1, 35, 6, tick, lag);
        CHECK(free.late > 0.9);                                     // without it the wheels lock
        for (int level : {1, 2}) for (double turn : {0.0, 1.0}) {
            const auto lim = slip::absLimits(level); const double want = lim.straight + (lim.turning - lim.straight) * turn;
            const Result r = run(true, level, turn, 1, 35, 6, tick, lag);
            if (!(r.late < want * 1.35 && r.late > want * 0.5)) std::printf("abs %d turn %.0f tick %.3f lag %d: mean %.2f want %.2f ripple %.2f\n", level, turn, tick, lag, r.late, want, r.ripple);
            CHECK(r.active && r.late < want * 1.35 && r.late > want * 0.5);
            CHECK(r.dist < free.dist * 1.45);
            const auto tl = slip::tcLimits(level); const double tw = tl.straight + (tl.turning - tl.straight) * turn;
            const Result g = run(false, level, turn, 1, 12, 3, tick, lag), gf = run(false, 0, turn, 1, 12, 3, tick, lag);
            if (!(g.late < tw * 1.35)) std::printf("tc %d turn %.0f tick %.3f lag %d: mean %.2f want %.2f free %.2f\n", level, turn, tick, lag, g.late, tw, gf.late);
            CHECK(g.late < tw * 1.35 && g.late < gf.late && g.end > gf.end * (turn > 0 ? 0.50 : 0.70));
        }
        CHECK(!run(true, 2, 0, 0.15, 35, 4, tick, lag).active);     // gentle braking is left alone
        CHECK(!run(false, 2, 0, 0.15, 12, 2, tick, lag).active);
    }
    {   // a standing start isn't smothered: it moves off
        const Result r = run(false, 2, 0, 1, 0, 3, 1 / 30.0, 1); CHECK(r.end > 5);
    }
    {   // an inside front wheel in the air, locked, doesn't cut the pedal
        tyre::Sample s; for (int i = 0; i < 4; ++i) { s.load[i] = 4000; s.road[i] = 60; s.spin[i] = 58; }
        s.load[0] = 0; s.spin[0] = 0; CHECK(slip::measure(s, 0).lock < 0.05);
        CHECK(slip::measure(s, 0).turn == 0); CHECK(slip::measure(s, 0.5).turn == 1);
        for (int i = 0; i < 4; ++i) s.road[i] = s.spin[i] = 0;
        const auto z = slip::measure(s, 0); CHECK(z.lock == 0 && z.spin == 0);
    }
    slip::Cap c; for (int i = 0; i < 20; ++i) c.step(0.9, 1, slip::absLimits(2), 1, 0.04); CHECK(c.cap >= 0.08 && c.cap < 0.3);
    for (int i = 0; i < 60; ++i) c.step(0, 0, slip::absLimits(2), 0, 0.04);
    CHECK(c.cap == 1 && !c.active);
    if (!fails) std::puts("ok slip control");
    return fails != 0;
}
