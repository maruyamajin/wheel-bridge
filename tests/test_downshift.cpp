#include "Downshift.h"

#include <cstdio>
#include <cstdlib>

#define CHECK(c) do { if (!(c)) { std::printf("Failed line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

int main() {
    const float ratios[] = {-3, 3, 2, 1.5f, 1, .8f};
    wb::HDownshift guard;
    auto fromFourth = [&](int target, bool coupled, double speed, double engine) {
        return guard.refuse(1, 4, 4, target, coupled, ratios, speed, engine, 760, 1.15);
    };
    // 4 -> 2 would produce 1200 rad/s, over the 874 rad/s limit.
    CHECK(fromFourth(2, true, 30, 600));
    for (int i = 0; i < 30; ++i) CHECK(fromFourth(2, false, 30, 100));
    CHECK(fromFourth(2, false, 22, 100));
    CHECK(!fromFourth(2, false, 21, 100));
    // Blipping the throttle with the clutch open does not change road RPM.
    CHECK(!fromFourth(2, false, 21, 740));
    CHECK(!fromFourth(2, false, 0, 740));
    // Neutral first, another selection, a cancellation and a new target.
    CHECK(!fromFourth(-1, true, 30, 600));
    CHECK(!fromFourth(-1, false, 30, 100));
    CHECK(fromFourth(2, false, 30, 100));
    CHECK(!fromFourth(4, false, 30, 100));
    CHECK(!fromFourth(5, false, 30, 100));
    CHECK(!fromFourth(3, false, 26, 100));
    CHECK(fromFourth(2, false, 26, 100));
    // A different car must not inherit a previous car's refusal. The first
    // available high-RPM observation can also be made with the clutch down.
    CHECK(!guard.refuse(2, 4, 4, 2, false, ratios, 30, 100, 760, 1.15));
    CHECK(guard.refuse(2, 4, 4, 2, false, ratios, 30, 600, 760, 1.15));
    CHECK(guard.refuse(2, 4, 4, 2, false, ratios, 30, 0, 760, 1.15));
    CHECK(!guard.refuse(2, 4, 4, 2, false, ratios, 30, 0, 760, 1.60));
    // Invalid telemetry preserves existing fail-open behavior.
    CHECK(!guard.refuse(2, 4, 4, 2, true, nullptr, 30, 600, 760, 1.15));
    CHECK(!guard.refuse(2, 4, 4, 2, true, ratios, 30, 600, 0, 1.15));
    CHECK(!guard.refuse(3, 4, 4, 1, false, ratios, 0, 740, 760, 1.15));
    std::puts("H-pattern downshift tests passed");
}
