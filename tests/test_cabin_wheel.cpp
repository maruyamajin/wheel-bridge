#include "CabinWheel.h"
#include <cassert>
#include <cstdio>
using namespace wb::cabin;
static bool near(double a, double b, double e = 1e-6) { return std::fabs(a - b) < e; }
int main() {
    // A rest pose tilted like a steering column; the game turns the wheel
    // about the bone's own y axis, the other way to our steering sign.
    const Quat rest = normalized(axisAngle(1, 0, 0, 0.4));
    Learner l;
    for (int i = 0; i < 25; ++i) l.observe(rest, 0.0, true);
    assert(l.haveRest && !l.haveAxis);
    // The real wheel at +0.5; the game shows its wheel turned -60 deg about y.
    l.observe(mul(rest, axisAngle(0, 1, 0, -60 * 3.14159265358979 / 180)), 0.5, false);
    assert(l.ready());
    assert(near(l.ax, 0) && near(l.ay, -1) && near(l.az, 0));
    // 450 degrees of real wheel: rest turned 450 deg the learned way.
    const Quat want = mul(rest, axisAngle(0, -1, 0, 450 * 3.14159265358979 / 180));
    const Quat got = l.pose(450);
    assert(near(std::fabs(got.x * want.x + got.y * want.y + got.z * want.z + got.w * want.w), 1, 1e-9));
    // Small turns don't teach the axis; a fresh learner waits for the rest.
    Learner m;
    m.observe(rest, 0.5, false);
    assert(!m.haveRest && !m.haveAxis);
    for (int i = 0; i < 25; ++i) m.observe(rest, 0.0, true);
    m.observe(mul(rest, axisAngle(0, 1, 0, 0.03)), 0.5, false);
    assert(!m.haveAxis);
    std::puts("cabin wheel: all tests passed");
}
