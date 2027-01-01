// A replay in the real plugin code, start to end (Windows only): the script's own loop
// runs against the small game of replay_world.h.
#include "replay_world.h"

struct Seen { double off = 0, worst = 0, turned = 0, first = -1, last = -1, light = 0, filmed = 0; int n = 0; };
static Seen g_seen;
static void look() {                                                // compares the car with the tape, whenever it is shown
    const auto& r = rp::g_run;
    if (!r.show.on() || r.show.phase != Show::kRunning || r.show.runningIn() || !r.rolling) return;
    // (the car has moved on since the tick that set r.now)
    const auto s = r.tape.at(r.now.t + 0);
    const double off = wb::cam::length(r.was - s.pos);
    g_seen.off += off * off; g_seen.worst = std::max(g_seen.worst, off); ++g_seen.n;
    if (g_seen.first < 0) g_seen.first = r.now.t;
    g_seen.last = r.now.t;
    if (r.now.dark < 0.01) { g_seen.light += 1; if (w.scripted && w.cams.count(w.onScreen)) g_seen.filmed += 1; }
}
static bool asBefore(const V& pos, const wb::cabin::Quat& q) {
    const double off = wb::cam::length(w.car.pos - pos), turned = wb::cam::length(wb::replay::turnBetween(w.car.q, q)) * 57.3;
    const bool ok = off < 0.15 && turned < 1.0 && w.forced == 0 && w.scale == 1 && w.carHurt && w.pedHurt && !w.wantedOff && !w.car.frozen && !replaylink::on.load() && w.cams.empty() && !w.scripted && w.blackNow == 0 && w.black == 0;
    if (!ok) SAY("  not as before: %.3f m off, %.2f degrees, speed of the game %.2f, hurt %d %d, wanted off %d, frozen %d, on %d, cameras %d, black %.2f\n", off, turned, w.scale, w.carHurt, w.pedHurt, w.wantedOff, w.car.frozen, int(replaylink::on.load()), int(w.cams.size()), w.black);
    return ok;
}
static void watch(const char* name, double bound, double worst, bool filmed = true) {        // a whole replay, and out
    g_seen = {}; w.jumps = w.seenJumps = 0;
    const V pos = w.car.pos; const auto q = w.car.q;
    replayKey();
    bool began = false; const double t0 = g_simT;
    loop([&] { began = began || rp::active(); look(); return !(began && rp::g_run.show.ended) && g_simT < t0 + 400; });
    assert(began && rp::g_run.show.ended);
    const auto& r = rp::g_run;
    const double length = r.show.to() - r.show.from(), mean = std::sqrt(g_seen.off / std::max(1, g_seen.n));
    SAY("%-34s %5.1f s shown of %.1f, off by %.3f m (most %.3f), turned %.2f deg, put %d, leaps %d (seen %d), filmed %.0f%%\n", name, g_seen.last - g_seen.first, length, mean, g_seen.worst, r.follow.meanTurn() * 57.3, r.follow.puts, w.jumps, w.seenJumps,
        100 * g_seen.filmed / std::max(1.0, g_seen.light));
    assert(g_seen.last - g_seen.first > length - 0.6 && mean < bound && g_seen.worst < worst && w.seenJumps == 0);
    if (filmed) assert(g_seen.filmed > 0.97 * g_seen.light);
    runFor(1); assert(rp::active() && w.car.frozen);                // it waits at the end
    press(VK_BACK); runFor(4); assert(!rp::active());
    assert(asBefore(pos, q) && w.seenJumps == 0);
}

// The gearbox hook while a replay drives: the gear of then is held, the engine is free where the
// clutch was in, and the game's own numbers come back after every update.
static void gears() {
    alignas(16) uint8_t memory[0x400] = {}, gb[0x200] = {}, other[0x200] = {};
    auto* const r = reinterpret_cast<wb::hook::Regs*>(memory + 0x200);
    float ratios[7] = {-3, 3.2f, 2, 1.4f, 1, 0.8f, 0.7f}; const float* p = ratios;
    const uint64_t stub = g_afterStub; g_afterStub = 0x1234;
    for (uint8_t* g : {gb, other}) { std::memcpy(g + kGbRatios, &p, 8); gbInt(g, kGbCount) = 7; gbInt(g, kGbFirst) = 1; gbInt(g, kGbReverse) = 0; gbInt(g, kGbHighest) = 6; gbInt(g, kGbLowest) = 0; gbInt(g, kGbDrive) = 1; gbInt(g, kGbEngaged) = gbInt(g, kGbWanted) = 2; }
    g_playerGb = gb; g_playerGbPub.store(gb); g_driving.store(true); g_manualActive.store(true); g_clutchIn.store(true); replaylink::on.store(true);     // (the driver's own clutch counts for nothing now)
    auto update = [&](uint8_t* g, int gear, bool freed) { replaylink::gear.store(gear); replaylink::freed.store(freed); r->rcx = reinterpret_cast<uint64_t>(g); r->ret = 0x140001234ull; gearCore(r, wb::hook::calleeSaved(r)); };
    for (int gear : {1, 3, 6, 9, 0}) for (bool freed : {false, true}) {
        update(gb, gear, freed); const int held = gear == 0 ? 0 : std::min(gear, 6);
        assert(r->ret == 0x1234 && gbInt(gb, kGbHighest) == held && gbInt(gb, kGbLowest) == held && gbInt(gb, kGbDrive) == 1);
        assert(gearAfter() == 0x140001234ull && gbInt(gb, kGbHighest) == 6 && gbInt(gb, kGbLowest) == 0 && gbInt(gb, kGbDrive) == (freed ? 3 : 1));
    }
    update(gb, -1, false); assert(r->ret == 0x140001234ull && gbInt(gb, kGbHighest) == 6 && gbInt(gb, kGbDrive) == 1);          // the game's own choice
    update(other, 3, false); assert(r->ret == 0x140001234ull && gbInt(other, kGbHighest) == 6);                               // another car's
    gbInt(gb, kGbHighest) = 99; update(gb, 3, false); assert(r->ret == 0x140001234ull && gbInt(gb, kGbHighest) == 99); gbInt(gb, kGbHighest) = 6;
    update(gb, 3, true); gearAfter(); assert(gbInt(gb, kGbDrive) == 3); replaylink::on.store(false); g_clutchIn.store(false); g_manualActive.store(false); update(gb, 3, false); assert(gbInt(gb, kGbDrive) == 1);     // over: the drive is back at the next update
    {   // the pedals and the steering of then go into the car itself, whatever its driver presses now; never into anything else
        alignas(16) static uint8_t body[0x300] = {}; auto f = [&](int at) { float v; std::memcpy(&v, body + at, 4); return v; }; const auto set = [&](int at, float v) { std::memcpy(body + at, &v, 4); };
        const uint64_t mine = reinterpret_cast<uint64_t>(gb), its = reinterpret_cast<uint64_t>(body); std::memcpy(body + 0x2A8, &mine, 8); replaylink::on.store(true); g_playerGb = gb; g_playerGbPub.store(gb);
        replaylink::gas.store(0.25f); replaylink::brake.store(0.5f); replaylink::steer.store(-0.5f); replaylink::at.store(GetTickCount64()); replaylink::car.store(its); set(0x1A8, 1); update(gb, 3, false); gearAfter();
        assert(std::fabs(f(0x1A8) - 0.22680f) < 1e-4f && std::fabs(f(0x1AC) - 0.48454f) < 1e-4f && std::fabs(f(0x1BC) - 0.435f) < 0.001f); update(gb, 0, false); gearAfter(); assert(std::fabs(f(0x1A8) + 0.22680f) < 1e-4f);
        set(0x1A8, 1); std::memset(body + 0x2A8, 0, 8); update(gb, 3, false); gearAfter(); assert(f(0x1A8) == 1); replaylink::car.store(0x7ff000000000ull); update(gb, 3, false); gearAfter(); replaylink::car.store(0); replaylink::on.store(false);
    }
    // The game gives the car another gearbox when it is put at the start: that one is looked for.
    for (auto& c : g_cands) c = {nullptr, 0, -1.0f}; g_playerGb = nullptr; g_playerGbPub.store(nullptr); g_roadCar.store(true); replaylink::on.store(true); update(other, 3, false); replaylink::on.store(false); g_roadCar.store(false);
    assert(std::any_of(std::begin(g_cands), std::end(g_cands), [&](const GbCandidate& c) { return c.gb == other && c.updates == 1; })); for (auto& c : g_cands) c = {nullptr, 0, -1.0f};
    g_afterStub = stub; g_playerGb = nullptr; g_playerGbPub.store(nullptr); g_driving.store(false); replaylink::gear.store(-1);
}

int main() {
    setUp(L"replay-test-files\\");
    gears();
    {   // nothing driven yet: it says so, and touches nothing
        replayKey(); runFor(1); assert(!rp::active() && !rp::g_run.taken && w.scale == 1 && !replaylink::on.load());
    }
    driveFor(50);
    SAY("driven: %d moments, %.1f s\n", int(rp::g_run.tape.size()), rp::g_run.tape.end());
    assert(rp::g_run.tape.end() > 50);
    watch("as it is", 0.01, 0.10);
    {   // the drive went on the tape as it was driven, and a replay adds nothing to it
        const double end = rp::g_run.tape.end(); watch("once more", 0.01, 0.10); assert(rp::g_run.tape.end() - end < 9);
    }
    // Whichever way the inputs take, however the game takes a turning speed, at any pace.
    struct Case { const char* name; Arrives by; wb::replay::TurnAxes turns; double fps; int least, most; bool hitches; double bound, worst; } cases[] = {
        {"inputs by name only", kByControl, wb::replay::TurnAxes::kWorld, 60, 1, 2, false, 0.01, 0.10},
        {"inputs by the controller only", kByPad, wb::replay::TurnAxes::kWorld, 60, 1, 2, false, 0.015, 0.12},
        {"no inputs at all", kNothing, wb::replay::TurnAxes::kWorld, 60, 1, 2, false, 0.03, 0.12},
        {"turned about the car's own axes", kBoth, wb::replay::TurnAxes::kCar, 60, 1, 2, false, 0.01, 0.10},
        {"turning speed does nothing", kBoth, wb::replay::TurnAxes::kNone, 60, 1, 2, false, 0.05, 1.5},
        {"30 frames a second", kBoth, wb::replay::TurnAxes::kWorld, 30, 1, 1, false, 0.01, 0.10},
        {"few ticks", kBoth, wb::replay::TurnAxes::kWorld, 60, 2, 5, false, 0.03, 0.25},
        {"hitches", kBoth, wb::replay::TurnAxes::kWorld, 60, 1, 2, true, 0.03, 0.30},
    };
    for (const Case& c : cases) {
        w.arrives = c.by; w.turns = c.turns; w.fps = c.fps; w.tickLeast = c.least; w.tickMost = c.most; w.hitches = c.hitches;
        if (c.turns != rp::g_run.axes) askAgain();                   // (it asks once a session)
        watch(c.name, c.bound, c.worst);
        assert(rp::g_run.axes == c.turns);
    }
    w.arrives = kBoth; w.turns = wb::replay::TurnAxes::kWorld; askAgain(); w.fps = 60; w.tickLeast = 1; w.tickMost = 2; w.hitches = false;

    const V home = w.car.pos; const auto homeQ = w.car.q;
    auto start = [&](double seconds) { replayKey(); runFor(seconds); assert(rp::active()); };
    {   // the keys: pause, slow motion, back and on, the next camera, out
        start(6); const auto& r = rp::g_run; assert(r.now.rate == 1 && r.show.phase == Show::kRunning && w.scale == 1);
        press(VK_RETURN); runFor(1); const double t = r.show.t(); const V at = w.car.pos;
        assert(w.car.frozen && w.scale < 0.02); runFor(20); assert(r.show.t() == t && wb::cam::length(w.car.pos - at) < 0.01);
        press('C'); runFor(1); assert(g_tvMode == 2 && w.scripted); press('C'); runFor(1); assert(g_tvMode == 3 && w.scripted);
        press(VK_RETURN); g_seen = {}; { const double end = g_simT + 3; loop([&] { look(); return g_simT < end; }); } SAY("after the pause: frozen %d, off %.3f, %.2f s on, put %d\n", w.car.frozen, g_seen.worst, r.show.t() - t, r.follow.puts); assert(!w.car.frozen && g_seen.worst < 0.12 && r.show.t() > t + 2.5);
        press('S'); const double t2 = r.show.t(); g_seen = {}; { const double end = g_simT + 6; loop([&] { look(); return g_simT < end; }); }
        assert(std::fabs(w.scale - 0.5) < 1e-6 && std::fabs(r.show.t() - t2 - 3) < 0.2 && g_seen.worst < 0.12);
        press('S'); runFor(1); assert(std::fabs(w.scale - 0.25) < 1e-6); press('S'); const double tFast = r.show.t(); g_seen = {}; { const double end = g_simT + 4; loop([&] { look(); return g_simT < end; }); } SAY("twice as fast: %.2f s in 4, off %.3f\n", r.show.t() - tFast, g_seen.worst); assert(w.scale == 2 && std::fabs(r.show.t() - tFast - 8) < 0.4 && g_seen.worst < 0.2); press('S'); runFor(0.5); assert(w.scale == 1);
        const double t3 = r.show.t(); press(VK_LEFT); press(VK_LEFT); runFor(2); assert(r.show.t() < t3 - 7 && w.seenJumps == 0);
        const double t4 = r.show.t(); press(VK_RIGHT); runFor(2); assert(r.show.t() > t4 + 4 && w.seenJumps == 0);
        replayKey(); runFor(3); assert(!rp::active() && asBefore(home, homeQ));
        assert(w.disabled.count(hashOf("INPUT_VEH_EXIT")) && !w.disabled.count(hashOf("INPUT_VEH_ACCELERATE")) && !w.disabled.count(hashOf("INPUT_VEH_HORN")));
    }
    {   // the bar: there at the start and after a key, gone by itself, and staying while it is paused
        const auto bar = [&](double wait) { runFor(wait); return g_barAlpha; };
        written.clear(); g_tvMode = 0; start(1.5); assert(wrote("REPLAY") && wrote("Director") && wrote("Enter pause") && wrote("0:0"));
        assert(bar(6) < 0.05); written.clear(); press('S'); assert(bar(1) > 0.9 && wrote("Slow motion 1/2")); assert(bar(6) < 0.05);
        press(VK_RETURN); assert(bar(20) > 0.9 && wrote("Paused")); written.clear(); g_menuOpen = true; runFor(1); assert(!wrote("REPLAY")); g_menuOpen = false;
        press(VK_RETURN); press('S'); press('S'); for (int i = 0; i < 40; ++i) { press(VK_RIGHT); runFor(0.7); } runFor(6); written.clear(); runFor(0.5); assert(wrote("The end"));
        press(VK_BACK); runFor(4); assert(!rp::active()); written.clear(); runFor(1); assert(!wrote("REPLAY"));
        w.car.pos = home; w.car.q = homeQ; w.car.vel = w.car.w = {}; runFor(1);
    }
    {   // the light and the weather of then, and yours again after it
        const double before = w.clock; const uint32_t weather = w.weather; const auto& r = rp::g_run; int looked = 0, mapped = 0;
        w.clock = 3 * 3600; w.weather = w.nextWeather = 0xBB02; replayKey(); const double end = g_simT + 25;          // it is night by now, and raining
        loop([&] { if (rp::active() && r.show.phase == Show::kRunning && !r.show.runningIn()) { const auto s = r.skies.at(r.show.t()); assert(s.ok() && wb::replay::apart(int(w.clock), s.seconds()) < 200 && (w.forced ? w.forced : w.mixFrom ? w.mixFrom : w.weather) == s.weather && s.weather == weather); mapped += w.map; ++looked; } return g_simT < end; });
        assert(looked > 300 && mapped < looked / 20 && w.cleared > 10 && w.crowded > 300); press(VK_BACK); runFor(4);
        assert(!rp::active() && std::fabs(w.clock - 3 * 3600) < 200 && w.forced == 0 && w.weather == 0xBB02 && w.map); (void)before; w.weather = w.nextWeather = weather;
        option(L"TimeAndWeather", false); option(L"HideMinimap", false); start(5); assert(wb::replay::apart(int(w.clock), 3 * 3600) < 600 && w.forced == 0 && w.map); press(VK_BACK); runFor(4); assert(!rp::active() && w.map);
        option(L"TimeAndWeather", true); option(L"HideMinimap", true);
    }
    {   // the car's shape: it starts as it was, gets each dent when it came, and has all of them again afterwards
        const auto& r = rp::g_run; std::vector<std::pair<double, World::Body>> truth; const auto before = r.tape; const auto skies = r.skies; const auto who = w.driver;
        w.car.pos = {10, 40, replaycar::hills(10, 40) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver.next = 1; w.body = {}; runFor(0.5); assert(r.tape.end() < 1 && w.records.empty());       // (moved: a new drive)
        const double t0 = g_simT; int hits = 0;
        const double until = g_simT + 40; w.driver = [until](double dt) -> replaycar::Input { if (g_simT < until) return g_driver.drive(w.car, dt); return {0, 0, 0.7, false, false}; };
        runFor(46, [&] { const double t = g_simT - t0; for (double at : {12.0, 12.2, 25.0}) if (t >= at && t - 0.05 < at && hits < 3 && (at < 12.1 ? hits == 0 : at < 20 ? hits == 1 : hits == 2)) { ++hits; w.body.health -= 60 * hits; w.body.dents += hits; } w.body.fuel -= 0.0005; if (r.tape.size() > 2) truth.push_back({r.tape.end(), w.body}); });
        assert(hits == 3 && w.records.size() == 3 && rp::g_shapes.all.size() == 3); const auto now = w.body; const V at = w.car.pos; const auto q = w.car.q;
        int looked = 0, wrong = 0; std::set<int> seen; replayKey(); const double end = g_simT + 60;
        loop([&] { if (rp::active() && r.show.phase == Show::kRunning && !r.show.runningIn()) { const auto i = std::lower_bound(truth.begin(), truth.end(), r.now.t, [](const auto& a, double t) { return a.first < t; }); if (i != truth.end()) { ++looked; wrong += i->second.dents != w.body.dents; seen.insert(w.body.dents); } } return !r.show.ended && g_simT < end; });
        SAY("its shape: %d looks, %d of them not as then, %d shapes put on\n", looked, wrong, w.shapesPut); assert(looked > 800 && wrong < 16 && seen == (std::set<int>{0, 3, 6}) && w.shapesPut == 3);
        press(VK_BACK); runFor(4); assert(!rp::active() && asBefore(at, q) && w.body.dents == now.dents && w.body.health == now.health && w.body.fuel == now.fuel && w.records.size() == 3);
        // Back and on, and out in the middle.
        start(20); assert(w.body.dents == 3); press(VK_LEFT); press(VK_LEFT); press(VK_LEFT); runFor(2); assert(w.body.dents == 0); runFor(14); assert(w.body.dents == 3); press(VK_BACK); runFor(4); assert(w.body.dents == now.dents);
        const auto tape = r.tape; const auto shapes = rp::g_shapes; const auto records = w.records;
        for (int how = 0; how < 3; ++how) {
            rp::g_run.tape = tape; rp::g_shapes = shapes; w.records = records; start(8); assert(w.body.dents == 0);
            if (how == 0) w.dead = true; else if (how == 1) w.cutscene = true; else unload();
            if (how == 2) assert(w.records.empty());
            runFor(1.5); assert(!rp::active() && w.body.dents == now.dents && w.body.health == now.health);
            w.dead = w.cutscene = false; w.car.pos = at; w.car.q = q; w.car.vel = w.car.w = {}; runFor(1);
        }
        // It has no such records, or they do nothing: it stays as it is.
        rp::g_shapes.all.clear(); w.records.clear(); w.noRecords = true; rp::g_shapes.hits = {}; runFor(8); assert(rp::g_shapes.off && w.records.empty()); start(6); assert(w.body.dents == now.dents); press(VK_BACK); runFor(4); w.noRecords = false; rp::g_shapes.off = false; rp::g_shapes.fails = 0;
        runFor(1); rp::forgetShapes(*g_natives); { rp::g_shapes.all = {{0, 501, 1000}, {15, 502, 500}}; w.records[501] = {1000, 0, 40, 0}; w.records[502] = {500, 0, 40, 9}; } w.shapesFail = true; const auto held = w.body; start(4); assert(rp::g_shapes.off && w.body.dents == held.dents); press(VK_BACK); runFor(4); w.shapesFail = false; rp::g_shapes.off = false; assert(w.records.empty());
        // No hit on the way: nothing is touched.
        rp::forgetShapes(*g_natives); assert(w.records.empty()); w.car.pos = {10, 40, replaycar::hills(10, 40) + 0.6}; w.car.vel = {}; w.car.q = {}; g_driver.next = 1; driveFor(16); const int put = w.shapesPut; assert(w.records.size() == 1); start(6); press(VK_BACK); runFor(4); assert(w.shapesPut == put && w.records.size() == 1);
        option(L"Damage", false); runFor(1); assert(w.records.empty()); option(L"Damage", true);
        // What is left in the tanks: read and put back in the car's own numbers, and only when they check out.
        alignas(16) uint8_t part[wb::gamecar::kDriveLen + 16] = {}; const uint64_t engine = reinterpret_cast<uint64_t>(part) + wb::gamecar::kDriveBack; auto put32 = [&](int o, float v) { std::memcpy(part + o, &v, 4); }; auto get32 = [&](int o) { float v; std::memcpy(&v, part + o, 4); return v; };
        std::memcpy(part + 0xF0, &engine, 8); put32(wb::gamecar::kNitroAt, 0.4f); put32(0xD0, 60); put32(wb::gamecar::kFuelAt, 31);
        const auto was = g_gameCar; g_gameCar.at = GetTickCount64(); g_gameCar.engineAt = engine; g_gameCar.tanksOk = true;
        assert(rp::setTanks(0.9, 33) && get32(wb::gamecar::kNitroAt) == 0.9f && get32(wb::gamecar::kFuelAt) == 33.0f && rp::setTanks(-1, 200) && get32(wb::gamecar::kNitroAt) == 0.9f && get32(wb::gamecar::kFuelAt) == 60.0f);
        const uint64_t other = engine + 8; std::memcpy(part + 0xF0, &other, 8); assert(!rp::setTanks(0.1, 1) && get32(wb::gamecar::kNitroAt) == 0.9f); std::memcpy(part + 0xF0, &engine, 8); g_gameCar.tanksOk = false; assert(!rp::setTanks(0.1, 1)); g_gameCar = was;
        w.body = {}; w.driver = who; w.car.pos = home; w.car.q = homeQ; w.car.vel = w.car.w = {}; runFor(1); rp::g_run.tape = before; rp::g_run.skies = skies; runFor(1); assert(r.tape.part(180).ok); w.jumps = w.seenJumps = 0;
    }
    {   // as in the pause menu: the whole controller is kept from the game, no gas and no sound while it stands or isn't at normal speed, and no radio
        start(4); auto& r = rp::g_run; assert(g_radio == 0 && !g_muteWanted.load()); const double end = g_simT + 3; loop([&] { assert(w.frames - g_heldFrame <= 2); return g_simT < end; });
        press(VK_RETURN); runFor(0.4); assert(r.show.paused && g_muteWanted.load() && replaylink::gas.load() == 0); press(VK_RETURN); runFor(0.4); assert(!g_muteWanted.load()); press('S'); runFor(0.4); assert(g_muteWanted.load()); press('S'); press('S'); runFor(0.4); assert(!g_muteWanted.load());
        press(VK_RIGHT); runFor(0.45); assert(g_muteWanted.load()); runFor(3); assert(!g_muteWanted.load()); press(VK_BACK); runFor(5); assert(!rp::active() && !g_muteWanted.load() && g_radio == 1 && replaylink::car.load() == 0);
        gamemute::step(true, 1000); assert(iniBool(L"Replay", L"Muted", false)); gamemute::step(false, 1010); assert(!iniBool(L"Replay", L"Muted", false) && gamemute::g_held.empty()); g_muteLeft.store(true); gamemute::step(false, 2000); gamemute::step(false, 70000);
    }
    {   // any keys, at any moment
        std::mt19937 rng(11); static const int keys[] = {VK_RETURN, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_SPACE, 'K', VK_BACK};
        for (int round = 0; round < 25; ++round) {
            const V at = w.car.pos; const auto q = w.car.q; start(0.05 + (rng() % 100) * 0.02); const double end = g_simT + 6; int left = 3;
            loop([&] { if (rng() % 12 == 0) { const int k = keys[rng() % 8]; if (k != VK_BACK || --left < 0) press(k); } return g_simT < end; });
            if (rp::active()) { press(VK_ESCAPE); runFor(0.2); if (rp::active() && !rp::g_run.show.leaving()) press(VK_ESCAPE); runFor(6); }      // (the first may only close the tools)
            runFor(1);                                               // (it may have ended just now: the black goes away)
            assert(!rp::active() && asBefore(at, q) && w.seenJumps == 0);
        }
        w.car.pos = home; w.car.q = homeQ; w.car.vel = w.car.w = {}; runFor(1);
    }
    {   // stopped short, by anything: everything is put back
        const std::pair<const char*, std::function<void(bool)>> ends[] = {
            {"the driver gets out", [](bool on) { w.inCar = !on; }}, {"the driver dies", [](bool on) { w.dead = on; }},
            {"a cutscene", [](bool on) { w.cutscene = on; }}, {"a loading screen", [](bool on) { w.fading = on; }}};
        const auto tape = rp::g_run.tape;                            // (left somewhere on the way, the car begins a new drive there)
        for (const auto& e : ends) for (double after : {0.1, 0.45, 5.0}) {
            rp::g_run.tape = tape; start(after); e.second(true); runFor(1.5); SAY("%s after %.2f s: %s\n", e.first, after, rp::active() ? "goes on" : "over"); assert(!rp::active() && !replaylink::on.load() && w.scale == 1 && w.carHurt && w.pedHurt && !w.wantedOff && !w.car.frozen);
            e.second(false); w.car.pos = home; w.car.q = homeQ; w.car.vel = w.car.w = {}; runFor(1);
        }
        rp::g_run.tape = tape;
        // Switched off: replays and the gallery work all the same.
        {
            iniWrite(L"Menu", L"Off", L"1", iniFile().c_str()); g_modOff = true; start(4); assert(rp::active()); runFor(2); assert(rp::active()); press(VK_BACK); runFor(5); SAY("switched off: active %d off %d leaving %d phase %d\n", rp::active(), g_modOff.load(), rp::g_run.show.leaving(), int(rp::g_run.show.phase)); assert(!rp::active() && g_modOff.load());
            g_galleryAsked = true; runFor(0.5); assert(g_galleryOpen.load()); g_galleryAsked = true; runFor(0.5); assert(!g_galleryOpen.load() && w.scale == 1); iniWrite(L"Menu", L"Off", L"0", iniFile().c_str()); g_modOff = false; rp::g_run.tape = tape;
            w.car.pos = home; w.car.q = homeQ; w.car.vel = w.car.w = {}; runFor(1);
        }
        // Wheel Bridge switched off while it runs: first out of it, then a second press switches it off.
        const V at = w.car.pos; const auto q = w.car.q; start(4); setModOff(true); assert(!g_modOff.load()); runFor(3); assert(!rp::active() && asBefore(at, q));
        // Unloaded (Insert): home at once.
        start(4); assert(wb::cam::length(w.car.pos - at) > 5); unload(); assert(!rp::active() && wb::cam::length(w.car.pos - at) < 0.05 && w.scale == 1 && !w.car.frozen && w.cams.empty());
        runFor(1);
    }
    {   // another mod's settings survive it: a car that can't be damaged, no police, a slower game
        w.carHurt = false; w.wantedOff = true; w.scale = 0.75; start(3); assert(!w.carHurt && !w.pedHurt); press(VK_BACK); runFor(4);
        assert(!rp::active() && !w.carHurt && w.pedHurt && w.wantedOff && std::fabs(w.scale - 0.75) < 1e-6); w.carHurt = true; w.wantedOff = false; w.scale = 1; runFor(1);
    }
    {   // the engine was off: it runs for the replay, and is off again
        w.engine = false; start(3); assert(w.engine); press(VK_BACK); runFor(4); assert(!w.engine); w.engine = true; runFor(1);
    }
    {   // the pause menu stops the script: nothing runs away
        const V at = w.car.pos; const auto q = w.car.q; start(5); const double t = rp::g_run.show.t(); g_simT += 25; runFor(0.5); assert(rp::active() && rp::g_run.show.t() < t + 1.0); press(VK_BACK); runFor(4); assert(asBefore(at, q));
    }
    {   // out of the car and in again where it stands: the drive is still there. Moved elsewhere: a new one.
        const double end = rp::g_run.tape.end(); w.inCar = false; runFor(5); w.inCar = true; runFor(2); assert(rp::g_run.tape.end() > end && rp::g_run.tape.part(180).ok);
        w.car.pos = w.car.pos + V{60, 0, 0}; w.car.pos.z = replaycar::hills(w.car.pos.x, w.car.pos.y) + 0.6; w.car.vel = {}; runFor(1); assert(rp::g_run.tape.end() < 2); replayKey(); runFor(1); assert(!rp::active());
    }
    {   // a build without some of the calls: it runs all the same, or says it can't
        driveFor(18);
        for (uint64_t gone : {rp::kSetTurnSpeed, rp::kGameTimer, rp::kRoadLoaded, rp::kAskRoad, rp::kSetTimeScale, rp::kGetTimeScale, rp::kCanBeHurt, rp::kSetCanBeHurt, rp::kSetWantedOff, rp::kIsWantedOff,
                              rp::kIsDead, rp::kDisableControl, rp::kControlNext, rp::kCutscene, rp::kEngineRuns, rp::kSetHeading, uint64_t(kGroundZ), uint64_t(kRayProbe), uint64_t(kCreateCamWithParams)}) {
            const V at = w.car.pos; const auto q = w.car.q;
            w.missing = {gone}; rp::g_run.asked = false; g_cockpit.veh = {}; askAgain(); g_seen = {};
            start(1); { const double end = g_simT + 6; loop([&] { look(); return g_simT < end; }); }
            assert(g_seen.n > 100 && g_seen.worst < (gone == rp::kSetTurnSpeed ? 1.5 : 0.2)); press(VK_BACK); runFor(4); assert(!rp::active() && asBefore(at, q));
        }
        for (uint64_t gone : {uint64_t(kSetEntityVelocity), rp::kSetCoordsExact, rp::kSetRotation, rp::kFreeze}) { const V at = w.car.pos; const auto q = w.car.q; w.missing = {gone}; rp::g_run.asked = false; replayKey(); runFor(1); assert(!rp::active() && asBefore(at, q)); }
        w.missing.clear(); g_cockpit.veh = {}; rp::g_run.asked = false; askAgain(); runFor(1);
        // Still rolling: not yet.
        w.driver = [](double) { return replaycar::Input{0, 0.6, 0, false, false}; }; runFor(3); replayKey(); runFor(0.5); assert(!rp::active());
        w.driver = [](double) { return replaycar::Input{0, 0, 1, false, false}; }; runFor(4);
    }
    {   // a long way: the start is far from here, and its road takes a moment
        w.car.ground = [](double x, double y) { return 1.5 * std::sin(x * 0.01) + 1.2 * std::sin(y * 0.013); };
        w.car.pos = {0, 0, 1}; w.car.q = {}; w.car.vel = w.car.w = {}; w.loadedAt = w.car.pos;
        g_driver = {}; g_driver.course.clear(); for (int i = 1; i < 60; ++i) g_driver.course.push_back({60 * std::sin(i * 0.5), i * 60.0, 0}); g_driver.top = 34;
        runFor(1); driveFor(75); const V at = w.car.pos; const auto q = w.car.q; assert(at.y > 1200); w.groundAsked = w.groundTooSoon = 0;
        askAgain(); watch("a long way", 0.01, 0.12); assert(rp::g_run.axes == wb::replay::TurnAxes::kWorld && w.groundTooSoon == 0 && w.groundAsked > 0);
        w.loadS = 60; start(3); assert(w.black == 1 && w.car.frozen); runFor(45); assert(!rp::active() || rp::g_run.show.leaving()); runFor(40); assert(!rp::active() && w.scale == 1 && !w.car.frozen);        // it never loads: back
        w.loadS = 1; w.car.pos = at; w.car.q = q; w.car.vel = w.car.w = {}; w.loadedAt = at; runFor(2);
        start(6); unload(); assert(!rp::active() && wb::cam::length(w.car.pos - at) > 500 && !w.car.frozen && w.scale == 1);        // unloaded far from home: it stays on the road it is on
        runFor(1);
    }
    {   // after a storm: it still comes from the rain, but the sky is nearly clear. That is what it must look like
        const auto& r = rp::g_run; w.weather = 0xCC03; w.nextWeather = 0xAA01;
        for (const bool can : {true, false}) {
            w.mixes = can; w.mix = 0.90f; runFor(3); w.car.vel = {}; driveFor(20);
            w.weather = w.nextWeather = 0xBB02; w.mix = 0; replayKey(); int good = 0; const double end = g_simT + 260;
            loop([&] { const auto s = r.skies.at(r.show.t()); if (rp::active() && r.show.phase == Show::kRunning && !r.show.runningIn() && s.weather == 0xCC03 && r.skies.at(r.show.t() - 2).weather == 0xCC03) {
                if (can) assert(w.mixFrom == 0xCC03 && w.mixTo == 0xAA01 && std::fabs(w.mixed - 0.9f) < 1e-4 && !w.forced); else assert(w.forced == 0xAA01 && r.mixOff); ++good; } return g_simT < end && good < 200; });
            assert(good >= 200); press(VK_BACK); runFor(4); assert(!rp::active() && !w.forced && !w.mixFrom && w.weather == 0xBB02); w.weather = 0xCC03; w.nextWeather = 0xAA01;
        }
        rp::g_run.mixOff = false; w.mixes = true; w.weather = w.nextWeather = 0xAA01; w.mix = 0;
    }
    SAY("replay in the game ok\n");
}
