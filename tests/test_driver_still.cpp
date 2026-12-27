#include "DriverStill.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <cstring>
#include <initializer_list>
#define CHECK(c) do { if (!(c)) { std::printf("Failed line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)
using namespace wb::still;
int main() {
    auto body = std::make_unique<Body>();
    const uintptr_t at[] = {0x10000, 0x90000}; const uint32_t n[] = {30, 5};
    // One pass of the game's animation: a slow sway by `a`.
    auto pass = [&](double a, float (&last)[12]) {
        for (int p = 0; p < 2; ++p) for (uint32_t i = 0; i < n[p]; ++i) {
            float o[12] = {float(std::sin(a / 2)), 0, 0, float(std::cos(a / 2)), 0.1f * i, float(0.01 * a), 0, 7, 1, 1, 1, 9};
            body->bone(at[p] + i * 0x50, o);
            if (p == 1 && i == 3) std::memcpy(last, o, sizeof(o));
        }
    };
    float o[12];
    pass(0.3, o); CHECK(!body->on() && std::fabs(o[0] - std::sin(0.15)) < 1e-6);        // off: untouched
    body->begin(at, n, 2); CHECK(body->on() && body->same(at, n, 2) && !body->take());    // nothing seen yet
    pass(0.10, o); CHECK(!body->take());
    pass(0.40, o); CHECK(!body->take());                                                  // it moves: not kept
    pass(0.41, o); CHECK(body->take() && body->have() && !body->holding());
    CHECK(std::fabs(o[0] - std::sin(0.205)) < 1e-6);                                       // only watched so far
    body->hold(true); CHECK(body->holding());
    for (double a : {0.0, 1.0, 2.5, -1.0}) {                                               // whatever the game plays
        pass(a, o); CHECK(std::fabs(o[0] - std::sin(0.205)) < 1e-6 && std::fabs(o[5] - 0.0041) < 1e-6 && o[8] == 1 && o[7] == 7 && o[11] == 9);
    }
    float x[12] = {5}; body->bone(0x10000 + 30 * 0x50, x); body->bone(0x10008, x); body->bone(0, x); CHECK(x[0] == 5);   // not a bone of ours
    body->hold(false); pass(1.0, o); CHECK(std::fabs(o[0] - std::sin(0.5)) < 1e-6);         // the phone: the game's own again
    body->hold(true); pass(1.0, o); CHECK(std::fabs(o[0] - std::sin(0.205)) < 1e-6);
    // Out and in again: the pose kept before, at once; other clothes: not.
    body->clear(); body->begin(at, n, 2); CHECK(!body->have() && body->resume()); body->hold(true); pass(2.0, o); CHECK(std::fabs(o[0] - std::sin(0.205)) < 1e-6);
    { const uint32_t other[] = {30, 6}; body->begin(at, other, 2); CHECK(!body->resume()); }
    // Another car: starts over. Broken numbers are never kept.
    body->begin(at, n, 1); CHECK(!body->have() && !body->holding() && !body->same(at, n, 2));
    for (int k = 0; k < 3; ++k) { for (uint32_t i = 0; i < 30; ++i) { float v[12] = {i == 4 ? NAN : 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1}; body->bone(at[0] + i * 0x50, v); } }
    body->take(); CHECK(body->take()); body->hold(true);
    float v[12] = {1, 0, 0, 0}; body->bone(at[0] + 4 * 0x50, v); CHECK(v[0] == 1);           // that one stays the game's
    body->clear(); CHECK(!body->on());

    const Point hub{0, 0.31, 0.38};
    CHECK(handsOnWheel(hub, {-0.19, 0.22, 0.42}, {0.19, 0.22, 0.42}));
    CHECK(!handsOnWheel(hub, {-0.55, 0.25, 0.45}, {0.19, 0.22, 0.42}));                    // arm on the window
    CHECK(!handsOnWheel(hub, {-0.19, 0.22, 0.42}, {0.30, 0.15, 0.10}));                    // on the stick
    CHECK(!handsOnWheel(hub, {0.10, 0.22, 0.52}, {0.19, 0.22, 0.30}));                     // turned over
    std::puts("driver still tests passed");
}
