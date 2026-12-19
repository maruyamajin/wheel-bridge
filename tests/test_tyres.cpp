// Tyre force feedback model (TyreFeel.h), with synthetic tyre samples built
// like the game's (Cheetah-like car, 1,650 kg).
#include "TyreFeel.h"

#include <cassert>
#include <cmath>
#include <cstdio>

using namespace wb::tyre;

static Sample rolling(double speedMs) {
    Sample s;
    const double loads[4] = {3425, 3425, 4655, 4655};
    for (int w = 0; w < 4; ++w) {
        s.load[w] = loads[w];
        s.road[w] = speedMs / 0.32;
        s.spin[w] = speedMs / 0.32;
        s.lon[w] = w < 2 ? -140 : 300;
    }
    return s;
}

// A corner using `use` of a 1.4 mu car's front grip (lateral only).
static Sample corner(double speedMs, double use, double mu = 1.4) {
    Sample s = rolling(speedMs);
    s.load[0] = 3000; s.load[1] = 3850; s.load[2] = 4100; s.load[3] = 5200;   // outer (right) wheels loaded
    for (int w = 0; w < 4; ++w) s.lat[w] = -use * mu * s.load[w];
    return s;
}

static void plausibility() {
    assert(plausible(rolling(20)));
    Sample s = rolling(20);
    s.load[2] = NAN;
    assert(!plausible(s));
    s = rolling(20);
    for (double& l : s.load) l = 100;          // 40 kg car: not a car
    assert(!plausible(s));
    s = rolling(20);
    s.load[0] = -5000;
    assert(!plausible(s));
    s = rolling(20);
    s.lat[1] = 1e9;
    assert(!plausible(s));
    Sample zero;                               // an empty object
    assert(!plausible(zero));
    assert(unloaded(zero));                    // (looks like a car in the air)
    s = rolling(20);
    s.load[2] = s.load[3] = 0; s.load[0] = s.load[1] = 8000;   // two wheels: a bike
    assert(!plausible(s) && !unloaded(s));
    s = rolling(20);
    s.load[1] = 0;                             // an inside wheel lifted: still a car
    assert(plausible(s));
    Sample air = rolling(30);
    for (double& l : air.load) l = 0;
    assert(!plausible(air) && unloaded(air));
}

static void slip() {
    assert(slipRatio(50, 50) == 0.0);
    assert(std::fabs(slipRatio(55, 28) + 0.49) < 0.01);   // the Cheetah's locked fronts
    assert(std::fabs(slipRatio(57.2, 59.1) - 0.033) < 0.01);
    assert(slipRatio(1.0, 30.0) == 0.0);                    // standing: not a ratio
    assert(slipRatio(-50, -25) < -0.4);                      // reversing works the same
}

static void cornering() {
    Model m;
    m.reset(1.4);
    // Straight: no cornering weight.
    Feel f = m.step(rolling(20), 0.0, 20, 0.5);
    assert(f.load < 0.05 && f.lock == 0.0 && f.spin == 0.0);
    // Weight builds with how hard the fronts work...
    const double l30 = m.step(corner(15, 0.3), 0.016, 15, 0.5).load;
    const double l60 = m.step(corner(15, 0.6), 0.016, 15, 0.5).load;
    assert(l30 > 0.3 && l60 > l30 && l60 <= 1.0);
    // ...is full by 80% of their grip...
    const double l80 = m.step(corner(15, 0.8), 0.016, 15, 0.5).load;
    assert(l80 > 0.95);
    // ...and falls off at the limit (understeer goes light), by the setting.
    Model n;
    n.reset(1.4);
    const double atLimit = n.step(corner(15, 1.0), 0.016, 15, 0.5).load;
    assert(atLimit < 0.6 && atLimit > 0.4);
    Model o;
    o.reset(1.4);
    assert(o.step(corner(15, 1.0), 0.016, 15, 0.0).load > 0.95);   // 0 = no lightness
}

static void learning() {
    // A grippy car: mu learned upward from what its fronts deliver.
    Model m;
    assert(std::fabs(m.mu - Model::kStartMu) < 1e-9);
    for (int i = 0; i < 200; ++i) m.step(corner(15, 1.0, 1.5), 0.016, 15, 0.5);
    assert(m.mu > 1.45 && m.mu < 1.52);   // (the rolling drag adds a little)
    // Never from a locked tyre, never while crawling, never past 2.2.
    Model k;
    Sample lockS = rolling(20);
    lockS.spin[0] = lockS.spin[1] = lockS.road[0] * 0.4;
    lockS.lon[0] = -2.0 * lockS.load[0];
    for (int i = 0; i < 100; ++i) k.step(lockS, 0.016, 20, 0.5);
    assert(std::fabs(k.mu - Model::kStartMu) < 1e-9);
    Model c;
    for (int i = 0; i < 100; ++i) c.step(corner(1.0, 1.0, 1.8), 0.016, 1.0, 0.5);
    assert(std::fabs(c.mu - Model::kStartMu) < 1e-9);
    Model x;
    for (int i = 0; i < 100; ++i) x.step(corner(20, 1.0, 5.0), 0.016, 20, 0.5);
    assert(x.mu <= 2.2);
    // A known car starts from its saved grip; silly saved values are ignored.
    Model r;
    r.reset(1.42);
    assert(std::fabs(r.mu - 1.42) < 1e-9);
    r.reset(9.0);
    assert(std::fabs(r.mu - Model::kStartMu) < 1e-9);
}

static void braking() {
    Model m;
    m.reset(1.4);
    for (int i = 0; i < 300; ++i) m.step(rolling(25), 0.016, 25, 0.5);   // learns the front load at rest
    // Braking hard without locking: weight moves forward, the wheel gets heavier.
    Sample b = rolling(25);
    b.load[0] = b.load[1] = 5300; b.load[2] = b.load[3] = 2980;
    b.lon[0] = b.lon[1] = -6000; b.lon[2] = b.lon[3] = -3000;
    Feel f = m.step(b, 0.016, 25, 0.5);
    assert(f.grip > 1.15 && f.grip <= 1.3 && f.lock == 0.0);
    // Locking the fronts: light.
    b.spin[0] = b.spin[1] = b.road[0] * 0.5;
    f = m.step(b, 0.016, 25, 0.5);
    assert(f.lock > 0.99 && f.grip < 0.6);
    // Standing still: no lock-up, whatever the wheels say.
    Sample st = rolling(0);
    st.spin[0] = 0;
    assert(m.step(st, 0.016, 0, 0.5).lock == 0.0);
}

static void wheelspin() {
    Model m;
    Sample s = rolling(15);
    s.spin[2] = s.spin[3] = s.road[2] * 1.03;     // normal drive slip: nothing
    assert(m.step(s, 0.016, 15, 0.5).spin == 0.0);
    s.spin[2] = s.spin[3] = s.road[2] * 1.6;      // spinning up
    assert(m.step(s, 0.016, 15, 0.5).spin > 0.99);
    // The rumble is full as they break loose and gone by about 1 s.
    Model c;
    Sample sp = rolling(15);
    sp.spin[2] = sp.spin[3] = sp.road[2] * 1.6;
    double first = 0.0, later = 1.0;
    for (int i = 0; i < 90; ++i) {
        const Feel f = c.step(sp, 1.0 / 60, 15, 0.5);
        if (i == 1) first = f.spinCue;
        later = f.spinCue;
    }
    assert(first > 0.99 && later < 0.05);
    // Grip back, then loose again: a new cue.
    c.step(rolling(15), 1.0 / 60, 15, 0.5);
    assert(c.step(sp, 1.0 / 60, 15, 0.5).spinCue > 0.99);
    Sample burnout = rolling(0);
    burnout.spin[2] = burnout.spin[3] = 80;       // standing burnout
    assert(m.step(burnout, 0.016, 0, 0.5).spin > 0.99);
}

// Codex review, point 2: locked braking must not teach the model a higher grip,
// at any tick rate, including the first free-rolling frames afterwards.
static void lockedBrakingDoesNotLearn() {
    for (double hz : {30.0, 60.0, 120.0}) {
        const double dt = 1.0 / hz;
        Model m;
        Sample lockS = rolling(20);
        for (int w = 0; w < 4; ++w) { lockS.load[w] = 4000; lockS.lon[w] = -6400; lockS.lat[w] = 0; }
        lockS.spin[0] = lockS.spin[1] = lockS.road[0] * 0.3;
        for (int i = 0; i < static_cast<int>(hz); ++i) m.step(lockS, dt, 20, 0.5);
        Sample freeS = rolling(20);
        for (int w = 0; w < 4; ++w) { freeS.load[w] = 4000; freeS.lon[w] = 0; freeS.lat[w] = 0; }
        for (int i = 0; i < static_cast<int>(hz); ++i) m.step(freeS, dt, 20, 0.5);
        assert(std::fabs(m.mu - Model::kStartMu) < 1e-9);
    }
    // A front wheel spinning (AWD wheelspin) is not a peak either.
    Model sp;
    Sample spinS = corner(20, 1.0, 1.6);
    spinS.spin[0] = spinS.road[0] * 1.5;
    for (int i = 0; i < 120; ++i) sp.step(spinS, 1.0 / 60, 20, 0.5);
    assert(std::fabs(sp.mu - Model::kStartMu) < 1e-9);
    // A launch (the fronts driving hard, weight moved off them) is not grip.
    Model l;
    Sample launch = rolling(8);
    launch.load[0] = launch.load[1] = 2000; launch.load[2] = launch.load[3] = 5100;
    launch.lon[0] = launch.lon[1] = 3800; launch.lon[2] = launch.lon[3] = 4500;
    launch.lat[0] = launch.lat[1] = 150;
    for (int i = 0; i < 120; ++i) l.step(launch, 1.0 / 60, 8, 0.5);
    assert(std::fabs(l.mu - Model::kStartMu) < 1e-9);
    // A short burst (under 0.3 s) does not teach it, and a gap starts over.
    Model b;
    for (int i = 0; i < 10; ++i) b.step(corner(15, 1.0, 1.6), 1.0 / 60, 15, 0.5);
    b.step(corner(15, 1.0, 1.6), 0.6, 15, 0.5);                    // a gap
    for (int i = 0; i < 10; ++i) b.step(corner(15, 1.0, 1.6), 1.0 / 60, 15, 0.5);
    assert(std::fabs(b.mu - Model::kStartMu) < 1e-9);
    // Sustained real grip still teaches it, at every rate.
    for (double hz : {30.0, 60.0, 120.0}) {
        Model g;
        for (int i = 0; i < static_cast<int>(hz); ++i) g.step(corner(15, 1.0, 1.5), 1.0 / hz, 15, 0.5);
        assert(g.mu > 1.4 && g.mu < 1.52);
    }
}

// Codex review, point 1: losing the data fades to the estimates, getting it
// back fades in, a long gap starts from the estimates, and no step either way.
static void blending() {
    Blend b;
    double mix = 0.0, prev = 0.0, maxStep = 0.0;
    for (int i = 0; i < 60; ++i) { mix = b.step(true, 1.0 / 60); maxStep = std::max(maxStep, mix - prev); prev = mix; }
    assert(mix > 0.99 && maxStep < 0.12);
    prev = mix;
    for (int i = 0; i < 12; ++i) { mix = b.step(false, 1.0 / 60); assert(prev - mix < 0.12); prev = mix; }
    assert(mix < 0.35);                                  // mostly gone in 0.2 s
    for (int i = 0; i < 60; ++i) mix = b.step(false, 1.0 / 60);
    assert(mix < 0.01);
    mix = b.step(true, 1.0 / 60);
    assert(mix < 0.12);                                  // back without a jump
    for (int i = 0; i < 60; ++i) b.step(true, 1.0 / 60);
    assert(b.step(true, 2.0) == 0.0);                    // after a long gap: from the estimates
    assert(std::fabs(Blend::mixValue(0.2, 0.8, 0.5) - 0.5) < 1e-12);
}

// Grip grows with speed (downforce): each band learns its own, a band not
// learned yet uses the slower ones', saved values load per band.
static void speedBands() {
    assert(speedBand(50 / 3.6) == 0 && speedBand(80 / 3.6) == 1 && speedBand(120 / 3.6) == 2);
    Model m;
    for (int i = 0; i < 120; ++i) m.step(corner(12, 1.0, 1.2), 1.0 / 60, 12, 0.5);     // 43 km/h
    assert(m.muBand[0] > 1.15 && m.muBand[0] < 1.25);
    assert(m.muAt(2) >= m.muBand[0]);                                                 // unknown fast band: no lower
    for (int i = 0; i < 120; ++i) m.step(corner(34, 1.0, 1.55), 1.0 / 60, 34, 0.5);   // 122 km/h
    assert(m.muBand[2] > 1.5 && m.muBand[0] < 1.25);                                  // the slow band kept its own
    const Feel slow = m.step(corner(12, 1.0, 1.2), 1.0 / 60, 12, 0.5);
    assert(slow.mu < 1.25 && slow.frontUse > 0.95);                                   // the slow limit is still felt
    const double saved[kBands] = {1.2, 1.3, 1.5};
    Model r;
    r.reset(saved);
    assert(std::fabs(r.muAt(0) - 1.2) < 1e-9 && std::fabs(r.muAt(2) - 1.5) < 1e-9);
    const double odd[kBands] = {1.2, 9.0, 0.1};                                       // silly values ignored
    r.reset(odd);
    assert(std::fabs(r.muBand[1] - Model::kStartMu) < 1e-9 && std::fabs(r.muAt(2) - 1.2) < 1e-9);
}

// At the game's 60 Hz: a landing (all four loads up together) leaves the
// weight-transfer reference alone, and flickers do not stop the learning.
static void sixtyHertz() {
    Model m;
    m.reset(1.15);
    for (int i = 0; i < 300; ++i) m.step(rolling(30), 1.0 / 60, 30, 0.5);
    Sample land = rolling(30);
    for (double& l : land.load) l *= 4.0;
    for (int i = 0; i < 30; ++i) m.step(land, 1.0 / 60, 30, 0.5);              // half a second of landing
    const Feel after = m.step(rolling(30), 1.0 / 60, 30, 0.5);
    assert(after.grip > 0.97 && after.grip < 1.03);                            // no lasting lightness
    // Cornering at the limit with a forward-force flicker every 5th frame: learns.
    Model c;
    for (int i = 0; i < 120; ++i) {
        Sample sm = corner(20, 1.0, 1.4);
        if (i % 5 == 0) { sm.lon[0] = sm.lon[1] = 4000; }                     // a one-frame flicker
        c.step(sm, 1.0 / 60, 20, 0.5);
    }
    assert(c.muBand[1] > 1.3);
    // A real break (0.3 s of something else) starts the half second over.
    Model b;
    for (int i = 0; i < 20; ++i) b.step(corner(20, 1.0, 1.4), 1.0 / 60, 20, 0.5);
    for (int i = 0; i < 18; ++i) b.step(rolling(20), 1.0 / 60, 20, 0.5);
    for (int i = 0; i < 20; ++i) b.step(corner(20, 1.0, 1.4), 1.0 / 60, 20, 0.5);
    assert(std::fabs(b.muBand[1] - Model::kStartMu) < 1e-9);
}

// A wheel off the ground (a kerb, three wheels down) gives no lock-up or
// wheelspin cue, whatever it turns at (Codex audit, 0.8).
static void liftedWheel() {
    Model m;
    Sample s = rolling(20);
    s.load[0] = 0;                       // front left in the air, stopped
    s.spin[0] = 0;
    const Feel f = m.step(s, 1.0 / 60, 20, 0.5);
    assert(plausible(s) && f.lock == 0.0);
    Sample r = rolling(20);
    r.load[3] = 50;                      // rear right barely touching, spinning up
    r.spin[3] = r.road[3] * 2.0;
    assert(m.step(r, 1.0 / 60, 20, 0.5).spin == 0.0);
    Sample both = rolling(20);           // a real lock-up on the ground still counts
    both.spin[1] = both.road[1] * 0.4;
    assert(m.step(both, 1.0 / 60, 20, 0.5).lock > 0.99);
}

int main() {
    plausibility();
    slip();
    cornering();
    learning();
    braking();
    wheelspin();
    lockedBrakingDoesNotLearn();
    blending();
    speedBands();
    sixtyHertz();
    liftedWheel();
    std::puts("Tyre feel tests passed.");
    return 0;
}
