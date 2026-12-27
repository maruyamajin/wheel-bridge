// QuickShift.h against a gearbox that shifts like the game's (recorded).
#include "QuickShift.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#define CHECK(c) do { if (!(c)) { std::printf("Failed line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

struct Box {
    int engaged = 1, wanted = 1; float timer = 0, clutch = 1, target = 1, wait = 0.35f;
    void update(int hold, float dt) {
        if (hold != wanted) { wanted = hold; if (wanted != engaged) target = 0; }
        if (engaged != wanted) {
            clutch = std::max(0.0f, clutch - dt / 0.05f);
            if (clutch <= 0) { timer += dt; if (timer >= wait) { engaged = wanted; timer = 0; target = 1; } }
        } else clutch = std::min(1.0f, clutch + dt / 0.1f);
    }
};
// ms until the new gear is in, and until it pulls
static void shift(bool quick, bool pedal, float wait, int& in, int& pulls) {
    Box b; b.wait = wait; in = pulls = -1; const float dt = 1 / 140.0f;
    for (int i = 0; i < 300 && pulls < 0; ++i) {
        if (quick) wb::quickShift(b.engaged, b.wanted, b.timer, b.clutch, b.target, pedal);
        b.update(2, dt);
        const int ms = int((i + 1) * dt * 1000);
        if (in < 0 && b.engaged == 2) in = ms;
        if (b.engaged == 2 && b.clutch >= 1) pulls = ms;
    }
}
int main() {
    int in, pulls;
    shift(false, false, 0.35f, in, pulls); std::printf("the game's own: in %d ms, pulls %d ms\n", in, pulls); CHECK(in > 350 && pulls > 450);
    shift(true, false, 0.35f, in, pulls); std::printf("quick: in %d ms, pulls %d ms\n", in, pulls); CHECK(in <= 80 && pulls <= 190);
    shift(true, true, 0.35f, in, pulls); std::printf("quick, clutch pedal down: in %d ms, ready %d ms\n", in, pulls); CHECK(in <= 25 && pulls <= 35);
    // Nothing to shift: nothing written. Fields that aren't what we know: hands off.
    float t = 0, c = 1; CHECK(!wb::quickShift(2, 2, t, c, 1, false) && t == 0 && c == 1);
    c = 0.4f; CHECK(!wb::quickShift(2, 2, t, c, 1, false) && c == 0.4f);
    t = NAN; CHECK(!wb::quickShift(1, 2, t, c, 0, true) && c == 0.4f);
    t = -5; CHECK(!wb::quickShift(1, 2, t, c, 0, true) && t == -5);
    t = 0; c = 12; CHECK(!wb::quickShift(1, 2, t, c, 0, true) && t == 0 && c == 12);
    c = 1; CHECK(!wb::quickShift(1, 2, t, c, 0.5f, true) && t == 0);
    std::puts("quick shift tests passed");
}
