// RevMatch.h: a gear without the clutch, with the engine the game has
// (measured in drives: free it falls 2500 rpm/s and rises 8000 rpm/s).
#include "RevMatch.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(c) do { if (!(c)) { std::printf("Failed line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

constexpr double kRpm = 0.10471975512, kTop = 7160 * kRpm, kAxle = 11.0;   // kAxle: rad/s per m/s at ratio 1
const double ratio[] = {-3.2, 3.3, 1.9, 1.35, 1.0, 0.8};
double road(int g, double v) { return kAxle * ratio[g] * v; }

int main() {
    uint64_t t = 1000;
    wb::RevMatch m;
    // Nothing known yet, or another car: the clutch is needed.
    CHECK(!m.fits(1, ratio[3], 20, road(3, 20), kTop));
    // Learned from a launch with the tyres spinning, then normal driving.
    auto drive = [&](uint32_t s, int g, double v, double spin, double seconds) {
        for (double x = 0; x < seconds; x += 0.016, t += 16) m.learn(s, t, ratio[g], v, road(g, v) * spin, kTop);
    };
    drive(1, 1, 7, 2.0, 1.5);
    drive(1, 2, 18, 1.0, 4);
    CHECK(std::fabs(m.needed(1, ratio[2], 18) / road(2, 18) - 1) < 0.03);
    CHECK(!m.fits(2, ratio[3], 18, road(3, 18), kTop));
    // Ten seconds of wheelspin or drifting barely move it.
    drive(1, 2, 14, 1.6, 10);
    CHECK(m.needed(1, ratio[2], 18) / road(2, 18) < 1.25);
    drive(1, 2, 18, 1.0, 2);
    CHECK(std::fabs(m.needed(1, ratio[2], 18) / road(2, 18) - 1) < 0.03);

    // Upshift 2 -> 3 at 5500 rpm, throttle lifted: not at once, in after the
    // revs fell, and there is time to hit it.
    const double v = 5500 * kRpm / kAxle / ratio[2];
    int firstAt = -1, last = -1;
    for (int ms = 0; ms < 2000; ms += 10)
        if (m.fits(1, ratio[3], v, (5500 - 2.5 * ms) * kRpm, kTop)) { if (firstAt < 0) firstAt = ms; last = ms; }
    CHECK(firstAt > 150 && firstAt < 600);
    CHECK(last - firstAt > 350 && last - firstAt < 700);
    // Throttle held: the revs go up instead, so it never goes in.
    for (int ms = 0; ms < 2000; ms += 10) CHECK(!m.fits(1, ratio[3], v, std::min(7160.0, 5500 + 8.0 * ms) * kRpm, kTop));

    // Downshift 3 -> 2 at 3500 rpm: grinds, then goes in with a blip.
    const double w = 3500 * kRpm / kAxle / ratio[3];
    CHECK(!m.fits(1, ratio[2], w, 3500 * kRpm, kTop));
    firstAt = last = -1;
    for (int ms = 0; ms < 600; ms += 5)
        if (m.fits(1, ratio[2], w, (3500 + 8.0 * ms) * kRpm, kTop)) { if (firstAt < 0) firstAt = ms; last = ms; }
    CHECK(firstAt > 0 && last - firstAt > 120);

    // Never: standing or crawling, a gear that would over-rev, broken numbers.
    CHECK(!m.fits(1, ratio[1], 0, 800 * kRpm, kTop));
    CHECK(!m.fits(1, ratio[1], 3, road(1, 3), kTop));
    CHECK(!m.fits(1, ratio[1], 30, kTop, kTop));
    CHECK(!m.fits(1, ratio[3], NAN, 300, kTop) && !m.fits(1, ratio[3], 20, NAN, kTop) && !m.fits(1, ratio[3], 20, 300, 0));
    m.learn(1, t, NAN, 20, 300, kTop); m.learn(1, t, 1.3, 20, NAN, kTop); m.learn(1, t, 0, 20, 300, kTop);
    CHECK(std::fabs(m.needed(1, ratio[2], 18) / road(2, 18) - 1) < 0.03);
    std::puts("rev match tests passed");
}
