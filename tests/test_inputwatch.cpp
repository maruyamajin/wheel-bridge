// Input check: throttle / brake sent but the car doesn't respond (issue #7).
#include "InputWatch.h"

#include <cassert>
#include <algorithm>
#include <cstdio>

using namespace wb;

int main() {
    {
        InputWatch w;
        for (int t = 10; t < 2000; t += 10)
            assert(w.step(t, t < 40 ? 0.9 : 0.21, 0, true, 90, 700, 0, false) == InputProblem::None);
        w.reset();
        w.step(100, 0.9, 0, true, 90, 700, 0, false);
        assert(w.step(4100, 0.9, 0, true, 90, 700, 0, false) == InputProblem::None);
        w.reset();
        w.step(100, 0, 1, true, 90, 700, 20, false);
        assert(w.step(4100, 0, 1, true, 90, 700, 20, false) == InputProblem::None);
        w.reset();
        for (int t = 10; t <= 1600; t += 10)
            assert(w.step(t, 1, 0, true, 90, 700, t < 1500 ? 0 : 1, false) == InputProblem::None);
    }
    {   // The game has the throttle, but a slide in a tall gear keeps the revs down: nothing.
        InputWatch w; uint64_t t = 0;
        for (int i = 0; i < 400; ++i, t += 10) assert(w.step(t, i < 10 ? 0 : 0.86, 0, true, 300 - i * 0.3, 700, 24 - i * 0.03, false, i < 14 ? 0 : 0.86) == InputProblem::None);
        // The game's throttle stays at zero while ours is down: still told.
        w.reset(); int told = 0;
        for (int i = 0; i < 400; ++i, t += 10) told += w.step(t, i < 10 ? 0 : 0.86, 0, true, 90, 700, 0, false, 0.0) == InputProblem::Throttle;
        assert(told == 1);
        // Not read: a gear change starts the count again.
        w.reset(); told = 0;
        for (int i = 0; i < 260; ++i, t += 10) told += w.step(t, i < 10 ? 0 : 0.86, 0, true, 300, 700, 20, false, -1, -1, i < 120 ? 5 : 4) != InputProblem::None;
        assert(told == 0);
        // The brake the same way.
        w.reset(); told = 0;
        for (int i = 0; i < 400; ++i, t += 10) told += w.step(t, 0, 1, true, 90, 700, 20, false, 0, i < 5 ? 0 : 1) != InputProblem::None;
        assert(told == 0); w.reset();
        for (int i = 0; i < 400; ++i, t += 10) told += w.step(t, 0, 1, true, 90, 700, 20, false, 0, 0) == InputProblem::Brake;
        assert(told == 1);
    }
    const double top = 700;   // rad/s
    // Working throttle: revs climb within the window -> nothing.
    {
        InputWatch w;
        uint64_t t = 0;
        double revs = 90;
        for (int i = 0; i < 200; ++i, t += 10) {
            const double rt = i < 10 ? 0.0 : 1.0;
            if (i >= 10) revs += 3;
            assert(w.step(t, rt, 0, true, revs, top, 0.0, false) == InputProblem::None);
        }
    }
    // Throttle sent, engine and car don't respond: reported once.
    {
        InputWatch w;
        uint64_t t = 0;
        int reports = 0;
        for (int i = 0; i < 600; ++i, t += 10) {
            const double rt = i < 10 ? 0.0 : 1.0;
            if (w.step(t, rt, 0, true, 90, top, 0.0, false) == InputProblem::Throttle) {
                ++reports;
                assert(t >= 1500 + 100 && t <= 1700);
            }
        }
        assert(reports == 1);
        // Released and pressed again, still nothing: not reported twice.
        for (int i = 0; i < 300; ++i, t += 10) {
            const double rt = (i / 100) % 2 ? 1.0 : 0.0;
            assert(w.step(t, rt, 0, true, 90, top, 0.0, false) == InputProblem::None);
        }
    }
    // Car speeding up counts as working even if the revs stay (upshift).
    {
        InputWatch w;
        uint64_t t = 0;
        double v = 10;
        for (int i = 0; i < 300; ++i, t += 10) {
            if (i >= 10) v += 0.02;
            assert(w.step(t, i < 10 ? 0.0 : 1.0, 0, true, 300, top, v, false) == InputProblem::None);
        }
    }
    // Already near the redline (flat out at top speed): not judged.
    {
        InputWatch w;
        uint64_t t = 0;
        for (int i = 0; i < 400; ++i, t += 10)
            assert(w.step(t, i < 10 ? 0.0 : 1.0, 0, true, 0.9 * top, top, 60, false) == InputProblem::None);
    }
    // Held through from before (no fresh press): not judged.
    {
        InputWatch w;
        w.thrArmed = false;
        uint64_t t = 0;
        for (int i = 0; i < 400; ++i, t += 10) assert(w.step(t, 1.0, 0, true, 90, top, 0, false) == InputProblem::None);
    }
    // Skipped (launch control holding revs, ignition block...): not judged.
    {
        InputWatch w;
        uint64_t t = 0;
        for (int i = 0; i < 400; ++i, t += 10) assert(w.step(t, i < 10 ? 0.0 : 1.0, 0, true, 90, top, 0, true) == InputProblem::None);
    }
    // Revs unknown or engine off: not judged.
    {
        InputWatch w;
        uint64_t t = 0;
        for (int i = 0; i < 400; ++i, t += 10) {
            assert(w.step(t, i < 10 ? 0.0 : 1.0, 0, false, 90, top, 0, false) == InputProblem::None);
            assert(w.step(t, i < 10 ? 0.0 : 1.0, 0, true, 0, top, 0, false) == InputProblem::None);
        }
    }
    // Brake working: speed falls -> nothing.
    {
        InputWatch w;
        uint64_t t = 0;
        double v = 20;
        for (int i = 0; i < 300; ++i, t += 10) {
            v = std::max(0.0, v - 0.08);
            assert(w.step(t, 0, 1.0, true, 300, top, v, false) == InputProblem::None);
        }
    }
    // Brake sent at speed, car doesn't slow: reported once.
    {
        InputWatch w;
        uint64_t t = 0;
        int reports = 0;
        for (int i = 0; i < 500; ++i, t += 10)
            if (w.step(t, 0, 1.0, true, 300, top, 20, false) == InputProblem::Brake) ++reports;
        assert(reports == 1);
    }
    // Brake at walking pace: not judged.
    {
        InputWatch w;
        uint64_t t = 0;
        for (int i = 0; i < 500; ++i, t += 10) assert(w.step(t, 0, 1.0, true, 100, top, 3, false) == InputProblem::None);
    }
    std::puts("inputwatch: all tests passed");
    return 0;
}
