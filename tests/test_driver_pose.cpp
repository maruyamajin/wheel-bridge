#include "../src/DriverPose.h"
#include <cstdio>
using namespace wb::driver;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)
static double wheelNow = 0;
static void run(Grip& g, double to, double rate, double limit, bool& bothOff, double& jump, int& lets, bool busyR = false) {
    const bool busy[2] = {false, busyR};
    for (int i = 0; i < 4000; ++i) {
        const double dt = i % 3 ? 0.016 : 0.033;
        wheelNow = toward(wheelNow, to, rate * dt);
        const Grip was = g; g.step(wheelNow, limit, dt, busy);
        if (g.hand[0].state == Hand::kMove && g.hand[1].state == Hand::kMove && g.hand[0].t < 0.5 && g.hand[1].t < 0.5) bothOff = true;
        for (int k = 0; k < 2; ++k) {
            jump = std::max(jump, std::fabs(g.hand[k].angle - was.hand[k].angle) / dt);
            lets += was.hand[k].state != Hand::kMove && g.hand[k].state == Hand::kMove;
            CHECK(std::fabs(g.hand[k].angle) <= limit + Grip::kStretch + 0.01 && g.hand[k].lift >= 0 && g.hand[k].lift <= 1);
        }
        if (wheelNow == to && i > 200) break;
    }
}
int main() {
    CHECK(boneTag("SKEL_HEAD") == 21030); CHECK(boneTag("SKEL_R_Forearm") == 0xD3AB);
    {   // turns and axes agree
        const Quat q = about({0.3, -0.5, 0.8}, 77);
        CHECK(degreesApart(fromAxes(turn(q, {1, 0, 0}), turn(q, {0, 1, 0}), turn(q, {0, 0, 1})), q) < 1e-4);
        const Quat p = about({-1, 0.2, 0.1}, 171);
        CHECK(degreesApart(fromAxes(turn(p, {1, 0, 0}), turn(p, {0, 1, 0}), turn(p, {0, 0, 1})), p) < 1e-4);
        const V v = turn(between({1, 2, 3}, {-2, 0, 1}), unit({1, 2, 3})); CHECK(len(v - unit({-2, 0, 1})) < 1e-9);
        CHECK(len(turn(between({0, 0, 1}, {0, 0, -1}), {0, 0, 1}) - V{0, 0, -1}) < 1e-9);
    }
    {   // the arm gets the hand there, turned as asked, elbow on its side
        Limb l; l.parent = about({0.2, 1, 0.4}, 50); l.root = {-0.55, -0.35, 0.55}; l.lower = {0.27, 0, 0.01}; l.end = {0.25, 0.01, 0};
        const Quat P = wb::cabin::conj(l.parent);
        l.q[0] = wb::cabin::mul(P, wb::cabin::mul(about({0, 0, 1}, 60), about({0, 1, 0}, 35))); l.q[1] = about({0, 0, 1}, 40); l.q[2] = about({1, 0, 0}, 20);
        const auto w0 = l.world();
        Quat out[3]; reach(l, w0.tip, &w0.r[2], out);
        for (int i = 0; i < 3; ++i) CHECK(degreesApart(out[i], l.q[i]) < 0.05);        // nothing asked, nothing changed
        for (double x = -0.6; x < -0.1; x += 0.1) for (double z = 0.35; z < 0.8; z += 0.1) {
            const V to{x, 0.02, z}; const Quat f = about({0.4, 1, 0}, x * 200);
            if (len(to - l.root) > 0.51) continue;
            reach(l, to, &f, out); Limb m = l; for (int i = 0; i < 3; ++i) m.q[i] = out[i];
            const auto w = m.world(); CHECK(len(w.tip - to) < 1e-6); CHECK(degreesApart(w.r[2], f) < 0.01);
            const V line = unit(to - l.root), was = turn(between(w0.tip - l.root, line), w0.mid - l.root);
            CHECK(dot(w.mid - l.root - line * dot(w.mid - l.root, line), was - line * dot(was, line)) > 0);
        }
        reach(l, {3, 3, 3}, nullptr, out); Limb m = l; for (int i = 0; i < 3; ++i) m.q[i] = out[i];
        const auto w = m.world(); CHECK(std::isfinite(w.tip.x) && len(w.tip - l.root) < 0.53);   // out of reach: a straight arm, no more
    }
    {   // a small turn: both hands stay on and follow exactly
        Grip g; bool both = false; double jump = 0; int lets = 0; wheelNow = 0;
        run(g, 60, 200, 90, both, jump, lets); CHECK(lets == 0); CHECK(std::fabs(g.hand[0].angle - 60) < 1e-6 && g.hand[0].lift == 0);
        run(g, 0, 200, 90, both, jump, lets); CHECK(lets == 0 && std::fabs(g.hand[1].angle) < 1e-6);
        // a big turn: they let go in turns and take hold again
        run(g, 430, 350, 90, both, jump, lets); std::printf("big turn %d\n", lets); CHECK(lets >= 2 && lets <= 12); CHECK(!both); CHECK(jump < 1100);
        CHECK(g.hand[0].state == Hand::kHold && g.hand[1].state == Hand::kHold);
        for (double at = 0; at < 2000; at += 7) { const bool b2[2] = {false, false}; Grip k = g; k.step(wheelNow + at, 65, 0.016, b2); }
        lets = 0; run(g, 0, 350, 90, both, jump, lets); CHECK(lets >= 3 && !both);
        CHECK(std::fabs(g.hand[0].angle) < 21 && std::fabs(g.hand[1].angle) < 21);         // home again
        // the wheel spins by itself: both let go, then take hold
        lets = 0; const bool busy[2] = {false, false}; bool loose = false;
        for (int i = 0; i < 25; ++i) { wheelNow += 1100 * 0.016; g.step(wheelNow, 90, 0.016, busy); loose |= g.hand[0].state == Hand::kLoose && g.hand[1].state == Hand::kLoose && g.hand[0].open > 0.5 && g.hand[0].lift < 0.2; }
        CHECK(loose);
        for (int i = 0; i < 60; ++i) g.step(wheelNow, 90, 0.016, busy);
        CHECK(g.hand[0].state == Hand::kHold && g.hand[0].lift == 0 && g.hand[1].lift == 0);
        // the right hand on the stick: the left keeps the wheel and doesn't let go
        run(g, 0, 300, 90, both, jump, lets); lets = 0; run(g, 200, 300, 90, both, jump, lets, true); CHECK(lets == 0 && g.hand[0].state == Hand::kHold);
    }
    {   // the grip: both hands, at any turn of the wheel
        const V back = unit({0, -0.9, 0.4}); const Rim r{{0.03, 0.27, 0.39}, back, back, rimUp(back, {0, 0, 1}), 0.18};
        for (bool left : {true, false}) {
            const double m = left ? 1 : -1; const Quat odd = about({0.3, 0.8, -0.2}, 123);   // the hand bone's own axes are anything
            // palm down, fingers forward: the left thumb is on the right
            const V index = turn(odd, {0.025 * m, 0.095, 0}), middle = turn(odd, {0.003 * m, 0.098, 0}), little = turn(odd, {-0.04 * m, 0.08, 0});
            const Shape h = shapeOf(index, middle, little, left); CHECK(h.ok());
            CHECK(dot(h.palm, turn(odd, {0, 0, -1})) > 0.99);                                  // both palms face down there
            V at; Quat f; holdRim(r, h, 0, 0, at, f);
            const V side{left ? -1.0 : 1.0, 0, 0};
            CHECK(dot(at - r.hub, side) > 0.17 && dot(at - r.hub, back) > 0.03);               // outside the rim, on the driver's side
            CHECK(dot(turn(f, h.palm), side) < -0.7);                                          // the palm faces the hub
            CHECK(dot(turn(f, h.dir), back) < -0.8 && dot(turn(f, h.across), r.up) > 0.8);      // fingers over the rim, thumb up
            const V touch = at + turn(f, h.dir * (h.size * 0.88) + h.palm * 0.030);
            CHECK(std::fabs(len(touch - r.hub) - 0.18) < 1e-9);
            V at2; Quat f2; holdRim(r, h, 90, 0, at2, f2); const V touch2 = at2 + turn(f2, h.dir * (h.size * 0.88) + h.palm * 0.030);
            CHECK(len(touch2 - (r.hub + turn(about(r.axis, 90), touch - r.hub))) < 1e-9);        // it goes round with the rim
            V up3; holdRim(r, h, 0, 1, up3, f2); CHECK(dot(up3 - at, back) > 0.04);
            // fingers: from a wild pose to closed round the rim
            for (int palmBone : {0, 1}) {                                                       // with and without a bone inside the palm
                Finger g; g.q[palmBone] = about({1, 1, 0}, 80); g.q[palmBone + 1] = about({0, 1, 1}, -50);
                if (palmBone) { g.q[0] = about({0.2, 1, 0}, 30); g.at[0] = turn(odd, {0, 0.025, 0}); g.at[1] = turn(wb::cabin::conj(g.q[0]), middle - g.at[0]); }
                else { g.at[0] = middle; g.bones = 3; }
                g.at[palmBone + 1] = {0.045, 0.004, 0}; g.at[palmBone + 2] = {0.028, 0, 0.002};
                g.find(); CHECK(g.knuckle == palmBone); CHECK(len(g.place(g.knuckle) - middle) < 1e-9);
                Quat o[4]; const double bends[3] = {60, 130, 185}; g.curl(h, bends, o); const Quat o0 = o[palmBone], o1 = o[palmBone + 1];
                const Quat w0 = palmBone ? wb::cabin::mul(g.q[0], o0) : o0;
                if (palmBone) CHECK(degreesApart(o[0], g.q[0]) < 1e-6);                         // the bone in the palm stays
                const V d0 = unit(turn(w0, g.at[palmBone + 1])), d1 = unit(turn(wb::cabin::mul(w0, o1), g.at[palmBone + 2]));
                CHECK(std::fabs(dot(d0, h.dir) - 0.5) < 1e-6 && dot(d0, h.palm) > 0.8); CHECK(dot(d1, h.palm) > 0.7 && dot(d1, h.dir) < -0.6);
            }
            V k; Quat kf; holdKnob(h, {0.35, 0.2, 0.2}, {0, 1, 0}, {1, 0, 0}, {0, 0, 1}, k, kf);
            CHECK(dot(turn(kf, h.palm), {0, 0, -1}) > 0.9 && k.z > 0.2 && k.y < 0.2);
            {   // the whole arm on the rim: it touches where it should, the wrist stays natural, nothing jumps
                Limb p; p.root = {0.19 * (left ? -1 : 1), -0.17, 0.45}; p.lower = {0.29, 0, 0}; p.end = {0.265, 0, 0};
                p.q[0] = about({0.2, 1, 0.1}, 70); p.q[1] = about({0, 0.2, 1}, 45); p.q[2] = about({1, 0.1, 0}, 25);
                const V hang{(left ? -1 : 1) * 0.45, -0.05, -0.55}; const V g = rimGrip(h); double roll = 0; Quat before[3]; double jump = 0;
                for (int deg = -65; deg <= 65; ++deg) {
                    V a1, touch; Quat f1, q[3]; holdRim(r, h, deg, 0, a1, f1, &touch); armTo(p, h, touch, g, f1, hang, q, &roll);
                    Limb x = p; for (int i = 0; i < 3; ++i) x.q[i] = q[i];
                    const auto w = x.world(); CHECK(len(w.tip + turn(w.r[2], g) - touch) < 0.002); CHECK(wristBend(p, q, h.dir) < 42); CHECK(degreesApart(w.r[2], f1) < 46);
                    CHECK((w.mid.x - p.root.x) * (left ? -1 : 1) > -0.08);                          // the elbow never crosses the body
                    if (deg > -65) for (int i = 0; i < 3; ++i) jump = std::max(jump, degreesApart(q[i], before[i]));
                    for (int i = 0; i < 3; ++i) before[i] = q[i];
                }
                if (jump > 6) std::printf("jump %.1f\n", jump);
                CHECK(jump < 6);
                Finger t; t.at[0] = turn(odd, {0.02 * m, 0.03, -0.01}); t.at[1] = {0.04, 0, 0}; t.at[2] = {0.035, 0.002, 0}; t.at[3] = {0.03, 0, 0}; t.q[0] = about({1, 0, 1}, 40); t.q[1] = about({0, 1, 0}, -70); t.q[2] = about({0, 0, 1}, 33);
                Quat o[4]; t.over(h, 0, o); const Quat w0 = o[0], w1 = wb::cabin::mul(w0, o[1]), w2 = wb::cabin::mul(w1, o[2]);
                CHECK(dot(unit(turn(w1, t.at[2])), h.across) > 0.65 && dot(unit(turn(w1, t.at[2])), h.palm) > 0.5); CHECK(dot(unit(turn(w2, t.at[3])), h.palm) > 0.75);
                t.over(h, 1, o); CHECK(dot(unit(turn(wb::cabin::mul(o[0], o[1]), t.at[2])), h.palm) < 0.75);
            }
            // the whole arm gets there, at every angle the hands go to
            Limb l; l.parent = about({0.1, 0.2, 1}, 20); l.root = {0.18 * (left ? -1 : 1), -0.02, 0.56}; l.lower = {0.28, 0, 0.004}; l.end = {0.26, 0.003, 0};
            l.q[0] = about({0.2, 1, 0.1}, 70); l.q[1] = about({0, 0.2, 1}, 45); l.q[2] = about({1, 0.1, 0}, 25);
            const V bend = unit(V{0.6 * side.x, -0.15, -0.9});
            Quat before[3]; double most = 0, roll = 0;
            for (double deg = -90; deg <= 90; deg += 3) {
                holdRim(r, h, deg, 0, at, f); Quat q[3]; reach(l, at, &f, q, &bend, &roll); Limb x = l; for (int i = 0; i < 3; ++i) x.q[i] = q[i];
                const auto w = x.world(); CHECK(len(w.tip - at) < 1e-6); CHECK(degreesApart(w.r[2], f) < 0.01); CHECK(w.mid.z < w.tip.z + 0.05 || deg != 0);
                if (deg > -90) for (int i = 0; i < 3; ++i) most = std::max(most, degreesApart(q[i], before[i]));
                for (int i = 0; i < 3; ++i) before[i] = q[i];
            }
            if (most > 14) std::printf("most %.1f\n", most);
            CHECK(most < 14);                                                                   // smooth: no joint flips
        }
    }
    {   // the bones along the forearm: twist grows toward the hand, none is lost at the wrist
        const V axis{1, 0, 0}; const Quat handRest = about({0.1, 1, 0}, 10), rest = about({1, 0.2, 0}, 15);
        const Quat hand = wb::cabin::mul(wb::cabin::mul(about(axis, 80), about({0, 0, 1}, 30)), handRest);
        double before = -1; for (double t : {0.05, 0.3, 0.6, 0.87}) { const double a = rollAbout(wb::cabin::mul(foreHelper(rest, t, hand, handRest, axis), wb::cabin::conj(rest)), axis); CHECK(std::fabs(a - 80 * t) < 0.5 && a > before); before = a; }
        const Quat w = wb::cabin::mul(foreHelper(rest, 1, hand, handRest, axis), wb::cabin::conj(rest)); const double bend = std::acos(turn(w, axis).x) * 57.3; CHECK(bend > 10 && bend < 20);
        CHECK(degreesApart(foreHelper(rest, 0.5, handRest, handRest, axis), rest) < 1e-3);                                  // the skeleton's own pose: nothing moves
        const Quat upRest = about({0, 1, 0}, 20); CHECK(std::fabs(rollAbout(wb::cabin::mul(upperHelper(rest, 0, wb::cabin::mul(upRest, about(axis, 40)), upRest, axis), wb::cabin::conj(rest)), axis) + 40) < 0.5);
        {   // a watch on the game's arm goes with ours
            const Spot bone1{wb::cabin::normalized(wb::cabin::axisAngle(0, 0, 1, 0.7)), {0.1, 0.4, 0.3}}, bone2{wb::cabin::normalized(wb::cabin::axisAngle(1, 0, 0, -1.1)), {0.3, 0.2, 0.5}}, sits{wb::cabin::axisAngle(0, 1, 0, 0.4), {0.02, 0.01, -0.03}};
            Worn x; for (int i = 0; i < 20; ++i) x.see(bone1, on(bone1, sits)); CHECK(x.ok());
            const Spot a = on(bone2, x.local), b = on(bone2, sits); CHECK(len(a.at - b.at) < 1e-9 && degreesApart(a.q, b.q) < 1e-3);
            Worn y; for (int i = 0; i < 40; ++i) y.see(bone1, {sits.q, {0.05 * i, 0, 0}}); CHECK(!y.ok());
        }
        {   // small swings on the road: nobody lets go
            Grip g; const bool busy[2] = {}; int lets = 0;
            for (int i = 0; i < 1200; ++i) { const auto a = g.hand[0].state, b = g.hand[1].state; g.step(75 * std::sin(i / 60.0 * 2.2), 65, 1 / 60.0, busy);
                lets += (a == Hand::kHold && g.hand[0].state == Hand::kMove) + (b == Hand::kHold && g.hand[1].state == Hand::kMove); }
            std::printf("lets %d\n", lets); CHECK(lets <= 4);
        }
        {   // paddles: up is the right hand, down the left, one pull each; neutral on the way is no shift
            Paddles p; p.step(1, true, 0.01); CHECK(p.out(0, 0) == 0 && p.out(1, 0) == 0);
            auto most = [&](int gear, int h) { double m = 0; for (int i = 0; i < 60; ++i) { p.step(gear, true, 0.01); m = std::max(m, p.out(h, 0)); CHECK(p.out(h, 2) == 0); } return m; };
            CHECK(most(2, 1) > 0.9 && p.out(1, 0) == 0); CHECK(most(3, 0) == 0); CHECK(most(2, 0) > 0.9);
            CHECK(most(-1, 0) == 0 && most(2, 0) == 0); p.step(3, false, 0.01); CHECK(p.out(1, 0) == 0);
        }
        for (int f = 0; f < 4; ++f) { double a[3], b[3]; fingerBends(f, 0, 0, a); fingerBends(f, 1, 0, b); CHECK(a[0] < a[1] && a[1] < a[2] && b[2] < a[2] - 80); }
    }
    {   // racing hands: on the wheel whatever it does, and no arm in the way of the other
        Grip g; const bool none[2] = {false, false}; for (int i = 0; i < 300; ++i) g.step(i * 1.5, 65, 0.016, none);
        double w = 400, jump = 0; for (int i = 0; i < 900; ++i) { const double was = g.hand[0].angle, before1 = w; w = wb::cabin::raceTurn(450 * std::sin(i / 60.0 * 5)); g.fixed(w, 0.016); if (i > 60) jump = std::max(jump, std::fabs(g.hand[0].angle - was) - std::fabs(w - before1));
            for (const Hand& h : g.hand) CHECK(h.state == Hand::kHold && (i < 60 || (std::fabs(h.angle - w) < 0.1 && h.lift == 0 && h.open == 0))); }
        CHECK(jump < 0.2);
        for (double d = -900; d < 900; d += 0.5) { const double a = wb::cabin::raceTurn(d), b = wb::cabin::raceTurn(d + 0.5); CHECK(b > a && b - a <= 0.5 + 1e-9 && std::fabs(a) < 140); if (std::fabs(d) <= 100) CHECK(a == d); }
        const V back = unit({0, -0.9, 0.4}); const Rim r{{0.0, 0.27, 0.39}, back, back, rimUp(back, {0, 0, 1}), 0.18};
        for (double deg = -138; deg <= 138; deg += 6) {
            V e[2], t[2]; for (bool left : {true, false}) {
                const double m = left ? 1 : -1; const Quat odd = about({0.3, 0.8, -0.2}, 123); const Shape h = shapeOf(turn(odd, {0.025 * m, 0.095, 0}), turn(odd, {0.003 * m, 0.098, 0}), turn(odd, {-0.04 * m, 0.08, 0}), left);
                Limb p; p.root = {-0.19 * m, -0.17, 0.45}; p.lower = {0.29, 0, 0}; p.end = {0.265, 0, 0}; p.q[0] = about({0.2, 1, 0.1}, 70); p.q[1] = about({0, 0.2, 1}, 45); p.q[2] = about({1, 0.1, 0}, 25);
                V a1, touch; Quat f1, q[3]; double roll = 0; holdRim(r, h, deg, 0, a1, f1, &touch); const V tube = cross(r.axis, touch - r.hub); armTo(p, h, touch, rimGrip(h), f1, {-0.45 * m, -0.05, -0.55}, q, &roll, &tube);
                Limb x = p; for (int i = 0; i < 3; ++i) x.q[i] = q[i]; const auto k = x.world(); CHECK(len(k.tip + turn(k.r[2], rimGrip(h)) - touch) < 0.002); CHECK(wristBend(p, q, h.dir) < 46); e[left] = k.mid; t[left] = k.tip;
            }
            double apart = 9; for (int i = 0; i <= 20; ++i) for (int j = 0; j <= 20; ++j) apart = std::min(apart, len(e[0] + (t[0] - e[0]) * (i / 20.0) - e[1] - (t[1] - e[1]) * (j / 20.0))); CHECK(apart > 0.11);
        }
    }
    {   // a move: the fingers are open before the hand is far, and closed only when it is there
        Grip g; const bool none[2] = {false, false}; double w = 0; for (int i = 0; i < 20; ++i) g.step(w, 65, 0.01, none);
        bool saw = false; for (int i = 0; i < 400; ++i) { w += 1.8; g.step(w, 65, 0.01, none); const Hand& h = g.hand[0]; if (h.state == Hand::kMove) { const double way = std::fabs(h.angle - h.from) / std::fabs(h.to - h.from); if (way > 0.1 && way < 0.9) { saw = true; CHECK(h.open > 0.5 && h.lift > 0.25); } } }
        CHECK(saw);
    }
    {   // the feet
        Feet f; for (int i = 0; i < 30; ++i) f.step(1, 0, 0, 0.016); CHECK(f.right.move.x == 0 && f.right.pitch > 12);
        for (int i = 0; i < 30; ++i) f.step(0, 0.8, 1, 0.016);
        CHECK(f.right.move.x < -0.10 && f.right.pitch > 9 && f.left.move.y > 0.07);
        for (int i = 0; i < 30; ++i) f.step(0, 0, 0, 0.016);
        CHECK(std::fabs(f.right.move.x) < 1e-9 && std::fabs(f.right.pitch) < 1e-9 && len(f.left.move) < 1e-9);
    }
    if (!columnStraight({0.0008, 0.9031, -0.4295}, {1, 0, 0}) || !columnStraight({0.0400, 0.9992, -0.0043}, {1, 0, 0}) ||
        columnStraight({0.0858, 0.9632, -0.2548}, {1, -0.0036, -0.0018})) { std::puts("FAIL column straight"); ++fails; }   // (the last: the Futo, saved while it was tilted)
    if (!fails) std::puts("ok driver pose");
    return fails != 0;
}
