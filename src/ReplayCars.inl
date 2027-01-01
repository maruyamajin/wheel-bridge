// The other cars of a replay (Traffic.h) in the game. Script thread; part of Replay.inl.
// While you drive, the cars near you with somebody at the wheel are watched, a few of them
// each tick. For a replay the nearest ones get a stand-in: small scripts of their own make
// them (that takes the game some frames), the replay's tick moves them. All of them are
// deleted again, however the replay ends.
namespace others {
using wb::traffic::Role; using wb::traffic::Track;

constexpr uint64_t kIsCarModel = 0x53852E42645E00E9ull;           // IS_THIS_MODEL_A_CAR (model); and what else it can be:
constexpr uint64_t kOtherModels[] = {0xDEDA33888CCE42E0ull, 0xA48BC4EA86630383ull, 0x6241EB3F464A92E9ull, 0x535078529427C5E3ull,      // a bike, a boat, a helicopter, a plane,
                                     0xB9874E62FB539C94ull, 0x3E120E8B03F73707ull, 0xEAFCEB0E8164EABFull};                            // a jet ski, a train, a quad
constexpr uint64_t kSirenOn = 0x2BD8340A7E0612F6ull, kSetSiren = 0xBF8DB1700AE93DC1ull;
constexpr uint64_t kHolds = 0xCF8C9C9D77880E7Aull;                // VI_IS_VEHICLE_ATTACHED_TO_VEHICLE (the one that holds, the other)
constexpr uint64_t kAttached = 0x6B68FAC1EAB5C3ADull;             // IS_ENTITY_ATTACHED_TO_ENTITY (entity, entity)
constexpr uint64_t kCarsNearPed = 0x05DEF27D30079634ull;          // GET_PED_NEARBY_VEHICLES (ped, address): a script array
constexpr uint64_t kMission = 0xF7D1A79123E63D77ull;              // SET_ENTITY_AS_MISSION_ENTITY (entity, 1, 1)
constexpr uint64_t kIsMission = 0xB24B442EEC7E6F09ull;
constexpr uint64_t kDelete = 0x42E65B68B32C7387ull;               // DELETE_ENTITY (address of the entity)
constexpr uint64_t kInvincible = 0x3BD903475A3C78C9ull;
constexpr uint64_t kCollision = 0xF6BAC47309907DF6ull;            // SET_ENTITY_COLLISION (entity, on, 0, 1)
constexpr uint64_t kCollisionAtAll = 0xB7EC78A51FA7F137ull;       // SET_ENTITY_COMPLETELY_DISABLE_COLLISION (entity, 0 takes it away, 1)
constexpr uint64_t kPassThrough = 0x7DDC3C721FC840F9ull;          // SET_ENTITY_NO_COLLISION_ENTITY (entity, entity, 0)
constexpr uint64_t kGravity = 0x5EF7C058F31248D7ull;
constexpr uint64_t kHandbrake = 0x3B1668EF6E41AE51ull, kSteerBias = 0x1611B03C7B2551EEull, kBrakeLights = 0x50DA6AD7E0691AF6ull;
constexpr uint64_t kPutInSeat = 0x61E3F9C208A4F29Dull;            // SET_PED_INTO_VEHICLE (ped, vehicle, seat)
constexpr uint64_t kDeaf = 0x9268240B607556B2ull;                 // SET_BLOCKING_OF_NON_TEMPORARY_EVENTS (ped, on)

constexpr uint64_t kDynamic = 0x09931CBB0403BB8Cull;              // SET_ENTITY_DYNAMIC (entity, on)
constexpr uint64_t kWake = 0x0F1DF8CF8EFCEE52ull;                 // ACTIVATE_PHYSICS (entity)
constexpr uint64_t kSetAlpha = 0xE2618458F20896D4ull;             // SET_ENTITY_ALPHA (entity, 0..255, 0)
constexpr double kFadeS = 0.6;     // s: to fade in or out
constexpr uint64_t kPressBrake = 0xA1F1DEE0AEDBD5CFull;           // VI_SET_VEHICLE_BRAKE_AMOUNT (vehicle, 0..1)

constexpr double kFar = 180;       // m: cars are watched as far as that
constexpr double kLead = 10;       // s: a stand-in is made that long before it is seen
constexpr double kUp = 25;         // m: and waits that high above its place, out of sight
constexpr int kMakers = 4;         // scripts that make them

// ViceHook's calls take an entity and a point as 16 bytes, on a 16-byte border.
struct alignas(16) Ref { uint64_t a = 0, b = 0; };
struct alignas(16) Point { float x = 0, y = 0, z = 0, w = 0; };
struct Hook {
    int (*all)(int, Entity*, int) = nullptr;
    int (*around)(int, const Point*, float, Entity*, int) = nullptr;
    int (*parts)(Ref, uint32_t*, int) = nullptr;
    BOOL (*addPart)(Ref, uint32_t) = nullptr;
    BOOL (*removePart)(Ref, uint32_t) = nullptr;
    BOOL (*makeCar)(uint64_t, Point, float, Ref*) = nullptr;
    BOOL (*makePed)(uint64_t, Point, float, Ref*) = nullptr;
    void (*script)(HMODULE, void (*)()) = nullptr;
    BOOL (*owner)(Ref, const char*) = nullptr;
};
Hook& hook() {
    static Hook h = [] {
        Hook k;
        const HMODULE m = GetModuleHandleW(L"ViceHook.dll");
        k.all = proc<decltype(k.all)>(m, "worldGetAll");
        k.around = proc<decltype(k.around)>(m, "worldGetNear");           // 0.32
        k.parts = proc<decltype(k.parts)>(m, "getVehicleParts");
        k.addPart = proc<decltype(k.addPart)>(m, "addVehiclePart");
        k.removePart = proc<decltype(k.removePart)>(m, "removeVehiclePart");
        k.makeCar = proc<decltype(k.makeCar)>(m, "spawnVehicle");
        k.makePed = proc<decltype(k.makePed)>(m, "spawnPed");
        k.script = proc<decltype(k.script)>(m, "scriptRegisterAdditionalThread");
        k.owner = proc<decltype(k.owner)>(m, "entityOwnerSet");
        return k;
    }();
    return h;
}
bool g_broken = false;             // this session the game makes no cars for us
bool sees() { return hook().all != nullptr; }
bool able() { return sees() && hook().makeCar && hook().script && !g_broken; }

using Key = std::pair<uint64_t, uint64_t>;
Key keyOf(const Entity& e) { return {e.a, e.b}; }
bool nowhere(const Vec& p) { return p.x == 0 && p.y == 0 && p.z == 0; }         // the game's answer for an entity that is gone

// Every vehicle the game tells of (near a point where it can say so itself).
std::vector<Entity> g_list;
void list(const Vec& at, double reach) {
    g_list.assign(1024, {});
    const Point p{static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z), 0};
    int n = hook().around ? hook().around(1, &p, static_cast<float>(reach), g_list.data(), 1024) : -1;
    if (n < 0) n = hook().all ? hook().all(1, g_list.data(), 1024) : 0;
    g_list.resize(static_cast<size_t>(std::clamp(n, 0, 1024)));
}

// ---------------------------------------------------------------------------
// Watching, while you drive.
struct Known {
    double again = 0, seatAt = 0, sirenAt = 0;         // when to ask again (the game's clock)
    uint64_t model = 0;
    Track* track = nullptr;
    bool here = false, checked = false, car = false;
    bool stood = false;                                // nobody drives it: how it stands there, and until when it did
    wb::traffic::Moment parked;
    double rested = 0;
};
std::map<Key, Known> g_known;
Entity g_notThis{};                    // the ghost: nobody to be watched
Key g_cursor;
double g_listAt = 0, g_since = -1;     // g_since: when the looking about began
wb::traffic::Watch g_watch;

void cut() { g_watch.cut(); g_known.clear(); g_listAt = 0; g_since = -1; }
void forget() { g_watch.clear(); cut(); }

// One look at a car: three questions for its place, one for its speed, one for the game's own angles.
bool see(Natives& n, const Entity& e, double tape, wb::traffic::Moment& m) {
    Pose p;
    Vec v, turn;
    if (!readPose(n, e, p) || nowhere(p.pos) || !readSpeed(n, e, v) || !vecOf(n.run(kGetEntityRot, {e.a, e.b, 2}), turn)) return false;
    m = wb::traffic::look(tape, p.pos, v, p.q);
    m.euler[0] = static_cast<float>(turn.x); m.euler[1] = static_cast<float>(turn.y); m.euler[2] = static_cast<float>(turn.z);
    return true;
}
// A model with four wheels and a body? (Bikes would fall over, and boats need water.)
bool carModel(Natives& n, uint64_t model) {
    static bool answers = false;                       // the game's answer means something: it has said yes before
    if (flag(n, kIsCarModel, {model}, false)) return answers = true;
    for (uint64_t id : kOtherModels) if (flag(n, id, {model}, false)) return false;
    return !answers;
}
// Is it on your hook? Then it goes along with your car anyway.
bool onHook(Natives& n, const Entity& mine, const Entity& e) {
    if (!n.has(kHolds) && !n.has(kAttached)) return true;
    return flag(n, kHolds, {mine.a, mine.b, e.a, e.b}, false) || flag(n, kAttached, {e.a, e.b, mine.a, mine.b}, false);
}
uint64_t modelOf(Natives& n, const Entity& e) { uint64_t* r = n.has(kGetEntityModel) ? n.run(kGetEntityModel, {e.a, e.b}) : nullptr; return r ? r[0] : 0; }

// One tick: at most a couple of dozen questions, however many cars there are.
// at, vel: your car. tape: the tape's time, now: the game's clock.
void watch(Natives& n, const Entity& mine, const Vec& at, const Vec& vel, double tape, double from, double now) {
    if (g_cfg.replay.cars < 1 || !able()) { if (!g_watch.all().empty()) forget(); return; }
    if (now - g_listAt >= 0.25 || now < g_listAt) {
        g_listAt = now;
        list(at, kFar + 30);
        for (auto& k : g_known) k.second.here = false;
        for (const Entity& e : g_list) if (e.valid() && !(e == mine) && !(e == g_notThis)) g_known[keyOf(e)].here = true;
        for (auto it = g_known.begin(); it != g_known.end();) {
            if (it->second.here) { ++it; continue; }
            if (it->second.track) it->second.track->open = false;
            it = g_known.erase(it);
        }
        g_watch.trim(from);
    }
    // Somebody new? Whoever has a driver, or moves without one. (The first look about is quicker.)
    if (g_since < 0 || now < g_since) g_since = now;
    const int most = now - g_since < 1.5 ? 40 : 12;
    int calls = 0;
    auto it = g_known.upper_bound(g_cursor);
    for (size_t i = 0; i < g_known.size() && calls < most; ++i, ++it) {
        if (it == g_known.end()) it = g_known.begin();
        g_cursor = it->first;
        Known& k = it->second;
        if (k.track || now < k.again) continue;
        const Entity e{it->first.first, it->first.second};
        float p[3];
        ++calls;
        if (!n.coords(e, p) || nowhere({p[0], p[1], p[2]})) { k.again = now + 1; continue; }
        const double d = wb::cam::length(Vec{p[0], p[1], p[2]} - at);
        if (d > kFar) { k.again = now + std::clamp((d - kFar) / 70, 0.3, 4.0); continue; }
        if (!k.checked) {
            k.checked = true;
            k.model = modelOf(n, e);
            static std::map<uint64_t, bool> cars;      // by model
            const auto known = cars.find(k.model);
            k.car = k.model && (known != cars.end() ? known->second : (cars[k.model] = carModel(n, k.model)));
            calls += 2;
        }
        if (!k.car) { k.again = now + 1e9; continue; }
        Entity driver{};
        if (now >= k.seatAt) { k.seatAt = now + 1.5; driver = n.driverOf(e); ++calls; }
        if (!driver.valid()) {
            Vec v;
            if (d < 40) { ++calls; if (!readSpeed(n, e, v)) v = {}; }
            if (wb::cam::length(v) < 0.6) {
                if (!k.stood) { calls += 5; k.stood = see(n, e, tape, k.parked); for (float& c : k.parked.vel) c = 0; }
                k.rested = tape;
                k.again = now + (d < 40 ? std::clamp(d / (wb::cam::length(vel) + 5) * 0.5, 0.07, 0.7) : 2.5);      // (before you can be there)
                continue;
            }
            if (d < 16 && wb::cam::length(v - vel) < 3 && onHook(n, mine, e)) { k.again = now + 0.5; continue; }
        }
        k.track = &g_watch.open(e.a, e.b, k.model);
        if (driver.valid()) { k.track->driver = modelOf(n, driver); ++calls; }
        else if (k.stood && k.parked.t < tape) { k.track->see(k.parked, d); k.track->stands(k.rested, d); }      // pushed: it stood there before
    }
    // Another look at those whose turn it is, the most overdue first.
    struct Due { double late; Known* k; Entity e; };
    static std::vector<Due> due;
    due.clear();
    for (auto& [key, k] : g_known) if (k.track && now >= k.track->due) due.push_back({now - k.track->due, &k, {key.first, key.second}});
    const size_t turns = std::min<size_t>(due.size(), 5);
    std::partial_sort(due.begin(), due.begin() + static_cast<ptrdiff_t>(turns), due.end(), [](const Due& a, const Due& b) { return a.late > b.late; });
    bool asked = false;
    for (size_t i = 0; i < turns; ++i) {
        Known& k = *due[i].k;
        const Entity e = due[i].e;
        Track& t = *k.track;
        wb::traffic::Moment m;
        const bool found = see(n, e, tape, m);
        const Vec pos = Track::vec(m.pos);
        const double d = wb::cam::length(pos - at), speed = wb::cam::length(Track::vec(m.vel));
        if (!found || d > kFar * 1.25) { t.open = false; k.track = nullptr; k.stood = false; k.again = now + 1; continue; }
        if (t.rests(pos, speed)) t.stands(tape, d); else t.see(m, d);
        t.due = now + wb::traffic::every(d, speed);
        if (!t.looked && !asked && hook().parts) {     // how it looks, once
            asked = t.looked = true;
            static uint32_t parts[1024];
            const int count = hook().parts(Ref{e.a, e.b}, parts, 1024);
            if (count > 0 && count <= 1024) t.parts.assign(parts, parts + count);
        }
        if (!t.siren && now >= k.sirenAt && n.has(kSirenOn)) { k.sirenAt = now + 1; t.siren = flag(n, kSirenOn, {e.a, e.b}, false); }
    }
}

// ---------------------------------------------------------------------------
// The stand-ins.
struct StandIn {
    Role role;
    Entity veh{}, ped{};
    bool need = false;             // the replay wants it now
    double needAt = 0;             // since then (real seconds)
    bool busy = false;             // one of the scripts is making it
    bool made = false, failed = false;
    bool out = false;              // on its line
    bool shown = false;            // and to be seen
    bool frozen = false, fresh = false, gliding = false, brakes = false;
    double since = 0;              // game seconds since its last push
    float steer = 0;
    int lights = -1;
    int alpha = 255;               // how solid it is: it fades in and out where it would pop up
    double came = -1e9;            // the replay's time when it came on the screen
    Vec pushed, putAt;             // the speed it was given, and where it was put (carried along)
    bool put = false, awake = false;
    wb::replay::Follower follow;
};
// Cars of the game's own that must not be seen in a replay: put out of sight where they
// are, touching nothing, and brought back when it ends. None of them is deleted.
struct Hidden { Entity car, who; Vec at; double since = 0; int alpha = -1; };      // since, alpha: fading out just now (-1: gone)
extern std::shared_ptr<StandIn> g_ghostCar;            // ReplayGhost.inl
std::shared_ptr<StandIn> g_loanCar;                    // ReplayLoan.inl
struct Crew {
    std::vector<Hidden> hidden;
    std::vector<std::shared_ptr<StandIn>> all;         // everybody with a part, in no order
    double t = 0;                  // the replay's time
    bool on = false, cleared = false;
    int makers = 0;                // scripts started
    wb::traffic::RollTest roll;
    // Carried along, not rolling on their own wheels: in the real game a car that was pushed
    // stood still or trailed its line by 2 m, and one that was carried was on it to the
    // centimetre. The other way is still here for a game that does it better.
    bool glide = true, settled = true;
    bool wake = false;                                 // they didn't at first: their physics are switched on first
    double coastSum = 0, coastTime = 0;                // carried along: how much of its way one goes by itself between two ticks
    double ahead() const { return coastTime > 0.3 && coastSum < 0.4 * coastTime ? 1 : 0; }     // not at all: it is put where it will be when the picture is drawn
    uint64_t sweptAt = 0, litAt = 0, placedAt = 0;
    std::vector<Entity> around;    // the cars in the world just now, and how far the looking has come
    size_t looked = 0;
    std::map<Key, double> again;   // when to look at one of them again (real seconds)
    unsigned tick = 0;
    // For the log.
    int made = 0, fails = 0, failsInRow = 0, pedFails = 0, most = 0, swept = 0;
    double makeMs = 0, makeMost = 0;
} g_crew;

void erase(Natives& n, Entity& e) {
    if (!e.valid()) return;
    if (flag(n, kExists, {e.a, e.b}, true) && n.has(kDelete)) {
        if (n.has(kMission)) n.run(kMission, {e.a, e.b, 1, 1});
        alignas(16) uint64_t cell[2] = {e.a, e.b};
        n.run(kDelete, {reinterpret_cast<uint64_t>(&cell[0])});
    }
    e = {};
}
void remove(Natives& n, StandIn& s) {
    erase(n, s.ped);
    erase(n, s.veh);
    s.made = s.out = s.shown = s.frozen = s.gliding = s.brakes = s.put = s.awake = false;
    s.alpha = 255; s.came = -1e9;
}
struct Ready { double sum = 0, most = 0; int n = 0, late = 0; } g_readyMs;     // from "it is needed" to "it is there"; late: when it should have been seen already
void switchOn(Natives& n, uint64_t id, const Entity& e, bool on);
constexpr double kGoS = 0.45;      // s: a car nobody should see fades out in this time
// bit: bit by bit, where you may be looking at it. (At once it was a flicker in the picture.)
void outOfSight(Natives& n, const Entity& e, const Entity& who, const Vec& at, bool bit) {
    bit = bit && n.has(kSetAlpha);
    g_crew.hidden.push_back({e, who, at, hudSeconds(), bit ? 255 : -1});
    if (!bit) {
        switchOn(n, kSetEntityVisible, e, false);
        if (who.valid()) switchOn(n, kSetEntityVisible, who, false);
    }
    n.run(kFreeze, {e.a, e.b, 1});
    if (n.has(kCollision)) n.run(kCollision, {e.a, e.b, 0, 0, 1});
}
void fadeOut(Natives& n, bool all) {
    for (Hidden& h : g_crew.hidden) {
        if (h.alpha < 0) continue;
        const int a = all ? 0 : static_cast<int>(std::lround(std::clamp(1 - (hudSeconds() - h.since) / kGoS, 0.0, 1.0) * 15)) * 17;
        if (a == h.alpha) continue;
        const bool there = flag(n, kExists, {h.car.a, h.car.b}, false), rides = h.who.valid() && flag(n, kExists, {h.who.a, h.who.b}, false);
        h.alpha = a > 0 && there ? a : -1;
        auto each = [&](const Entity& e) {
            if (!a) switchOn(n, kSetEntityVisible, e, false);
            n.run(kSetAlpha, {e.a, e.b, static_cast<uint64_t>(a ? a : 255), 0});      // (gone: solid again for when it comes back)
        };
        if (there) each(h.car);
        if (rides) each(h.who);
    }
}
// The replay is over: there they are again. clearOf: where your car stands now, or will.
void bringBack(Natives& n, const std::vector<Vec>& clearOf) {
    int back = 0;
    fadeOut(n, true);
    for (Hidden& h : g_crew.hidden) {
        if (!flag(n, kExists, {h.car.a, h.car.b}, false)) continue;           // (the game took it away meanwhile, as it does far from you)
        if (h.who.valid() && !flag(n, kExists, {h.who.a, h.who.b}, false)) h.who = {};
        if (n.has(kCollision)) n.run(kCollision, {h.car.a, h.car.b, 1, 0, 1});
        n.run(kFreeze, {h.car.a, h.car.b, 0});
        switchOn(n, kSetEntityVisible, h.car, true);
        if (h.who.valid()) switchOn(n, kSetEntityVisible, h.who, true);
        if (std::any_of(clearOf.begin(), clearOf.end(), [&](const Vec& v) { return wb::cam::length(v - h.at) < 5; })) { erase(n, h.who); erase(n, h.car); continue; }
        ++back;
    }
    if (!g_crew.hidden.empty()) log(fmt(L"Replay: %d of the game's own cars were out of sight, %d are back.", static_cast<int>(g_crew.hidden.size()), back));
    g_crew.hidden.clear();
}
void hold(Natives& n, StandIn& s, bool on) { n.run(kFreeze, {s.veh.a, s.veh.b, on ? 1u : 0u}); s.frozen = on; }
void place(Natives& n, StandIn& s, const Vec& pos, const float (&e)[3]) {
    if (s.frozen) hold(n, s, false);
    uint64_t a, b;
    vcells(pos, a, b);
    n.run(kSetCoordsExact, {s.veh.a, s.veh.b, a, b, 0, 0, 0, fcell(0)});
    setRotation(n, s.veh, e);
}
void switchOn(Natives& n, uint64_t id, const Entity& e, bool on) { if (e.valid() && n.has(id)) n.run(id, {e.a, e.b, on ? 1u : 0u}); }
void show(Natives& n, StandIn& s, bool on) {
    switchOn(n, kSetEntityVisible, s.veh, on);
    switchOn(n, kSetEntityVisible, s.ped, on);
    s.shown = on;
}
void solid(Natives& n, StandIn& s, int alpha) {
    if (alpha == s.alpha || !n.has(kSetAlpha)) return;
    s.alpha = alpha;
    for (const Entity& e : {s.veh, s.ped}) if (e.valid()) n.run(kSetAlpha, {e.a, e.b, static_cast<uint64_t>(alpha), 0});
}
// Its physics on, and nobody at its brakes: for a car that stands still however it is pushed.
void wake(Natives& n, StandIn& s) {
    s.awake = true;
    switchOn(n, kDynamic, s.veh, true);
    if (n.has(kWake)) n.run(kWake, {s.veh.a, s.veh.b});
    switchOn(n, kHandbrake, s.veh, false);
    if (n.has(kPressBrake)) n.run(kPressBrake, {s.veh.a, s.veh.b, fcell(0)});
}
// Carried along: it touches nothing, and nothing pulls at it.
void glide(Natives& n, StandIn& s) {
    s.gliding = true;
    if (n.has(kCollision)) n.run(kCollision, {s.veh.a, s.veh.b, 0, 0, 1});
    switchOn(n, kGravity, s.veh, false);
    if (n.has(kCollisionAtAll)) n.run(kCollisionAtAll, {s.veh.a, s.veh.b, 0, 1});
}

// --- making one, in a script of its own ---
bool still(Natives& n, StandIn& s) {                   // after a wait: is it wanted, and there?
    if (s.need && s.veh.valid()) return true;
    remove(n, s);
    return false;
}
void dress(Natives& n, StandIn& s, const std::vector<uint32_t>& want) {
    if (want.empty() || !hook().parts || !hook().addPart || !hook().removePart) return;
    const Ref car{s.veh.a, s.veh.b};
    auto has = [&] {
        std::vector<uint32_t> p(1024);
        p.resize(static_cast<size_t>(std::clamp(hook().parts(car, p.data(), 1024), 0, 1024)));
        std::sort(p.begin(), p.end());
        return p;
    };
    int steps = 0;                                     // a few each tick, or more where the screen is black
    auto step = [&] { if (++steps % (g_run.now.dark >= 1 ? 48 : 8)) return true; waitMs(0); return still(n, s); };
    std::vector<uint32_t> have = has();
    if (have.empty()) return;
    for (uint32_t part : want) if (!std::binary_search(have.begin(), have.end(), part)) { hook().addPart(car, part); if (!step()) return; }
    if (!steps) return;
    waitMs(0);
    if (!still(n, s)) return;
    // What it came with and the other one didn't have goes, once everything else is on.
    std::vector<uint32_t> sorted = want;
    std::sort(sorted.begin(), sorted.end());
    have = has();
    for (uint32_t part : sorted) if (!std::binary_search(have.begin(), have.end(), part)) return;
    for (uint32_t part : have) if (!std::binary_search(sorted.begin(), sorted.end(), part)) { hook().removePart(car, part); if (!step()) return; }
}
void make(Natives& n, StandIn& s) {
    const Track& t = *s.role.track;                    // (only until the first wait: the track may be gone after it)
    const State first = t.where(std::max(t.start(), g_crew.t));
    const uint64_t model = t.model, driver = t.driver;
    const std::vector<uint32_t> parts = t.parts;
    const bool siren = t.siren;
    const Vec f = wb::replay::rotate(first.q, {0, 1, 0});
    const Point at{static_cast<float>(first.pos.x), static_cast<float>(first.pos.y), static_cast<float>(first.pos.z + kUp), 0};
    const double began = hudSeconds();
    Ref got;
    if (!hook().makeCar(model, at, static_cast<float>(std::atan2(-f.x, f.y)), &got) || !(got.a || got.b)) {
        s.failed = true;
        ++g_crew.fails;
        if (++g_crew.failsInRow >= 6 && !g_crew.made && !g_broken) { g_broken = true; log(L"Replay: the game makes no cars here; replays go without the others."); }
        return;
    }
    s.veh = {got.a, got.b};
    g_crew.failsInRow = 0;
    show(n, s, false);
    if (!still(n, s)) return;
    hold(n, s, true);
    if (hook().owner) hook().owner(got, "Wheel Bridge");
    if (n.has(kMission)) n.run(kMission, {s.veh.a, s.veh.b, 1, 1});
    switchOn(n, kInvincible, s.veh, true);
    switchOn(n, kHandbrake, s.veh, false);
    if (g_run.car.valid() && &s != g_ghostCar.get() && &s != g_loanCar.get() && n.has(kPassThrough)) n.run(kPassThrough, {s.veh.a, s.veh.b, g_run.car.a, g_run.car.b, 0});
    if (g_crew.glide && &s != g_loanCar.get()) glide(n, s);
    dress(n, s, parts);
    if (!still(n, s)) return;
    if (driver && hook().makePed && g_cfg.replay.drivers && g_crew.pedFails < 4 && n.has(kPutInSeat)) {
        Ref who;
        Point beside = at;
        beside.x += 3;
        if (hook().makePed(driver, beside, 0, &who) && (who.a || who.b)) {
            s.ped = {who.a, who.b};
            show(n, s, false);
            if (!still(n, s)) return;
            if (n.has(kMission)) n.run(kMission, {s.ped.a, s.ped.b, 1, 1});
            switchOn(n, kDeaf, s.ped, true);
            switchOn(n, kInvincible, s.ped, true);
            const int seat = -1;
            uint64_t cell = 0;
            std::memcpy(&cell, &seat, sizeof seat);
            n.run(kPutInSeat, {s.ped.a, s.ped.b, s.veh.a, s.veh.b, cell});
        } else ++g_crew.pedFails;
        if (!still(n, s)) return;
    }
    if (siren) switchOn(n, kSetSiren, s.veh, true);
    s.lights = -1;
    s.steer = 0;
    s.made = true;
    const double took = (hudSeconds() - began) * 1000;
    { const double wait = (hudSeconds() - s.needAt) * 1000; Ready& k = g_readyMs; k.sum += wait; k.most = std::max(k.most, wait); ++k.n; k.late += s.role.track && g_crew.t > s.role.seen + 0.05 && !g_run.now.hold; }
    ++g_crew.made; g_crew.makeMs += took; g_crew.makeMost = std::max(g_crew.makeMost, took);
}
std::shared_ptr<StandIn> nextJob() {
    std::shared_ptr<StandIn> best;
    double soonest = 1e18;
    if (g_crew.on && !g_broken)
        for (const auto& s : g_crew.all) {
            if (!s->need || s->busy || s->made || s->failed || s->veh.valid()) continue;
            const double wait = std::max(0.0, s->role.seen - g_crew.t) * 1000 + s->role.track->nearest;
            if (wait < soonest) { soonest = wait; best = s; }
        }
    return best;
}
void maker() {
    for (;;) {
        std::shared_ptr<StandIn> job;
        if (g_loanCar && g_loanCar->need && !g_loanCar->busy && !g_loanCar->made && !g_loanCar->failed && !g_loanCar->veh.valid()) job = g_loanCar;
        if (!job) job = nextJob();
        if (!job && !g_broken && g_ghostCar && g_ghostCar->need && !g_ghostCar->busy && !g_ghostCar->made && !g_ghostCar->failed && !g_ghostCar->veh.valid()) job = g_ghostCar;
        if (!job || !g_natives) { waitMs(g_crew.on ? 0 : 200); continue; }
        job->busy = true;
        make(*g_natives, *job);
        job->busy = false;
        job.reset();
        waitMs(0);
    }
}

void startMakers() { for (; g_crew.makers < kMakers; ++g_crew.makers) hook().script(g_module, maker); }

// --- the replay ---
void begin(double from, double to, const std::list<Track>& them) {
    Crew& c = g_crew;
    c.all.clear();
    c.again.clear();
    c.around.clear();
    c.on = c.cleared = false;
    c.made = c.fails = c.failsInRow = c.most = c.swept = 0;
    c.makeMs = c.makeMost = 0;
    c.tick = 0;
    c.sweptAt = 0;
    size_t seen = 0;
    for (const Track& t : them) seen += t.end() > from && t.start() < to;
    if (g_cfg.replay.cars < 1 || !able()) return;
    for (const Role& r : wb::traffic::cast(them, from, to, static_cast<int>(g_cfg.replay.cars), kLead)) {
        auto s = std::make_shared<StandIn>();
        s->role = r;
        c.all.push_back(std::move(s));
    }
    log(fmt(L"Replay: other cars: %d were near, %d take part.", static_cast<int>(seen), static_cast<int>(c.all.size())));
    if (c.all.empty()) return;
    c.on = true;
    startMakers();
}
// All of them go. Whoever is being made just now is deleted by its maker.
void over(Natives& n) {
    Crew& c = g_crew;
    if (c.on || !c.all.empty()) {
        double off = 0;
        int ticks = 0;
        for (auto& s : c.all) { off += s->follow.mean() * s->follow.ticks(); ticks += s->follow.ticks(); s->need = false; remove(n, *s); }
        if (c.made || c.fails)
            log(fmt(L"Replay: other cars: %d made (%.0f ms each, %.0f at most), %d not, %d at a time; %ls (%.1f m/s lost a second); off their lines by %.2f m on average; %d moved out of the way.",
                    c.made, c.made ? c.makeMs / c.made : 0.0, c.makeMost, c.fails, c.most, c.glide ? L"carried along" : L"they roll", c.roll.loss(), ticks ? off / ticks : 0.0, c.swept));
        if (g_readyMs.n) log(fmt(L"Replay: from needed to ready: %.0f ms on average, %.0f at most; %d of %d came when they should have been seen already (they faded in).", g_readyMs.sum / g_readyMs.n, g_readyMs.most, g_readyMs.late, g_readyMs.n));
        if (c.glide && c.coastTime > 0.3) log(fmt(L"Replay: carried along, a car goes %.0f%% of its way by itself%ls.", 100 * c.coastSum / c.coastTime, c.ahead() > 0 ? L"; put a frame ahead" : L""));
    }
    c.all.clear();
    c.on = false;
    std::vector<Vec> mine{g_run.home.at.pos};
    if (float p[3]; g_run.car.valid() && !c.hidden.empty() && flag(n, kExists, {g_run.car.a, g_run.car.b}, false) && n.coords(g_run.car, p)) mine.push_back({p[0], p[1], p[2]});
    bringBack(n, mine);
}
// On the black screen: is everybody there who is seen as soon as it gets light?
bool ready(double t) {
    if (!g_crew.on || g_broken || GetTickCount64() - g_crew.placedAt > 9000) return true;
    for (const auto& s : g_crew.all) if (t + 0.5 >= s->role.seen && t < s->role.to && !s->made && !s->failed) return false;
    return true;
}

bool late() { return g_crew.on && GetTickCount64() - g_crew.placedAt > 1200 && !ready(g_crew.t); }

// Every tick of a replay. put: a new place on the tape (black). dt: game seconds since the last tick.
void play(Natives& n, const Show::Now& go, const Vec& mine, bool put, double dt) {
    Crew& c = g_crew;
    if (!c.on) return;
    c.t = go.t;
    if (put) {
        c.placedAt = GetTickCount64();
        if (!c.cleared) {                              // nobody drives there twice: the ones of then go, where they are now
            c.cleared = true;
            for (const auto& s : c.all) {
                const Track& t = *s->role.track;
                Entity then{t.a, t.b};
                if (!flag(n, kExists, {then.a, then.b}, false) || modelOf(n, then) != t.model || flag(n, kIsMission, {then.a, then.b}, false)) continue;
                if (std::any_of(c.hidden.begin(), c.hidden.end(), [&](const Hidden& h) { return h.car == then; })) continue;
                const Entity who = n.driverOf(then);
                if (who == g_run.home.ped) continue;
                float p[3];
                if (n.coords(then, p)) outOfSight(n, then, who, {p[0], p[1], p[2]}, false);
            }
        }
    }
    const bool standing = go.hold || go.rate <= 0;
    const uint64_t now = GetTickCount64();
    const bool light = now - c.litAt > 1000;
    if (light) c.litAt = now;
    const wb::replay::Sky sky = filmSkies().at(go.t);
    const int lights = sky.ok() && (sky.h >= 19 || sky.h < 7) ? 2 : 0;
    ++c.tick;
    int there = 0;
    for (size_t i = 0; i < c.all.size(); ++i) {
        StandIn& s = *c.all[i];
        const Role& r = s.role;
        const bool was = s.need;
        s.need = go.phase != Show::kReturning && go.t >= r.from && go.t < r.to;
        if (s.need && !was) s.needAt = hudSeconds();
        if (!s.need) { if (!s.busy) remove(n, s); continue; }
        if (!s.made) continue;
        ++there;
        if (put) s.out = false;
        if (go.t < r.seen) {                           // waits, out of sight
            if (s.shown) {                             // (back to before it came)
                show(n, s, false);
                const State w = r.track->where(r.seen);
                place(n, s, w.pos + Vec{0, 0, kUp}, w.euler);
                hold(n, s, true);
            }
            continue;
        }
        const State w = r.track->where(go.t);
        s.since += dt;
        if (!s.out) {                                  // to its place, and there it is
            place(n, s, w.pos, w.euler);
            if (!s.shown) {
                if (go.dark < 0.9 && !standing) { s.came = go.t; solid(n, s, 0); }      // into the picture: not all at once
                else s.came = -1e9;
                show(n, s, true);
                s.lights = -1;
                if (r.track->driver && n.engineControl && !flag(n, kEngineRuns, {s.veh.a, s.veh.b}, false)) n.engineOn(s.veh, true, true, false);
            }
            s.out = s.fresh = true;
            if (standing) { setSpeed(n, s.veh, {}); hold(n, s, true); }
        }
        if (s.lights != lights || light) { s.lights = lights; if (s.ped.valid() || r.track->driver) n.vehicle(kSetVehicleLights, s.veh, {static_cast<uint64_t>(lights)}); }
        {   // into the picture and out of it bit by bit (it was the game that put it there or took it away then)
            const double in = s.came > go.t ? 1 : (go.t - s.came) / kFadeS, left = (r.to - go.t) / kFadeS;
            solid(n, s, static_cast<int>(std::lround(std::clamp(std::min(in, left), 0.0, 1.0) * 15)) * 17);
        }
        const double speed = wb::cam::length(w.vel);
        if (standing || (speed < 0.05 && wb::cam::length(w.turn) < 0.02 && wb::cam::length(r.track->where(go.t + 0.2).vel) < 0.05)) {
            if (!s.frozen) { if (!standing) place(n, s, w.pos, w.euler); setSpeed(n, s.veh, {}); hold(n, s, true); }
            continue;
        }
        if (s.frozen) { hold(n, s, false); s.fresh = true; }
        const double away = wb::cam::length(w.pos - mine);
        if (away > 70 && !s.fresh && ((c.tick + i) & 1)) continue;         // far away: every other tick
        const double step = s.since;
        s.since = 0;
        if (c.glide && !s.gliding) glide(n, s);
        if (s.gliding) {
            // Does it go on by itself until the next tick? If not, it is put where it will be by then:
            // at the place of this tick it would always be a frame behind your car, and shake.
            if (Pose is; s.put && !s.fresh && speed > 5 && step > 0.004 && step < 0.2 && c.coastTime < 5 && readPose(n, s.veh, is)) {
                const Vec gone = is.pos - s.putAt;
                c.coastSum += std::clamp((gone.x * s.pushed.x + gone.y * s.pushed.y) / std::max(1.0, s.pushed.x * s.pushed.x + s.pushed.y * s.pushed.y), -0.2, 0.4);
                c.coastTime += step;
            }
            const State there = c.ahead() > 0 ? r.track->where(go.t + g_run.tick) : w;
            place(n, s, there.pos, there.euler);
            setSpeed(n, s.veh, there.vel);
            s.put = true; s.putAt = there.pos; s.pushed = there.vel;
        } else {
            Pose is;
            if (!readPose(n, s.veh, is) || nowhere(is.pos)) { s.failed = true; remove(n, s); continue; }
            if (!c.settled && !s.fresh && away < 70 && (!c.wake || s.awake)) {
                if (Vec v; readSpeed(n, s.veh, v)) c.roll.see(s.pushed, v, step);
                if (c.roll.seconds() > 6) c.settled = true;
                if (c.roll.known() && !c.roll.rolls() && !c.wake) {
                    c.wake = true;
                    log(fmt(L"Replay: the other cars don't roll on when they are pushed (%.1f m/s lost a second): their physics are switched on.", c.roll.loss()));
                    c.roll = {};
                } else if (c.roll.known() && !c.roll.rolls()) { c.glide = c.settled = true; c.coastSum = c.coastTime = 0; log(fmt(L"Replay: a car with nobody at its pedals brakes by itself (%.1f m/s a second): the others are carried along.", c.roll.loss())); }
            }
            if (c.wake && !s.awake) { wake(n, s); place(n, s, w.pos, w.euler); s.fresh = true; }
            wb::replay::Push p;
            if (s.fresh) { s.follow.reset(); p.vel = w.vel; p.turn = w.turn; }
            else p = s.follow.step(w, is, std::max(step, 0.005));
            if (p.put) place(n, s, w.pos, w.euler);
            if (!p.rest) { setSpeed(n, s.veh, p.vel); setTurn(n, s.veh, p.turn, p.put || s.fresh ? w.q : is.q); }
            if (g_run.axes == TurnAxes::kNone && !p.put && !s.fresh && s.follow.offTurn > 0.045) setRotation(n, s.veh, w.euler);
            s.pushed = p.rest ? w.vel : p.vel;
        }
        const Vec ahead = wb::replay::rotate(w.q, {0, 1, 0});
        const float steer = static_cast<float>(wb::traffic::steerFor(w.turn.z, w.vel.x * ahead.x + w.vel.y * ahead.y));
        if (std::fabs(steer - s.steer) > 0.02f && n.has(kSteerBias)) { s.steer = steer; n.run(kSteerBias, {s.veh.a, s.veh.b, fcell(steer)}); }
        const bool brakes = away < 90 && wb::cam::length(r.track->where(go.t + 0.15).vel) < speed - 0.25;
        if (brakes || s.brakes) switchOn(n, kBrakeLights, s.veh, brakes);
        s.brakes = brakes;
        s.fresh = false;
    }
    c.most = std::max(c.most, there);
}

// Whoever stands in the way of your car goes: a parked car the game has put there since.
// line: the way ahead. all: look at every car there is now, at once (on the black screen);
// otherwise a few each tick.
// home: your car is about to be put back there.
void sweep(Natives& n, const Entity& mine, const Entity& ped, const std::vector<Vec>& line, bool all, bool home = false) {
    Crew& c = g_crew;
    const uint64_t tick = GetTickCount64();
    fadeOut(n, all);
    if (!sees() || line.empty()) return;
    if (all || tick - c.sweptAt >= 250) {
        c.sweptAt = tick;
        list(line.front(), 400);
        alignas(16) uint64_t out[2] = {0, 0};
        if (n.has(kCarsNearPed) && ped.valid()) n.run(kCarsNearPed, {ped.a, ped.b, reinterpret_cast<uint64_t>(&out[0])});
        uint8_t head[0x28];
        if (out[0] > 0x10000 && readGame(out[0], head, sizeof head, nullptr)) {      // it also tells of those the list leaves out
            uint32_t count = 0, size = 0;
            std::memcpy(&count, head + 0x08, 4); std::memcpy(&size, head + 0x10, 4);
            if (size == 16 && count > 0 && count <= 512) {
                std::vector<Entity> near_(count);
                if (readGame(out[0] + 0x28, near_.data(), count * sizeof(Entity), nullptr)) g_list.insert(g_list.end(), near_.begin(), near_.end());
            }
        }
        c.around = g_list;
        c.looked = 0;
        if (c.again.size() > 4000) c.again.clear();
    }
    const double now = hudSeconds();
    int calls = 0;
    // The way of the others, some seconds on: whatever is parked there now goes before anybody drives through it.
    std::vector<Vec> theirs;
    for (const auto& s : c.all) if (s->out) for (double t : {0.0, 0.4, 0.8, 1.3, 1.9, 2.6, 3.4}) {
        const double at = c.t + t;
        if (at > s->role.to) break;
        const State w = s->role.track->where(at);
        if (t > 0 && wb::cam::length(w.vel) < 0.3) continue;
        theirs.push_back(w.pos);
    }
    for (; c.looked < c.around.size() && (all || calls < 25); ++c.looked) {
        const Entity e = c.around[c.looked];
        if (!e.valid() || e == mine) continue;
        double& again = c.again[keyOf(e)];
        if (!all && now < again) continue;
        if (std::any_of(c.all.begin(), c.all.end(), [&](const auto& s) { return s->veh == e; }) || std::any_of(c.hidden.begin(), c.hidden.end(), [&](const Hidden& h) { return h.car == e; })) { again = now + 1; continue; }
        ++calls;
        float p[3];
        if (!n.coords(e, p) || nowhere({p[0], p[1], p[2]})) { again = now + 1; continue; }
        const Vec pos{p[0], p[1], p[2]};
        double off = wb::traffic::offLine(pos, line);
        for (const Vec& v : theirs) off = std::min(off, wb::cam::length(v - pos) + 0.3);
        // Out of the way what stands on the line; and whoever still drives about: they weren't
        // there then, and would go through the others.
        const bool inWay = off <= 2.6;
        Entity who{};
        if (!inWay) {
            if (!home && c.on && wb::cam::length(pos - line.front()) < 260) { ++calls; who = n.driverOf(e); }
            if (!who.valid() || who == ped) { again = now + std::clamp((off - 3) / 60, 0.2, 1.5); continue; }
        }
        again = now + 1;
        if (flag(n, kIsMission, {e.a, e.b}, false)) {  // somebody's: it stays, and lets you through
            if (n.has(kPassThrough)) n.run(kPassThrough, {e.a, e.b, mine.a, mine.b, 0});
            continue;
        }
        if (inWay) who = n.driverOf(e);
        if (who == ped) continue;
        if (home) { Entity gone = e; erase(n, who); erase(n, gone); }          // (your own car comes back to that very place)
        else outOfSight(n, e, who, pos, !all);
        ++c.swept;
    }
}
}  // namespace others
