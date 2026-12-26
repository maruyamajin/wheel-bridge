// GyroSteer.h: a controller tilted in every pose, with noisy sensors.
#undef NDEBUG
#include "GyroSteer.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace wb::gyro;
static double noise() { return (std::rand() % 2001 - 1000) / 1000.0; }
int main() {
    const double D = 3.14159265358979 / 180;
    for (double pose : {0.0, 40.0, 85.0}) for (double sign : {1.0, -1.0}) {
        // The axis it is turned about: level, pointing at the player. Up in the
        // controller: pose = how far it stands up; lean = the wheel's angle.
        Lean L; double t = 0, worst = 0, lean = 0, out = 0; const double dt = 0.004;
        auto up = [&](double a) { return Vec{-std::sin(a * D), std::cos(a * D) * std::cos(pose * D), -std::cos(a * D) * std::sin(pose * D)}; };
        for (int i = 0; i < 10000; ++i, t += dt) {
            const double next = t < 1 ? 0 : 50 * std::sin((t - 1) * 2.2);
            const double rate = (next - lean) / dt; lean = next;
            // Turning right (clockwise for the player) about the axis toward the player is negative about it.
            const Vec axis{0, std::sin(pose * D), std::cos(pose * D)};
            Sample s; s.pull = up(lean); s.pull.x += noise() * 0.03; s.pull.y += noise() * 0.03; s.pull.z += noise() * 0.03;
            s.turn = {sign * axis.x * -rate + 1.5 + noise(), sign * axis.y * -rate - 1 + noise(), sign * axis.z * -rate + 0.5 + noise()};
            out = L.step(s, dt);
            if (t > 6) worst = std::max(worst, std::fabs(out - lean));
        }
        if (worst > 6) { std::printf("pose %.0f sign %.0f: off by %.1f\n", pose, sign, worst); return 1; }
        for (int i = 0; i < 1500; ++i) { Sample s; s.pull = up(0); s.turn = {1.5, -1, 0.5}; out = L.step(s, dt); }   // held level: no drift
        assert(std::fabs(out) < 0.5);
    }
    { Lean L; Sample s; s.pull = {-std::sin(30 * D), std::cos(30 * D), 0}; double a = 0; for (int i = 0; i < 100; ++i) a = L.step(s, .004); assert(std::fabs(a - 30) < .5);
      s.pull = {}; for (int i = 0; i < 1000; ++i) a = L.step(s, .004); assert(std::isfinite(a) && std::fabs(a - 30) < .5); s.pull = {9, 9, 9}; a = L.step(s, 1e9); assert(std::isfinite(a)); }
    assert(steer(0, 35, false) == 0 && steer(1, 35, false) == 0 && steer(35, 35, false) == 1 && steer(-90, 35, false) == -1 && steer(20, 35, true) < 0 && steer(20, 35, false) > .3 && steer(20, 35, false) < .6);
    assert(join(.5, .05) == .5 && join(.8, .8) == 1 && join(.5, -.5) == 0);
    uint8_t r[78] = {1}; r[16] = 0; r[17] = 0x40; r[22] = 0; r[23] = 0x20; Sample s;
    assert(parse(r, 64, s) && std::fabs(s.turn.x - 1000) < 1 && s.pull.x == 1); assert(!parse(r, 10, s)); r[0] = 0x31; r[17] = 0; r[18] = 0xC0; assert(parse(r, 78, s) && s.turn.x < -999); assert(!parse(r, 64, s));
    std::puts("gyro steering ok");
}
