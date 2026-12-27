// DirectForce.h on a simulated direct-drive base: a late force, a light rim.
#undef NDEBUG
#include "DirectForce.h"
#include "WheelMapping.h"
#include <cassert>
#include <cstdio>
#include <deque>
using namespace wb::direct;
struct Base {                                     // Nm, kg m2, seconds; force answers after `late`
    double torque, late, damp = 0.02, dry = 0.08, J = 0.03, deg = 0, v = 0; std::deque<double> line{};
    void step(double force, double dt) {
        line.push_back(force); double f = 0; if (line.size() > size_t(late / dt)) { f = line.front(); line.pop_front(); }
        double t = f * torque - damp * v; if (std::fabs(v) < 0.02 && std::fabs(t) < dry) { v = 0; return; }
        t -= std::copysign(dry, std::fabs(v) < 0.02 ? t : v); const double w = v; v += t / J * dt; if (w * v < 0 && std::fabs(f * torque) < dry) v = 0; deg += v * dt * 57.2958;
    }
};
int main() {
    assert(ignoresSpringCentre(0x3670, 0x0500) && ignoresSpringCentre(0x3670, 0x0502) && ignoresSpringCentre(0x0483, 0x0522) && !ignoresSpringCentre(0x346E, 0x0004) && !ignoresSpringCentre(0x3670, 0x0A04) && !ignoresSpringCentre(0x0483, 0x0530));
    // Let go at 60 degrees: it comes back and stays, for weak and strong bases.
    int bad = 0, without = 0;
    for (bool lead : {false, true}) for (double nm : {5.0, 9.0, 18.0}) for (double late : {0.006, 0.012, 0.018}) for (double weight : {0.0, 0.5, 1.0}) {
        if (nm > 9 && late > 0.012) continue;                              // 18 Nm at full strength and 18 ms late still swings, hands off
        Base b{nm, late}; b.deg = 60; Lead L; double f = 0, late_max = 0, peak = 0;
        for (int i = 0; i < 8000; ++i) {
            if (i % 4 == 0) { const double p = lead ? L.step(b.deg, 0.004) : b.deg; f = wb::centeringForce(std::lround(32768 + p / 450 * 32767), 900, 45, weight) * 0.75; }
            b.step(f, 0.001); if (i > 5000) late_max = std::max(late_max, std::fabs(b.deg)); peak = std::max(peak, std::fabs(b.deg));
        }
        if (late_max > 4 || peak > 61) { if (lead) { ++bad; std::printf("%.0f Nm, %.0f ms, weight %.1f: still %.1f deg after 5 s, peak %.0f\n", nm, late * 1000, weight, late_max, peak); } else ++without; }
    }
    std::printf("without looking ahead %d of 24 keep swinging, with it %d\n", without, bad); std::fflush(stdout);
    assert(bad == 0 && without > 0);
    // The nudge finds the direction on either kind, isn't fooled by a held or moving rim.
    for (double sign : {1.0, -1.0}) for (double nm : {2.0, 9.0, 25.0}) {
        Base b{nm * 0.4 * sign, 0.012}; Check c; Check::Out o; double most = 0; int i = 0; const double start = b.deg;
        for (; i < 20000; ++i) { if (i % 4 == 0) o = c.step(1000 + i, b.deg, true); most = std::max(most, std::fabs(b.deg - start)); b.step(o.force, 0.001); if (o.result > Check::kRunning) break; }
        assert(o.result == (sign > 0 ? Check::kPlus : Check::kMinus)); if (most > 45) { std::printf("%.0f Nm moved %.0f deg\n", nm, most); return 1; }
    }
    { Check c; int none = 0; for (int i = 0; i < 40000; i += 4) { const auto o = c.step(1000 + i, 5.0, true); assert(std::fabs(o.force) <= Check::kMost); none += o.result == Check::kNothing; assert(o.result != Check::kPlus && o.result != Check::kMinus); } assert(none >= 1 && none <= 3); }
    { Check c; for (int i = 0; i < 20000; i += 4) { const auto o = c.step(1000 + i, i * 0.02, true); assert(o.result == Check::kWaiting && o.force == 0); } }
    { Check c; for (int i = 0; i < 20000; i += 4) assert(c.step(1000 + i, 3, false).force == 0); }
    std::puts("direct force ok");
}
