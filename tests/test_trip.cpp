#undef NDEBUG
#include "TripComputer.h"
#include <cassert>
#include <cstdio>
using namespace wb;
static bool close_(double a, double b, double e) { return std::fabs(a - b) < e; }
int main() {
    TripComputer t;
    assert(t.per100km() < 0 && t.rangeKm() < 0 && t.averageKmh() == 0);
    double fuel = 40;
    for (int i = 0; i < 36000; ++i) { t.step(0.01, 30, fuel); fuel -= 0.01 * 0.03 * 0.5; }   // 6 min at 30 m/s, 0.5 l/km
    assert(close_(t.km, 10.8, 0.01) && close_(t.seconds, 360, 0.1) && close_(t.litres, 5.4, 0.01));
    assert(close_(t.averageKmh(), 108, 0.1) && close_(t.per100km(), 50, 0.1) && close_(t.rangeKm(), fuel / 0.5, 0.7));
    const double before = t.litres;
    t.step(0.01, 30, fuel + 20); assert(close_(t.litres, before, 1e-9));                    // filled up
    t.step(0.01, 30, 5); assert(close_(t.litres, before, 1e-9));                            // the tank emptied at once: not used
    t.newCar(); assert(t.rangeKm() < 0); t.step(0.01, 30, 12);
    assert(close_(t.litres, before, 1e-9) && t.km > 10.8);                                  // another car goes on counting, its tank doesn't
    const double km = t.km;
    t.step(5, 30, 12); t.step(-1, 30, 12); t.step(0.01, NAN, 12); t.step(0.01, 0, 12); t.step(0.01, 900, 12);
    assert(t.km == km);                                                                     // pauses, standing still, nonsense
    t.step(0.01, 30, -1); t.step(0.01, 30, 11.9); assert(close_(t.litres, before, 1e-9));   // couldn't be read for a moment
    TripComputer u;
    assert(u.load(t.save()) && close_(u.km, t.km, 0.001) && close_(u.litres, t.litres, 0.001));
    assert(!u.load("") && !u.load("1 2") && !u.load("-1 2 3") && !u.load("nan 2 3") && close_(u.km, t.km, 0.001));
    t.reset(); assert(t.km == 0 && t.litres == 0 && t.seconds == 0);
    assert(close_(milesPerGallon(10), 23.52, 0.01) && milesPerGallon(-1) < 0);
    std::puts("trip ok");
}
