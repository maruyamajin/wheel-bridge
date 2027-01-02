// Cameras: the button cycle, rotations, the head's movement, opentrack.
#include "Camera.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

using namespace wb::cam;

static bool near(double a, double b, double eps = 1e-6) { return std::fabs(a - b) <= eps; }
static bool nearVec(Vec a, Vec b, double eps = 1e-6) { return near(a.x, b.x, eps) && near(a.y, b.y, eps) && near(a.z, b.z, eps); }

int main() {
    for (int fps : {20,30,60,120,240}) {
        NativeSwing s;
        const double dt = 1.0 / fps;
        assert(s.step(dt,20,0,0,0.5,0.6,0.4)==0);
        assert(s.step(dt,20,9,0,0.5,0.6,0.4)>0);
        for (int i=0;i<fps;++i) {
            const int v=s.step(dt,20,9,0,0.5,0.6,0.4);
            assert(std::abs(v)<=14100);
            if(i>fps/2) assert(v==0);
        }
        assert(s.step(dt,20,0,0,0.5,0.6,0.4)<0);
        assert(s.step(dt,-5,9,0,0.5,0.6,0.4)==0);
        assert(s.step(dt,20,0,80,0.5,0.6,0.4)<0);
        assert(s.step(dt,20,9,0,0,0.6,0.4)==0);
        assert(s.step(0.5,20,9,0,0.5,0.6,0.4)==0);
        assert(s.step(dt,20,NAN,0,0.5,0.6,0.4)==0);
    }
    {
        const Vec driver{-0.374,-0.186,0.754};
        assert(driverView(driver, {0,0,0.60}, false));
        assert(!driverView({12.668,1.325,4.173}, driver, true));
        assert(!driverView({0.374,-0.186,0.754}, driver, true));
        assert(!driverView({0, -5, 2}, driver, false));
        assert(!cabinEye({NAN,0,0}));
    }
    {
        const Vec eye{-0.37, -0.18, 0.75};
        assert(nearVec(aimTarget(eye, {}), eye + Vec{0,20,0}));
        assert(nearVec(aimTarget(eye, {0,0,180}), eye - Vec{0,20,0}));
        for (int yaw = -360; yaw <= 360; ++yaw) {
            const Basis car = fromEuler({7,-12,double(yaw)});
            const Vec pos{1000.0 + yaw, -2100.0, 50.0};
            const Vec target = pos + apply(car, aimTarget(eye, {-2,0,0}));
            const Vec ray = unit(target - (pos + apply(car, eye)));
            assert(near(dot(ray,car.f), std::cos(2*kDeg)));
            assert(near(dot(ray,car.u), -std::sin(2*kDeg)));
            assert(near(dot(ray,car.r), 0));
        }
    }
    {
        TrackPose pose{0, 0, 0, 40, 0, 0};
        for (int fps : {60, 120, 240}) {
            TrackSmooth s;
            for (int i = 0; i < fps / 4; ++i)
                s.step(i % (fps / 20) == 0 ? &pose : nullptr, 1.0 / fps, 100);
            assert(near(s.v.yaw, 40 * (1 - std::exp(-2.5))));
        }
        ForwardAccel a;
        assert(a.step(1, 30, 1) == 0);
        const double push = a.step(1.05, 30.5, 1.05);
        assert(push > 0 && push < 10);
        assert(a.step(1.05, 30.5, 1.06) == push);
        assert(a.step(1.05, 0, 1.5) == 0);
        assert(a.step(1.6, 40, 1.6) == 0);
        assert(a.step(1.7, 39, 1.7) < 0);
        {   // the driver's eyes are behind the steering wheel (x right, y ahead, z up)
            const Vec elegy{-0.37, 0.29, 0.47}, futo{-0.36, 0.39, 0.31};
            assert(eyesBehindWheel({-0.345, -0.153, 0.756}, elegy) && eyesBehindWheel({-0.374, -0.186, 0.754}, elegy));
            assert(!eyesBehindWheel({0.080, -0.326, 0.549}, futo));                    // between the seats
            assert(eyesBehindWheel(eyeFromWheel(futo), futo) && length(eyeFromWheel(elegy) - Vec{-0.345, -0.153, 0.756}) < 0.02);
            assert(headToEyeFits({0.020, 0.034, 0.003}) && headToEyeFits({-0.010, 0.050, 0.002}));
            assert(!headToEyeFits({-0.086, -0.092, 0.013}) && !headToEyeFits({0.036, -0.153, 0.022}));
        }
        EyeLearner eyes;
        eyes.add({}, 50, 0.02);
        assert(!eyes.add({NAN, 0, 0}, 50, 0.02) && eyes.n == 0);
    }
    // --- The cycle: three game views, then ours, back to the game.
    {
        Cycle c; CycleConfig cfg;   // 3 views, no head tracking
        const bool want[] = {true, true, false, true, true, true, false, true};
        const int modes[] = {kGame, kGame, kCockpit, kGame, kGame, kGame, kCockpit, kGame};
        for (int i = 0; i < 8; ++i) { assert(c.press(cfg) == want[i]); assert(c.mode == modes[i]); }
    }
    {
        Cycle c; CycleConfig cfg; cfg.headTracking = true;
        const bool want[] = {true, true, false, false, true, true, true, false, false};
        const int modes[] = {kGame, kGame, kCockpit, kTracked, kGame, kGame, kGame, kCockpit, kTracked};
        for (int i = 0; i < 9; ++i) { assert(c.press(cfg) == want[i]); assert(c.mode == modes[i]); }
        // Every game view shows between our stops: 3 game presses each round.
    }
    {
        Cycle c; CycleConfig cfg; cfg.gameViews = 1;   // one game view: game, ours, game, ours
        assert(c.press(cfg) == false && c.mode == kCockpit);
        assert(c.press(cfg) == true && c.mode == kGame);
        assert(c.press(cfg) == false && c.mode == kCockpit);
    }
    {
        Cycle c; CycleConfig off; off.enabled = false;
        for (int i = 0; i < 6; ++i) assert(c.press(off) && c.mode == kGame);
        CycleConfig ht; ht.headTracking = true; ht.gameViews = 1;
        c.press(ht); c.press(ht); assert(c.mode == kTracked);
        CycleConfig noHt; noHt.gameViews = 1;
        c.settle(noHt); assert(c.mode == kCockpit);
        c.settle(off); assert(c.mode == kGame);
    }

    // --- Rotations: round trip, the game's heading direction, composition.
    for (double p : {-70.0, -10.0, 0.0, 25.0, 80.0})
        for (double r : {-160.0, -30.0, 0.0, 12.0, 170.0})
            for (double y : {-179.0, -90.0, 0.0, 45.0, 135.0}) {
                const Euler e = toEuler(fromEuler({p, r, y}));
                assert(near(e.pitch, p, 1e-6) && near(wrap180(e.roll - r), 0, 1e-6) && near(wrap180(e.yaw - y), 0, 1e-6));
            }
    // Heading 90 faces west (-x): the game's heading counts up turning left.
    assert(nearVec(fromEuler({0, 0, 90}).f, {-1, 0, 0}));
    // Pitch up looks up.
    assert(fromEuler({20, 0, 0}).f.z > 0.3);
    // A level car at heading 30, head turned 20 left: heading 50.
    {
        const Basis cam = compose(fromEuler({0, 0, 30}), fromEuler({0, 0, 20}));
        const Euler e = toEuler(cam);
        assert(near(e.yaw, 50, 1e-6) && near(e.pitch, 0, 1e-6) && near(e.roll, 0, 1e-6));
    }
    // A car rolled 10 deg, head turned 90 to the side: the roll shows as pitch.
    {
        const Euler e = toEuler(compose(fromEuler({0, 10, 0}), fromEuler({0, 0, 90})));
        assert(near(std::fabs(e.pitch), 10, 1e-6) && near(e.yaw, 90, 1e-6));
    }
    // Squaring measured axes.
    {
        Basis b;
        assert(squareUp({1.02, 0.01, 0}, {0.05, 0.98, 0.01}, {0.02, -0.03, 1.01}, b));
        assert(near(length(b.r), 1, 1e-9) && near(length(b.f), 1, 1e-9) && near(length(b.u), 1, 1e-9));
        assert(near(dot(b.r, b.f), 0, 1e-9) && near(dot(b.f, b.u), 0, 1e-9) && near(dot(b.r, b.u), 0, 1e-9));
        assert(nearVec(cross(b.r, b.f), b.u, 1e-9));   // right-handed
        Basis bad;
        assert(!squareUp({0, 0, 0}, {0, 0, 0}, {0, 0, 1}, bad));
    }
    // The game's signs: learned from matching angles; flipped where they differ.
    {
        ConventionCheck same, flipped;
        for (int i = 0; i < 40; ++i) {
            same.observe({5, 6, 45}, {5, 6, 45});
            flipped.observe({5, 6, 45}, {5, -6, 45});
        }
        assert(same.settled() && same.pitchSign == 1 && same.rollSign == 1 && same.yawSign == 1);
        assert(flipped.rollSign == -1 && flipped.pitchSign == 1);
        assert(near(flipped.toGame({1, 2, 3}).roll, -2));
        // Unrelated angles never vote.
        ConventionCheck none;
        for (int i = 0; i < 100; ++i) none.observe({5, 6, 45}, {30, 1, 120});
        assert(!none.pitchSign && !none.rollSign && !none.yawSign);
    }

    // --- The neck spring: settles, swings with a loose neck, stable.
    {
        Spring firm, loose;
        double overFirm = 0, overLoose = 0;
        for (int i = 0; i < 300; ++i) {
            firm.step(10, 1.0 / 60, 1.6, 1.0);
            loose.step(10, 1.0 / 60, 1.6, 0.45);
            overFirm = std::max(overFirm, firm.x - 10);
            overLoose = std::max(overLoose, loose.x - 10);
        }
        assert(near(firm.x, 10, 0.01) && near(loose.x, 10, 0.05));
        assert(overFirm < 0.01 && overLoose > 0.5);
        Spring big;
        for (int i = 0; i < 50; ++i) big.step(10, 0.1, 3.0, 0.2);   // 10 fps, stiff, loose: still finite
        assert(std::isfinite(big.x) && std::fabs(big.x) < 30);
    }

    // --- The head: slides, corners, g-forces, horizon.
    {
        MotionConfig cfg;
        auto settle = [&](MotionInput in) {
            HeadMotion h; HeadPose p;
            in.dt = 1.0 / 60;
            for (int i = 0; i < 600; ++i) p = h.step(in, cfg);
            return p;
        };
        // A drift to the left (it travels 18 deg to the right of its nose): the head looks right, about 10 deg.
        MotionInput slide; slide.speed = 16; slide.vRight = 5; slide.vForward = 15;
        const HeadPose s = settle(slide);
        assert(s.yaw < -8.5 && s.yaw > -11.5);
        { MotionInput r = slide; r.vRight = -5; assert(settle(r).yaw > 8.5); }        // to the right: looks left
        { MotionInput r = slide; r.yawRate = 30; assert(settle(r).yaw < -8); }         // the turning itself doesn't pull it back
        { MotionConfig in = cfg; in.driftLook = -0.6; std::swap(cfg, in); assert(settle(slide).yaw > 8.5); std::swap(cfg, in); }   // into the corner, if wanted
        // A big slide at full Look where you slide: never past 45 deg, so the road ahead stays in view.
        {
            MotionConfig full = cfg; full.driftLook = 1.0; full.maxYaw = 45;
            MotionInput big; big.speed = 16; big.vRight = 14; big.vForward = 10;
            HeadMotion h; HeadPose p;
            big.dt = 1.0 / 60;
            for (int i = 0; i < 600; ++i) p = h.step(big, full);
            assert(p.yaw < -40 && p.yaw > -45.5);
            // Straight again: back toward the road ahead within half a second.
            MotionInput straight; straight.speed = 16; straight.vForward = 16; straight.dt = 1.0 / 60;
            int k = 0;
            do { p = h.step(straight, full); ++k; } while (std::fabs(p.yaw) > 5 && k < 600);
            assert(k < 30);
        }
        // A slide that fades over 1.2 s: the head is back before the slide ends,
        // and sooner with a higher Head return speed.
        {
            auto backAfter = [&](double returnSpeed) {
                MotionConfig f = cfg; f.driftLook = 1.0; f.returnSpeed = returnSpeed; f.maxYaw = 45;
                HeadMotion h; HeadPose p; double t = 0; const double dt = 1.0 / 35;
                for (int i = 0; i < 35 * 8; ++i, t += dt) {
                    const double slip = t < 2 ? 40 * t / 2 : t < 3 ? 40 : t < 4.2 ? 40 * (1 - (t - 3) / 1.2) : 0;
                    MotionInput in; in.dt = dt; in.speed = 15;
                    in.vForward = 15 * std::cos(slip * kDeg); in.vRight = 15 * std::sin(slip * kDeg);
                    p = h.step(in, f);
                    if (t > 3 && std::fabs(p.yaw) < 5) return t - 3;
                }
                return 99.0;
            };
            const double slow = backAfter(1.0), normal = backAfter(2.0), quick = backAfter(3.0);
            assert(normal < 1.0 && quick < normal && normal < slow);
        }
        // The default limit is small: a big slide turns the head at most 20 deg.
        {
            MotionConfig f = cfg; f.driftLook = 1.0;
            MotionInput big; big.speed = 16; big.vRight = 14; big.vForward = 10; big.dt = 1.0 / 60;
            HeadMotion h; HeadPose p;
            for (int i = 0; i < 600; ++i) p = h.step(big, f);
            assert(std::fabs(p.yaw) <= 20.5);
        }
        // Head turn limit: a big slide at full look stays within it.
        {
            MotionConfig f = cfg; f.driftLook = 1.0; f.maxYaw = 25;
            MotionInput big; big.speed = 16; big.vRight = 14; big.vForward = 10; big.dt = 1.0 / 60;
            big.yawRate = 60;
            HeadMotion h; HeadPose p;
            for (int i = 0; i < 600; ++i) p = h.step(big, f);
            assert(std::fabs(p.yaw) <= 25.5 && std::fabs(p.yaw) > 20);
        }
        // Turning left at 30 deg/s, 20 m/s: look left into the corner, pushed right.
        MotionInput corner; corner.speed = 20; corner.vForward = 20; corner.yawRate = 30;
        const HeadPose c = settle(corner);
        assert(c.yaw > 3 && c.yaw < 4.5);
        assert(c.x > 0.02 && c.x < 0.04);
        // Braking hard: forward and nodding down.
        MotionInput brake; brake.speed = 20; brake.vForward = 20; brake.accelForward = -8;
        const HeadPose b = settle(brake);
        assert(b.y > 0.02 && b.pitch < -1.0);
        // Body roll 4 deg: the head holds half of it back.
        MotionInput roll; roll.carRoll = 4;
        assert(near(settle(roll).roll, -2, 0.01));
        // Parked: still.
        MotionInput parked; parked.vRight = 0.3; parked.vForward = 0.2;
        const HeadPose p = settle(parked);
        assert(near(p.yaw, 0, 1e-6) && near(p.x, 0, 1e-6));
        // A drift that comes all the way round to sideways and past it: the look
        // stays with it (it used to jump forward at 88 degrees), also as the
        // angle comes down to 50 again, and lets go when the slide really ends.
        for (const double side : {1.0, -1.0}) {
            MotionConfig f = cfg; f.driftLook = 1.0; f.returnSpeed = 2.0; f.maxYaw = 45;
            HeadMotion h; HeadPose p; const double dt = 1.0 / 35; double least = 99, jump = 0, was = 0;
            for (int i = 0; i < 35 * 9; ++i) {
                const double t = i * dt;
                const double slip = t < 1.5 ? 80 * t / 1.5 : t < 3 ? 80 + 25 * (t - 1.5) / 1.5 : t < 4 ? 105 : t < 5.5 ? 105 - 55 * (t - 4) / 1.5 : t < 6.5 ? 50 : t < 7.5 ? 50 * (7.5 - t) : 0;
                MotionInput in; in.dt = dt; in.speed = 14;
                in.vForward = 14 * std::cos(slip * kDeg); in.vRight = side * 14 * std::sin(slip * kDeg);
                p = h.step(in, f);
                if (t > 2 && t < 6.5) least = std::min(least, -side * p.yaw);
                jump = std::max(jump, std::fabs(p.yaw - was)); was = p.yaw;
            }
            assert(least > 38 && jump < 12 && std::fabs(p.yaw) < 2);
        }
        assert(near(slipDeg(10, 0), 85, 1e-9) && near(slipDeg(-10, -1), -85, 1e-9) && slipDeg(1, -10) == 0.0);
        // Reversing never counts as a slide.
        assert(slipDeg(2, -5) == 0.0);
        // Sensitivity scales it all; the limit can be narrow.
        {
            MotionConfig half = cfg; half.amount = 0.5; const double full1 = settle(slide).yaw; std::swap(cfg, half);
            assert(near(settle(slide).yaw, full1 * 0.5, 0.05)); cfg.amount = 0; assert(near(settle(slide).yaw, 0, 1e-6)); std::swap(cfg, half);
            MotionConfig thin = cfg; thin.maxYaw = 6; thin.smooth = 0.7; std::swap(cfg, thin);
            const double y = std::fabs(settle(slide).yaw); assert(y > 3 && y < 6); std::swap(cfg, thin);
        }
        // Smooth: a twitchy drive (tyres, bumps) through the game's 0.3 s straight
        // glides. The corners between the glides are what looks choppy.
        {
            auto choppy = [&](double smooth, double amount, double& most) {
                MotionConfig f = cfg; f.smooth = smooth; f.amount = amount; f.driftLook = 1.0; f.returnSpeed = 2;
                HeadMotion h; most = 0; double sum = 0, last = 0, slope = 0; int n = 0;
                const double dt = 1.0 / 37;
                for (int i = 0; i < 37 * 30; ++i) {
                    const double t = i * dt;
                    const double slip = 14 * std::sin(t * 1.1) + 3.0 * std::sin(t * 9.0) + 2.0 * std::sin(t * 17.3 + 1);
                    MotionInput in; in.dt = dt; in.speed = 16; in.vForward = 16 * std::cos(slip * kDeg); in.vRight = 16 * std::sin(slip * kDeg);
                    in.yawRate = 20 * std::sin(t * 1.1 + 0.5) + 14 * std::sin(t * 13.0); in.accelForward = 4 * std::sin(t * 7);
                    const double yaw = h.step(in, f).yaw;
                    most = std::max(most, std::fabs(yaw));
                    if (i % 11) continue;                          // the next glide
                    const double now = (yaw - last) / (11 * dt);
                    if (i > 110) { sum += (now - slope) * (now - slope); ++n; }
                    last = yaw; slope = now;
                }
                return std::sqrt(sum / n);                         // deg/s of change at each corner
            };
            double wide = 0, w2 = 0, w3 = 0;
            const double before = choppy(0, 1, wide), after = choppy(0.5, 1, w2), mine = choppy(0.8, 0.4, w3);
            std::printf("head swing: corners %.1f deg/s before, %.1f at 50%% smooth, %.1f at 80%% and 40%% sensitivity; widest %.0f, %.0f, %.0f deg\n", before, after, mine, wide, w2, w3);
            assert(after < before * 0.6 && mine < before * 0.2);
        }
        // All off: nothing moves.
        MotionConfig off{0, 0, 0, 0, 0};
        HeadMotion h; HeadPose q;
        MotionInput all = slide; all.yawRate = 40; all.accelForward = -5; all.carRoll = 5; all.dt = 1.0 / 60;
        for (int i = 0; i < 200; ++i) q = h.step(all, off);
        assert(near(q.yaw, 0) && near(q.pitch, 0) && near(q.roll, 0) && near(q.x, 0) && near(q.y, 0));
    }

    // --- opentrack.
    {
        double d[6] = {1.5, -2, 3, 20, -10, 5};
        uint8_t buf[64];
        std::memcpy(buf, d, sizeof(d));
        TrackPose t;
        assert(parseOpentrack(buf, 48, t) && near(t.yaw, 20) && near(t.z, 3));
        assert(!parseOpentrack(buf, 40, t));
        d[3] = std::nan(""); std::memcpy(buf, d, sizeof(d));
        assert(!parseOpentrack(buf, 48, t));
        d[3] = 20; d[0] = 500; std::memcpy(buf, d, sizeof(d));
        assert(!parseOpentrack(buf, 48, t));

        TrackConfig cfg;
        const HeadPose h = fromTrack({10, 5, -20, 30, 15, 4}, cfg);
        assert(near(h.yaw, -30) && near(h.pitch, 15) && near(h.roll, 4));
        assert(near(h.x, 0.10) && near(h.z, 0.05) && near(h.y, 0.20));
        cfg.invertYaw = cfg.invertPitch = true; cfg.turn = 2; cfg.move = 0.5;
        const HeadPose g = fromTrack({10, 5, -20, 30, 15, 4}, cfg);
        assert(near(g.yaw, 60) && near(g.pitch, -30) && near(g.x, 0.05));

        TrackSmooth s;
        TrackPose on{0, 0, 0, 40, 0, 0};
        for (int i = 0; i < 60; ++i) s.step(&on, 1.0 / 60, 30);
        assert(s.v.yaw > 39);
        for (int i = 0; i < 30; ++i) s.step(nullptr, 1.0 / 60, 30);   // 0.5 s quiet: held
        assert(s.v.yaw > 39);
        for (int i = 0; i < 240; ++i) s.step(nullptr, 1.0 / 60, 30);  // lost: back to centre
        assert(std::fabs(s.v.yaw) < 1.0);
    }

    // --- The eyes from the seat.
    {
        bool ok = false;
        const Vec e = eyeFromSeat({-0.4, -0.3, 0.1}, ok);
        assert(ok && nearVec(e, {-0.4, -0.2, 0.7}, 1e-9));
        const Vec f = eyeFromSeat({5, 0, 0}, ok);
        assert(!ok && nearVec(f, {-0.35, -0.1, 0.6}, 1e-9));
    }

    // Projection stays fixed during a slide and look-behind.
    {
        for (int yaw = -360; yaw <= 360; ++yaw) {
            assert(near(nearClip(false, yaw), 0.05));
            assert(near(nearClip(true, yaw), 0.16));
        }
        assert(nearClip(true, 0) < 0.4);
    }
    // --- The game's first person, by where its camera is.
    {
        assert(looksFirstPerson({-0.35, -0.05, 0.62}, {-0.4, -0.2, 0.7}));
        assert(!looksFirstPerson({0.0, -5.5, 1.8}, {-0.4, -0.2, 0.7}));   // chase camera
        assert(!looksFirstPerson({0.0, 1.2, 0.9}, {-0.4, -0.2, 0.7}));    // hood camera
    }
    // --- Learning the eye point: steady samples for half a second.
    {
        EyeLearner l;
        bool fin = false;
        int frames = 0;
        for (; frames < 100 && !fin; ++frames) fin = l.add({-0.36 + (frames % 2) * 0.004, -0.1, 0.63}, 57.0, 1.0 / 60);
        assert(fin && l.done && frames >= 30 && frames <= 32);
        assert(near(l.eye.x, -0.358, 0.003) && near(l.eye.z, 0.63, 1e-9) && near(l.fov, 57.0, 1e-9));
        assert(!l.add({0, 0, 0}, 50, 1.0 / 60));   // done: no more
        // A jump (the camera moved: another view) starts again.
        EyeLearner j;
        for (int i = 0; i < 25; ++i) j.add({-0.36, -0.1, 0.63}, 57, 1.0 / 60);
        j.add({0, -5, 2}, 50, 1.0 / 60);
        assert(!j.done && j.n == 1);
        // The game's own head bob (a few cm) doesn't restart it.
        EyeLearner bob;
        bool got = false;
        for (int i = 0; i < 60 && !got; ++i) got = bob.add({-0.36, -0.1, 0.63 + 0.03 * std::sin(i * 0.7)}, 57, 1.0 / 60);
        assert(got);
    }
    // --- Taking over the game's first person and handing back.
    {
        const double dt = 1.0 / 60;
        FpTakeover t;
        bool on = false;
        for (int i = 0; i < 20; ++i) on = t.step(true, true, false, false, true, false, dt);
        assert(!on);                                                // not yet (0.33 s)
        for (int i = 0; i < 15; ++i) on = t.step(true, true, false, false, true, false, dt);
        assert(on);                                                 // after half a second
        // Ours on screen: the game's first person can't be seen; it stays on.
        for (int i = 0; i < 100; ++i) on = t.step(true, false, false, false, true, false, dt);
        assert(on);
        // The game's camera under ours leaves the eyes (F7 off): hand back after 0.3 s.
        for (int i = 0; i < 10; ++i) on = t.step(true, false, false, false, true, true, dt);
        assert(on);
        for (int i = 0; i < 15; ++i) on = t.step(true, false, false, false, true, true, dt);
        assert(!on);
        // Can't read under ours: only the button or key hands back.
        FpTakeover u;
        for (int i = 0; i < 40; ++i) u.step(true, true, false, false, false, false, dt);
        assert(u.on);
        for (int i = 0; i < 100; ++i) assert(u.step(true, false, false, false, false, true, dt));
        assert(!u.step(true, false, false, true, false, false, dt));   // button: back to the game
        // Still the game's first person after the button: no take-over again...
        for (int i = 0; i < 100; ++i) assert(!u.step(true, true, false, false, true, false, dt));
        // ...until it goes and comes back.
        u.step(true, false, false, false, true, false, dt);
        for (int i = 0; i < 40; ++i) on = u.step(true, true, false, false, true, false, dt);
        assert(on);
        // While the camera button shows ours, it never starts.
        FpTakeover w;
        for (int i = 0; i < 100; ++i) assert(!w.step(true, true, true, false, true, false, dt));
        // Option off: never.
        FpTakeover x;
        for (int i = 0; i < 100; ++i) assert(!x.step(false, true, false, false, true, false, dt));
    }

    std::puts("camera: all tests passed");
    return 0;
}
