#include "Ignition.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

#define CHECK(c) do { if (!(c)) { std::printf("Failed line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

int main() {
    using A = wb::EngineAction;
    wb::Ignition car;
    auto sample = [&](uint64_t t, float revs, bool press = false, bool held = false) {
        return car.tick(t, t, revs, true, false, press, held);
    };
    // 03:20:21.314 seated at idle, then a key event at 03:20:22.586.
    car.enter(1000, true);
    CHECK(sample(1100, 105) == A::None && !car.blockPedal(1100, true, true, false));
    CHECK(sample(2272, 105, true, true) == A::HoldToStop);
    CHECK(sample(2350, 105) == A::None);
    CHECK(sample(3200, 105) == A::None && !car.off);
    CHECK(sample(3300, 105, true, true) == A::Stop);
    CHECK(sample(3400, 105) == A::None && car.off);
    CHECK(sample(3600, 0, true, true) == A::Start);
    CHECK(sample(4200, 105, true, true) == A::None);
    // Same car or different car, don't carry over crank or stop timers.
    car.enter(4300);
    CHECK(sample(4400, 105, true, true) == A::HoldToStop);
    CHECK(sample(4899, 105, false, true) == A::None);
    CHECK(sample(4900, 105, false, true) == A::Stop);
    CHECK(sample(5000, 0, false, true) == A::None);
    car.enter(5100, true);
    CHECK(sample(5200, 0) == A::None);
    CHECK(sample(5400, 0) == A::None && car.off);
    CHECK(car.blockPedal(5400, true, true, false));
    CHECK(!car.blockPedal(5400, false, true, false));
    CHECK(sample(5600, 105) == A::None && !car.off && !car.blockPedal(5600, true, true, false));
    CHECK(sample(6000, 0) == A::None && !car.off);
    CHECK(car.tick(8000, 8000, 105, true, false, true, true, true) == A::HoldToStop);
    CHECK(sample(8050, 105) == A::None);
    CHECK(sample(8600, 105) == A::None);

    // Key held through entry, menu, reconnect, and accessory remap.
    wb::EngineKey key;
    CHECK(!key.sample(0, 35, true, true));
    CHECK(!key.sample(1, 35, true, true));
    CHECK(!key.sample(1, 35, false, false));
    CHECK(key.sample(1, 35, true, true));
    CHECK(!key.sample(2, 35, true, true));
    CHECK(!key.sample(2, 35, false, false));
    CHECK(!key.sample(2, 68, true, true));
    CHECK(!key.sample(2, 68, false, false));
    CHECK(key.sample(2, 68, true, true));
    CHECK(!key.sample(0, 68, false, false));
    CHECK(!key.sample(2, 68, true, true));

    // Stale samples and missing RPM. Repeated reads of one zero don't count.
    car.enter(1000);
    CHECK(car.tick(1010, 900, 105, true, false, false, false) == A::None && !car.runningSeen);
    CHECK(sample(1100, 0) == A::None);
    CHECK(car.tick(1300, 1100, 0, true, false, false, false) == A::None && !car.off);
    CHECK(sample(1320, 0) == A::None && car.off);
    CHECK(car.tick(2400, 0, 0, true, false, false, false) == A::None);
    CHECK(!car.blockPedal(2400, true, true, false));
    CHECK(car.tick(2500, 0, 0, true, false, true, true) == A::Start);
    CHECK(car.tick(4500, 0, 0, true, false, true, true) == A::HoldToStop);
    CHECK(car.tick(5000, 0, 0, true, false, false, true) == A::Stop);
    CHECK(car.tick(6000, 0, 0, true, true, true, true) == A::Start);
    car.enter(1000);
    CHECK(sample(1100, 0) == A::None && sample(1270, 0) == A::None);
    CHECK(sample(1300, 0, true, true) == A::Start && !car.blockPedal(1300, true, true, false));
    CHECK(sample(1400, 0, true, true) == A::None);
    CHECK(sample(1510, 105) == A::None && !car.off);

    int frames = 0;
    for (int dt : {8, 16, 33, 100}) for (int pattern = 0; pattern < 256; ++pattern) {
        car.enter(1000, pattern & 1);
        for (int t = 0; t < 4000; t += dt) {
            const int phase = (pattern >> ((t / 200) % 8)) & 3;
            const uint64_t now = 1000 + t;
            const float radS = phase == 0 ? 105.f : phase == 1 ? 0.f : NAN;
            CHECK(car.tick(now, phase == 3 ? 0 : now, radS, t % 7 != 0, false, false, true) == A::None);
            ++frames;
        }
    }
    std::printf("Ignition tests passed, %d frames with no unsolicited engine command.\n", frames);
}
