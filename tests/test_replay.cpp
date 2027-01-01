#undef NDEBUG
#include "replay_car.h"
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
using namespace wb::replay;
using namespace replaycar;
using wb::cam::Euler; using wb::cam::fromEuler;

static bool near_(const Vec& a, const Vec& b, double e) { return length(a - b) < e; }
static Vec asFloats(const Vec& v) { return {double(float(v.x)), double(float(v.y)), double(float(v.z))}; }

// A drive as the game's script sees it: a tick every one or two frames, a timer of whole milliseconds.
struct Rec { Tape tape; Car end; double top = 0, slid = 0; };
static Rec record(double seconds, int seed, double fps = 60, bool goodTimer = true) {
    Rec r;
    std::mt19937 rng(seed);
    Car car; car.ground = hills; car.pos = {0, 10, hills(0, 10) + 0.6};
    Driver who; who.top = 26;
    GameTime clock; double ms = 1000, real = 0; int until = 0;
    for (int f = 0; f < seconds * fps; ++f) {
        const double dt = 1 / fps;
        const Input in = f < fps ? Input{0, 0, 1} : who.drive(car, dt);        // stands for a second first
        car.step(in, dt); ms += dt * 1000; real += dt;
        r.top = std::max(r.top, length(car.vel)); r.slid += std::max(car.slip[2], car.slip[3]) > 3 ? dt : 0;
        if (--until > 0) continue;
        until = 1 + static_cast<int>(rng() % 2);
        clock.step(goodTimer, static_cast<uint32_t>(ms), real + (goodTimer ? 0 : (rng() % 100) * 4e-5));
        Sample s;
        s.t = clock.now; s.pos = asFloats(car.pos); s.vel = asFloats(car.vel); s.q = car.q;
        s.steer = float(in.steer); s.gas = float(in.gas); s.brake = float(in.brake);
        s.flags = static_cast<uint8_t>((in.hand ? kHand : 0) | (car.onGround ? 0 : kAir));
        r.tape.add(s, goodTimer ? 0.0012 : 0.010);
    }
    r.end = car;
    return r;
}

struct Way { double fps = 60; int least = 1, most = 2; bool inputs = true; double grip = 1, mass = 1, rate = 1; bool hitches = false, goodTimer = true, turns = true; };
struct Got { double off, worst, turn, worstTurn, kick, kickSide, spin; int puts; };
static Got follow(const Rec& r, const Way& w, int seed = 9) {
    const auto part = r.tape.part(300);
    assert(part.ok);
    std::mt19937 rng(seed);
    Car k = r.end; k.grip *= w.grip; k.mass *= w.mass;
    Follower fo; GameTime clock; FineTime fine; fine.slack = w.goodTimer ? 0.0012 : 0.010;
    double t = part.from + 4, ms = 5000, real = 0, tick = 0.03, sum = 0, side = 0, turn = 0; int until = 0, n = 0;
    const State s0 = r.tape.at(t);
    k.pos = s0.pos; k.vel = s0.vel; k.q = s0.q; k.w = s0.turn;
    for (double& x : k.spin) x = dot(s0.vel, rotate(k.q, {0, 1, 0})) / Car::kRadius;
    fine.set(t); clock.step(w.goodTimer, 5000, 0);
    Vec was = k.pos, cmd = k.vel; Input in;
    while (t < part.to - 0.2) {
        double dt = w.rate / w.fps;
        if (w.hitches && rng() % 150 == 0) dt = 0.12 * w.rate;
        if (--until <= 0) {
            until = w.least + static_cast<int>(rng() % (w.most - w.least + 1));
            const double gone = clock.step(w.goodTimer, static_cast<uint32_t>(ms), real + (w.goodTimer ? 0 : (rng() % 100) * 4e-5), w.rate);
            t = fine.step(gone, length(k.pos - was), cmd, k.vel);
            if (gone > 0) tick += (gone - tick) * 0.3;
            const State want = r.tape.at(t);
            const Push p = fo.step(want, {asFloats(k.pos), k.q}, tick);
            if (p.put) { k.pos = want.pos; k.q = want.q; k.vel = want.vel; k.w = want.turn; }
            else if (!p.rest) {
                const Vec d = p.vel - k.vel;
                sum += dot(d, d); side += std::pow(dot(d, rotate(k.q, {1, 0, 0})), 2); ++n;
                turn += std::pow(length(p.turn - k.w), 2);
                k.vel = p.vel;
                if (w.turns) k.w = p.turn;
            }
            was = k.pos; cmd = k.vel;
            if (w.inputs) in = {want.steer, want.gas, want.brake, want.is(kHand), false};
        }
        k.step(in, dt); ms += dt * 1000; real += dt / w.rate;
    }
    return {fo.mean(), fo.worst, fo.meanTurn() * 57.3, fo.worstTurn * 57.3, std::sqrt(sum / n), std::sqrt(side / n), std::sqrt(turn / n), fo.puts};
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    {   // directions: a quaternion turns the axes as the basis does, and the turn between two is found and undone
        std::mt19937 rng(1); std::uniform_real_distribution<double> any(-180, 180);
        for (int i = 0; i < 2000; ++i) {
            const auto a = fromEuler({any(rng) / 2.1, any(rng), any(rng)}), b = fromEuler({any(rng) / 2.1, any(rng), any(rng)});
            const Quat p = fromBasis(a), q = fromBasis(b);
            assert(near_(rotate(p, {1, 0, 0}), a.r, 1e-9) && near_(rotate(p, {0, 1, 0}), a.f, 1e-9) && near_(rotate(p, {0, 0, 1}), a.u, 1e-9));
            const Vec d = turnBetween(p, q); assert(length(d) < 3.1416);
            const Quat back = turned(p, d); assert(near_(rotate(back, {0, 1, 0}), b.f, 1e-7) && near_(rotate(back, {1, 0, 0}), b.r, 1e-7));
        }
        assert(length(turnBetween(Quat{}, Quat{})) < 1e-12);
        const Vec yaw = turnBetween(fromBasis(fromEuler({0, 0, 10})), fromBasis(fromEuler({0, 0, 40})));
        assert(near_(yaw, {0, 0, 30 * wb::cam::kDeg}, 1e-9));                                      // left is up
    }
    {   // a circle at 20 m/s: between the samples it is on the circle, turning as fast as it should
        Tape t; const double r = 40, v = 20, w = v / r;
        auto on = [&](double at) { Sample s; s.t = 500 + at; s.pos = {1000 + r * std::cos(w * at), -2000 + r * std::sin(w * at), 5}; s.vel = {-v * std::sin(w * at), v * std::cos(w * at), 0};
            s.q = fromBasis(fromEuler({0, 0, w * at / wb::cam::kDeg})); s.gas = 0.5f; s.gear = 3; return s; };
        double at = 0; std::mt19937 rng(2);
        assert(t.add(on(0)) == Tape::kFirst);
        while (at < 12) { at += 0.02 + (rng() % 60) * 0.001; assert(t.add(on(at)) == Tape::kNext); }
        assert(std::fabs(t.end() - at) < 0.0013 && t.start() == 0);
        for (double x = 0.3; x < 11.5; x += 0.0137) {
            const State s = t.at(x), e = [&] { State q; static_cast<Sample&>(q) = on(x); return q; }();
            assert(length(s.pos - e.pos) < 0.03 && length(s.vel - e.vel) < 0.08 && length(turnBetween(s.q, e.q)) < 0.002);
            assert(near_(s.turn, {0, 0, w}, 0.02) && s.gear == 3 && std::fabs(s.gas - 0.5f) < 1e-6);
        }
        assert(near_(t.at(-5).pos, t[0].pos, 1e-9) && near_(t.at(99).pos, t[t.size() - 1].pos, 1e-9));
        assert(t.add(on(at + 0.004)) == Tape::kNext && std::fabs(t.end() - at) < 0.0013);           // too soon: left out
        // Away from the car and back in where it stood: the drive goes on, without the gap.
        t.interrupt(); Sample s = on(at); s.t += 300; const double end = t.end(); const size_t n = t.size();
        assert(t.add(s) == Tape::kStitched && t.size() == n + 1 && t.end() - end < 0.05);
        s.t += 0.03; assert(t.add(s) == Tape::kNext && std::fabs(t.end() - end - 0.0633) < 0.002);
        // Moved elsewhere, stopped or not: a new drive.
        s.t += 0.03; s.pos.x += 50; assert(t.add(s) == Tape::kNew && t.size() == 1 && t.end() == 0);
        assert(!t.lost.empty() && t.gapM > 45 && t.gapS < 0.05);          // whoever wants it can keep the drive before
        t.interrupt(); s.t += 5; s.pos.x += 3; assert(t.add(s) == Tape::kNew);
        {   // no teleport: one tick took two seconds at speed, or the pause menu came up while driving. But a leap within a tick is one, at any speed.
            Tape f; Sample k; k.vel = {60, 0, 0}; for (int i = 0; i < 100; ++i) { k.t += 0.03; k.pos.x += 1.8; assert(i == 0 || f.add(k) == Tape::kNext || f.size() == 1); }
            k.t += 2; k.pos.x += 118; assert(f.add(k) == Tape::kNext && std::fabs(f[f.size() - 1].t - f[f.size() - 2].t - 2) < 0.01);
            f.interrupt(); k.t += 0.2; k.pos.x += 12.5; assert(f.add(k) == Tape::kNext && f.size() > 90);
            k.t += 0.03; k.pos.x += 30; assert(f.add(k) == Tape::kNew);
            k.vel = {}; f.add(k); k.t += 2; k.pos.x += 20; assert(f.add(k) == Tape::kNew);
            const auto all = f.take(); assert(!all.empty() && f.empty());
        }
        t.interrupt(); s.t += 5; s.q = fromBasis(fromEuler({0, 0, 170})); assert(t.add(s) == Tape::kNew);
    }
    {   // a wall: the speed goes in one sample; between them nothing shoots past
        Tape t; Sample s; double x = 0;
        for (int i = 0; i < 100; ++i) { s.t = i * 0.033; s.pos = {x, 0, 0}; s.vel = {i < 60 ? 30.0 : 0.0, 0, 0}; t.add(s); x += i < 59 ? 30 * 0.033 : 0; }
        for (double at = 1.5; at < 2.6; at += 0.001) assert(t.at(at).pos.x < x + 0.3 && t.at(at).pos.x >= t.at(at - 0.001).pos.x - 0.02);
    }
    {   // it keeps the last minutes only, and shows the part that moves
        Tape t; t.keep = 60; Sample s; double x = 0;
        for (int i = 0; i < 6000; ++i) {
            const double sec = i * 0.03; const double v = sec < 125 ? 0 : sec < 160 ? 12 : 0;
            s.t = sec; s.pos = {x, 0, 0}; s.vel = {v, 0, 0}; t.add(s); x += v * 0.03;
        }
        assert(t.end() - t.start() < 82 && 160 - 125 + 20 <= t.end() - t.start());                  // (60 s back from where it stopped, and 20 s of standing)
        const auto p = t.part(120); assert(p.ok && std::fabs(p.length() - 37.5) < 0.3);
        const auto q = t.part(30); assert(q.ok && std::fabs(q.length() - 30) < 0.3);                      // counted from where it last drove
        assert(t.part(5).ok && std::fabs(t.part(5).length() - 5) < 0.1);
        Tape u; for (int i = 0; i < 900; ++i) { s.t = i * 0.03; s.vel = {}; u.add(s); } assert(!u.part(60).ok);      // it only stood there
        t.clear(); assert(t.empty() && !t.part(60).ok && t.add(s) == Tape::kFirst && !t.part(60).ok);
    }
    {   // the clock: the game's timer, through a pause menu, slow motion and its wrap
        GameTime g; double real = 10; uint32_t ms = 0xFFFFFF00u; g.step(true, ms, real);
        for (int i = 0; i < 100; ++i) { ms += 33; real += 0.0331; assert(std::fabs(g.step(true, ms, real) - 0.033) < 1e-9); }
        assert(g.known && g.good()); real += 30; assert(g.step(true, ms, real) == 0);
        for (int i = 0; i < 200; ++i) { ms += 8; real += 0.033; assert(std::fabs(g.step(true, ms, real, 0.25) - 0.008) < 1e-9); }
        assert(g.good());
        // A timer that stands still, or can't be read: the real clock, at the speed asked for.
        for (int i = 0; i < 100; ++i) { real += 0.033; g.step(true, ms, real); }
        assert(!g.good()); real += 0.033; assert(std::fabs(g.step(true, ms, real) - 0.033) < 1e-6);
        real += 0.04; assert(std::fabs(g.step(true, ms, real, 0.25) - 0.01) < 1e-6);
        real += 9; assert(g.step(false, 0, real) <= 0.2);
        for (int i = 0; i < 100; ++i) { ms += 33; real += 0.033; g.step(true, ms, real); }
        assert(g.good());                                                                           // it runs again
    }
    {   // how the game takes a turning speed
        for (double heading : {60.0, 95.0, 180.0, 230.0, 300.0}) {
            const Quat q = fromBasis(fromEuler({1, 2, heading})); assert(TurnTest::facing(q));
            auto is = [&](Vec got) { TurnTest t; for (int i = 0; i < 2; ++i) t.see(q, turned(q, got * 0.033), 0.033); return t.answer(); };
            assert(is(TurnTest::ask()) == TurnAxes::kWorld && is(rotate(q, TurnTest::ask())) == TurnAxes::kCar);
            assert(is({}) == TurnAxes::kNone && is(TurnTest::ask() * (3.14159 / 180)) == TurnAxes::kNone && is({0, 0, 3}) == TurnAxes::kNone);
            assert(is(TurnTest::ask() * 0.8 + Vec{0, 0.15, 0.1}) == TurnAxes::kWorld);
        }
        for (double heading : {0.0, 20.0, -30.0}) assert(!TurnTest::facing(fromBasis(fromEuler({0, 0, heading}))));
        assert(TurnTest().answer() == TurnAxes::kUnknown);
    }

    // The same line again, with the car's own physics doing most of it.
    const Rec r = record(75, 5);
    printf("the drive: %.0f s, %.0f km/h at most, %.0f s of sliding\n", r.tape.end(), r.top * 3.6, r.slid);
    assert(r.top > 18 && r.slid > 4);
    struct Case { const char* name; Way w; double off, worst, turn, kick; } cases[] = {
        {"as it was", {}, 0.004, 0.03, 0.15, 0.06},
        {"30 frames a second", {30, 1, 1}, 0.004, 0.03, 0.15, 0.07},
        {"a tick every 2 to 4 frames", {60, 2, 4}, 0.008, 0.06, 0.3, 0.12},
        {"hitches", {60, 1, 2, true, 1, 1, 1, true}, 0.008, 0.08, 0.3, 0.10},
        {"a quarter of the speed", {60, 1, 2, true, 1, 1, 0.25}, 0.004, 0.03, 0.15, 0.05},
        {"less grip", {60, 1, 2, true, 0.75}, 0.01, 0.05, 0.4, 0.12},
        {"lighter, more grip", {60, 1, 2, true, 1.3, 0.8}, 0.02, 0.06, 0.5, 0.2},
        {"its inputs don't arrive", {60, 1, 2, false}, 0.03, 0.08, 1.2, 0.3},
        {"no timer", {60, 1, 2, true, 1, 1, 1, false, false}, 0.03, 0.12, 0.4, 0.25},
    };
    for (const Case& c : cases) {
        const Got g = follow(c.w.goodTimer ? r : record(75, 5, 60, false), c.w);
        printf("%-28s off %.3f m (most %.3f), turned %.2f deg (most %.2f), pushes %.3f m/s, %.3f to the side, %.3f rad/s, put %d\n", c.name, g.off, g.worst, g.turn, g.worstTurn, g.kick, g.kickSide, g.spin, g.puts);
        assert(g.off < c.off && g.worst < c.worst && g.turn < c.turn && g.kick < c.kick && g.puts == 0);
    }
    {   // the turning speed has no effect in this game: it is put right every now and then, and stays near
        Way w; w.turns = false; const Got g = follow(r, w); assert(g.off < 0.05 && g.worstTurn < 60);
    }
    {   // something in its way: it can't get on, so it is put past it; far off: put at once; standing: left alone
        Follower f; State s; s.vel = {15, 0, 0}; int put = 0; Pose stuck;
        for (int i = 0; i < 120 && !put; ++i) { s.pos.x += 0.5; const Push p = f.step(s, stuck, 0.033); if (p.put) put = i + 1; }
        assert(put > 3 && put < 40);
        f.reset(); s.pos = {100, 0, 0}; assert(f.step(s, {{90, 0, 0}, {}}, 0.03).put && !f.step(s, {{98.5, 0, 0}, {}}, 0.03).put);
        s.q = fromBasis(fromEuler({0, 0, 80})); assert(f.step(s, {{100, 0, 0}, {}}, 0.03).put);
        s = {}; assert(f.step(s, {{0.01, 0, 0}, {}}, 0.03).rest && !f.step(s, {{0.2, 0, 0}, {}}, 0.03).rest);
        const Push p = f.step(s, {{0.2, 0, 0}, {}}, 0.03); assert(p.vel.x < -1 && p.vel.x > -1.5);
        s.vel = {40, 0, 0}; assert(length(f.step(s, {{-4, 0, 0}, {}}, 0.25).vel - s.vel) < 11.1);     // never a leap
    }

    {   // the order of things, start to end
        Show s; s.begin(3, 10, 30); double t = 0; Show::Now n; bool lit = false; int puts = 0, restores = 0, cuts = 0; double firstLight = 0;
        auto run = [&](double seconds, bool ready = true) {
            for (double e = t + seconds; t < e; t += 0.03) { n = s.step(0.03, 0.03 * n.rate, ready); if (n.put) { ++puts; assert(n.dark == 1); } restores += n.restore; cuts += n.cut; if (n.dark < 1 && cuts && !lit) { lit = true; firstLight = n.t; } }
        };
        run(0.15); assert(n.dark > 0.5 && !puts); run(0.3); assert(puts == 1 && n.phase == Show::kPlacing && n.hold && std::fabs(n.t - 9.5) < 1e-9);
        run(3, false); assert(n.hold && n.dark == 1 && !cuts);                                       // the road isn't there yet
        run(0.1); assert(cuts == 1 && n.phase == Show::kRunning && s.runningIn() && n.dark == 1 && n.rate == 1);
        run(1.0); assert(lit && firstLight >= 9.99 && firstLight < 10.1 && n.dark == 0);
        s.nextSpeed(1); run(1); assert(n.rate == 0.5); s.nextSpeed(1); assert(kSpeeds[s.speed] == 0.25); s.nextSpeed(1); run(1); assert(n.rate == 2); s.nextSpeed(1); assert(s.speed == 0);
        s.pause(); run(0.1); const double held = n.t; run(5); assert(n.t == held && n.rate == 0 && n.dark == 0);
        s.seek(-5); run(2); assert(puts == 2 && s.paused && n.rate == 0 && std::fabs(n.t - std::max(10.0, held - 5)) < 0.05 && n.dark == 0);
        s.pause(); run(0.5); assert(n.rate == 1 && n.t > held - 5);
        s.seek(5); s.seek(5); run(2); assert(puts == 3 && n.t > held + 4 && n.t < held + 13);        // two presses, one jump
        s.seek(99); run(3); assert(s.ended && n.t == 30 && n.rate == 0 && s.on());
        s.pause(); run(2); assert(!s.ended && n.t < 13 && n.rate == 1 && puts == 5);                 // again from the start
        s.leave(); run(0.4); assert(puts == 6 && restores == 0 && n.phase == Show::kReturning); run(1); assert(restores == 1 && !s.on() && n.dark == 0);
        run(1); assert(restores == 1 && puts == 6);
        s.begin(0, 0, 9); s.longWay = true; run(0.3); s.longWay = true; run(0.9); assert(n.hold); run(0.6); assert(!n.hold);
        s.leave(); s.leave(); s.seek(3); s.pause(); run(2.5); assert(!s.on() && restores == 2);
        s.begin(0, 0, 9); run(25, false); assert(s.late && n.phase != Show::kPlacing);               // the road never came: it doesn't hang
        s.leave(); run(25, false); assert(!s.on() && restores == 3);
    }
    {   // any keys at any moment: never put anything in the light, always home once at the end
        std::mt19937 rng(3);
        for (int round = 0; round < 300; ++round) {
            Show s; s.begin(0, 2, 2 + 3 + rng() % 20); Show::Now n; double before = 0; int restores = 0; bool everPut = false; double lastHold = 0;
            for (int i = 0; i < 4000 && (s.on() || i == 0); ++i) {
                if (rng() % 25 == 0) switch (rng() % 7) { case 0: s.pause(); break; case 1: s.seek(5); break; case 2: s.seek(-5); break; case 3: s.nextSpeed(1); break; case 4: s.seek(-0.1); break; default: break; }
                if (i > 3000 || rng() % 900 == 0) s.leave();
                n = s.step(0.005 + (rng() % 40) * 0.001, 0.03 * n.rate, rng() % 4 != 0);
                if (n.put) { assert(before == 1 && n.dark == 1); everPut = true; }
                if (n.hold) { assert(n.dark == 1); lastHold += 1; }
                assert(n.t >= 0 && n.t <= s.to() + 1e-9 && n.dark >= 0 && n.dark <= 1 && n.rate >= 0 && n.rate <= 2);
                restores += n.restore; before = n.dark;
            }
            assert(!s.on() && restores == 1 && everPut && lastHold > 0);
        }
    }
    {   // hits: one new shape each, when the car has come to rest from it
        Hits h; int kept = 0; std::vector<double> since; double health = 1000; std::mt19937 rng(2);
        for (int i = 0; i < 3000; ++i) {
            const double t = i * 0.1;
            health -= i == 400 ? 40 : i == 402 ? 25 : i == 403 ? 3 : 0;                 // one crash, in steps
            if (i >= 900 && i < 960) health -= 1;                                                               // along a wall for six seconds
            if (i == 1500) health = 1000;                                                                        // repaired
            if (h.step(t, health + (rng() % 100) * 0.001)) { ++kept; since.push_back(h.since); assert(std::fabs(h.health() - health) < 0.2); }
        }
        assert(since.size() >= 4 && std::fabs(since.front() - 40) < 0.11 && std::fabs(since.back() - 150) < 0.11 && kept <= 7 && !h.moving());
        std::deque<Shape> all; assert(shapeAt(all, 5) == -1); all = {{10, 1, 1000}, {40, 2, 932}, {90, 3, 900}};
        assert(shapeAt(all, 0) == 0 && shapeAt(all, 39.9) == 0 && shapeAt(all, 40) == 1 && shapeAt(all, 89) == 1 && shapeAt(all, 500) == 2);
    }
    {   // the light and the weather along the way
        assert(apart(10, 86390) == 20 && apart(86390, 10) == 20 && apart(0, 43200) == 43200 && apart(7200, 3600) == 3600);
        Skies k; assert(!k.at(5).ok()); k.add({}); assert(!k.size());                                 // (not read: nothing to keep)
        for (int i = 0; i < 300; ++i) { Sky s; s.t = i * 0.5; const int c = (86000 + i * 15) % 86400; s.h = c / 3600; s.m = c / 60 % 60; s.s = c % 60; s.weather = i < 100 ? 1 : 2; k.add(s); }
        assert(k.size() == 150);                                                                        // one a second, whatever it is given
        for (double t : {0.0, 20.4, 49.9, 77.0, 149.0}) { const Sky s = k.at(t); assert(s.ok() && s.t <= t && t - s.t <= 1 && apart(s.seconds(), (86000 + int(t * 30)) % 86400) <= 31); }
        assert(k.at(49).weather == 1 && k.at(51).weather == 2 && k.at(1e6).t == 149);
        k.trim(100.5); assert(k.at(0).t == 100 && k.at(100.7).t == 100 && k.size() == 50); k.trim(1e6); assert(k.size() == 1 && k.at(0).ok()); k.clear(); assert(!k.at(0).ok());
        Sky a; a.h = 12; a.t = 10; a.weather = 7; a.next = 8; a.mix = 0.2f; a.rain = 0.4f; Sky b = a; b.t = 11; b.mix = 0.4f; b.rain = 0.2f; Sky c = b; c.t = 12; c.weather = 8; c.next = 9; c.mix = 0; k.add(a); k.add(b); k.add(c);
        assert(std::fabs(k.at(10.5).mix - 0.3f) < 1e-5 && std::fabs(k.at(10.5).rain - 0.3f) < 1e-5 && k.at(11.5).mix == 0.4f && k.at(12.5).weather == 8 && a.most() == 7);      // a new pair: not mixed with the old one
        a.mix = 0.5f; assert(a.most() == 8); a.next = 0; assert(a.most() == 7);
    }
    char b[16]; clockText(75.9, b, sizeof b); assert(!std::strcmp(b, "1:15")); clockText(-1, b, sizeof b); assert(!std::strcmp(b, "0:00"));
    printf("replay ok\n");
}
