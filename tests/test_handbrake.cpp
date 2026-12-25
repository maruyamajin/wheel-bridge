#include "Handbrake.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(c) do { if (!(c)) { std::printf("Failed line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

int main() {
    using Brake = wb::Handbrake<8>;
    Brake::Rests rests;
    Brake slots[2];
    const Brake::Device a{1}, b{2};
    constexpr double span = 65535;
    // New hardware keeps its original behavior, including inverted axes.
    slots[0].connect(rests, a, {0, 65535});
    CHECK(!slots[0].sample(0, 0, span, 30, 100).active);
    CHECK(slots[0].sample(0, 65535, span, 30, 101).active);
    CHECK(slots[0].sample(1, 0, span, 30, 102).active);
    // Same accessory reconnects in another slot with both axes displaced.
    slots[1].connect(rests, a, {65535, 0});
    CHECK(slots[1].sample(0, 65535, span, 30, 500).percent == 100);
    CHECK(!slots[1].sample(0, 65535, span, 30, 600).active);
    CHECK(!slots[1].sample(1, 0, span, 30, 600).active);
    // A brief return to rest cannot rearm the handbrake.
    CHECK(!slots[1].sample(0, 0, span, 30, 610).active);
    CHECK(!slots[1].sample(0, 65535, span, 30, 620).active);
    CHECK(!slots[1].sample(0, 0, span, 30, 690).active);
    CHECK(!slots[1].sample(0, 65535, span, 30, 700).active);
    // Small rest-position noise is acceptable. Next pull works normally.
    CHECK(!slots[1].sample(0, 800, span, 5, 730).active);
    CHECK(!slots[1].sample(0, 500, span, 5, 790).active);
    CHECK(slots[1].sample(0, 3400, span, 5, 810).active);
    CHECK(!slots[1].sample(0, 3400, span, 30, 811).active);
    CHECK(!slots[1].sample(1, 0, span, 30, 812).active);
    CHECK(!slots[1].sample(1, 65535, span, 30, 820).active);
    CHECK(!slots[1].sample(1, 65535, span, 30, 880).active);
    CHECK(slots[1].sample(1, 0, span, 30, 900).active);
    // Another instance in the same slot has a different rest position.
    slots[1].connect(rests, b, {65535});
    CHECK(!slots[1].sample(0, 65535, span, 30, 920).active);
    CHECK(slots[1].sample(0, 0, span, 30, 940).active);
    CHECK(rests.size() == 2);
    slots[0].connect(rests, {}, {0});
    slots[0].connect(rests, {}, {65535});
    CHECK(slots[0].sample(0, 65535, span, 30, 960).percent == 0);
    CHECK(rests.size() == 2);
    {   // A lever that sends nothing until it moves (issue #11): the middle is not a pull.
        const Brake::Device c{3}, d{4}, e{5};
        slots[0].connect(rests, c, {32768});
        CHECK(!slots[0].sample(0, 32768, span, 50, 1000).active && slots[0].sample(0, 32768, span, 50, 5000).percent == 0);
        CHECK(!slots[0].sample(0, 900, span, 50, 5010).active);
        CHECK(slots[0].sample(0, 60000, span, 50, 5020).active);
        CHECK(!slots[0].sample(0, 0, span, 50, 5100).active && slots[0].sample(0, 0, span, 50, 5100).percent == 0);
        CHECK(slots[0].sample(0, 40000, span, 50, 5200).active);
        CHECK(slots[0].sample(0, 32768, span, 50, 5210).active);   // a real middle, once it reports
        slots[1].connect(rests, c, {32768});                       // plugged in again: still silent
        CHECK(!slots[1].sample(0, 32768, span, 5, 6000).active);
        CHECK(!slots[1].sample(0, 0, span, 50, 6010).active && !slots[1].sample(0, 0, span, 50, 6080).active);
        CHECK(slots[1].sample(0, 60000, span, 50, 6100).active);
        slots[0].connect(rests, d, {32767});                       // the same, reversed
        CHECK(!slots[0].sample(0, 65000, span, 50, 7000).active && slots[0].sample(0, 5000, span, 50, 7010).active);
        slots[0].connect(rests, e, {32767});                       // an axis that does rest in the middle
        CHECK(!slots[0].sample(0, 33500, span, 30, 8000).active && slots[0].sample(0, 60000, span, 30, 8010).active);
        CHECK(!slots[0].sample(0, 32767, span, 30, 8020).active);
    }
    std::puts("Handbrake reconnect tests passed.");
}
