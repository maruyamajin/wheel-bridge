// Replay editing (ReplayEdit.h): marks, cameras along the way, the part and the loop, the
// free camera, the ghost, and the file.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "ReplayEdit.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace wb::replay;
using wb::cam::length;

// A drive north at 20 m/s, 60 looks a second; `with` changes each look.
template <class F> static Tape drive(double seconds, F&& with, double speed = 20) {
    std::vector<Sample> all;
    Vec p;
    for (int i = 0; i <= seconds * 60; ++i) {
        Sample s; s.t = i / 60.0; s.vel = {0, speed, 0};
        with(s);
        p = p + s.vel * (1 / 60.0); s.pos = p;
        all.push_back(s);
    }
    Tape t; t.fill(all); return t;
}
static Quat yawed(double a) { return turned({}, {0, 0, a}); }

int main() {
    {   // marks: one of each, and none for hard braking, a corner or a small slide
        const Tape t = drive(60, [](Sample& s) {
            if (s.t > 5 && s.t < 7) s.vel.y = 20 - 9 * (s.t - 5);                        // hard on the brakes
            if (s.t > 10 && s.t < 13) s.q = yawed(35 / 57.29578);                          // a drift
            if (s.t > 11 && s.t < 11.3) s.q = yawed(4 / 57.29578);                         // (that goes on after a moment)
            if (s.t > 20 && s.t < 20.5) s.q = yawed(35 / 57.29578);                        // a twitch
            if (s.t > 25 && s.t < 27) s.q = yawed(14 / 57.29578);                          // a little slide
            if (s.t > 30 && s.t < 31.2) s.flags |= kAir;
            if (s.t > 33 && s.t < 33.2) s.flags |= kAir;                                   // a bump
            if (s.t > 40 && s.t < 46) s.vel.y = 12;                                        // a hit at 40; it drives on
        });
        const auto m = findMarks(t, 0, 60);
        for (const Mark& k : m) std::printf("  %d at %.2f to %.2f, %.1f\n", k.kind, k.t, k.to, k.size);
        assert(m.size() == 5 && m[0].kind == Mark::kHit && std::fabs(m[0].t - 7) < 0.2);   // (the end of my braking is a jump in speed)
        assert(m[1].kind == Mark::kDrift && std::fabs(m[1].t - 10) < 0.05 && std::fabs(m[1].to - 13) < 0.05 && std::fabs(m[1].size - 35) < 0.1);
        assert(m[2].kind == Mark::kJump && std::fabs(m[2].size - 1.2) < 0.05 && m[3].kind == Mark::kHit && std::fabs(m[3].t - 40) < 0.2 && std::fabs(m[3].size - 8) < 0.1);
        assert(findMarks(t, 15, 29).empty() && findMarks(Tape{}, 0, 10).empty());
        // Through them, either way, without sticking to one.
        double at = 0; std::vector<int> seen;
        for (int k; (k = nextMark(m, at, 1)) >= 0;) { seen.push_back(k); at = m[k].t - kMarkLead; }
        assert(seen.size() == 5); seen.clear(); at = 60;
        for (int k; (k = nextMark(m, at, -1)) >= 0;) { seen.push_back(k); at = m[k].t - kMarkLead; }
        assert(seen.size() == 5 && nextMark({}, 5, 1) == -1);
        assert(nextMark(m, m[1].t - kMarkLead + 0.9, -1) == 0 && nextMark(m, m[1].t - kMarkLead + 1.4, -1) == 1);
    }
    {   // parked for a long time: the drive before it stays, a red light too, and it goes on without a jump
        Tape t; t.keep = 200; double clock = 5; Vec p; auto go = [&](double seconds, double v) { Tape::Join last = Tape::kNext; for (int i = 0; i < seconds * 25; ++i) { Sample s; s.t = clock += 0.04; s.vel = {0, v, 0}; p = p + s.vel * 0.04; s.pos = p; const auto how = t.add(s); if (how != Tape::kNext) last = how; } return last; };
        go(30, 15); go(12, 0); assert(go(20, 15) == Tape::kNext); const double red = t.end(); assert(std::fabs(red - 62) < 0.5);
        go(3000, 0); assert(t.end() - red < 21 && t.size() < 2200); const auto part = t.part(180); assert(part.ok && std::fabs(part.length() - 63.5) < 1);
        assert(go(10, 15) == Tape::kStitched && t.part(180).length() > 90 && length(t[t.size() - 1].pos - p) < 1e-9);
    }
    {   // cameras along the way
        std::vector<Cut> c; assert(cutAt(c, 5) == -1);
        assert(setCut(c, {10, 2, {}, 0}) && setCut(c, {5, 1, {}, 0}) && setCut(c, {20, kSpot, {1, 2, 3}, 30}) && c.size() == 3 && c[0].t == 5);
        assert(cutAt(c, 4) == -1 && cutAt(c, 5) == 0 && cutAt(c, 19) == 1 && cutAt(c, 99) == 2);
        assert(setCut(c, {10.2, 3, {}, 0}) && c.size() == 3 && c[1].mode == 3 && c[1].t == 10);
        for (int i = 0; i < 200; ++i) setCut(c, {30.0 + i, 1, {}, 0});
        assert(c.size() == kCutsMost && !setCut(c, {1, 1, {}, 0}));
    }
    {   // the part and the loop
        auto run = [](Show& s, double seconds, double* least = nullptr, double* most = nullptr) {
            for (double e = 0; e < seconds; e += 1 / 30.0) { const auto n = s.step(1 / 30.0, s.paused || s.ended ? 0 : 1 / 30.0, true); if (least && n.phase == Show::kRunning && n.dark < 1) { *least = std::min(*least, n.t); *most = std::max(*most, n.t); } }
        };
        Show s; s.begin(0, 2, 60); run(s, 3); assert(!s.cut() && s.phase == Show::kRunning);
        s.part(20, 25); assert(s.cut() && s.from() == 20 && s.allFrom() == 2 && s.allTo() == 60); run(s, 2); assert(s.t() >= 20 && s.t() < 23 && !s.ended);
        run(s, 6); assert(s.ended && std::fabs(s.t() - 25) < 1e-9);
        s.loop = true; s.pause(); double least = 1e9, most = 0; run(s, 40, &least, &most); assert(!s.ended && least > 19.8 && most < 25.5 && most > 24.9);
        s.seek(-50); run(s, 1.5); assert(s.t() >= 20 && s.t() < 22); s.part(0, 100); assert(!s.cut() && s.from() == 2 && s.to() == 60);
        s.part(59.9, 60); assert(s.to() - s.from() >= 1 && s.to() <= 60); s.part(30, 10); assert(std::fabs(s.to() - 31) < 1e-9);
        s.leave(); run(s, 3); assert(!s.on());
    }
    {   // the free camera: looks where it is told, moves in its own directions, stays near
        FreeCam f; const Vec car{100, 200, 10}; f.look({100, 180, 12}, car, 40);
        assert(std::fabs(f.yaw) < 1e-9 && f.pitch < 0 && length(wb::cam::unit(car - f.at) - f.ahead()) < 1e-6);
        f.look({120, 200, 10}, car, 40); assert(length(f.ahead() - Vec{-1, 0, 0}) < 1e-6);
        FreeInput in; in.right = 1; for (int i = 0; i < 60; ++i) f.step(in, 1 / 60.0, car); assert(f.at.y > 204 && std::fabs(f.at.x - 120) < 1e-6);
        in = {}; in.turn = 1; const double y = f.yaw; f.step(in, 0.1, car); assert(std::remainder(f.yaw - y, 6.2831853) < 0);                    // to the right
        in = {}; in.ahead = -1; in.fast = true; for (int i = 0; i < 900; ++i) f.step(in, 1 / 60.0, car); assert(std::fabs(length(f.at - car) - FreeCam::kReach) < 0.5);
        in = {}; in.zoom = 1; in.tilt = 1; for (int i = 0; i < 900; ++i) f.step(in, 1 / 60.0, car); assert(f.fov == 8 && f.pitch <= 1.5);
    }
    {   // the ghost: from a stand, 1000 m; you are 10 % faster, then slower, then you give up
        const Tape t = drive(60, [](Sample& s) { s.vel.y = std::clamp(s.t * 4, 0.0, 20.0) * (s.t > 55 ? std::max(0.0, (59 - s.t) / 4) : 1); });
        GhostRace g; assert(!g.set(t, 0, 2) && g.state == GhostRace::kOff && g.set(t, 0, 60) && g.state == GhostRace::kWaiting && g.length() > 50);
        auto race = [&](double k, double side, double until, double& deltaMid) {
            int started = 0, finished = 0, gone = 0; double clock = 1000; Vec p{side, -10, 0};
            for (int i = 0; i < 90 * 40; ++i) {
                const double v = k * std::clamp(3 + i / 40.0 * 4, 0.0, 20.0); if (p.y > until) p.x += 1; p.y += v / 40; clock += 1 / 40.0;
                const auto e = g.step(clock, p, {0, v, 0}); started += e == GhostRace::kStarted; finished += e == GhostRace::kFinished; gone += e == GhostRace::kGone;
                if (std::fabs(p.y - 500) < 0.4) deltaMid = g.delta();
            }
            return started * 100 + finished * 10 + gone;
        };
        double mid = 0; assert(race(1.1, 2, 1e9, mid) == 110 && mid < -1.5 && g.result < g.before && std::fabs(g.delta() - (g.result - g.before)) < 1e-9); std::printf("  ghost %.2f s, you %.2f s\n", g.before, g.result);
        assert(race(0.8, -3, 1e9, mid) == 110 && mid > 3 && g.result > g.before + 5);
        assert(race(1, 0, 300, mid) == 101 && g.state == GhostRace::kWaiting);                                        // off the road for good
        assert(race(1, 20, 1e9, mid) == 0);                                                                           // the next street
        // The same drive once more: nothing between you, all the way.
        g.set(t, 0, 60); double worst = 0; int fin = 0;
        for (double s = -1; s < 60; s += 1 / 25.0) { const auto a = t.at(std::max(0.0, s)); const auto e = g.step(50 + s, a.pos, a.vel); if (g.state == GhostRace::kRacing) worst = std::max(worst, std::fabs(g.delta())); fin += e == GhostRace::kFinished; }
        std::printf("  the same drive: %.3f s apart at most, %.3f at the end\n", worst, g.result - g.before); assert(fin == 1 && worst < 0.06 && std::fabs(g.result - g.before) < 0.02);
    }
    {   // more laps than one: over the start in the middle is no new start; turning back at once is
        const Tape t = drive(60, [](Sample& s) { const double a = 0.25 * s.t; s.vel = {-20 * std::sin(a), 20 * std::cos(a), 0}; });      // (a lap in 25 s)
        GhostRace g; assert(g.set(t, 1, 59)); int starts = 0, ends = 0;
        for (double s = 0; s < 60; s += 0.03) { const auto a = t.at(s * 1.01); const auto e = g.step(s, a.pos, a.vel * 1.01); starts += e == GhostRace::kStarted; ends += e == GhostRace::kFinished; }
        assert(starts == 1 && ends == 1 && g.result < g.before - 0.4);
        const auto a = t.at(1.5); Vec p = a.pos; const Vec f = wb::cam::unit(t.at(1.3).vel); starts = 0; p = t.at(1.2).pos - f * 10; double c = 100;
        for (int round = 0; round < 2; ++round) { for (int i = 0; i < 40; ++i) { p = p + f * 1.0; c += 0.05; starts += g.step(c, p, f * 20) == GhostRace::kStarted; } for (int i = 0; i < 80; ++i) { p = p - f * 0.5; c += 0.05; starts += g.step(c, p, f * -10) == GhostRace::kStarted; } }
        assert(starts == 2);
    }
    {   // the file: there and back, and nothing that is broken gets in
        std::mt19937 rng(5); auto f = [&] { return float(rng() % 2000) / 1000 - 1; };
        Reel r; r.tape = drive(40, [&](Sample& s) { s.steer = f(); s.gas = 0.5f; s.nitro = 0.3f; s.gear = 3; s.flags = kHand; s.euler[2] = f(); s.q = yawed(f()); });
        r.from = 5; r.to = 35; r.in = 10; r.out = 20; r.model = 0x123456789ABCDEFull; r.car = "Elegy"; r.parts = {11, 22, 4000000000u};
        for (int i = 0; i < 40; ++i) r.skies.add({double(i), 13, i % 60, 5, 77, 78, 0.5f, 0.25f});
        setCut(r.cuts, {12, 2, {}, 45}); setCut(r.cuts, {15, kSpot, {1, 2, 3}, 20});
        for (int c = 0; c < 170; ++c) { r.cars.emplace_back(); auto& t = r.cars.back(); t.model = 5 + c; t.driver = 9; t.nearest = c; t.parts = {1, 2, uint32_t(c)}; for (int i = 0; i < 30; ++i) t.see(wb::traffic::look(i, {double(i), 1, 2}, {1, 0, 0}, {}), c); }
        const std::string file = writeReel(r); Reel o; assert(readReel(file, o)); std::printf("  a file of %d kB\n", int(file.size() / 1024));
        assert(o.model == r.model && o.parts == r.parts && o.car == "Elegy" && o.from == 5 && o.in == 10 && o.out == 20 && o.cuts.size() == 2 && o.cuts[1].mode == kSpot && length(o.cuts[1].eye - Vec{1, 2, 3}) == 0 && o.cars.size() == 150);
        for (double t = 5; t < 35; t += 0.37) { const State a = r.tape.at(t), b = o.tape.at(t); assert(length(a.pos - b.pos) < 1e-6 && length(a.vel - b.vel) < 1e-4 && length(turnBetween(a.q, b.q)) < 1e-5 && std::fabs(a.steer - b.steer) < 1e-6 && a.gear == b.gear && a.flags == b.flags); assert(o.skies.at(t).m == r.skies.at(t).m && o.skies.at(t).weather == 77 && o.skies.at(t).next == 78 && o.skies.at(t).mix == 0.5f && o.skies.at(t).rain == 0.25f); }
        {   // a file from before the weather had two kinds (version 1)
            Reel q = r; q.skies.clear(); q.skies.add({10, 13, 1, 5, 0x7A7B7C7D, 78, 0.5f, 0.25f}); std::string f = writeReel(q); const std::string mark = "\x7D\x7C\x7B\x7A"; size_t at = f.find(mark); assert(at != std::string::npos);
            while ((at = f.find(mark, at)) != std::string::npos) { f.erase(at + 4, 12); at += 4; }
            const size_t head = sizeof kFileMark + 12; f.erase(head + 8 + 2 + q.car.size(), 4 + 4 * q.parts.size()); const uint32_t v = 1, size = uint32_t(f.size() - head), sum = checkOf(f.data() + head, f.size() - head);
            std::memcpy(&f[sizeof kFileMark], &v, 4); std::memcpy(&f[sizeof kFileMark + 4], &size, 4); std::memcpy(&f[sizeof kFileMark + 8], &sum, 4);
            Reel old; assert(readReel(f, old) && old.skies.at(20).weather == 0x7A7B7C7D && old.skies.at(20).next == 0 && old.skies.at(20).rain == -1 && !old.cars.empty() && old.parts.empty() && old.car == "Elegy" && old.to == 35);
        }
        assert(o.cars.front().model == 5 && o.cars.front().parts.size() == 3 && length(o.cars.front().where(7.5).pos - r.cars.front().where(7.5).pos) < 1e-5);
        assert(!readReel("", o) && !readReel(file.substr(0, file.size() - 1), o) && !readReel(file + "x", o));
        for (int i = 0; i < 300; ++i) { std::string b = file; b[rng() % b.size()] ^= char(1 + rng() % 255); assert(!readReel(b, o)); }
        // Broken inside, with a check that fits: refused or read, never a crash.
        int in = 0; Reel small; small.tape = drive(6, [](Sample&) {}); small.from = small.in = 1; small.to = small.out = 5; small.model = 1; for (int c = 0; c < 3; ++c) { small.cars.emplace_back(); small.cars.back().model = 1; small.cars.back().see(wb::traffic::look(2, {}, {}, {}), 1); }
        const std::string base = writeReel(small);
        for (int i = 0; i < 20000; ++i) { std::string b = base; for (int k = 0; k < 3; ++k) b[20 + rng() % (rng() % 2 ? 60 : b.size() - 20)] = char(rng()); const uint32_t c = checkOf(b.data() + 20, b.size() - 20); std::memcpy(&b[16], &c, 4); in += readReel(b, o); if (i % 50 == 0 && o.tape.size()) (void)o.tape.at(3); }
        {   // the gallery's card: what it says, there and back, and its picture
        std::vector<Sample> v;
        for (double t = 0; t <= 60; t += 0.05) { Sample k; k.t = t; k.pos = {20 * t, t < 30 ? 0.0 : 5 * (t - 30), 0}; k.vel = {20, t < 30 ? 0.0 : 5.0, 0}; const double yaw = (t > 10 && t < 14 ? 0.6 : 0) - 1.5707963; k.q = {0, 0, std::sin(yaw / 2), std::cos(yaw / 2)}; v.push_back(k); }
        Tape t; t.fill(v);
        const Facts f = factsOf(t, 0, 60);
        assert(std::fabs(f.length - 60) < 1e-9 && std::fabs(f.way - (600 + 30 * std::hypot(20.0, 5.0))) < 2 && std::fabs(f.top - std::hypot(20.0, 5.0)) < 0.01 && f.drifts == 1 && f.widest > 30 && f.line.size() == kDots);
        Facts g; assert(readFacts(writeFacts(f), g) && std::fabs(g.way - f.way) < 0.1 && g.drifts == 1 && g.line.size() == f.line.size() && g.line[30].kind == f.line[30].kind);
        assert(!f.tuned && !g.tuned); v[700].flags = kTuned | kHand; Tape tt; tt.fill(v); Facts h = factsOf(tt, 0, 60); h.liked = true; h.title = "setup"; assert(h.tuned && !tunedIn(tt, 0, 30) && readFacts(writeFacts(h), g) && g.tuned && g.liked && g.title == "setup"); h.tuned = false; assert(readFacts(writeFacts(h), g) && !g.tuned);   // a car setup is told
        std::string cut = writeFacts(f); cut.resize(cut.size() / 2); assert(!readFacts(cut, g) && !readFacts("", g) && !readFacts("wbcard 1 nan 1 1 1 0 0 0 0 1 0", g) && !readFacts("wbcard 1 1 1 1 1 0 0 0 0 1 99999999", g));
        const auto px = mapPicture(f, 384, 216, 0x00FF00); int line = 0, drift = 0; for (uint32_t c : px) { assert((c >> 24) == 255); line += (c & 0xFFFFFF) == 0x00FF00; drift += (c & 0xFFFFFF) == 0xFFC23A; } assert(px.size() == 384u * 216 && line > 100 && drift > 20);
        assert(mapPicture({}, 64, 36, 0).size() == 64u * 36);
    }
    std::printf("  %d of 20000 broken ones could still be read\n", in);
    }
    std::puts("replay edit ok");
}
