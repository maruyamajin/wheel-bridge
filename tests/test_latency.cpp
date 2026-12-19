#include "Latency.h"
#include <cstdio>

#define CHECK(c) do { if (!(c)) { std::printf("Failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main() {
    wb::LatencyPress press;
    // Fast ramp with several samples in the 3-10% interval.
    CHECK(!press.crossedTen(0, 0));
    CHECK(!press.crossedTen(500, 0.05));
    CHECK(!press.crossedTen(502, 0.09));
    CHECK(press.crossedTen(504, 0.20));
    CHECK(!press.crossedTen(508, 0.60));
    // A clean step and the 300 ms boundary.
    CHECK(!press.crossedTen(600, 0.02));
    CHECK(press.crossedTen(900, 0.65));
    // A 299 ms rest cannot become 300 ms by moving slowly to 10%.
    CHECK(!press.crossedTen(1000, 0));
    CHECK(!press.crossedTen(1299, 0.04));
    CHECK(!press.crossedTen(1310, 0.12));
    // A staged pre-load and a reset during the ramp both disarm.
    CHECK(!press.crossedTen(1400, 0));
    CHECK(!press.crossedTen(1750, 0.05));
    CHECK(!press.crossedTen(1901, 0.90));
    CHECK(!press.crossedTen(2000, 0));
    CHECK(!press.crossedTen(2400, 0.07));
    press = {};
    CHECK(!press.crossedTen(2410, 0.55));
    CHECK(!press.crossedTen(2500, 0));
    CHECK(!press.crossedTen(2900, NAN));
    CHECK(!press.crossedTen(2904, 0.6));
    CHECK(wb::canTimeThrottle(1, 0, true, false));
    CHECK(!wb::canTimeThrottle(0, 0.9, true, false)); // brake on RT in reverse
    CHECK(!wb::canTimeThrottle(0, 0, true, false));
    CHECK(!wb::canTimeThrottle(-1, 0, true, false));
    CHECK(!wb::canTimeThrottle(1, 0.3, true, false));
    CHECK(!wb::canTimeThrottle(1, 0, false, false));
    CHECK(!wb::canTimeThrottle(1, 0, true, true));
    CHECK(wb::validLatency(2.1, 4.5));
    CHECK(!wb::validLatency(-1, 3));
    CHECK(!wb::validLatency(3, -1));
    CHECK(!wb::validLatency(4, 500));
    CHECK(!wb::validLatency(NAN, 3));
    std::puts("Latency tests passed.");
}
