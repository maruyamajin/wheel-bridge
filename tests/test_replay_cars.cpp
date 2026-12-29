// The other cars of a replay in the real plugin code (Windows only): traffic drives about
// in the small game of replay_world.h, and in the replay each car has to be where it was.
#include "replay_world.h"
namespace ot = rp::others;
using wb::cam::length;
using wb::replay::turnBetween;

// Where everybody was, by the tape's time. Every car has a model of its own here.
struct Truth { std::vector<double> t; std::vector<V> pos; std::vector<wb::cabin::Quat> q; std::set<uint32_t> parts; bool driven = false, siren = false; };
static std::map<uint64_t, Truth> g_truth;
struct Snap { V pos; wb::cabin::Quat q; uint64_t model = 0; bool ours = false, seen = false, solid = true, passes = false; };
static std::map<uint64_t, Snap> g_before;                        // what the plugin's last tick saw
static V g_mineBefore;
static double g_noted = -1, g_callSum = 0;
static int g_callTicks = 0;
static bool was(const Truth& u, double t, V& pos, wb::cabin::Quat& q) {
    const auto i = std::lower_bound(u.t.begin(), u.t.end(), t);
    if (i == u.t.end() || i == u.t.begin()) return false;
    const size_t b = size_t(i - u.t.begin()), a = b - 1;
    const double gap = u.t[b] - u.t[a], k = (t - u.t[a]) / std::max(1e-6, gap);
    if (gap > 0.5) return false;
    pos = u.pos[a] + (u.pos[b] - u.pos[a]) * k; q = wb::replay::turned(u.q[a], turnBetween(u.q[a], u.q[b]) * k);
    return true;
}
struct Verdict { double worst = 0, sum = 0, turned = 0, nearest = 1e9; int n = 0, expected = 0, missing = 0, late = 0, most = 0; } g_v;
static int g_reach = 60;                                         // everybody as near as that has to be there
static bool g_lenient = false;                                   // (they need not all be there)
static bool g_looks = true;                                      // each looks as it did
static int g_soft = 0;                                             // how many came into the picture that way
static void watchAll() {
    const auto& r = rp::g_run;
    g_callSum += w.calls; ++g_callTicks;
    const double t = r.tape.size() >= 2 ? r.tape.end() : -1;
    if (t < g_noted) g_truth.clear();                            // a new drive
    if (!rp::active() && t > g_noted) for (auto& [id, s] : g_before) if (!s.ours) if (const auto o = w.others.find(id); o != w.others.end()) {
        Truth& u = g_truth[s.model]; u.t.push_back(t); u.pos.push_back(s.pos); u.q.push_back(s.q); u.parts = o->second.parts; u.driven = bool(o->second.drive); u.siren = o->second.siren;
    }
    g_noted = t;
    if (r.show.on() && r.show.phase == Show::kRunning && !r.show.runningIn() && r.rolling && r.now.rate > 0) {
        std::map<uint64_t, const Snap*> seen;
        for (auto& [id, s] : g_before) {
            if (s.ours && s.seen) { assert(!seen.count(s.model)); seen[s.model] = &s; }
            if (!s.ours && !s.passes && s.seen) g_v.nearest = std::min(g_v.nearest, std::hypot(s.pos.x - g_mineBefore.x, s.pos.y - g_mineBefore.y));
        }
        g_v.most = std::max(g_v.most, int(seen.size()));
        for (auto& [model, s] : seen) {
            const auto u = g_truth.find(model); assert(u != g_truth.end());
            V p; wb::cabin::Quat q; if (!was(u->second, r.now.t, p, q)) continue;
            const double off = length(s->pos - p), turn = length(turnBetween(s->q, q)) * 57.3;
            g_v.worst = std::max(g_v.worst, off); g_v.sum += off; g_v.turned = std::max(g_v.turned, turn); ++g_v.n;
        }
        for (auto& [model, u] : g_truth) {
            V p, before; wb::cabin::Quat q; if (!u.driven || model == kBikeModel || !was(u, r.now.t, p, q) || length(p - g_mineBefore) > g_reach || !was(u, r.now.t - 0.6, before, q)) continue;
            ++g_v.expected; if (!seen.count(model)) { ++g_v.missing; if (!g_lenient && g_v.missing < 4) SAY("  missing: %llX at %.2f, %.0f m away\n", static_cast<unsigned long long>(model), r.now.t, length(p - g_mineBefore)); }
        }
        for (auto& [id, o] : w.others) if (o.ours && o.visible && r.now.t > 0) {
            const Truth& u = g_truth[o.model]; if (u.t.empty()) continue;
            if (g_looks) assert(o.parts == u.parts);
            if (!(o.safe && o.mission && !o.handbrake && o.passes && o.siren == u.siren && o.engine == u.driven)) { SAY("%llX: safe %d mission %d handbrake %d passes %d siren %d/%d engine %d/%d\n", static_cast<unsigned long long>(o.model), o.safe, o.mission, o.handbrake, o.passes, o.siren, u.siren, o.engine, u.driven); assert(false); }
            if (o.driver.valid()) { const SomePed* d = pedOf(o.driver.a, o.driver.b); assert(d && d->deaf && d->safe && d->visible && d->model); } else assert(!u.driven || w.pedFails);
        }
        // Nobody pops up in the picture: whoever comes then is see-through first.
        if (w.black < 0.5 && w.blackNow < 0.5) for (auto& [id, o] : w.others) if (o.ours && o.visible) { const auto b = g_before.find(id); if (b != g_before.end() && !b->second.seen) { ++g_soft; assert(o.alpha <= 34); } }
        // Nobody appears out of nothing in the middle of the picture.
        if (w.black < 0.5) for (auto& [id, o] : w.others) if (o.ours && o.visible) { const auto b = g_before.find(id); V p; wb::cabin::Quat q; if (b != g_before.end() && !b->second.seen && was(g_truth[o.model], r.now.t - 1.0, p, q) && length(p - w.car.pos) < 145) { ++g_v.late; if (!g_lenient) SAY("  late: %llX at %.2f, %.0f m away\n", static_cast<unsigned long long>(o.model), r.now.t, length(p - w.car.pos)); } }
    }
    g_before.clear(); for (auto& [id, o] : w.others) g_before[id] = {o.car.pos, o.car.q, o.model, o.ours, o.visible, o.solid, o.passes}; g_mineBefore = w.car.pos;
}
static void go(double seconds) { runFor(seconds, watchAll); }
static int ours() { int n = 0; for (auto& [id, o] : w.others) n += o.ours; for (auto& [id, p] : w.peds) n += p.ours; return n; }
static bool until(const std::function<bool()>& done, double most) { const double end = g_simT + most; bool ok = false; loop([&] { watchAll(); ok = done(); return !ok && g_simT < end; }); return ok; }
static void setNumber(const wchar_t* key, const wchar_t* v) { iniWrite(L"Replay", key, v, iniFile().c_str()); }

// Traffic: some on the road you drive, some on a ring around it.
static uint64_t g_nextModel = 0x1000;
static void traffic(int near_, int far_, int parked) {
    static const std::vector<V> ring{{-60, -90, 0}, {-70, 60, 0}, {-20, 170, 0}, {120, 190, 0}, {230, 90, 0}, {220, -60, 0}, {110, -120, 0}, {0, -120, 0}};
    std::mt19937 rng(8);
    for (int i = 0; i < near_ + far_; ++i) {
        replaycar::Driver d; if (i >= near_) d.course = ring;
        const size_t from = (i * 2 + 1) % d.course.size(); d.next = (from + 1) % d.course.size(); d.top = 11 + rng() % 7;
        const V a = d.course[from], b = d.course[d.next];
        Other& o = addCar({a.x + (rng() % 5) - 2.0, a.y + (rng() % 5) - 2.0, 0}, std::atan2(-(b.x - a.x), b.y - a.y), i == near_ + 1 ? kBikeModel : g_nextModel++, true);
        auto who = std::make_shared<replaycar::Driver>(d);
        o.drive = [who](replaycar::Car& c, double dt) { auto in = who->drive(c, dt); in.hand = false; return in; };
        o.siren = i == 2;
    }
    for (int i = 0; i < parked; ++i) addCar({-250.0 + double(rng() % 700), -260.0 + double(rng() % 700), 0}, 0.1 * i, g_nextModel++, false);
}
static void clean() { for (auto i = w.others.begin(); i != w.others.end();) if (i->second.drive || !i->second.ours) { w.peds.erase(i->second.driver.a); i = w.others.erase(i); } else ++i; }

static void say(const char* name) {
    SAY("%-32s %2d at a time, off by %.3f m (most %.3f), turned %.1f deg at most; %d of %d looks somebody was missing, %d came late, nearest other %.1f m; %.0f calls a tick, %d at most\n", name, g_v.most, g_v.sum / std::max(1, g_v.n), g_v.worst, g_v.turned, g_v.missing, g_v.expected, g_v.late, g_v.nearest, g_callSum / std::max(1, g_callTicks), w.mostCalls);
}
static void whole(const char* name, double bound) {                 // one replay, start to end, and out
    g_v = {}; w.mostCalls = 0; g_callSum = g_callTicks = 0;
    const V home = w.car.pos; const size_t before = w.others.size(); (void)before;
    replayKey(); assert(until([] { return rp::active(); }, 2) && iniBool(L"Replay", L"Running", false) == ot::g_crew.on);
    assert(until([] { return rp::g_run.show.ended; }, 300)); say(name);
    assert(g_v.n > 500 && g_v.worst < bound && (g_v.turned < 12 || w.deaf || w.asleep) && (g_lenient || g_v.late == 0) && g_v.nearest > 1.8);
    if (!g_lenient) assert(g_v.missing == 0 && g_v.expected > 500);
    press(VK_BACK); go(4); assert(!rp::active() && ours() == 0 && length(w.car.pos - home) < 0.2 && !iniBool(L"Replay", L"Running", false));
}

static uint64_t g_victim = 0;
int main() {
    setUp(L"replay-cars-files\\");
    traffic(9, 7, 260);
    const double until_ = g_simT + 50;
    w.driver = [until_](double dt) -> replaycar::Input {
        if (g_simT < until_) return g_driver.drive(w.car, dt);
        const double v = replaycar::dot(w.car.vel, replaycar::rotate(w.car.q, {0, 1, 0})); return {0, 0, std::fabs(v) > 0.3 ? 0.7 : 1.0, false, false};
    };
    setNumber(L"OtherCars", L"0"); go(4); w.mostCalls = 0; go(7); const int aloneMost = w.mostCalls; const double alone = g_callSum / g_callTicks; setNumber(L"OtherCars", L"24");
    w.car.pos = {0, 40, replaycar::hills(0, 40) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver.next = 0;      // (somewhere else: a new drive)
    go(4); w.mostCalls = 0; g_callSum = g_callTicks = 0;
    { Other& v = addCar({78, 124, 0}, 1.2, g_victim = g_nextModel++, false); const uint64_t id = v.e.a; bool pushed = false;
      runFor(46, [&] { watchAll(); Other& o = w.others[id]; if (!pushed && length(o.car.pos - w.car.pos) < 7) { pushed = true; o.car.vel = {5, 3, 1.5}; o.car.w = {0, 0, 2}; } }); assert(pushed); }
    SAY("driven: %.1f s among %d others; %d of them watched; %.0f calls a tick (%.0f without them), %d at most (%d)\n", rp::g_run.tape.end(), int(w.others.size()), int(ot::g_watch.all().size()), g_callSum / g_callTicks, alone, w.mostCalls, aloneMost);
    assert(g_callSum / g_callTicks < alone + 20 && w.mostCalls < aloneMost + 60);
    const uint64_t victim = g_victim;
    assert(g_truth.count(victim));
    const auto roll = [] { ot::g_crew.roll = {}; ot::g_crew.glide = ot::g_crew.settled = ot::g_crew.wake = false; };
    whole("carried along, as it comes", 0.35); assert(ot::g_crew.glide && g_soft > 0); roll();
    whole("on their own wheels", 0.35);
    assert(w.made > 10 && w.partsPut > 10 && w.partsTaken >= w.made * 5 && !ot::g_crew.glide && ot::g_crew.roll.known());
    {   // pushed away by you: it stands there until then, and nobody is there twice
        int still = 0, moving = 0; replayKey(); until([&] { int n = 0; for (auto& [id, o] : w.others) if (o.model == victim && (o.ours || o.visible)) { ++n; assert(o.ours || !rp::g_run.taken || !ot::g_crew.cleared); if (o.ours && o.visible) (o.car.frozen ? still : moving)++; } assert(n < 2 || !ot::g_crew.cleared); return rp::active() && rp::g_run.show.ended; }, 300);
        SAY("the one that was hit: stands for %d ticks, moves for %d\n", still, moving); assert(still > 20 && moving > 20); press(VK_BACK); go(4); assert(ours() == 0);
    }
    w.emptyBrakes = true; roll(); whole("they stand on their brakes", 0.35); assert(ot::g_crew.glide); whole("carried along from the start", 0.35); w.emptyBrakes = false; roll();
    // They don't move however they are pushed: their physics are asleep, or they never do. Then they are put a frame ahead, so they are where your car is in time.
    w.asleep = true; roll(); whole("asleep: switched on", 6); assert(ot::g_crew.wake && !ot::g_crew.glide); whole("awake from the start", 0.35); assert(!ot::g_crew.glide); w.asleep = false; roll();
    w.deaf = true; roll(); g_lenient = true; whole("they never move by themselves", 6); g_lenient = false; assert(ot::g_crew.glide && ot::g_crew.ahead() > 0); whole("put a frame ahead", 6); SAY("  on average %.3f m\n", g_v.sum / g_v.n); assert(g_v.sum / g_v.n < 0.25); w.deaf = false; roll();
    w.turns = wb::replay::TurnAxes::kNone; askAgain(); whole("turning speed does nothing", 0.6);
    w.turns = wb::replay::TurnAxes::kCar; askAgain(); whole("turned about their own axes", 0.35); w.turns = wb::replay::TurnAxes::kWorld; askAgain();
    w.fps = 30; w.tickMost = 1; whole("30 frames a second", 0.35); w.fps = 60; w.tickLeast = 2; w.tickMost = 4; whole("few ticks", 0.6); w.tickLeast = 1; w.tickMost = 2; w.hitches = true; whole("hitches", 0.6); w.hitches = false;
    w.pedFails = true; whole("nobody at the wheel", 0.35); w.pedFails = false; assert(ot::g_crew.pedFails >= 4 && ot::g_crew.pedFails <= 6); ot::g_crew.pedFails = 0;
    g_lenient = true; w.spawnTicks = 45; whole("it takes the game long", 0.35); w.spawnTicks = 5;
    setNumber(L"OtherCars", L"5"); whole("five at most", 0.35); assert(g_v.most <= 5 && g_v.most >= 4);
    const V home = w.car.pos; const auto homeQ = w.car.q; const auto tape = rp::g_run.tape; const auto watched = ot::g_watch; const auto truth = g_truth;
    const auto again = [&] { w.car.pos = home; w.car.q = homeQ; w.car.vel = w.car.w = {}; w.inCar = true; w.dead = w.cutscene = w.fading = false; go(1); rp::g_run.tape = tape; ot::cut(); ot::g_watch = watched; ot::g_watch.cut(); g_truth = truth; g_noted = tape.end(); };
    {   // none: an empty road, as before
        const int made = w.made; setNumber(L"OtherCars", L"0"); replayKey(); go(12); assert(rp::active() && w.made == made && ours() == 0); press(VK_BACK); go(4); setNumber(L"OtherCars", L"24"); assert(!rp::active()); again();
    }
    {   // somebody has parked where you drive, and where you stood
        g_lenient = false; whole("everybody again", 0.35); again(); const auto& r = rp::g_run; std::vector<uint64_t> ids; const size_t before = w.others.size();
        for (double t : {9.0, 20.0, 31.0}) { const V p = r.tape.at(t).pos; ids.push_back(addCar({p.x + 0.8, p.y + 0.5, 0}, t, g_nextModel++, false).e.a); }
        uint64_t mine = 0; replayKey(); g_v = {};
        until([&] { return rp::active() && r.show.ended; }, 300);
        const auto parkAtHome = [&] { mine = addCar({home.x + 1, home.y, 0}, 0, g_nextModel++, false).e.a; }; parkAtHome();
        for (uint64_t id : ids) assert(w.others.count(id) && !w.others[id].visible && !w.others[id].solid); SAY("nearest %.2f\n", g_v.nearest); assert(g_v.nearest > 2); press(VK_BACK); go(4); assert(!rp::active() && !w.others.count(mine) && ours() == 0 && length(w.car.pos - home) < 0.2);
        for (uint64_t id : ids) { assert(w.others.count(id) && w.others[id].visible && w.others[id].solid && !w.others[id].car.frozen); w.others.erase(id); } SAY("parked in the way: out of sight, and back, %d cars are left of %d\n", int(w.others.size()), int(before));
        again(); replayKey(); go(9); parkAtHome(); go(0.5); assert(w.others.count(mine)); press(VK_BACK); go(4); assert(!rp::active() && !w.others.count(mine));       // (left early: home is far from the line just then)
        // A script's own car stays, and lets you through.
        again(); { const V p = r.tape.at(12).pos; Other& o = addCar({p.x + 0.8, p.y, 0}, 0, g_nextModel++, false); o.mission = true; ids = {o.e.a}; } replayKey(); go(14); assert(w.others.count(ids[0]) && w.others[ids[0]].passes); press(VK_BACK); go(4); w.others.erase(ids[0]); again();
    }
    {   // back and on, faster and slower: everybody is where they were at that moment
        g_lenient = true; g_v = {}; const auto& r = rp::g_run; replayKey(); until([&] { return r.show.t() > 22; }, 60); assert(g_v.n > 300);
        press(VK_LEFT); press(VK_LEFT); go(4); press('S'); go(5); press(VK_RETURN); go(3); { int n = 0; for (auto& [id, o] : w.others) if (o.ours && o.visible) { assert(o.car.frozen); ++n; } assert(n > 5); } press(VK_RETURN); go(3); press('S'); go(3); press('S'); go(2); press('S'); go(2);
        say("back, slow, still"); assert(g_v.worst < 0.35 && g_v.missing < g_v.expected / 50 + 2); press(VK_BACK); go(4); assert(ours() == 0); again();
        std::mt19937 rng(21); static const int keys[] = {VK_RETURN, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_RIGHT};
        for (int round = 0; round < 10; ++round) {
            g_v = {}; replayKey(); go(0.1 + (rng() % 100) * 0.03); const double end = g_simT + 12; runFor(12, [&] { watchAll(); if (rng() % 25 == 0) press(keys[rng() % 6]); }); (void)end;
            assert(g_v.worst < 0.6); if (rp::active()) { press(VK_ESCAPE); go(0.2); if (rp::active() && !rp::g_run.show.leaving()) press(VK_ESCAPE); } go(5); assert(!rp::active() && ours() == 0 && length(w.car.pos - home) < 0.3); again();
        }
        SAY("any keys: nobody out of place, and nobody left\n");
    }
    {   // stopped short, by anything, also while they are being made: nobody is left
        const std::pair<const char*, std::function<void()>> ends[] = {{"the driver gets out", [] { w.inCar = false; }}, {"the driver dies", [] { w.dead = true; }}, {"a cutscene", [] { w.cutscene = true; }}, {"out", [] { press(VK_BACK); }}, {"unloaded", [] { unload(); }}};
        for (int slow : {5, 25}) for (const auto& e : ends) for (double after : {0.3, 0.55, 0.8, 1.4, 6.0}) {
            w.spawnTicks = slow; replayKey(); go(after); e.second(); if (!std::strcmp(e.first, "unloaded")) assert(ours() == 0); go(3); assert(!rp::active()); if (ours()) SAY("%s after %.2f s: %d left\n", e.first, after, ours()); assert(ours() == 0 && !iniBool(L"Replay", L"Running", false)); again();
        }
        w.spawnTicks = 5; SAY("stopped short: nobody is left\n");
    }
    {   // it makes no cars: the replay goes on without them, and doesn't wait for ever
        w.spawnFails = true; g_v = {}; const double t0 = g_simT; replayKey(); assert(until([] { return rp::g_run.show.phase == Show::kRunning; }, 20)); SAY("no cars from the game: it runs after %.1f s\n", g_simT - t0); assert(g_simT - t0 < 7);
        until([] { return rp::g_run.show.ended; }, 300); assert(ot::g_broken && ours() == 0); press(VK_BACK); go(4); again(); replayKey(); assert(until([] { return rp::g_run.show.phase == Show::kRunning; }, 3)); press(VK_BACK); go(4); w.spawnFails = false; ot::g_broken = false; again();
    }
    {   // another ViceHook: it lists what is near by itself, or lists nothing at all
        ot::hook().around = [](int kind, const Point* at, float reach, Entity* out, int cap) { assert(kind == 1 && reinterpret_cast<uintptr_t>(at) % 16 == 0); int n = 0; for (auto& [id, o] : w.others) if (length(o.car.pos - V{at->x, at->y, at->z}) < reach) { if (n < cap) out[n] = o.e; ++n; } return n; };
        w.driver = nullptr; g_lenient = false; const double end = g_simT + 25; w.car.pos = {0, 40, replaycar::hills(0, 40) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver.next = 0; clean(); traffic(6, 5, 60);
        w.driver = [end](double dt) -> replaycar::Input { if (g_simT < end) return g_driver.drive(w.car, dt); const double v = replaycar::dot(w.car.vel, replaycar::rotate(w.car.q, {0, 1, 0})); return {0, 0, std::fabs(v) > 0.3 ? 0.7 : 1.0, false, false}; };
        go(31); whole("the newer list", 0.35);
        const int made = w.made; ot::hook().around = nullptr; const auto all = ot::hook().all; ot::hook().all = nullptr; g_lenient = true; replayKey(); go(10); assert(rp::active() && w.made == made); press(VK_BACK); go(4); ot::hook().all = all; go(1);
    }
    {   // a car on your own hook: it comes along by itself, nobody plays it, and it is still yours afterwards
        clean(); g_lenient = true; Other& o = addCar({0, 30, 0}, 0, g_nextModel++, false); o.towed = true; const uint64_t id = o.e.a, model = o.model; traffic(3, 0, 4);
        w.car.pos = {0, 40, replaycar::hills(0, 40) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver.next = 0; const double end = g_simT + 15; w.driver = [end](double dt) -> replaycar::Input { if (g_simT < end) return g_driver.drive(w.car, dt); const double v = replaycar::dot(w.car.vel, replaycar::rotate(w.car.q, {0, 1, 0})); return {0, 0, std::fabs(v) > 0.3 ? 0.7 : 1.0, false, false}; };
        go(20); for (const auto& t : ot::g_watch.all()) assert(t.model != model); replayKey(); go(10); assert(rp::active() && w.others.count(id) && g_v.most >= 1); press(VK_BACK); go(4); assert(!rp::active() && w.others.count(id) && ours() == 0); w.others.erase(id);
    }
    {   // the game stopped in the middle of one: they are off at the next start
        iniWrite(L"Replay", L"Running", L"1", iniFile().c_str()); rp::g_askedCrash = false; go(0.5); assert(g_cfg.replay.cars == 0 && !g_cfg.replay.damage && iniDouble(L"Replay", L"OtherCars", 12) == 0 && !iniBool(L"Replay", L"Running", false));
        setNumber(L"OtherCars", L"12"); setNumber(L"Damage", L"1"); go(0.5); assert(g_cfg.replay.cars == 12 && g_cfg.replay.damage);
    }
    SAY("replay cars ok\n");
}
