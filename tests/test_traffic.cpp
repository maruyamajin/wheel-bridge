// The other cars of a replay: what is kept of them, where they are in between, and who
// takes part (src/Traffic.h).
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/Traffic.h"
#include <cassert>
#include <cstdio>
#include <random>
#include <set>
using namespace wb::traffic;
using wb::cam::length;
using wb::replay::turned;
using wb::replay::turnBetween;

// A car in town: it pulls away, takes corners, brakes, waits, goes on.
struct Way {
    Vec pos{100, -40, 5}, vel;
    double yaw = 0.4, rate = 0, speed = 0, t = 0;
    void step(double dt) {
        t += dt;
        const double c = std::fmod(t, 40);
        const double want = c < 14 ? 15 : c < 20 ? 6 : c < 24 ? 0 : 20;
        speed += std::clamp(want - speed, -5 * dt, 3 * dt);
        const double turn = c > 15 && c < 19.5 ? 0.45 : c > 30 && c < 34 ? -0.3 : 0;
        rate += std::clamp(turn - rate, -1.2 * dt, 1.2 * dt);
        yaw += rate * dt * std::min(1.0, speed / 3);
        vel = {-std::sin(yaw) * speed, std::cos(yaw) * speed, 0.03 * speed * std::sin(t)};
        pos = pos + vel * dt;
    }
    Quat q() const { return turned(Quat{}, {0, 0, yaw}); }
};

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    {   // where it was in between, however seldom it was looked at
        for (double every_ : {0.1, 0.2, 0.35, 0.5}) {
            Way w; Track t; std::vector<std::pair<double, Way>> truth; double next = 0;
            for (int i = 0; i < 12000; ++i) {
                w.step(0.005);
                if (i % 7 == 0) truth.push_back({w.t, w});
                if (w.t < next) continue;
                next = w.t + every_;
                Moment m = look(w.t, w.pos, w.vel, w.q()); m.euler[2] = float(std::remainder(w.yaw, 6.283185307179586));
                if (t.rests(w.pos, w.speed)) t.stands(w.t, 50); else t.see(m, 50 + length(w.pos) * 0.01);
            }
            double worst = 0, turn = 0, vel = 0, euler = 0; int n = 0;
            for (const auto& [at, was] : truth) {
                if (at < t.start() || at > t.end()) continue;
                const State s = t.where(at); ++n;
                worst = std::max(worst, length(s.pos - was.pos)); turn = std::max(turn, length(turnBetween(s.q, was.q()))); vel = std::max(vel, length(s.vel - was.vel));
                euler = std::max(euler, std::fabs(std::remainder(s.euler[2] - was.yaw, 6.283185307179586)));
            }
            printf("looked at every %.2f s: %d looks kept, off by %.3f m at most, %.1f degrees, %.2f m/s\n", every_, int(t.at.size()), worst, turn * 57.3, vel);
            assert(n > 1500 && worst < 0.03 + every_ * 0.5 && turn < 0.02 + every_ * 0.12 && vel < 0.4 + every_ * 3 && euler < 0.02 + every_ * 0.12);
        }
    }
    {   // it stands for a while: that costs nothing, and it stays where it is until it goes
        Track t;
        for (int i = 0; i <= 10; ++i) t.see(look(i * 0.1, {0, i * 0.5, 0}, {0, 5, 0}, {}), 20);
        t.see(look(1.2, {0, 5.2, 0}, {0, 0, 0}, {}), 20);
        for (int i = 0; i < 40; ++i) t.stands(1.7 + i * 0.5, 9);
        assert(t.at.size() == 12 && std::fabs(t.end() - 21.2) < 1e-9 && t.nearest == 9);
        t.see(look(21.7, {0, 5.6, 0}, {0, 1.5, 0}, {}), 12); t.see(look(21.9, {0, 6.0, 0}, {0, 2.5, 0}, {}), 12);
        for (double at = 1.3; at < 21.1; at += 0.3) { const State s = t.where(at); assert(std::fabs(s.pos.y - 5.2) < 1e-3 && length(s.vel) < 1e-6 && length(s.turn) < 1e-6); }
        assert(t.where(21.45).pos.y > 5.2 && t.where(21.45).pos.y < 5.6 && t.where(30).pos.y == 6.0 && length(t.where(30).vel) == 0);
        assert(t.where(-5).pos.y == 0 && length(t.where(-5).vel) == 0);
        // A hit in between two looks: no swing out of the way.
        Track h; h.see(look(0, {0, 0, 0}, {0, 20, 0}, {}), 5); h.see(look(0.2, {0.4, 3.2, 0}, {3, -1, 0}, {}), 5);
        for (double at = 0; at <= 0.2; at += 0.01) { const State s = h.where(at); assert(s.pos.y >= -1e-6 && s.pos.y <= 3.2001 && s.pos.x <= 0.4001); }
        // Its three numbers go the short way round.
        assert(std::fabs(std::remainder(turnedBetween(3.1f, -3.1f, 0.5) - 3.14159265, 6.2831853)) < 0.001);
    }
    {   // the list of everybody
        Watch w; Track& a = w.open(1, 2, 77); a.see(look(0, {}, {}, {}), 9); a.see(look(10, {}, {}, {}), 9);
        Track& b = w.open(3, 4, 78); b.see(look(5, {}, {}, {}), 9); assert(w.find(3, 4) == &b && w.find(1, 2) == &a && !w.find(9, 9) && w.watched() == 2);
        w.cut(); assert(!w.find(1, 2) && w.watched() == 0 && w.all().size() == 2);
        Track& c = w.open(1, 2, 77); for (int i = 0; i < 100; ++i) c.see(look(11 + i, {}, {}, {}), 9); assert(w.find(1, 2) == &c && c.id == 3);
        w.trim(8); assert(w.all().size() == 2); w.trim(60.5); assert(w.all().size() == 1 && c.at.size() == 51 && c.start() == 60); w.trim(1e6); assert(w.all().size() == 1 && c.at.size() == 2); w.clear(); assert(w.all().empty());
    }
    {   // who takes part: the nearest, never too many at once, everybody when there is room
        std::mt19937 rng(5); auto any = [&](double a, double b) { return a + (b - a) * (rng() % 10000) / 10000.0; };
        for (int round = 0; round < 60; ++round) {
            std::list<Track> all; const int cars = 1 + int(rng() % 120), most = 1 + int(rng() % 16);
            for (int i = 0; i < cars; ++i) { all.emplace_back(); Track& t = all.back(); t.id = i; t.model = rng() % 20 ? 5 : 0; const double from = any(0, 170); t.see(look(from, {}, {1, 0, 0}, {}), any(3, 170)); t.see(look(from + any(0.1, 40), {30, 0, 0}, {1, 0, 0}, {}), any(3, 170)); }
            const auto c = cast(all, 20, 160, most, 4.5);
            std::set<const Track*> in; for (const Role& r : c) { in.insert(r.track); assert(r.track->model && r.to > 20 && r.seen < 160 && r.from == r.seen - 4.5); }
            assert(in.size() == c.size());
            auto at = [&](double when, double nearer) { int n = 0; for (const Role& r : c) n += r.seen <= when && when < r.to && r.track->nearest <= nearer; return n; };
            for (double when = 0; when < 200; when += 0.25) assert(at(when, 1e9) <= most);
            // Whoever was left out: at some moment of it enough nearer ones are there.
            for (const Track& t : all) if (t.model && !in.count(&t) && std::min(t.end(), 160.0) - std::max(t.start(), 20.0) > 0.7) {
                int busiest = 0; for (double when = t.start(); when < t.end(); when += 0.01) busiest = std::max(busiest, at(when, t.nearest)); for (const Role& r : c) if (r.seen >= t.start() && r.seen < t.end()) busiest = std::max(busiest, at(r.seen, t.nearest)); assert(busiest >= most);
            }
            assert(cast(all, 20, 160, 0, 4.5).empty());
        }
    }
    {   // rolls on, or brakes by itself
        for (double brake : {0.0, 1.8, 6.5, 9.0}) for (double dt : {0.016, 0.033, 0.07}) {
            RollTest r; for (int i = 0; i < 60; ++i) r.see({3, 14, 0.2}, {3 * (1 - brake * dt / 14.32), 14 * (1 - brake * dt / 14.32), 0.2 - 0.5 * dt}, dt);
            assert(r.known() && r.rolls() == (brake < 3) && std::fabs(r.loss() - brake) < 0.1);
        }
        RollTest r; for (int i = 0; i < 100; ++i) { r.see({0, 2, 0}, {0, 0, 0}, 0.03); r.see({0, 20, 0}, {0, 20, -0.3}, 0.03); r.see({0, 20, 0}, {0, 5, 0}, 0.5); } assert(!r.known());      // slow, falling, or a hitch: it says nothing
    }
    {   // the front wheels, and what is in the way
        assert(steerFor(0.3, 0) == 0 && steerFor(0.3, 10) > 0.1 && steerFor(0.3, 10) < 0.2 && steerFor(-0.3, 10) == -steerFor(0.3, 10) && steerFor(0.3, -5) < 0 && steerFor(5, 3) == 1);
        const std::vector<Vec> line{{0, 0, 0}, {0, 10, 0}, {10, 20, 1}, {30, 20, 1}};
        assert(std::fabs(offLine({3, 5, 0.5}, line) - 3) < 1e-9 && offLine({3, 5, 9}, line) == 1e9 && std::fabs(offLine({20, 22, 1}, line) - 2) < 1e-9 && std::fabs(offLine({0, -4, 0}, line) - 4) < 1e-9);
        assert(offLine({1, 1, 0}, {{0, 1, 0}}) == 1 && offLine({1, 1, 0}, {}) == 1e9);
        assert(every(10, 20) < every(60, 20) && every(60, 20) < every(150, 20) && every(10, 0) == 0.5);
    }
    printf("traffic ok\n");
}
