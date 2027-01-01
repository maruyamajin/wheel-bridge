#include "CabinWheel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace wb::cabin;
static bool near(double a, double b, double e = 1e-6) { return std::fabs(a - b) < e; }
static void stickSpots() {
    using namespace wb::cabin;
    auto at = [](int g, int n, double c, double r) { const auto s = stickSpot(g, n); return std::fabs(s.col - c) < 1e-9 && std::fabs(s.row - r) < 1e-9; };
    assert(at(-1, 6, 0, 0));                         // neutral: the middle
    assert(at(1, 6, -1, 1) && at(2, 6, -1, -1));    // 1 forward-left, 2 back-left
    assert(at(3, 6, 0, 1) && at(4, 6, 0, -1));
    assert(at(5, 6, 1, 1) && at(6, 6, 1, -1));
    assert(at(7, 7, 2, 1));
    assert(at(0, 5, 1, -1) && at(0, 6, 1.5, -1));   // reverse: right and back
}
static double spinOf(const Quat& rest, const Quat& q, double ax, double ay, double az) {
    Quat r = mul(conj(rest), q); if (r.w < 0) r = {-r.x, -r.y, -r.z, -r.w};
    return 2 * std::atan2(r.x * ax + r.y * ay + r.z * az, r.w) * 180 / 3.14159265358979;
}
// Drives: the game's wheel follows the car (sign * 55 deg per lock), late, from any start.
static void drives() {
    const Quat rest = normalized(axisAngle(1, 0, 0, 0.4));
    for (int sign : {1, -1}) for (double start : {0.0, 24.0, -30.0}) for (int style : {0, 1, 2}) {
        Learner l; double shown = start; int took = 0;
        for (int i = 0; i < 3000 && !l.ready(); ++i, ++took) {
            const double t = i / 60.0;
            const double real = style == 0 ? 0.45 * std::sin(t * 1.3) : style == 1 ? std::max(0.0, 0.5 * std::sin(t * 0.7)) : (i < 120 ? 0.0 : 0.6 * std::sin(t * 2.5));
            shown += (sign * 55 * real - shown) * 0.12;                                   // it lags, and first swings back from its start
            l.observe(mul(rest, axisAngle(0, 1, 0, (shown + 0.4 * std::sin(t * 9)) * 3.14159265358979 / 180)), real);
        }
        assert(l.ready() && took < 1500);
        assert(near(l.ay, sign, 1e-3) && near(l.ax, 0, 0.05) && near(l.az, 0, 0.05));     // the right way round, whatever it started with
        assert(std::fabs(spinOf(rest, l.rest, 0, 1, 0)) < 30);                            // and its middle
        const Quat s = straight(l.rest, l.ax, l.ay, l.az); assert(std::fabs(spinOf(rest, s, 0, 1, 0)) < 0.5);
    }
    // Hands off, or the game's wheel going its own way: nothing is learned.
    Learner idle, odd;
    for (int i = 0; i < 3000; ++i) {
        const double t = i / 60.0;
        idle.observe(mul(rest, axisAngle(0, 1, 0, 0.3 * std::sin(t))), 0.01);
        odd.observe(mul(rest, axisAngle(0, 1, 0, 0.5 * std::sin(t * 1.1))), 0.4 * std::sin(t * 2.7));
    }
    assert(!idle.ready() && !odd.ready());
}
int main() {
    stickSpots();
    // A rest pose tilted like a steering column; the game turns the wheel
    // about the bone's own y axis, the other way to our steering sign.
    drives();
    // 450 degrees of real wheel: rest turned 450 deg the learned way.
    Learner l; l.rest = normalized(axisAngle(1, 0, 0, 0.4)); l.ay = -1; l.haveRest = l.haveAxis = true;
    const Quat want = mul(l.rest, axisAngle(0, -1, 0, 450 * 3.14159265358979 / 180));
    const Quat got = l.pose(450);
    assert(near(std::fabs(got.x * want.x + got.y * want.y + got.z * want.z + got.w * want.w), 1, 1e-9));
    {   // learned 24 degrees off its centre: straightened; tilt and a big turn of the bone's own stay
        const Quat tilt = axisAngle(1, 0, 0, 0.4), off = axisAngle(0, -1, 0, 24 * 3.14159265358979 / 180);
        const Quat a = straight(mul(tilt, off), 0, -1, 0);
        assert(near(std::fabs(a.x * tilt.x + a.y * tilt.y + a.z * tilt.z + a.w * tilt.w), 1, 1e-9));
        const Quat big = axisAngle(0, 1, 0, 1.5), b = straight(big, 0, -1, 0);
        assert(near(b.y, big.y, 1e-12) && near(b.w, big.w, 1e-12));
    }
    {   // a new car: right away when the game turns it as expected, never otherwise
        Guess g; g.rest = normalized(axisAngle(1, 0, 0, 0.4)); g.on = true; bool ok = false;
        for (int i = 0; i < 40; ++i) ok = g.observe(mul(g.rest, axisAngle(0, 1, 0, -0.3 + 0.01 * i)));
        assert(ok && g.wheel().ready() && near(g.wheel().ay, 1, 1e-12));
        g.fits = 0; ok = false;
        for (int i = 0; i < 400; ++i) ok |= g.observe(mul(g.rest, axisAngle(1, 0, 0, 0.3)));
        assert(!ok);
        Settle s; int at = -1;                                     // sitting down for 2.5 s, then still with a little breathing
        for (int i = 0; i < 300 && at < 0; ++i) {
            const double t = i / 30.0, down = t < 2.5 ? 0.25 * (2.5 - t) / 2.5 : 0;
            if (s.step(0, 0, 0.7 - down + 0.002 * std::sin(t * 2), static_cast<uint64_t>(1000 + t * 1000), 700, 0.012)) at = i;
        }
        assert(at >= 90 && at < 110 && near(s.z, 0.7, 0.004));
    }
    {   // the gear stick: the real one in both cars, never the car's root
        const Spot root{}, elegyWheel{-0.37, 0.29, 0.47}, futoWheel{-0.36, 0.39, 0.31};
        const auto e = StickSearch::fromWheel(elegyWheel), f = StickSearch::fromWheel(futoWheel);
        assert(e.takes({-0.02, 0.30, 0.20}) && f.takes({0.00, 0.27, 0.06}));
        assert(!e.takes(root) && !f.takes(root));
        for (const Spot& s : {Spot{0, 0.05, 0.03}, Spot{0, -0.15, 0.01}, Spot{0.38, 0.03, -0.05}, Spot{0, 0.01, -0.35}}) assert(!f.takes(s));
        const auto eye = StickSearch::fromEye({-0.35, -0.33, 0.55});     // the Futo's: this is what picked the root
        assert(eye.off(root) < eye.reach && !eye.takes(root) && !eye.takes({0.01, -0.01, 0.01}));
    }
    std::puts("cabin wheel: all tests passed");
}
