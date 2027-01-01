// The car radar's drawing: smooth with uneven updates, no blinking, turned boxes.
#include "Radar.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace wb::radar;

int main() {
    float l, r; const Size you;
    std::mt19937 rng(4);
    // A car going past at a steady 8 m/s, looked at unevenly (20 to 60 ms), drawn at 120 a second.
    {   Cars c; double next = 0, most = 0, least = 1e9; float before = 0; bool had = false; int n = 0;
        for (double t = 0; t < 4; t += 1 / 120.0) {
            while (next <= t) { c.sample(next, {{7, 3.3f, float(-16 + 8 * next), 0, {}}}); next += 0.02 + 0.04 * (rng() % 1000) / 1000.0; }
            const auto& d = c.draw(t, you, l, r);
            if (t > 0.5 && d.size() == 1) { if (had) { const double v = (d[0].y - before) * 120; most = std::max(most, v); least = std::min(least, v); ++n; } before = d[0].y; had = true; }
        }
        std::printf("steady 8 m/s drawn at %.1f to %.1f m/s\n", least, most); assert(n > 300 && least > 6 && most < 10); }
    // Turning through north and through 180: the short way round, never a jump.
    {   Cars c; float was = 0; bool had = false;
        for (int k = 0; k < 400; ++k) { const double t = k / 100.0; if (k % 3 == 0) { float a = std::fmod(float(t) * 90 + 170, 360.0f); if (a > 180) a -= 360; c.sample(t, {{1, 5, 5, a, {}}}); }
            const auto& d = c.draw(t, you, l, r); if (!d.empty()) { if (had) assert(std::fabs(turnStep(was, d[0].turn)) < 3); was = d[0].turn; had = true; } } }
    // At the limit of the glow: a car shaking 10 cm in and out of it doesn't make it blink.
    {   Cars c; int flips = 0; bool on = false; const float edge = 2.4f + 0.95f * 2;
        for (int k = 0; k < 600; ++k) { const double t = k / 100.0; if (k % 3 == 0) c.sample(t, {{1, -(edge - 0.05f + ((k / 3) % 2 ? 0.1f : -0.1f)), 0, 0, {}}});
            const float a = l; c.draw(t, you, l, r); if (k > 1) assert(std::fabs(l - a) < 0.2f); const bool now = l > 0.5f; flips += now != on; on = now; assert(r == 0); }
        assert(flips == 1 && on); }
    // Comes and goes softly, at the edge and when the game takes it away; a moved one doesn't streak.
    {   Cars c; float was = 0; double most = 0; int seen = 0;
        for (int k = 0; k < 500; ++k) { const double t = k / 100.0; if (k % 3 == 0) { std::vector<Seen> v; if (k < 300) v = {{1, 3, 24 - float(t) * 8, 0, {}}}; c.sample(t, v); }
            const auto& d = c.draw(t, you, l, r); const float a = d.empty() ? 0 : d[0].alpha; most = std::max(most, double(std::fabs(a - was))); was = a; seen += a > 0.9f; }
        assert(most < 0.12 && seen > 150 && was == 0 && c.last.empty());
        c.sample(6, {{1, 5, 10, 0, {}}}); c.sample(6.03, {{1, 5, 10, 0, {}}}); c.draw(6.03, you, l, r); c.sample(6.06, {{1, 5, -10, 0, {}}});
        const auto& d = c.draw(6.07, you, l, r); for (const auto& x : d) assert(x.y == -10); }
    // Not read for a few looks: it stays as it is. Standing with a shiver of millimetres: it doesn't move at all.
    {   Cars c; float x = 0;
        for (int k = 0; k < 400; ++k) { const double t = k / 100.0; if (k % 3 == 0) { std::vector<Seen> v; if ((k / 3) % 12 < 4 || k < 60) v = {{1, 4 + 0.004f * float(k % 5), 3, 0.1f * float(k % 2), {}}}; c.sample(t, v); }
            const auto& d = c.draw(t, you, l, r); if (k > 60) { assert(d.size() == 1 && d[0].alpha > 0.99f); if (x != 0) assert(d[0].x == x); x = d[0].x; } }
        assert(c.came == 1 && c.went == 0 && c.missed > 50); }
    {   float xy[8]; corners(50, 50, 0, {}, 2.5f, xy); assert(std::fabs(xy[0] - 47.625f) < .01f && std::fabs(xy[1] - 44.375f) < .01f && std::fabs(xy[4] - 52.375f) < .01f && std::fabs(xy[5] - 55.625f) < .01f);
        corners(50, 50, 90, {0.3f, 6, 1}, 2.5f, xy); assert(xy[0] < 36 && xy[2] < 36 && xy[4] > 52); }      // turned left: the nose is at the left
    // The game's handles: the first half can be the same for every car. Each is a car of its own.
    {   std::vector<uint64_t> ids; for (uint64_t b = 0; b < 3000; ++b) for (uint64_t k : {b, b << 32, b * 256 + 1}) ids.push_back(idOf(0x40, k));
        std::sort(ids.begin(), ids.end()); ids.erase(std::unique(ids.begin(), ids.end()), ids.end()); assert(ids.size() > 8900 && idOf(1, 5) != idOf(2, 5));
        Cars c; for (int k = 0; k < 40; ++k) { std::vector<Seen> v; for (uint64_t b = 0; b < 10; ++b) v.push_back({idOf(0x40, b), float(b) - 5, 6, 0, {}}); c.sample(k * .03, v); const auto& d = c.draw(k * .03, you, l, r); if (k > 10) { assert(d.size() == 10); for (size_t i = 0; i < 10; ++i) assert(d[i].x == float(i) - 5); } }
        assert(c.came == 10 && c.went == 0); }
    // Long ones: a bus whose middle is 9 m ahead is still beside you; a small car there isn't. In front is not beside.
    {   const auto beside = [&](float x, float y, float turn, Size s) { Cars c; for (int k = 0; k < 60; ++k) { c.sample(k * .02, {{1, x, y, turn, s}}); c.draw(k * .02, you, l, r); } return l > 0.5f || r > 0.5f; };
        assert(beside(3, 8, 0, {1.3f, 6, 6}) && !beside(3, 8, 0, {}) && !beside(0.1f, 5, 0, {}) && !beside(0.3f, -4.8f, 0, {}));
        assert(beside(-4.6f, 0, 90, {}) && !beside(-9, 0, 0, {}) && beside(-3.2f, 0, 180, {})); }
    // A pause in between: no gliding from the old place.
    {   Cars c; c.sample(1, {{1, 5, 10, 0, {}}}); c.draw(1, you, l, r); c.sample(9, {{1, 5, 4, 0, {}}}); for (const auto& x : c.draw(9.01, you, l, r)) assert(x.y == 4);
        c.sample(3, {{2, 1, 1, 0, {}}}); assert(c.last.size() == 1 && c.last[0].id == 2); }
    // The box: its area is right at every angle, it stays in the block, and straight it is one piece.
    for (int turn = -180; turn <= 180; turn += 7) {
        double area = 0, mx = 0; int n = 0;
        box(50, 50, float(turn), {}, 2.5f, 0.4f, 2, 98, [&](float x, float y, float w, float h) { area += w * h; mx += (x + w / 2) * w * h; (void)y; ++n; });
        assert(std::fabs(area / (1.9 * 4.5 * 6.25) - 1) < 0.12 && std::fabs(mx / area - 50) < 0.3 && n < 60);
    }
    {   int n = 0; box(50, 50, 0, {}, 2.5f, 0.4f, 2, 98, [&](float x, float y, float w, float h) { ++n; assert(std::fabs(w - 4.75f) < .01f && std::fabs(h - 11.25f) < .5f && x > 47 && y > 43); }); assert(n == 1); }
    {   // Turned 45 degrees to the left: the nose is up and to the left.
        float top = 99, at = 0; box(50, 50, 45, {0.3f, 6, 1}, 2.5f, 0.4f, 2, 98, [&](float x, float y, float w, float) { if (y < top) { top = y; at = x + w / 2; } }); assert(at < 43 && top < 41); }
    box(97, 3, 30, {1.3f, 6, 6}, 2.5f, 0.4f, 2, 98, [&](float x, float y, float w, float h) { assert(x >= 2 && y >= 1.99f && x + w <= 98.01f && y + h <= 98.01f); });
    assert(sane(NAN, 1, 1).half == Size{}.half && sane(0, 0, 0).front == Size{}.front && sane(1.3f, 50, 6).front == 14);
    std::printf("radar drawing ok\n");
}
