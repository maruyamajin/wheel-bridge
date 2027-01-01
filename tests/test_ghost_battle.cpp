// The race against the ghost: the start, when the cars may touch, where the mark is.
#include <cassert>
#include <cstdio>

#include "../src/GhostBattle.h"
#include "../src/ReplayEdit.h"
using namespace wb::battle;
int main() {
    for (const bool rolling : {false, true}) for (const double dt : {1 / 30.0, 1 / 144.0, 0.2}) {
        Stage s; s.begin(rolling); int puts = 0, beeps = 0, gos = 0; double heldAt = -1, goAt = -1, pushed = 0, t = 0; int last = 4;
        for (; t < 12 && (s.on() || t == 0); t += dt) {
            const auto n = s.step(dt, t > 2);
            puts += n.put; beeps += n.beep; gos += n.go; assert(!(n.go && n.hold) && n.dark >= 0 && n.dark <= 1);
            if (n.put) { assert(n.dark == 1 && n.hold); heldAt = t; }
            if (n.number) { assert(n.number <= last && last - n.number <= 1 && n.hold); last = n.number; }
            if (n.go) { goAt = t; assert(last == 1 && n.dark == 0); }
            if (n.push) pushed += dt;
        }
        assert(puts == 1 && beeps == 4 && gos == 1 && !s.on() && heldAt > 0 && goAt > 2 + Stage::kCount - 0.3 && goAt < 2 + Stage::kCount + 0.8);
        assert(rolling ? pushed > 0.2 && pushed < 0.9 : pushed == 0);
    }
    {   Stage s; s.begin(true); bool gave = false; double t = 0; for (; t < 60 && s.on(); t += 0.05) { const auto n = s.step(0.05, false); gave = gave || n.gaveUp; assert(!n.go); } assert(gave && t < 25); }
    {   // contact: nose to tail, side by side, across, above
        const double a = 0.98, f = 2.35; auto air = [&](double x, double y, double z, double yaw) { return Contact::air({x, y, z}, yaw, a, f); };
        assert(std::fabs(air(0, 5, 0, 0) - 0.3) < 1e-9 && std::fabs(air(2.2, 0, 0, 0) - 0.24) < 1e-9 && air(0, 0, 0, 0) < -1.2 && air(0, 0, 3, 0) > 1);
        assert(air(2.2, 0, 0, 1.5708) < -1 && air(0, 4, 0, 1.5708) > 0.5);      // turned across: wider, and shorter
        Contact c; assert(!c.step(-3) && !c.step(0.1) && c.step(0.4) && c.step(-0.2) && c.step(-0.6) && !c.step(-0.8) && !c.step(0) && c.step(1));
    }
    {   // the picture: looking north, then west, then down; left and right behind you
        const Vec eye{100, 200, 10};
        auto s = spotOf({100, 250, 10}, eye, {0, 0, 0}, 50, 16 / 9.0); assert(s.seen && std::fabs(s.x - 0.5) < 1e-9 && std::fabs(s.y - 0.5) < 1e-9 && std::fabs(s.away - 50) < 1e-9);
        s = spotOf({110, 250, 15}, eye, {0, 0, 0}, 50, 16 / 9.0); assert(s.seen && s.x > 0.5 && s.y < 0.5 && s.side == 1);
        s = spotOf({50, 200, 10}, eye, {0, 0, 90}, 50, 16 / 9.0); assert(s.seen && std::fabs(s.x - 0.5) < 1e-9);      // yaw 90: west
        s = spotOf({50, 210, 10}, eye, {0, 0, 90}, 50, 16 / 9.0); assert(s.seen && s.x > 0.5);                       // north of it is to the right then
        s = spotOf({100, 210, 0}, eye, {-45, 0, 0}, 50, 16 / 9.0); assert(s.seen && std::fabs(s.y - 0.5) < 1e-9);
        s = spotOf({100, 250, 20}, eye, {0, 90, 0}, 50, 16 / 9.0); assert(std::fabs(s.y - 0.5) < 1e-9 && s.x < 0.5);      // leaned over to the right: what is above lies to the left
        s = spotOf({90, 150, 10}, eye, {0, 0, 0}, 50, 16 / 9.0); assert(!s.seen && s.side == -1); s = spotOf({130, 150, 10}, eye, {0, 0, 0}, 50, 16 / 9.0); assert(!s.seen && s.side == 1);
        const double edge = std::tan(25 * 3.14159265 / 180) * 100; s = spotOf({100, 300, 10 + edge * 0.9}, eye, {0, 0, 0}, 50, 16 / 9.0); assert(std::fabs(s.y - 0.05) < 1e-6);
    }
    {   // the race: from a stand at its very first moment, sectors, and a finish set on the way
        using namespace wb::replay;
        Tape t; t.keep = 200; double y = 0; for (int i = 0; i <= 60 * 40; ++i) { Sample s; s.t = i / 40.0; s.vel = {0, std::clamp(s.t * 4, 0.0, 20.0), 0}; y += s.vel.y / 40; s.pos = {0, y, 0}; t.add(s, 0.001); }
        GhostRace g; assert(g.set(t, 0, 60, 0.0, 50.03) && std::fabs(g.length() - 50.03) < 1e-9 && g.startT() == 0);
        auto race = [&](double k, int& secs) { int fin = 0; secs = 0; g.go(500); for (double s = 0; s < 62 && !fin; s += 0.031) { const State a = t.at(std::min(60.0, s * k)); const auto e = g.step(500 + s, a.pos, a.vel * k); assert(e != GhostRace::kStarted && e != GhostRace::kGone); if (g.sector > secs) { ++secs; assert(k == 1 ? std::fabs(g.sectorDelta) < 0.06 : g.sectorDelta < -0.3); } fin += e == GhostRace::kFinished; } return fin; };
        int secs = 0; assert(race(1, secs) == 1 && secs == 2 && std::fabs(g.result - g.before) < 0.03); assert(race(1.1, secs) == 1 && secs == 2 && std::fabs(g.result - 50.03 / 1.1) < 0.05);
        assert(!g.gate({40, 300, 0}, true) && !g.gate({0, 5, 0}, true) && g.gate({3, 500, 0}, true) && std::fabs(g.endAt().y - 500) < 2); assert(race(1, secs) == 1 && secs == 2 && g.result < 30);
        assert(!g.gate({0, 480, 0}, false) && g.gate({0, 200, 0}, false) && std::fabs(g.startAt().y - 200) < 2 && g.length() < 16);
        g.go(900); g.halt(); assert(g.state == GhostRace::kWaiting);
    }
    std::puts("ghost battle ok");
}
