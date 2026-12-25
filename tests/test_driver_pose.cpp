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
            CHECK(std::fabs(g.hand[k].angle) <= limit + 0.01 && g.hand[k].lift >= 0 && g.hand[k].lift <= 1);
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
        run(g, 430, 350, 90, both, jump, lets); CHECK(lets >= 3 && lets <= 12); CHECK(!both); CHECK(jump < 900);
        CHECK(g.hand[0].state == Hand::kHold && g.hand[1].state == Hand::kHold);
        lets = 0; run(g, 0, 350, 90, both, jump, lets); CHECK(lets >= 3 && !both);
        CHECK(std::fabs(g.hand[0].angle) < 21 && std::fabs(g.hand[1].angle) < 21);         // home again
        // the wheel spins by itself: both let go, then take hold
        lets = 0; const bool busy[2] = {false, false}; bool loose = false;
        for (int i = 0; i < 25; ++i) { wheelNow += 1100 * 0.016; g.step(wheelNow, 90, 0.016, busy); loose |= g.hand[0].state == Hand::kLoose && g.hand[1].state == Hand::kLoose && g.hand[0].lift > 0.9; }
        CHECK(loose);
        for (int i = 0; i < 60; ++i) g.step(wheelNow, 90, 0.016, busy);
        CHECK(g.hand[0].state == Hand::kHold && g.hand[0].lift == 0 && g.hand[1].lift == 0);
        // the right hand on the stick: the left keeps the wheel and doesn't let go
        run(g, 0, 300, 90, both, jump, lets); lets = 0; run(g, 200, 300, 90, both, jump, lets, true); CHECK(lets == 0 && g.hand[0].state == Hand::kHold);
    }
    {   // a hand's place on the rim, and a hand that isn't on it
        const Rim r{{-0.37, 0.35, 0.55}, unit({0, -0.9, 0.4}), unit({0, -0.9, 0.4})}; const V rest{-0.55, 0.33, 0.57};
        V at; Quat f; onRim(r, rest, {}, 0, 0, at, f); CHECK(len(at - rest) < 1e-9); CHECK(nearRim(r, rest));
        onRim(r, rest, {}, 180, 0, at, f); CHECK(std::fabs(len(at - r.hub) - len(rest - r.hub)) < 1e-9 && at.x > -0.25);
        onRim(r, rest, {}, 40, 1, at, f); CHECK(dot(at - r.hub, r.back) > dot(rest - r.hub, r.back) + 0.03);
        CHECK(!nearRim(r, {-0.37, -0.1, 0.4})); CHECK(!nearRim(r, {0.0, 0.2, 0.3}));
    }
    {   // the feet
        Feet f; for (int i = 0; i < 30; ++i) f.step(1, 0, 0, 0.016); CHECK(f.right.move.x == 0 && f.right.pitch > 12);
        for (int i = 0; i < 30; ++i) f.step(0, 0.8, 1, 0.016);
        CHECK(f.right.move.x < -0.10 && f.right.pitch > 9 && f.left.move.y > 0.07);
        for (int i = 0; i < 30; ++i) f.step(0, 0, 0, 0.016);
        CHECK(std::fabs(f.right.move.x) < 1e-9 && std::fabs(f.right.pitch) < 1e-9 && len(f.left.move) < 1e-9);
    }
    if (!fails) std::puts("ok driver pose");
    return fails != 0;
}
