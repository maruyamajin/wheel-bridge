// The engine sound: in range, in tune with the revs, silent when it should be, no clicks.
#include "EngineSound.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace wb::engine;
static std::vector<float> run(Synth& s, double seconds) { std::vector<float> b(size_t(seconds * 44100) * 2, 0.0f); for (size_t i = 0; i + 1024 <= b.size(); i += 1024) s.render(&b[i], 512); return b; }
static double level(const std::vector<float>& b, size_t from = 0) { double q = 0; for (size_t i = from; i < b.size(); ++i) q += b[i] * b[i]; return std::sqrt(q / double(b.size() - from)); }
static double tone(const std::vector<float>& b, double hz) { double re = 0, im = 0; const size_t n = b.size() / 2; for (size_t i = 0; i < n; ++i) { const double v = b[2 * i] + b[2 * i + 1], a = 6.283185307 * hz * double(i) / 44100; re += v * std::cos(a); im += v * std::sin(a); } return std::hypot(re, im) / double(n); }
int main() {
    for (int k = 1; k < kKinds; ++k) for (double rpm : {900.0, 3000.0, 6000.0, 9000.0}) for (bool inside : {false, true}) {
        Synth s; s.set(Kind(k), rpm, rpm / 9000, 1, 1, 1, inside, 1); run(s, .5); const auto b = run(s, 1);
        for (float v : b) assert(std::isfinite(v) && std::fabs(v) < 1);
        assert(level(b) > .02 && level(b) < .6);
        double mean = 0; for (float v : b) mean += v; assert(std::fabs(mean / double(b.size())) < .03);
        const double fires = rpm / 120 * layout(Kind(k)).n; if (fires > 60 && !inside) { const double on = tone(b, fires), off = tone(b, fires * 1.037 + 3); if (on < 4 * off) std::printf("kind %d at %.0f: %.4f against %.4f\n", k, rpm, on, off); assert(on > 4 * off); }
    }
    {   // louder with the throttle; off is off, and stays cheap; a stopped engine is silent
        Synth s; s.set(kEight, 4000, .6, 0, 0, 1, false, 0); run(s, .5); const double shut = level(run(s, 1)); s.set(kEight, 4000, .6, 1, 1, 1, false, 0); run(s, .5); assert(level(run(s, 1)) > 2 * shut);
        s.set(kEight, 4000, .6, 1, 1, 0, false, 0); run(s, 1); assert(s.silent()); Synth z; z.set(kSix, 0, 0, 1, 1, 1, false, 1); assert(level(run(z, .5)) < 1e-6); }
    {   // a lifted foot crackles for a moment, and not with the crackle off
        const auto lift = [](double crackle) { Synth s; s.set(kFour, 6500, .9, 1, 1, 1, false, crackle); run(s, 1); s.set(kFour, 6300, .88, 0, 0, 1, false, crackle); run(s, .15); double top = 0; for (float v : run(s, 1)) top = std::max(top, double(std::fabs(v))); return top; };
        const double with = lift(1), without = lift(0); std::printf("crackle %.3f, without %.3f\n", with, without); assert(with > 1.6 * without); }
    {   // readings 31 times a second, a gear change among them: no clicks
        Synth s; double rpm = 3000, most = 0; float was = 0; for (int i = 0; i < 90; ++i) { rpm = i == 50 ? rpm * .7 : rpm + 50; s.set(kTen, rpm, rpm / 9000, i == 50 ? 0 : 1, 1, 1, false, 0); std::vector<float> b(2 * 1422, 0.0f); s.render(b.data(), 1422); for (size_t j = 0; j < b.size(); j += 2) { if (i > 5) most = std::max(most, double(std::fabs(b[j] - was))); was = b[j]; } } std::printf("largest step %.3f\n", most); assert(most < .25); }
    assert(choose(9000, 540) == kTen && choose(6500, 600) == kEight && choose(7000, 200) == kFour && choose(7200, 350) == kSix);
    std::printf("engine sound ok\n");
}
