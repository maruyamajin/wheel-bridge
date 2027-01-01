// The car radar and the tandem check in a busy city (Windows only): the game's list has
// hundreds of vehicles, in no order, and the ones beside you can be anywhere in it.
#include "replay_world.h"
using wb::cam::length;

static bool onRadar(uint64_t id, wb::radar::Seen* out = nullptr) {
    std::lock_guard<std::mutex> lock(g_radarLock);
    static std::map<uint64_t, uint64_t> other;      // the second half of its handle (also of one that is gone)
    if (const auto o = w.others.find(id); o != w.others.end()) other[id] = o->second.e.b;
    for (const wb::radar::Seen& c : g_radar.last) if (c.id == wb::radar::idOf(id, other[id])) { if (out) *out = c; return true; }
    return false;
}
// Where it is from your seat: to the right and ahead.
static V fromYou(const Other& o) { return replaycar::rotate(wb::cabin::conj(w.car.q), o.car.pos - w.car.pos); }

static std::map<uint64_t, double> g_nearSince;
static int g_checks = 0, g_missed = 0, g_ticks = 0;
static double g_off = 0, g_calls = 0;
static void check() {
    ++g_ticks; g_calls += w.calls;
    for (auto& [id, o] : w.others) {
        const V d = o.car.pos - w.car.pos;
        if (std::hypot(d.x, d.y) > 21 || std::fabs(d.z) > 3.5) { g_nearSince.erase(id); continue; }
        const double since = g_nearSince.emplace(id, g_simT).first->second;
        if (g_simT - since < 0.15) continue;                     // (a moment to find it)
        wb::radar::Seen c; ++g_checks;
        if (!onRadar(id, &c)) { if (++g_missed < 5) SAY("  not on the radar: %llu, %.1f m away for %.2f s\n", static_cast<unsigned long long>(id), length(d), g_simT - since); continue; }
        const V at = fromYou(o); g_off = std::max(g_off, std::hypot(c.x - at.x, c.y - at.y));
    }
}
static void start() { g_nearSince.clear(); g_checks = g_missed = g_ticks = 0; g_off = g_calls = 0; w.mostCalls = 0; }

int main() {
    setUp(L"radar-files\\");
    option(L"Keep", false);
    w.driver = [](double dt) { return g_driver.drive(w.car, dt); };
    runFor(2); start(); runFor(5, check);
    const double alone = g_calls / g_ticks; const int aloneMost = w.mostCalls;

    std::mt19937 rng(3);
    for (int i = 0; i < 470; ++i) addCar({-350.0 + double(rng() % 900), -350.0 + double(rng() % 900), 0}, i * 0.7, 0x1000 + i, i % 3 == 0);
    runFor(1); start(); runFor(60, check);
    SAY("%d cars about: %d looks at one near you, %d of them not on the radar, off by %.2f m at most; %.0f game calls a tick (%.0f with no other car), %d at most (%d)\n",
        int(w.others.size()), g_checks, g_missed, g_off, g_calls / g_ticks, alone, w.mostCalls, aloneMost);
    assert(g_checks > 1500 && g_missed == 0 && g_off < 4 && g_calls / g_ticks < alone + 40 && w.mostCalls < aloneMost + 90);

    // Somebody comes from far off, very fast, the last one in the list.
    for (double speed : {30.0, 60.0, 90.0}) {
        start(); int seen = 0; Other& o = addCar({0, 0, 0}, 0, 0x5000, true); const uint64_t id = o.e.a; const double t0 = g_simT; const V side{3.2, 0, 0};
        runFor(2.2 * 300 / speed, [&] { Other& c = w.others[id]; const double y = 300 - (g_simT - t0) * speed; c.car.q = w.car.q; c.car.pos = w.car.pos + replaycar::rotate(w.car.q, V{side.x, y, 0}); c.car.vel = {}; c.car.w = {}; check(); seen += onRadar(id); });
        SAY("%.0f m/s: on the radar for %d ticks, %d missed\n", speed, seen, g_missed); assert(seen > 8 && g_missed == 0 && !onRadar(id)); w.others.erase(id);
    }
    // One that is gone is off the radar at once, and one far above you never on it.
    {   const V p = w.car.pos; Other& a = addCar({p.x + 4, p.y, 0}, 0, 0x6000, false); const uint64_t id = a.e.a; const auto beside = [&](uint64_t which, double up) { Other& c = w.others[which]; c.car.pos = w.car.pos + V{4, 0, up}; c.car.vel = {}; };
        runFor(1, [&] { beside(id, 0); }); assert(onRadar(id)); runFor(1, [&] { beside(id, 9); }); assert(!onRadar(id)); runFor(1, [&] { beside(id, 0); }); assert(onRadar(id)); w.others.erase(id); runFor(0.2); assert(!onRadar(id)); }

    // Two in a slide: the other one 8 m behind, also with everybody else about.
    {   Other& o = addCar({0, 0, 0}, 0, 0x7000, true); const uint64_t id = o.e.a; int pair = 0, looks = 0; double most = 0; const double t0 = g_simT;
        runFor(6, [&] {
            Other& c = w.others[id]; c.car.q = w.car.q; c.car.pos = w.car.pos - replaycar::rotate(w.car.q, V{0, 8, 0}); c.car.vel = replaycar::rotate(w.car.q, V{6, 14, 0});
            g_cfg.gear.tandem = true; g_sessionDrift.run.sliding = true; updateTandem(*g_natives, kCar, g_natives->heading(kCar), GetTickCount64());
            if (g_simT - t0 > 0.6) { ++looks; pair += g_tandemDistance > 0; most = std::max(most, std::fabs(g_tandemDistance - 8)); } });
        SAY("a tandem: seen in %d of %d ticks, off by %.2f m\n", pair, looks, most); assert(looks > 50 && pair == looks && most < 1.5); }
    // None left, and a list that is empty.
    w.others.clear(); w.peds.clear(); runFor(1); { std::lock_guard<std::mutex> lock(g_radarLock); assert(g_radar.last.empty()); }
    iniWrite(L"Telemetry", L"Radar", L"0", iniFile().c_str()); addCar({w.car.pos.x + 4, w.car.pos.y, 0}, 0, 1, false); runFor(0.5); { std::lock_guard<std::mutex> lock(g_radarLock); assert(g_radar.last.empty()); }
    SAY("radar ok\n");
}
