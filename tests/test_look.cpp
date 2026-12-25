#include "../src/LookAround.h"
#include "../src/Camera.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
using namespace wb::look;
int main() {
    for (unsigned long c : {0xFFFFFFFFul, 0xFFFFul}) CHECK(!fromHat(c).any() && !hatUp(c));
    CHECK(hatUp(0) && !fromHat(0).any());                                  // up: a press, no look
    CHECK(fromHat(9000).side == -1 && !fromHat(9000).back);
    CHECK(fromHat(27000).side == 1 && !fromHat(27000).back);
    CHECK(fromHat(18000).back && fromHat(18000).side == 0);
    CHECK(fromHat(13500).back && fromHat(13500).side == -1);               // over the right shoulder
    CHECK(fromHat(22500).back && fromHat(22500).side == 1);
    CHECK(fromHat(4500).side == -1 && !hatUp(4500) && fromHat(31500).side == 1 && !hatUp(31500));
    CHECK(target({1, false}, 70, 0) == 70 && target({-1, false}, 70, 0) == -70 && target({}, 70, 40) == 0);
    CHECK(target({0, true}, 70, 0) == 180 && target({0, true}, 70, -70) == -180 && target({-1, true}, 70, 0) == -135);
    double v = 0;                                                          // smooth, no overshoot, all the way back
    for (int i = 0; i < 40; ++i) { const double n = ease(v, 70, 0.02); CHECK(n >= v && n <= 70); v = n; }
    CHECK(v == 70);
    for (int i = 0; i < 40; ++i) v = ease(v, 0, 0.02);
    CHECK(v == 0 && ease(5, 70, 0) == 5);
    // The game's own view: a camera that turns at the stick's speed (either way
    // round, with a dead zone and a few frames of delay) is held at the aim.
    for (int dir : {1, -1}) for (double dt : {1 / 60.0, 1 / 30.0}) {
        wb::cam::AxisHold hold; double yaw = 0, late[3] = {0, 0, 0};
        auto run = [&](double to, double secs) {
            for (double t = 0; t < secs; t += dt) {
                const double out = hold.step(-(to - yaw), dt, 2.0, 0.22, 30.0);
                const double s = late[2]; late[2] = late[1]; late[1] = late[0]; late[0] = out;
                if (std::fabs(s) > 0.2) yaw += -dir * s * 180.0 * dt;
            }
        };
        run(70, 3); CHECK(std::fabs(yaw - 70) < 12);
        run(-70, 3); CHECK(std::fabs(yaw + 70) < 12);
        run(0, 2); CHECK(std::fabs(yaw) < 12);
    }
    std::puts("look around: D-pad, angles, easing, game view hold: all passed");
}
