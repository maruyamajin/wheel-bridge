// Moments of a drive and the comparison of two (Moments.h).
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Moments.h"
#include <cassert>
#include <functional>
using namespace wb::replay;

// A drive from its speed, the way it goes and the angle it stands at (all in t); slip + : the nose points left of the way.
struct Plan { std::function<double(double)> v, course, slip; std::function<void(Sample&)> more = [](Sample&) {}; };
static Tape drive(const Plan& p, double secs, double noise = 0) {
    std::vector<Sample> all; Vec pos; int k = 0;
    for (double t = 0; t <= secs; t += 0.04) {
        const double c = p.course(t) / 57.29578, yaw = c + p.slip(t) / 57.29578, v = p.v(t);
        Sample s; s.t = t; s.vel = {-std::sin(c) * v, std::cos(c) * v, 0}; pos = pos + s.vel * 0.04; s.pos = pos + Vec{noise * std::sin(k * 1.7), noise * std::cos(k * 2.3), 0}; ++k;
        s.q = {0, 0, std::sin(yaw / 2), std::cos(yaw / 2)}; s.gear = 3; p.more(s); all.push_back(s);
    }
    Tape t; t.fill(all); return t;
}
static double bump(double t, double a, double up, double hold, double down, double high) {      // 0, up to `high`, held, and back
    if (t < a) return 0;
    t -= a; if (t < up) return high * (0.5 - 0.5 * std::cos(3.14159265 * t / up)); t -= up; if (t < hold) return high; t -= hold; if (t < down) return high * (0.5 + 0.5 * std::cos(3.14159265 * t / down)); return 0;
}
static const auto kSteady = [](double) { return 20.0; };
static const auto kStraight = [](double) { return 0.0; };
static int count(const std::vector<Moment>& m, Moment::Kind k) { int n = 0; for (const auto& x : m) n += x.kind == k; return n; }
static const Moment& get(const std::vector<Moment>& m, Moment::Kind k) { for (const auto& x : m) if (x.kind == k) return x; assert(false); return m.front(); }

int main() {
    {   // driving, cornering and ordinary reversing are nothing
        assert(findMoments(drive({kSteady, kStraight, kStraight}, 40, 0.01), 0, 40).empty());
        assert(findMoments(drive({[](double) { return 25.0; }, [](double t) { return 30 * std::sin(t / 3); }, [](double t) { return 6 * std::sin(t); }}, 40), 0, 40).empty());
        const auto m = findMoments(drive({[](double t) { return t < 10 ? 12 - t * 1.2 : std::min(7.0, (t - 10)); }, kStraight, [](double t) { return t < 10 ? 0.0 : 180.0; }}, 30), 0, 30); assert(m.empty());
        assert(findMoments(Tape{}, 0, 10).empty());
    }
    {   // a short wide one and a long narrow one: best and longest are told apart
        const auto t = drive({kSteady, kStraight, [](double t) { return bump(t, 5, 0.6, 3.5, 0.7, 45) + bump(t, 20, 0.8, 6, 0.8, -16); }}, 40);
        const auto m = findMoments(t, 0, 40); for (const auto& x : m) std::printf("  %s: %s\n", kMomentNames[x.kind], momentText(x, false).c_str());
        assert(count(m, Moment::kBest) == 1 && std::fabs(get(m, Moment::kBest).value - 45) < 1 && get(m, Moment::kBest).t < 6 && count(m, Moment::kLongest) == 1 && get(m, Moment::kLongest).t > 20 && !count(m, Moment::kReverse));
    }
    {   // a save: the angle runs to 65 and comes back. Not when it hits something, or stops
        const auto slip = [](double t) { return bump(t, 5, 0.5, 2, 0, 25) * (t < 7.5) + (t >= 7.5 ? 25 + bump(t, 7.5, 0.5, 0.05, 0.6, 40) - bump(t, 8.65, 0.5, 99, 0, 25) : 0); };
        const auto m = findMoments(drive({kSteady, kStraight, slip}, 20), 0, 20); assert(count(m, Moment::kSave) == 1 && std::fabs(get(m, Moment::kSave).value - 65) < 2);
        const auto hit = findMoments(drive({[](double t) { return t < 8.2 ? 20.0 : 13.0; }, kStraight, slip}, 20), 0, 20); assert(!count(hit, Moment::kSave));
        const auto stop = findMoments(drive({[](double t) { return t < 7.9 ? 20.0 : std::max(0.0, 20 - (t - 7.9) * 14); }, kStraight, slip}, 20), 0, 20); assert(!count(stop, Moment::kSave) && !count(stop, Moment::kBest));
    }
    {   // backwards in and caught: either side. A spin, one that stops there, one with a hit, and plain reversing are not
        for (double side : {1.0, -1.0}) {
            const auto slip = [side](double t) { return side * (bump(t, 6, 0.9, 0.8, 1.2, 80) + bump(t, 5.8, 0.6, 2.6, 0.9, 38)); };
            const auto m = findMoments(drive({[](double t) { return t < 6 ? 28.0 : std::max(12.0, 28 - (t - 6) * 4); }, kStraight, slip}, 25), 0, 25);
            assert(count(m, Moment::kReverse) == 1 && std::fabs(get(m, Moment::kReverse).value - 118) < 2 && !count(m, Moment::kBest));
            std::printf("  %s: %s\n", kMomentNames[Moment::kReverse], momentText(get(m, Moment::kReverse), true).c_str());
            assert(!count(findMoments(drive({[](double t) { return t < 7.4 ? 28.0 : 20.0; }, kStraight, slip}, 25), 0, 25), Moment::kReverse));
            assert(!count(findMoments(drive({[](double t) { return t < 6 ? 28.0 : std::max(0.0, 28 - (t - 6) * 14); }, kStraight, slip}, 25), 0, 25), Moment::kReverse));
        }
        const auto spin = findMoments(drive({[](double t) { return t < 6 ? 28.0 : std::max(9.0, 28 - (t - 6) * 5); }, kStraight, [](double t) { return t < 6 ? 0 : std::min(360.0, (t - 6) * 150); }}, 25), 0, 25);
        assert(!count(spin, Moment::kReverse) && !count(spin, Moment::kSave) && !count(spin, Moment::kBest));
        const auto half = findMoments(drive({[](double t) { return t < 6 ? 28.0 : std::max(7.0, 28 - (t - 6) * 5); }, kStraight, [](double t) { return t < 6 ? 0 : std::min(180.0, (t - 6) * 120); }}, 25), 0, 25); assert(!count(half, Moment::kReverse));
    }
    {   // from side to side: the one that lost least
        const auto slip = [](double t) { return bump(t, 4, .5, 1.5, .4, 30) + bump(t, 6.4, .4, 1.5, .5, -30) + bump(t, 15, .5, 1.5, .4, 30) + bump(t, 17.4, .4, 1.5, .5, -30); };
        const auto m = findMoments(drive({[](double t) { return t < 6 || t > 7 ? (t < 6 ? 25.0 : t < 14 ? 21.0 : 24.0) : 25 - (t - 6) * 4; }, kStraight, slip}, 25), 0, 25);
        assert(count(m, Moment::kSwitch) == 1 && get(m, Moment::kSwitch).t > 14 && get(m, Moment::kSwitch).value < 1);
    }
    {   // 0 to 100: timed from standing; not down a cliff, nor over a hole in the recording
        const auto v = [](double t) { return t < 3 ? 0.0 : std::min(40.0, (t - 3) * 5); };
        auto t = drive({v, kStraight, kStraight}, 20); auto m = findMoments(t, 0, 20); assert(count(m, Moment::kLaunch) == 1 && std::fabs(get(m, Moment::kLaunch).value - 5.55) < 0.25);
        auto air = drive({v, kStraight, kStraight, [](Sample& s) { if (s.t > 5 && s.t < 6) s.flags |= kAir; }}, 20); assert(!count(findMoments(air, 0, 20), Moment::kLaunch));
        std::vector<Sample> cut; for (size_t i = 0; i < t.size(); ++i) if (t[i].t < 5 || t[i].t > 6.2) cut.push_back(t[i]); Tape hole; hole.fill(cut); assert(!count(findMoments(hole, 0, 20), Moment::kLaunch));
    }
    {   // a clutch kick, and a gear change that isn't one
        auto kick = [](int gearAfter, float spin, bool rim) { return drive({kSteady, kStraight, kStraight, [=](Sample& s) { s.gas = 0.9f; if (rim) s.flags |= kRim; if (s.t > 5 && s.t < 5.2) s.flags |= kFree; if (s.t >= 5.2) { s.gear = static_cast<int8_t>(gearAfter); if (s.t < 6) s.spin = spin; } }}, 12); };
        assert(count(findMoments(kick(3, 6, true), 0, 12), Moment::kKick) == 1 && !count(findMoments(kick(4, 6, true), 0, 12), Moment::kKick) && !count(findMoments(kick(3, 0.5f, true), 0, 12), Moment::kKick) && !count(findMoments(kick(3, 6, false), 0, 12), Moment::kKick));
    }
    {   // two drives on one road, with a hairpin and a crossing: the slower one is behind by what it lost, and where
        const auto course = [](double way) { return way < 200 ? 0 : way < 240 ? (way - 200) * 4.3 : way < 440 ? 172 : way < 500 ? 172 + (way - 440) * 4.7 : 454.0; };
        auto lap = [&](double v0, double slowFrom, double slowTo, double side) {
            std::vector<Sample> all; Vec pos{side, 0, 0}; double way = 0; for (double t = 0; way < 800; t += 0.03) { const double v = way > slowFrom && way < slowTo ? v0 * 0.6 : v0, c = course(way) / 57.29578; way += v * 0.03; Sample s; s.t = t; s.vel = {-std::sin(c) * v, std::cos(c) * v, 0}; pos = pos + s.vel * 0.03; s.pos = pos; s.q = {0, 0, std::sin(c / 2), std::cos(c / 2)}; s.brake = way > slowFrom && way < slowFrom + 40 ? 0.8f : 0; all.push_back(s); }
            Tape t; t.fill(all); return t; };
        const Tape a = lap(20, 1e9, 1e9, 0), b = lap(20, 300, 400, 1.5);
        const auto same = compare(a, 0, a.end(), a, 0, a.end()); assert(same.ok() && same.shared > 0.99 && same.first < 0 && std::fabs(same.at.back().delta) < 0.05);
        const auto c = compare(a, 0, a.end(), b, 0, b.end()); std::printf("  shared %.2f, behind %.2f s, first differs at %.1f s: %s\n", c.shared, c.at.back().delta, c.first, c.why.c_str());
        assert(c.ok() && c.shared > 0.95 && std::fabs(c.at.back().delta - 100 / 12.0 + 5) < 0.2 && std::fabs(c.first - 15) < 1 && c.why == "the brake"); double was = -1; for (const auto& p : c.at) if (p.ok) { assert(p.tb >= was - 0.35); was = p.tb; }
        // The other way round, or somewhere else: nothing in common.
        std::vector<Sample> back; for (size_t i = a.size(); i-- > 0;) { Sample s = a[i]; s.t = a.end() - a[i].t; s.vel = s.vel * -1; back.push_back(s); } Tape r; r.fill(back); assert(!compare(a, 0, a.end(), r, 0, r.end()).ok());
        Tape off = lap(20, 1e9, 1e9, 700); assert(!compare(a, 0, a.end(), off, 0, off.end()).ok() && !compare(a, 0, a.end(), Tape{}, 0, 1).ok());
    }
    std::puts("moments ok");
}
