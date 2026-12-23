#undef NDEBUG
#include "TorqueCurve.h"
#include <cassert>
#include <cstdio>
using namespace wb;
static bool close_(double a, double b, double e) { return std::fabs(a - b) < e; }
template <class F> static TorqueCurve make(F f, double lo = 0.2, double hi = 1.0) {
    TorqueCurve c;
    for (double w = lo; w < hi; w += 0.004) c.add(w, f(w));
    return c;
}
int main() {
    TorqueCurve none;
    assert(none.at(0.5) < 0 && none.learned() == 0 && none.peakPowerAt() == 0 && bestUpshift(none, 0.75) == 0);
    none.add(NAN, 1); none.add(0.5, NAN); none.add(0.5, -1); none.add(5, 1); none.add(0.5, 99);
    assert(none.learned() == 0);
    none.add(0.51, 0.9); none.add(0.51, 0.9); assert(none.at(0.51) < 0);        // two readings aren't enough
    none.add(0.51, 0.9); assert(close_(none.at(0.51), 0.9, 1e-9));
    auto flat = make([](double) { return 1.0; });                                // flat torque: stay to the end
    assert(close_(bestUpshift(flat, 0.75), kLastShift, 1e-9));
    // Falling hard near the top: T = 1 to 70%, then down to 0.4 at 100%.
    auto f = [](double w) { return w < 0.7 ? 1.0 : 1.0 - 2.0 * (w - 0.7); };
    auto peaky = make(f);
    assert(close_(peaky.at(0.8), 0.8, 0.01) && close_(peaky.at(0.5), 1.0, 0.01));
    const double s = bestUpshift(peaky, 0.75);                                   // f(w) = 0.75 x f(0.75 w) = 0.75: w = 0.825
    assert(close_(s, 0.825, 0.012));
    assert(bestUpshift(peaky, 0.6) > bestUpshift(peaky, 0.85));                  // a bigger gap waits longer
    assert(bestUpshift(peaky, 0) == 0 && bestUpshift(peaky, 1.2) == 0 && bestUpshift(peaky, NAN) == 0);
    auto half = make(f, 0.2, 0.8);                                               // the top not driven yet
    assert(bestUpshift(half, 0.75) == 0);
    auto most = make(f, 0.2, 0.91);                                              // driven to 91%: enough to see where the next gear wins
    assert(close_(bestUpshift(most, 0.75), s, 0.006));
    assert(bestUpshift(make([](double) { return 1.0; }, 0.2, 0.91), 0.75) == 0);  // still best at 91%: beyond that isn't known
    auto top = make(f, 0.9, 1.0);                                                // the bottom not driven yet
    assert(bestUpshift(top, 0.75) == 0);
    assert(close_(peaky.peakPowerAt(), 0.71, 0.05) && peaky.peakTorqueAt() > 0);
    TorqueCurve back;                                                            // kept between drives
    assert(back.load(peaky.save()) && close_(bestUpshift(back, 0.75), s, 0.006) && back.learned() == peaky.learned());
    TorqueCurve keep = back;
    for (const char* bad : {"", "1,2,3", "x", "1000"}) assert(!keep.load(bad));
    assert(!keep.load(peaky.save() + ",1") && keep.save() == back.save());
    TorqueCurve gap = make([](double w) { return w; }, 0.2, 0.5);                // one missing step is bridged, a big hole isn't
    for (double w = 0.54; w < 0.7; w += 0.004) gap.add(w, w);
    for (double w = 0.9; w < 1.0; w += 0.004) gap.add(w, w);
    assert(close_(gap.at(0.52), 0.52, 0.01) && gap.at(0.8) < 0);
    assert(close_(shiftLightAt(0.95, 0.2), 0.91, 1e-9) && close_(shiftLightAt(0.95, 9), 0.88, 1e-9) && shiftLightAt(0.95, -3) == 0.95 && shiftLightAt(0, 1) == 0);
    std::puts("torque_curve ok");
}
