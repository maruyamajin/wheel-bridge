// Assists: creep, shift cut and blip, launch control, counter-steer assist,
// cruise and limiter, ABS pulse, standstill weight.
#include "Assists.h"

#include <cassert>
#include <cmath>
#include <cstdio>

using namespace wb;

static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

static void creep() {
    // 1st, stopped, clutch out, no brake: creeps.
    assert(creepThrottle(1, 0.0, 0.0, 1.0, 0.15) > 0.1);
    // Fades to nothing at walking pace, per gear.
    assert(creepThrottle(1, 7.0 / 3.6, 0.0, 1.0, 0.15) == 0.0);
    assert(creepThrottle(0, 5.0 / 3.6, 0.0, 1.0, 0.15) == 0.0);
    assert(creepThrottle(2, 9.0 / 3.6, 0.0, 1.0, 0.15) > 0.0);
    assert(creepThrottle(2, 10.0 / 3.6, 0.0, 1.0, 0.15) == 0.0);
    // Weaker in 2nd.
    assert(creepThrottle(2, 0.0, 0.0, 1.0, 0.15) < creepThrottle(1, 0.0, 0.0, 1.0, 0.15));
    // Reverse creeps (backward speed counts by size).
    assert(creepThrottle(0, -0.5, 0.0, 1.0, 0.15) > 0.0);
    // Brake, clutch in, neutral, 3rd, off: nothing.
    assert(creepThrottle(1, 0.0, 0.1, 1.0, 0.15) == 0.0);
    assert(creepThrottle(1, 0.0, 0.0, 0.0, 0.15) == 0.0);
    assert(creepThrottle(-1, 0.0, 0.0, 1.0, 0.15) == 0.0);
    assert(creepThrottle(3, 0.0, 0.0, 1.0, 0.15) == 0.0);
    assert(creepThrottle(1, 0.0, 0.0, 1.0, 0.0) == 0.0);
    // Through a slipping clutch: less.
    assert(near(creepThrottle(1, 0.0, 0.0, 0.5, 0.15), creepThrottle(1, 0.0, 0.0, 1.0, 0.15) / 2));
    // Never more than half throttle, whatever the setting.
    assert(creepThrottle(1, 0.0, 0.0, 1.0, 5.0) <= 0.5);
}

static void shifts() {
    ShiftAssist s;
    uint64_t t = 1000;
    // First gear seen: no shift.
    assert(s.onGear(1, t, 0.9, 0.0, true, true) == 0);
    // Sequential upshift with the throttle held: cut for 80 ms.
    t += 2000;
    assert(s.onGear(2, t, 0.9, 0.0, true, true) == 1);
    assert(s.apply(0.9, t + 10, 0.0) == 0.0);
    assert(s.apply(0.9, t + kCutMs, 0.0) == 0.9);
    // Upshift with a light throttle: no cut.
    t += 2000;
    assert(s.onGear(3, t, 0.3, 0.0, true, true) == 1);
    assert(s.apply(0.3, t + 10, 0.0) == 0.3);
    // H-pattern downshift through neutral, off the brake and throttle: blip.
    t += 2000;
    assert(s.onGear(-1, t, 0.0, 0.0, true, true) == 0);
    assert(s.onGear(2, t + 400, 0.0, 0.0, true, true) == -1);
    assert(near(s.apply(0.0, t + 450, 0.0), kBlipLevel));
    assert(s.blippedRecently(t + 450));
    // The blip never fights the brake, even if it pressed during the blip.
    assert(s.apply(0.0, t + 450, 0.5) == 0.0);
    // With the clutch in, the blip does not push the car.
    assert(s.apply(0.0, t + 450, 0.0, 0.0) == 0.0);
    assert(near(s.apply(0.0, t + 450, 0.0, 0.5), kBlipLevel / 2));
    assert(s.apply(0.0, t + 400 + kBlipMs, 0.0) == 0.0);
    // Downshift while braking: no blip.
    t += 2000;
    assert(s.onGear(1, t, 0.0, 0.4, true, true) == -1);
    assert(s.apply(0.0, t + 10, 0.0) == 0.0);
    // Sitting in neutral too long: the next gear is a fresh start, not a shift.
    t += 2000;
    s.onGear(-1, t, 0.0, 0.0, true, true);
    assert(s.onGear(3, t + kShiftWindowMs + 1, 0.9, 0.0, true, true) == 0);
    // Reverse forgets the forward gear.
    s.onGear(0, t + 5000, 0.0, 0.0, true, true);
    assert(s.onGear(1, t + 5100, 0.9, 0.0, true, true) == 0);
    // Switched off: shifts still seen, nothing applied.
    ShiftAssist off;
    off.onGear(1, 0, 0.9, 0.0, false, false);
    assert(off.onGear(2, 100, 0.9, 0.0, false, false) == 1);
    assert(off.apply(0.9, 110, 0.0) == 0.9);
    for (int next : {-2, -1, 0, 3}) {
        ShiftAssist pulse;
        pulse.onGear(3, 100, 0, 0, true, true);
        pulse.onGear(2, 150, 0, 0, true, true);
        assert(pulse.apply(0, 160, 0) > 0);
        pulse.onGear(next, 170, 0, 0, true, true);
        assert(pulse.apply(0, 180, 0) == 0);
    }
    ShiftAssist interrupted;
    interrupted.onGear(3, 100, 0, 0, true, true);
    interrupted.onGear(2, 150, 0, 0, true, true);
    interrupted.onGear(2, 160, 0, 0.2, true, true);
    interrupted.onGear(2, 170, 0, 0, true, true);
    assert(interrupted.apply(0, 180, 0) == 0);
}

static void launch() {
    LaunchControl l;
    const double top = 700, pct = 0.65;
    uint64_t t = 0;
    // Stopped in 1st, throttle floored, clutch in: armed, nothing sent.
    auto o = l.step(t, true, 1, 0.0, 1.0, 0.0, true, 0.0, true, 0, top, pct);
    assert(l.state == LaunchState::Armed && o.changed && o.throttle == 0.0);
    // Clutch out: launching; revs over the target are trimmed, never below 20%.
    t += 500;
    o = l.step(t, true, 1, 0.5, 1.0, 1.0, false, 0.0, true, 0.9 * top, top, pct);
    assert(l.state == LaunchState::Launching && o.throttle < 1.0 && o.throttle >= 0.2);
    // At or under the target: full throttle.
    o = l.step(t + 50, true, 1, 2.0, 1.0, 1.0, false, 0.0, true, 0.6 * top, top, pct);
    assert(o.throttle == 1.0);
    // Unknown revs: passes the throttle through.
    o = l.step(t + 60, true, 1, 2.0, 1.0, 1.0, false, 0.0, false, 0, 0, pct);
    assert(o.throttle == 1.0);
    // 2nd gear ends it.
    o = l.step(t + 100, true, 2, 10.0, 1.0, 1.0, false, 0.0, true, 0.9 * top, top, pct);
    assert(l.state == LaunchState::Off && o.throttle == 1.0);

    // Brake version: armed with the brake, the throttle is held (no burnout).
    LaunchControl b;
    o = b.step(0, true, 1, 0.0, 1.0, 1.0, false, 0.6, true, 100, top, pct);
    assert(b.state == LaunchState::Armed && o.throttle == 0.0);
    o = b.step(100, true, 1, 0.0, 1.0, 1.0, false, 0.0, true, 100, top, pct);
    assert(b.state == LaunchState::Launching);
    // A lift ends it; times out after 5 s.
    o = b.step(200, true, 1, 3.0, 0.3, 0.3, false, 0.0, true, 100, top, pct);
    assert(b.state == LaunchState::Off);
    LaunchControl c;
    c.step(0, true, 1, 0.0, 1.0, 0.0, true, 0.0, true, 0, top, pct);
    c.step(10, true, 1, 0.0, 1.0, 1.0, false, 0.0, true, 0, top, pct);
    assert(c.state == LaunchState::Launching);
    c.step(5100, true, 1, 5.0, 1.0, 1.0, false, 0.0, true, 0, top, pct);
    assert(c.state == LaunchState::Off);

    // Not armed: moving, part throttle, 2nd gear, off.
    LaunchControl n;
    n.step(0, true, 1, 3.0, 1.0, 1.0, true, 0.0, true, 0, top, pct);
    assert(n.state == LaunchState::Off);
    n.step(0, true, 1, 0.0, 0.5, 0.5, true, 0.0, true, 0, top, pct);
    assert(n.state == LaunchState::Off);
    n.step(0, true, 2, 0.0, 1.0, 1.0, true, 0.0, true, 0, top, pct);
    assert(n.state == LaunchState::Off);
    o = n.step(0, false, 1, 0.0, 1.0, 0.7, true, 0.0, true, 0, top, pct);
    assert(n.state == LaunchState::Off && o.throttle == 0.7);
    // Lifting while armed disarms.
    LaunchControl d;
    d.step(0, true, 1, 0.0, 1.0, 0.0, true, 0.0, true, 0, top, pct);
    d.step(10, true, 1, 0.0, 0.5, 0.0, true, 0.0, true, 0, top, pct);
    assert(d.state == LaunchState::Off);
}

static void counterSteer() {
    // Off or no slide: unchanged.
    assert(counterSteerAssist(1000, 20000, 1.0, 0.0) == 1000);
    assert(counterSteerAssist(1000, 20000, 0.0, 1.0) == 1000);
    // Moves part of the way toward opposite lock.
    const double a = counterSteerAssist(0, 20000, 1.0, 0.5);
    assert(near(a, 10000));
    const double b = counterSteerAssist(0, -20000, 0.5, 1.0);
    assert(near(b, -10000));
    // Already past the target, or counter-steering more: left alone.
    assert(counterSteerAssist(25000, 20000, 1.0, 1.0) == 25000);
    assert(counterSteerAssist(-25000, -20000, 1.0, 1.0) == -25000);
    // Steering into the slide: pulled toward the target, never past it.
    const double c = counterSteerAssist(-10000, 20000, 1.0, 1.0);
    assert(near(c, 20000));
}

static void speedHold() {
    SpeedHold h;
    // Below the set speed: throttle; above: none.
    assert(h.throttle(25.0, 20.0, 0.004, true) > 0.3);
    SpeedHold k;
    assert(k.throttle(20.0, 25.0, 0.004, true) == 0.0);
    // The integral learns the throttle that holds the speed, and is capped.
    SpeedHold i;
    for (int n = 0; n < 100000; ++n) i.throttle(30.0, 29.0, 0.004, true);
    assert(i.i <= SpeedHold::kMaxI + 1e-12);
    // Not in charge: it does not learn.
    SpeedHold f;
    f.reset(0.3);
    f.throttle(30.0, 20.0, 0.004, false);
    assert(near(f.i, 0.3));
    // A silly dt is ignored.
    f.throttle(30.0, 20.0, 5.0, true);
    assert(near(f.i, 0.3));
    // Settles near the set speed on a simple car model.
    SpeedHold c;
    double v = 20.0;
    for (int n = 0; n < 250 * 60; ++n) {
        const double thr = c.throttle(27.0, v, 0.004, true);
        v += (thr * 6.0 - 0.006 * v * v * 0.5 - 0.5) * 0.004;
    }
    assert(std::fabs(v - 27.0) < 0.5);

    assert(cruiseCanSet(25.0 / 3.6, 3));
    assert(!cruiseCanSet(15.0 / 3.6, 3));
    assert(!cruiseCanSet(50.0 / 3.6, -1));
    assert(!cruiseCanSet(50.0 / 3.6, 0));
    assert(cruiseCanSet(50.0 / 3.6, -2));   // automatic gearbox
    assert(cruiseCancels(0.1, false, 3));
    assert(cruiseCancels(0.0, true, 3));
    assert(cruiseCancels(0.0, false, -1));
    assert(!cruiseCancels(0.0, false, 4));
}

static void feel() {
    assert(absPulse(0.5, 30.0, false) == 0.0);       // not hard enough
    assert(absPulse(1.0, 3.0, false) == 0.0);        // too slow
    assert(near(absPulse(1.0, 100.0, false), 1.0));
    assert(absPulse(1.0, 100.0, true) == 0.0);       // in the air
    assert(near(standstillDamper(50, 30, 0.0), 80));
    assert(near(standstillDamper(50, 30, 3.5), 50));
    assert(near(standstillDamper(90, 30, 0.0), 100)); // capped
    assert(near(standstillDamper(50, -10, 0.0), 50)); // never lighter
}

int main() {
    creep();
    shifts();
    launch();
    counterSteer();
    speedHold();
    feel();
    std::puts("Assist tests passed.");
    return 0;
}
