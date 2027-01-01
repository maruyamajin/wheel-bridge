// Replay (Replay.h) in the game. Script thread. While you drive, one moment goes on
// the tape every tick. A replay gives the car its inputs of then (the wheel thread and
// the gearbox hook read them from replaylink) and keeps it on its line by its speed;
// the TV cameras film it. Whatever it changes in the game is put back at the end.
namespace replay {
using wb::cam::Vec;
using wb::replay::Pose; using wb::replay::Sample; using wb::replay::Show; using wb::replay::State; using wb::replay::TurnAxes;

constexpr uint64_t kGameTimer = 0x582C0998B0981713ull;            // -> ms
constexpr uint64_t kSetCoordsExact = 0x53E25C7ADC65CCAEull;       // SET_ENTITY_COORDS_NO_OFFSET (entity, point, 0, 0, 0, 0.0)
constexpr uint64_t kSetRotation = 0x0121BBE16337CEB2ull;          // (entity, rotation, order, 1)
constexpr uint64_t kSetHeading = 0xBA3B9AE430D463F9ull;           // (entity, heading)
constexpr uint64_t kSetTurnSpeed = 0x6C024422F1CAC1EAull;         // SET_ENTITY_ANGULAR_VELOCITY (entity, turn)
constexpr uint64_t kFreeze = 0x294E68AB82610485ull;               // FREEZE_ENTITY_POSITION (entity, on)
constexpr uint64_t kRoadLoaded = 0xAD4630A3414E9FF6ull;           // HAS_COLLISION_LOADED_AROUND_ENTITY (entity)
constexpr uint64_t kAskRoad = 0x9D5FCC36F5C8DF0Eull;              // REQUEST_COLLISION_AT_COORD (point)
constexpr uint64_t kSetTimeScale = 0xAF7AB7A9697D509Full;         // (scale)
constexpr uint64_t kGetTimeScale = 0xAC6FA54338A21472ull;
constexpr uint64_t kCanBeHurt = 0x0D0FFA028A20618Cull;            // GET_ENTITY_CAN_BE_DAMAGED (entity)
constexpr uint64_t kSetCanBeHurt = 0x46F179E0F2F92ADDull;         // (entity, on)
constexpr uint64_t kIsWantedOff = 0x607BEC74A4846816ull;          // (ped)
constexpr uint64_t kSetWantedOff = 0xC6E004E4798B2EC7ull;         // _SET_DISABLE_PLAYER_WANTED_LEVEL (ped, on)
constexpr uint64_t kIsDead = 0x18AFB44582A4E077ull;               // (entity)
constexpr uint64_t kExists = 0xD1F0E9882BD42914ull;               // DOES_ENTITY_EXIST (entity)
constexpr uint64_t kDisableControl = 0xF863094301664992ull;       // (0, control, 0)
constexpr uint64_t kControlNow = 0xACD84A9C13C36472ull;           // GET_CONTROL_NORMAL (0, control)
constexpr uint64_t kRadioVolume = 0x3ABE57D595F9AD3Full;          // VI_SET_ENTITY_RADIO_VOLUME (vehicle, 0..1, 0)
constexpr uint64_t kControlNext = 0x045C4FA1175DA798ull;          // SET_CONTROL_VALUE_NEXT_FRAME (0, control, value)
constexpr uint64_t kCutscene = 0x5729033625EDA6F2ull;
constexpr uint64_t kEngineRuns = 0xD33613CFE552CF8Aull;           // (vehicle)
constexpr uint64_t kClockHours = 0x3D4E6E6637D30DF7ull, kClockMinutes = 0x47DC2440B1E9DDCEull, kClockSeconds = 0x9D4A0F7F49EFE541ull;
constexpr uint64_t kSetClock = 0x04D21127C5AD3A60ull;             // SET_CLOCK_TIME (h, m, s, 0)
constexpr uint64_t kWeatherNow = 0x4358CD16B414BD51ull;           // GET_PREV_WEATHER_TYPE_HASH_NAME
constexpr uint64_t kWeatherMix = 0xCBD0EB0DF539864Dull;           // GET_CURR_WEATHER_STATE (from*, to*, how far*)
constexpr uint64_t kSetWeatherMix = 0x5E2192A205C1C357ull;        // SET_CURR_WEATHER_STATE (from, to, how far, 0)
constexpr uint64_t kRainNow = 0x3ECFDDB46CE4A0B3ull;              // GET_RAIN_LEVEL
constexpr uint64_t kSetWeather = 0x01F6A4A5A6E8B0E5ull;           // SET_WEATHER_TYPE (name, 1, 1, 1, seconds, 1, 0): stays until it is released
constexpr uint64_t kReleaseWeather = 0xECE1B51627A201A3ull;       // CLEAR_WEATHER_TYPE_PERSIST
constexpr uint64_t kClearArea = 0x15882A4EC477D569ull;            // (point, radius, 0)
constexpr uint64_t kMinimap = 0xA1EA197B49682366ull;              // (shown): the game puts it back by itself, so it is said every tick
// How much traffic there is, how many cars are parked and how many people there are, for one frame.
constexpr uint64_t kDensity[] = {0x03D84ECC9F9C8B14ull, 0x6F1E15F3E06E2BBBull, 0xC729E2B501205689ull, 0x20E10293D13ADD21ull, 0x5E3FC76785AA9EBCull};
constexpr uint64_t kParkedDensity = kDensity[2];

enum { kSteer, kGas, kBrake, kHandbrake, kNitroHorn, kControls };
const uint32_t* controls() {
    static const uint32_t k[kControls] = {joaat("INPUT_VEH_MOVE_LR"), joaat("INPUT_VEH_ACCELERATE"), joaat("INPUT_VEH_BRAKE"),
                                          joaat("INPUT_VEH_HANDBRAKE"), joaat("INPUT_VEH_HORN")};
    return k;
}

struct Home {                      // how it was before
    Sample at;
    Entity ped{};
    double nitro = -1, fuel = -1;
    bool carHurt = true, pedHurt = true, wantedOff = false, engineOff = false;
    double scale = 1, tvMode = 0;
    wb::replay::Sky sky;
};
struct Run {
    wb::replay::GameTime clock;
    wb::replay::Reel reel;         // a saved drive
    bool file = false;             // that one is shown, not the last drive
    std::string reelName;
    std::wstring photo;            // the last drive's picture for the gallery
    bool fromGallery = false;      // it was started there, and goes back there
    std::vector<wb::replay::Mark> marks;
    std::vector<wb::replay::Cut> cuts;                 // the cameras set along the last drive
    double partIn = 0, partOut = 0;                    // the part of it that was chosen (0, 0: all)
    int cutOn = -1, pressesSeen = 0, stills = 0;
    double baseMode = 1;           // the camera before the first cut
    bool spotOn = false, freeOn = false, tools = false;
    int inside = 0, insideWas = 0, outsideWas = 1;     // a recording view in the car (1..), the last one, and the last camera outside
    wb::replay::Cut spot;
    wb::replay::FreeCam free;
    double freeAt = 0;
    int tool = 1;
    double fastReal = 0, fastGame = 0;                 // twice as fast: does the game do that?
    double clipIn = 0, clipOut = 0;                    // only this part of it, this once (a moment from the gallery)
    std::vector<wb::replay::Moment> moments;
    bool clipped = false, openTools = false;           // openTools: from the gallery, to work on it at once
    bool hidden = false;           // H: nothing on the screen, also when it stands
    wb::replay::Tape tape;
    wb::replay::Skies skies;
    wb::replay::Show show;
    wb::replay::Follower follow;
    wb::replay::FineTime fine;
    wb::replay::TurnTest test;
    Show::Now now;
    Home home;
    Entity car{};                  // whose drive is on the tape
    Sample put;                    // where the car was put last
    bool asked = false, can = false, paused = false, marked = false, taken = false, frozen = false, rolling = false, told = false, tested = false;
    int presses = 0, testStep = 0, nones = 0, gearWas = -1;      // nones: how often the turn test said "no effect" (3: it is settled)
    wb::replay::Frames frames;
    wb::replay::Cost traffic, screen;                  // of a tick in a replay: the other cars; what is drawn
    wb::replay::Error steerErr, gasErr, brakeErr, revsErr;
    uint64_t model = 0;            // the kind of car on the tape
    std::vector<uint32_t> parts;                       // of the car on the tape
    uint64_t partsAt = 0;
    std::vector<wb::replay::Reel> earlier;             // drives that ended when the car was moved or changed, the newest first
    int earlierId = 0, pickEarlier = 0;
    double real = 0, tick = 0.03, fineWas = 0, rate = 1, barShown = 0, barAt = 0;
    Vec was, pushed;               // where the car was a tick ago, and the speed it was given
    wb::cabin::Quat testWas;
    TurnAxes axes = TurnAxes::kUnknown;
    uint64_t loadedAt = 0, blockedAt = 0, keyAt = 0, clearedAt = 0, skyAt = 0, tankAt = 0;
    uint32_t weatherSet = 0;       // the weather it has set, 0 none
    wb::replay::Sky mixSet;        // the same with two of them: what was asked for last
    int mixBad = 0;                // how often the game had something else a moment later
    bool mixOff = false;           // it doesn't do that: one weather at a time
    wb::replay::Cost rainOff;      // for the log: the rain of then against the rain now
    int longTicks = 0;
    bool clockSet = false, mapHidden = false;
    int hints = 0;                 // whose keys the bar names: 0 keyboard, 1 PlayStation, 2 a wheel or another controller
    // For the log.
    wb::replay::Cost keeping, running;                 // what a tick of it takes: while you drive, and in a replay
    int ticks = 0, inputTicks = 0, spinTicks = 0;
    double realRun = 0, spinThen = 0, spinNow = 0;
} g_run;
std::mutex g_keyLock;
constexpr DWORD kFromPad = 0x10000;
std::vector<DWORD> g_keys;         // pressed since the last tick (onKey)

wb::replay::Tape& film() { return g_run.file ? g_run.reel.tape : g_run.tape; }
wb::replay::Skies& filmSkies() { return g_run.file ? g_run.reel.skies : g_run.skies; }
std::vector<wb::replay::Cut>& cuts() { return g_run.file ? g_run.reel.cuts : g_run.cuts; }
bool active() { return g_run.show.on(); }
int inside() {
    Run& r = g_run;
    if (r.inside && std::lround(g_tvMode)) r.inside = 0;        // another camera was chosen in the menu
    return r.show.on() && r.taken && !r.spotOn && !r.freeOn ? r.inside : 0;
}
void noInside() { g_run.inside = 0; }
int modeNow() { return g_run.inside ? wb::replay::kInside + g_run.inside : static_cast<int>(std::lround(g_tvMode)); }
bool filming() { return g_run.hidden; }          // nothing of ours in the picture
bool moving() { return g_run.show.on() && g_run.taken && (g_run.now.hold || g_run.now.put); }     // on the black screen: nothing to film yet
double pace() { return g_run.show.on() && g_run.taken ? g_run.now.rate : 1.0; }
Vec line(double t, Vec* heading) {
    const Run& r = g_run;
    const State s = film().at(std::min(r.show.t() + t, r.show.allTo()));
    if (heading) {
        const Vec flat{s.vel.x, s.vel.y, 0};
        *heading = wb::cam::length(flat) > 0.5 ? wb::cam::unit(flat) : wb::cam::unit(wb::replay::rotate(s.q, {0, 1, 0}));
    }
    return s.pos;
}
Vec speed() { return film().at(g_run.show.t()).vel; }
void leave() { g_run.show.leave(); }
void key(DWORD k, bool repeat) {
    if (repeat && k != VK_LEFT && k != VK_RIGHT) return;
    if (g_keyFromPad) g_inputHint.store(g_padVid.load() == 0x054C && ageMs(GetTickCount64(), g_padReadAt.load()) < 500 && !replaylink::byWheel.load() ? 1 : 2);
    g_run.hints = g_inputHint.load();
    std::lock_guard<std::mutex> lock(g_keyLock);
    if (g_keys.size() < 16) g_keys.push_back(g_keyFromPad ? k | kFromPad : k);
}

// ---------------------------------------------------------------------------
// The game, in small steps.
bool flag(Natives& n, uint64_t id, std::initializer_list<uint64_t> args, bool unknown) {
    if (!n.has(id)) return unknown;
    uint64_t* r = n.run(id, args);
    return r ? (r[0] & 0xFF) != 0 : unknown;
}
double number(Natives& n, uint64_t id, std::initializer_list<uint64_t> args, double unknown) {
    if (!n.has(id)) return unknown;
    uint64_t* r = n.run(id, args);
    float f = 0;
    if (r) std::memcpy(&f, r, sizeof f);
    return r && std::isfinite(f) ? f : unknown;
}
// The car's place and direction, from points of its own axes: no angles to misread.
bool readPose(Natives& n, const Entity& veh, Pose& p) {
    constexpr double kReach = 20;                 // metres: far out, so a coordinate's last digit is no angle
    float at[3];
    if (!n.coords(veh, at)) return false;
    p.pos = {at[0], at[1], at[2]};
    uint64_t a, b;
    Vec f, u;
    vcells({0, kReach, 0}, a, b);
    if (!vecOf(n.run(kGetOffsetInWorld, {veh.a, veh.b, a, b}), f)) return false;
    vcells({0, 0, kReach}, a, b);
    if (!vecOf(n.run(kGetOffsetInWorld, {veh.a, veh.b, a, b}), u)) return false;
    f = f - p.pos; u = u - p.pos;
    wb::cam::Basis axes;
    if (!wb::cam::squareUp(wb::cam::cross(f, u), f, u, axes)) return false;
    p.q = wb::replay::fromBasis(axes);
    return true;
}
bool readSpeed(Natives& n, const Entity& veh, Vec& v) { return vecOf(n.run(kGetEntitySpeedVector, {veh.a, veh.b, 0}), v); }
void setSpeed(Natives& n, const Entity& veh, const Vec& v) {
    uint64_t a, b;
    vcells(v, a, b);
    n.run(kSetEntityVelocity, {veh.a, veh.b, a, b});
}
void setTurn(Natives& n, const Entity& veh, const Vec& turn, const wb::cabin::Quat& q) {
    if (g_run.axes == TurnAxes::kNone || !n.has(kSetTurnSpeed)) return;
    uint64_t a, b;
    vcells(g_run.axes == TurnAxes::kCar ? wb::replay::rotate(wb::cabin::conj(q), turn) : turn, a, b);
    n.run(kSetTurnSpeed, {veh.a, veh.b, a, b});
}
void setRotation(Natives& n, const Entity& veh, const float (&e)[3]) {
    uint64_t a, b;
    vcells({e[0], e[1], e[2]}, a, b);
    n.run(kSetRotation, {veh.a, veh.b, a, b, 2, 1});
}
void freeze(Natives& n, const Entity& veh, bool on) {
    n.run(kFreeze, {veh.a, veh.b, on ? 1u : 0u});
    g_run.frozen = on;
}
void put(Natives& n, const Entity& veh, const Vec& pos, const float (&e)[3]) {
    if (g_run.frozen) freeze(n, veh, false);
    uint64_t a, b;
    vcells(pos, a, b);
    n.run(kSetCoordsExact, {veh.a, veh.b, a, b, 0, 0, 0, fcell(0)});
    setRotation(n, veh, e);
}
void setRate(Natives& n, double rate) {           // held every tick while it isn't the normal one
    Run& r = g_run;
    if (!n.has(kSetTimeScale) || (rate == 1 && r.rate == 1)) return;
    r.rate = rate;
    n.run(kSetTimeScale, {fcell(rate == 1 ? r.home.scale : rate)});
}

#include "ReplayCars.inl"
void clear(Natives& n, const Vec& at, double radius);
bool roadThere(Natives& n, const Entity& veh, bool far_);
#include "ReplayGhost.inl"

int whole(Natives& n, uint64_t id) { uint64_t* r = n.has(id) ? n.run(id, {}) : nullptr; return r ? static_cast<int>(static_cast<int32_t>(r[0] & 0xFFFFFFFF)) : -1; }
wb::replay::Sky sky(Natives& n) {
    wb::replay::Sky k;
    k.h = whole(n, kClockHours); k.m = std::clamp(whole(n, kClockMinutes), 0, 59); k.s = std::clamp(whole(n, kClockSeconds), 0, 59);
    k.weather = n.has(kWeatherNow) ? static_cast<uint32_t>(whole(n, kWeatherNow)) : 0;
    // That one alone is only where it comes from: after a storm it says "rain" for minutes
    // while the sky has long been clear. So both, and how far it has got.
    if (n.has(kWeatherMix)) {
        alignas(16) uint64_t a[2] = {}, b[2] = {}, c[2] = {};
        n.run(kWeatherMix, {reinterpret_cast<uint64_t>(a), reinterpret_cast<uint64_t>(b), reinterpret_cast<uint64_t>(c)});
        float mix = 0;
        std::memcpy(&mix, c, sizeof mix);
        const uint32_t from = static_cast<uint32_t>(a[0]), to = static_cast<uint32_t>(b[0]);
        if (from && to && std::isfinite(mix) && mix >= -0.01f && mix <= 1.01f) { k.weather = from; k.next = to; k.mix = std::clamp(mix, 0.0f, 1.0f); }
    }
    if (n.has(kRainNow)) k.rain = static_cast<float>(std::clamp(number(n, kRainNow, {}, -1), -1.0, 1.0));
    return k;
}
// The light and the weather of then. The game's clock runs on by itself, so it is only
// set at a cut, and when it is off by more than two of its minutes.
void setSky(Natives& n, const wb::replay::Sky& want, bool cut) {
    Run& r = g_run;
    if (!want.ok()) return;
    const wb::replay::Sky now = sky(n);
    if (n.has(kSetClock) && now.ok() && wb::replay::apart(now.seconds(), want.seconds()) > (cut ? 20 : 120)) {
        n.run(kSetClock, {static_cast<uint64_t>(want.h), static_cast<uint64_t>(want.m), static_cast<uint64_t>(want.s), 0});
        r.clockSet = true;
    }
    if (want.next && !r.mixOff && n.has(kSetWeatherMix)) {
        const auto& s = r.mixSet;
        if (s.next && !cut) {                          // did it do what it was told?
            const bool same = now.weather == s.weather && now.next == s.next && std::fabs(now.mix - s.mix) < 0.15f;
            r.mixBad = same || s.weather == s.next ? 0 : r.mixBad + 1;
            if (r.mixBad >= 3) {
                r.mixOff = true;
                log(fmt(L"Replay: the game doesn't keep a mix of two weathers (asked %08X > %08X %.0f%%, has %08X > %08X %.0f%%); one at a time from now on.", s.weather, s.next, s.mix * 100.0, now.weather, now.next, now.mix * 100.0));
            }
        }
        if (!r.mixOff) {
            n.run(kSetWeatherMix, {want.weather, want.next, fcell(want.mix), 0});
            r.mixSet = want;
            r.weatherSet = want.most();
            return;
        }
        r.weatherSet = 0;
    }
    const uint32_t one = want.most();
    if (one && n.has(kSetWeather) && (r.weatherSet ? r.weatherSet : now.most()) != one) {
        n.run(kSetWeather, {one, 1, 1, 1, fcell(cut ? 0 : 8), 1, 0});
        r.weatherSet = one;
    }
}
void resetSky(Natives& n) {
    Run& r = g_run;
    const auto& h = r.home.sky;
    if (r.clockSet && h.ok()) n.run(kSetClock, {static_cast<uint64_t>(h.h), static_cast<uint64_t>(h.m), static_cast<uint64_t>(h.s), 0});
    if (r.weatherSet) {
        // (a mix is let go of by setting one: also when it mostly looked the same)
        if (h.weather && (h.most() != r.weatherSet || r.mixSet.next) && n.has(kSetWeather)) n.run(kSetWeather, {h.most(), 1, 1, 1, fcell(0), 1, 0});
        if (n.has(kReleaseWeather)) n.run(kReleaseWeather, {});
    }
    r.clockSet = false; r.weatherSet = 0; r.mixSet = {}; r.mixBad = 0;
}
// Nobody in the way: no new traffic and no people while it runs, and what is there
// goes, around the car and along the way ahead. Parked cars may stay beside the road
// (where the ones on the line can be told and taken away).
void clear(Natives& n, const Vec& at, double radius) {
    if (!n.has(kClearArea)) return;
    uint64_t a, b;
    vcells(at, a, b);
    n.run(kClearArea, {a, b, fcell(radius), 0});
}
void emptyRoad(Natives& n, const Entity& veh, const Entity& ped, bool cut) {
    Run& r = g_run;
    for (uint64_t id : kDensity) if (n.has(id) && !(id == kParkedDensity && others::sees())) n.run(id, {fcell(0)});
    std::vector<Vec> way;
    for (double t = 0; t <= 5; t += 0.25) way.push_back(line(t, nullptr));
    others::sweep(n, veh, ped, way, cut);
    const uint64_t now = GetTickCount64();
    if (!cut && now - r.clearedAt < 500) return;
    r.clearedAt = now;
    if (cut) { clear(n, r.put.pos, 80); for (double t : {1.5, 3.0, 4.5}) clear(n, line(t, nullptr), 45); }
    if (!others::sees()) clear(n, line(6, nullptr), 45);      // (else every car in the way is seen and goes by itself: this took parked ones away in plain view, and new ones came)
}

// ---------------------------------------------------------------------------
// The shape the car is in. The game keeps records of it for us (its damage, dirt and
// fuel; for this session, they never go into a save): one from the start of the drive,
// one after every hit. A replay puts them on again at the same moments, and at the end
// the one the car had before.
constexpr uint64_t kKeepShape = 0x22F74E670A7452D6ull;            // VI_STORE_VEHICLE_CONDITION (vehicle) -> record
constexpr uint64_t kPutShape = 0x14E5F2782BB15189ull;             // VI_RESTORE_VEHICLE_CONDITION (vehicle, record, 0: leave nothing out) -> done
constexpr uint64_t kForgetShape = 0x18E5C2204FFA7A1Full;          // VI_REMOVE_TEMPORARY_STORED_VEHICLE (record)
constexpr uint64_t kBodyHealth = 0x81CC3E91BDEEC47Aull;           // GET_VEHICLE_BODY_HEALTH (vehicle)
struct Shapes {
    std::deque<wb::replay::Shape> all;
    wb::replay::Hits hits;
    uint32_t home = 0;             // how it was before the replay
    double homeHealth = 0;
    int on = -1;                   // which one it has on, -1 its own
    int put = 0, fails = 0;
    double lookAt = 0;
    bool off = false;              // the game doesn't do it: not again this session
} g_shapes;
void hurt(Natives& n, const Entity& e, bool on) { if (e.valid() && n.has(kSetCanBeHurt)) n.run(kSetCanBeHurt, {e.a, e.b, on ? 1u : 0u}); }

bool shapesWork(Natives& n) { return !g_shapes.off && n.has(kKeepShape) && n.has(kPutShape) && n.has(kForgetShape) && n.has(kBodyHealth); }
void forgetShape(Natives& n, uint32_t& record) { if (record && n.has(kForgetShape)) n.run(kForgetShape, {record}); record = 0; }
void forgetShapes(Natives& n) {
    for (auto& s : g_shapes.all) forgetShape(n, s.record);
    g_shapes.all.clear();
    g_shapes.hits = {};
}
uint32_t keepShape(Natives& n, const Entity& veh) {
    uint64_t* const r = n.run(kKeepShape, {veh.a, veh.b});
    const uint32_t record = r ? static_cast<uint32_t>(r[0]) : 0;
    if (!record && ++g_shapes.fails >= 2) { g_shapes.off = true; log(L"Replay: the game keeps no record of this car's damage; replays show it as it is now."); }
    return record;
}
// While you drive. t: the tape's time, from: its first moment, now: the game's clock.
void watchShape(Natives& n, const Entity& veh, double t, double from, double now) {
    Shapes& g = g_shapes;
    if (!g_cfg.replay.damage || !shapesWork(n)) { if (!g.all.empty()) forgetShapes(n); return; }
    if (now - g.lookAt < 0.1 && now >= g.lookAt) return;
    g.lookAt = now;
    const double health = number(n, kBodyHealth, {veh.a, veh.b}, -1);
    if (health < 0) return;
    const bool hit = g.hits.step(t, health);
    if (g.all.empty() ? !g.hits.moving() && t - from > 3 : hit) {
        if (const uint32_t record = keepShape(n, veh)) g.all.push_back({g.all.empty() && !hit ? from : g.hits.since, record, health});
    }
    while (g.all.size() > 1 && (g.all[1].t <= from || g.all.size() > 24)) { forgetShape(n, g.all.front().record); g.all.pop_front(); }
}
bool putShape(Natives& n, const Entity& veh, uint32_t record, double health) {
    hurt(n, veh, true);
    uint64_t* const r = n.run(kPutShape, {veh.a, veh.b, record, 0});
    const bool done = r && (r[0] & 0xFF) != 0;
    hurt(n, veh, false);
    return done && std::fabs(number(n, kBodyHealth, {veh.a, veh.b}, health) - health) < 60;
}
// Did it change on the way? Then the shape it has now is kept, to come back to.
void beginShapes(Natives& n, const Entity& veh, double from) {
    Shapes& g = g_shapes;
    g.on = -1; g.put = 0;
    if (!g_cfg.replay.damage || !shapesWork(n) || g.all.empty()) return;
    const double health = number(n, kBodyHealth, {veh.a, veh.b}, -1);
    if (health < 0) return;
    if (g.hits.moving()) {                             // hit just now
        g.hits.rest();
        if (const uint32_t record = keepShape(n, veh)) g.all.push_back({g.hits.since, record, health});
    }
    if (wb::replay::shapeAt(g.all, from) == static_cast<int>(g.all.size()) - 1 && std::fabs(g.all.back().health - health) <= 0.5) return;
    g.home = keepShape(n, veh);
    g.homeHealth = health;
}
void homeShape(Natives& n, const Entity& veh) {
    Shapes& g = g_shapes;
    if (g.home && g.on >= 0 && veh.valid()) {
        const bool back = putShape(n, veh, g.home, g.homeHealth);
        log(fmt(L"Replay: its shape changed %d times; its own is %ls (health %.0f, before %.0f).", g.put, back ? L"back" : L"NOT back",
                number(n, kBodyHealth, {veh.a, veh.b}, -1), g.homeHealth));
    }
    forgetShape(n, g.home);
    g.on = -1;
}
void shapeOf(Natives& n, const Entity& veh, double t) {
    Shapes& g = g_shapes;
    if (!g.home) return;
    const int at = wb::replay::shapeAt(g.all, t);
    if (at < 0 || at == g.on) return;
    g.on = at;
    ++g.put;
    if (putShape(n, veh, g.all[static_cast<size_t>(at)].record, g.all[static_cast<size_t>(at)].health)) return;
    log(fmt(L"Replay: the car didn't take the shape it had then (health %.0f, wanted %.0f); replays show it as it is now.",
            number(n, kBodyHealth, {veh.a, veh.b}, -1), g.all[static_cast<size_t>(at)].health));
    homeShape(n, veh);
    g.off = true;
}
// Nitro and fuel: the car's own numbers (GameCar.h), as they were. Below 0: left alone.
bool setTanks(double nitro, double fuel) {
    const GameCar& g = g_gameCar;
    if (!g.fresh(GetTickCount64()) || !g.tanksOk || !g.engineAt) return false;
    const uint64_t part = g.engineAt - wb::gamecar::kDriveBack;
    uint8_t now[wb::gamecar::kDriveLen];
    wb::gamecar::Tanks is;
    if (!readGame(part, now, sizeof now, nullptr) || !wb::gamecar::decodeTanks(now, sizeof now, g.engineAt, is)) return false;
    auto set = [&](int at, double v) {
        const float f = static_cast<float>(v);
        SIZE_T did = 0;
        return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(part + static_cast<uint64_t>(at)), &f, sizeof f, &did) && did == sizeof f;
    };
    bool ok = true;
    if (nitro >= 0 && std::fabs(nitro - is.nitro) > 0.005) ok = set(wb::gamecar::kNitroAt, std::clamp(nitro, 0.0, 1.0));
    if (fuel >= 0 && std::fabs(fuel - is.fuel) > 0.01) ok = set(wb::gamecar::kFuelAt, std::clamp(fuel, 0.0, is.tank)) && ok;
    return ok;
}

// How much faster than the road the driven wheels turn (m/s); 0 where that can't be read.
float spinOf(const Entity& veh, double speed) {
    struct Wheel { float radius, rotation, load, driveShare; uint32_t driven; };      // ViceHook's VhWheel
    static const auto wheels = proc<int (*)(Entity, Wheel*, int)>(GetModuleHandleW(L"ViceHook.dll"), "vehicleWheels");
    Wheel w[8] = {};
    const int count = wheels ? std::min(wheels(veh, w, 8), 8) : 0;
    double most = 0;
    for (int i = 0; i < count; ++i) if (w[i].driven && std::isfinite(w[i].rotation) && w[i].radius > 0.1f && w[i].radius < 2) most = std::max(most, std::fabs(double(w[i].rotation) * w[i].radius) - speed);
    return static_cast<float>(std::min(most, 100.0));
}

// ---------------------------------------------------------------------------
// The tape.
void ask(Natives& n) {
    Run& r = g_run;
    r.asked = true;
    r.can = true;
    for (uint64_t id : {kGetEntityCoords, kGetOffsetInWorld, kGetEntitySpeedVector, kGetEntityRot, kSetEntityVelocity, kSetCoordsExact, kSetRotation, kFreeze})
        if (!n.has(id)) { r.can = false; log(fmt(L"Replay: not in this game build (function %016llX is missing).", static_cast<unsigned long long>(id))); }
    if (!n.has(kSetTurnSpeed)) { r.axes = TurnAxes::kNone; r.nones = 3; }
}
// A drive that ended because the car was moved or changed: kept until the game closes,
// with what was around it. False: too short to be worth it.
namespace autosave { void ended(const wb::replay::Reel* k); void tick(bool driving, float speed); void flush(); }
namespace loan { bool on(); void ask(Natives& n, const Entity& veh, const Entity& ped, bool driving); void giveBack(Natives& n); bool tick(Natives& n, const Entity& veh, const Entity& ped, bool driving, float speed); void drop(Natives& n); }
bool keepEarlier(std::deque<Sample> all) {
    Run& r = g_run;
    if (all.size() < 50 || !g_cfg.replay.keep) { autosave::ended(nullptr); return false; }
    wb::replay::Reel k;
    k.tape.fill(all);
    const auto part = k.tape.part(g_cfg.replay.minutes * 60);
    double way = 0;
    for (size_t i = 1; i < k.tape.size(); ++i) way += wb::cam::length(k.tape[i].pos - k.tape[i - 1].pos);
    if (!part.ok || part.length() < 8 || way < 80) { autosave::ended(nullptr); return false; }
    k.from = k.in = part.from; k.to = k.out = part.to;
    if (r.partOut > r.partIn && r.partIn >= part.from - 0.01 && r.partOut <= part.to + 0.01) { k.in = r.partIn; k.out = r.partOut; }
    k.skies = r.skies; k.cuts = r.cuts; k.cars = others::g_watch.all(); k.model = r.model; k.parts = r.parts;
    k.id = ++r.earlierId;
    r.earlier.insert(r.earlier.begin(), std::move(k));
    if (r.earlier.size() > 4) r.earlier.pop_back();
    autosave::ended(&r.earlier.front());
    return true;
}
void record(Natives& n, const Entity& veh, bool driving) {
    Run& r = g_run;
    if (!g_cfg.replay.keep) { if (r.tape.size()) { r.tape.clear(); others::forget(); forgetShapes(n); } return; }
    Pose p;
    Sample s;
    auto pause = [&] { if (!r.paused) { r.paused = true; r.tape.interrupt(); others::cut(); } };
    if (!r.can || !driving || g_hudBlocked.load() || !readPose(n, veh, p) || !readSpeed(n, veh, s.vel)) { pause(); return; }
    if (!(veh == r.car)) {
        if (keepEarlier(r.tape.take())) log(L"Replay: another car; the drive in the one before is kept as an earlier drive.");
        others::forget(); forgetShapes(n); r.cuts.clear(); r.skies.clear(); r.photo.clear(); r.partIn = r.partOut = 0; r.car = veh; r.gearWas = 1;
        r.model = others::modelOf(n, veh);
        r.partsAt = 0; r.parts.clear();
    }
    if (const uint64_t t = GetTickCount64(); !r.partsAt || t - r.partsAt > 10000) { r.partsAt = t; if (auto p2 = ghost::partsOf(veh); !p2.empty()) r.parts = std::move(p2); else if (r.parts.empty()) r.partsAt = t - 9000; }
    r.tape.keep = g_cfg.replay.minutes * 60 + 20;
    s.t = r.clock.now;
    s.pos = p.pos; s.q = p.q;
    if (Vec e; vecOf(n.run(kGetEntityRot, {veh.a, veh.b, 2}), e)) { s.euler[0] = float(e.x); s.euler[1] = float(e.y); s.euler[2] = float(e.z); }
    else { pause(); return; }
    r.paused = false;
    // What the game was given: the same for a wheel, a controller and the keyboard.
    const uint32_t* const c = controls();
    const uint64_t now = GetTickCount64();
    const bool car = g_gameCar.fresh(now) && g_gameCar.carOk;
    const auto& got = g_gameCar.car;
    s.steer = float(std::clamp(number(n, kControlNow, {0, c[kSteer]}, car ? wb::gamecar::steerControl(got.steer) : 0), -1.0, 1.0));
    s.gas = float(std::clamp(number(n, kControlNow, {0, c[kGas]}, car ? wb::gamecar::pedalControl(got.throttle) : 0), 0.0, 1.0));
    s.brake = float(std::clamp(number(n, kControlNow, {0, c[kBrake]}, car ? wb::gamecar::pedalControl(got.brake) : 0), 0.0, 1.0));
    if (number(n, kControlNow, {0, c[kHandbrake]}, car && got.handbrake ? 1 : 0) > 0.5) s.flags |= wb::replay::kHand;
    if (number(n, kControlNow, {0, c[kNitroHorn]}, 0) > 0.5) s.flags |= wb::replay::kHorn;
    if (g_airborne.load()) s.flags |= wb::replay::kAir;
    if (carsetup::changed(veh)) s.flags |= wb::replay::kTuned;
    // The gear, and whether the engine was free of the wheels.
    const bool revs = g_playerGbPub.load() && ageMs(now, g_revsAt.load()) < 300;
    const int gear = revs ? g_gearShown.load() : g_gameCar.fresh(now) && g_gameCar.gearNamed ? g_gameCar.gear : -1;
    if (gear >= 0) r.gearWas = gear;
    s.gear = static_cast<int8_t>(r.gearWas);
    if (revs) s.revs = g_engineRadS.load();
    if (revs && gear < 0) s.flags |= wb::replay::kFree;
    if (!padDrives() && g_manualActive.load() && (g_clutchIn.load() || g_neutral.load() || g_stalled.load())) s.flags |= wb::replay::kFree;
    if (!padDrives()) { s.flags |= wb::replay::kRim; s.rim = wb::probe::g_wheelDeg.load() + wb::probe::g_wheelShake.load(); }
    if (g_gameCar.fresh(now) && g_gameCar.tanksOk) s.nitro = static_cast<float>(g_gameCar.tanks.nitro);
    s.spin = spinOf(veh, wb::cam::length(s.vel));
    const double was = r.tape.end();
    const auto how = r.tape.add(s, r.clock.good() ? 0.0012 : 0.010);
    if (how == wb::replay::Tape::kNew) {
        // One leap often comes as several within a second: only the drive before the first is worth keeping, and said.
        const double secs = r.tape.lost.empty() ? 0 : r.tape.lost.back().t - r.tape.lost.front().t;
        const bool kept = keepEarlier(std::move(r.tape.lost));
        r.tape.lost.clear();
        if (kept || secs > 3) log(fmt(L"Replay: the car was moved %.0f m within %.2f s. The drive before that (%.0f s) is %ls.", r.tape.gapM, r.tape.gapS, secs, kept ? L"kept as an earlier drive" : L"too short to keep"));
    }
    if (how == wb::replay::Tape::kNew || how == wb::replay::Tape::kFirst) { r.cuts.clear(); r.photo.clear(); r.partIn = r.partOut = 0; r.skies.clear(); others::forget(); forgetShapes(n); }
    if (how == wb::replay::Tape::kStitched) others::cut();
    if (how != wb::replay::Tape::kNext || r.tape.end() > was) others::watch(n, veh, p.pos, s.vel, r.tape.end(), r.tape.start(), r.clock.now);
    watchShape(n, veh, r.tape.end(), r.tape.start(), r.clock.now);
    if (now - r.skyAt >= 1000 || !r.skies.size()) {
        r.skyAt = now;
        wb::replay::Sky k = sky(n);
        k.t = r.tape.end();
        r.skies.add(k);
        r.skies.trim(r.tape.start());
    }
}

// ---------------------------------------------------------------------------
// The replay.
// A mark in the ini while one runs that asks more of the game than usual: other cars, or
// the car's damage. Still there at the next start, it says that the game stopped in one:
// both stay off then, until somebody wants them again.
void mark(bool on) {
    if (std::exchange(g_run.marked, on) != on) iniWrite(L"Replay", L"Running", on ? L"1" : nullptr, iniFile().c_str());
}
bool g_askedCrash = false;         // (once, when Wheel Bridge is loaded)
void afterCrash() {
    if (std::exchange(g_askedCrash, true) || !iniBool(L"Replay", L"Running", false)) return;
    iniWrite(L"Replay", L"Running", nullptr, iniFile().c_str());
    g_cfg.replay.cars = 0;
    g_cfg.replay.damage = false;
    iniWrite(L"Replay", L"OtherCars", L"0", iniFile().c_str());
    iniWrite(L"Replay", L"Damage", L"0", iniFile().c_str());
    log(L"Replay: the game stopped during a replay. \"Other cars\" and \"Damage when it came\" are off now (View > Replay).");
    toast("The game stopped during a replay: Other cars and Damage are off now");
}

namespace gallery { extern bool held; extern double scale; void open(Natives& n, float speed, bool again); void close(Natives& n); bool hold(Natives& n); }
#include "ReplayFiles.inl"
#include "ReplayPhoto.inl"

// saved: the drive that was read from a file (r.reel), not the last one.
void begin(Natives& n, const Entity& veh, const Entity& ped, bool driving, float speed, bool saved) {
    Run& r = g_run;
    if (!saved && !g_cfg.replay.keep) { toast("Replay: switch on \"Keep the last minutes\" first"); return; }
    if (!r.can) { toast("Replay: not in this game build"); return; }
    if (!driving && !saved) { toast("Replay: get in the car you drove"); return; }
    if (driving && std::fabs(speed) > 3) { toast("Replay: stop the car first"); return; }
    if (g_hudBlocked.load() || flag(n, kCutscene, {}, false)) { toast("Replay: not now"); return; }
    if (saved && (!driving || others::modelOf(n, veh) != r.reel.model)) { loan::ask(n, veh, ped, driving); return; }      // its own car comes
    if (flag(n, kIsDead, {veh.a, veh.b}, false)) { toast("Replay: this car is wrecked"); return; }
    auto part = r.tape.part(g_cfg.replay.minutes * 60);
    if (saved) {
        part.from = r.reel.from; part.to = r.reel.to; part.ok = true;
    }
    Pose p;
    if (!(veh == r.car || saved) || !part.ok || !readPose(n, veh, p)) { toast("Replay: drive a little first"); return; }
    if (!(veh == r.car)) { keepEarlier(r.tape.take()); others::forget(); forgetShapes(n); r.cuts.clear(); r.skies.clear(); r.photo.clear(); r.car = veh; r.gearWas = 1; r.model = others::modelOf(n, veh); r.partsAt = 0; r.parts.clear(); }
    r.file = saved;
    Home h;
    if (r.tape.size()) h.at = r.tape[r.tape.size() - 1];
    h.at.pos = p.pos; h.at.q = p.q;
    if (Vec e; vecOf(n.run(kGetEntityRot, {veh.a, veh.b, 2}), e)) { h.at.euler[0] = float(e.x); h.at.euler[1] = float(e.y); h.at.euler[2] = float(e.z); }
    h.ped = ped;
    h.carHurt = flag(n, kCanBeHurt, {veh.a, veh.b}, true);
    h.pedHurt = flag(n, kCanBeHurt, {ped.a, ped.b}, true);
    h.wantedOff = flag(n, kIsWantedOff, {ped.a, ped.b}, false);
    h.scale = r.fromGallery ? gallery::scale : std::clamp(number(n, kGetTimeScale, {}, 1), 0.1, 2.0);
    h.engineOff = !flag(n, kEngineRuns, {veh.a, veh.b}, true);
    h.tvMode = g_tvMode;
    h.sky = sky(n);
    if (g_gameCar.fresh(GetTickCount64()) && g_gameCar.tanksOk) { h.nitro = g_gameCar.tanks.nitro; h.fuel = g_gameCar.tanks.fuel; }
    ghost::letGo(n);
    r.home = h;
    ghost::hide(n);
    if (!saved) beginShapes(n, veh, part.from);
    r.tape.interrupt();
    r.taken = r.rolling = r.told = false;
    r.testStep = 0; r.tested = false;
    r.follow = {};
    r.ticks = r.inputTicks = r.spinTicks = 0; r.realRun = r.spinThen = r.spinNow = 0;
    r.frames.clear(); r.traffic = r.screen = {}; r.steerErr = r.gasErr = r.brakeErr = r.revsErr = {};
    others::g_readyMs = {};
    r.blockedAt = 0;
    r.keyAt = GetTickCount64();
    { std::lock_guard<std::mutex> lock(g_keyLock); g_keys.clear(); }
    hurt(n, veh, false); hurt(n, ped, false);
    if (!h.wantedOff && n.has(kSetWantedOff)) n.run(kSetWantedOff, {ped.a, ped.b, 1});
    if (h.engineOff && n.engineControl) n.engineOn(veh, true, true, false);
    g_cruiseOn.store(false);
    if (g_tvMode == 0) g_tvMode = g_cfg.replay.camera;
    r.show.begin(film().start(), part.from, part.to);
    if (saved) r.show.part(r.reel.in, r.reel.out);
    else if (r.partOut > r.partIn && r.partIn >= part.from - 0.01) r.show.part(r.partIn, r.partOut);
    r.marks = wb::replay::findMarks(film(), part.from, part.to);
    r.moments = wb::replay::findMoments(film(), part.from, part.to);
    if ((r.clipped = r.clipOut > r.clipIn)) r.show.part(r.clipIn, r.clipOut);
    r.clipIn = r.clipOut = 0;
    r.fastReal = r.fastGame = 0;
    r.rainOff = {}; r.longTicks = 0;
    r.inside = 0; replaylink::byHand.store(g_manualActive.load());
    r.cutOn = -1; r.baseMode = g_tvMode; r.pressesSeen = g_tvPresses.load();
    r.spotOn = r.freeOn = false; r.tool = 1; r.hidden = false;
    r.tools = std::exchange(r.openTools, false);
    {   // the gallery's picture: the first drift or jump of it if that comes soon, else after a few seconds
        double when = r.show.from() + 3;
        for (const auto& m : r.marks) if (m.kind != wb::replay::Mark::kHit && m.t > r.show.from() + 2 && m.t < r.show.from() + 25) { when = m.t + 0.6; break; }
        static bool swept = false;
        if (!std::exchange(swept, true)) {             // (pictures of drives from before this session: away with them)
            WIN32_FIND_DATAW f;
            if (const HANDLE h2 = FindFirstFileW((savedDir() + L"~*.png").c_str(), &f); h2 != INVALID_HANDLE_VALUE) {
                do DeleteFileW((savedDir() + f.cFileName).c_str()); while (FindNextFileW(h2, &f));
                FindClose(h2);
            }
        }
        if (!saved && r.photo.empty()) r.photo = savedDir() + fmt(L"~last-%llu.png", static_cast<unsigned long long>(GetTickCount64()));
        photo::begin(photoOf(saved), when);
    }
    others::begin(part.from, part.to, saved ? r.reel.cars : others::g_watch.all());
    if (others::g_crew.on || g_shapes.home) mark(true);
    replaylink::at.store(0);
    replaylink::on.store(true);
    if (n.has(kRadioVolume)) n.run(kRadioVolume, {veh.a, veh.b, fcell(0), 0});
    log(fmt(L"Replay: %.0f s of driving, %d moments kept (%.0f a second), from %.0f m away; the clock is %ls; keeping it took %.2f ms a tick (%.2f at most).",
            part.length(), static_cast<int>(film().size()), film().size() / std::max(1.0, film().end() - film().start()),
            wb::cam::length(film().at(part.from).pos - h.at.pos), r.clock.good() ? L"the game's timer" : L"the PC's", r.keeping.mean(), r.keeping.most));
    {
        double gap = 0, when = 0;
        for (size_t i = film().before(part.from) + 1; i < film().size() && film()[i].t <= part.to; ++i) if (const double d = film()[i].t - film()[i - 1].t; d > gap) { gap = d; when = film()[i].t; }
        log(fmt(L"Replay: %ls; the longest time between two moments is %.0f ms, at %.1f s; %d of its own cameras.", saved ? L"a saved or earlier drive" : L"the last drive", gap * 1000, when, static_cast<int>(cuts().size())));
    }
    r.keeping = r.running = {};
}

// Everything as it was. The car is home already, or stays where it is.
// The wheel in the car, and the hands and feet, as they were in the drive: for a camera that
// sees them. From outside the game's own driver does.
void rim(bool on, double now = 0, double rate = 0) {
    if (on) {
        wb::probe::g_rimDeg.store(static_cast<float>(now)); wb::probe::g_rimRate.store(static_cast<float>(rate));
        wb::probe::g_rimAt.store(wb::probe::microNow());
    }
    replaylink::rim.store(on);
    wb::probe::g_rimOn.store(on, std::memory_order_release);
}
void restore(Natives& n, const Entity& veh) {
    Run& r = g_run;
    replaylink::on.store(false);
    replaylink::car.store(0);
    g_muteWanted.store(false);
    others::over(n);
    mark(false);
    setRate(n, 1);
    resetSky(n);
    if (std::exchange(r.mapHidden, false)) n.run(kMinimap, {1});
    homeShape(n, veh);
    if (veh.valid()) {
        if (n.has(kRadioVolume)) n.run(kRadioVolume, {veh.a, veh.b, fcell(1), 0});
        if (r.frozen) freeze(n, veh, false);
        setTanks(r.home.nitro, r.home.fuel);
        hurt(n, veh, r.home.carHurt);
        if (r.home.engineOff && n.engineControl) n.engineOn(veh, false, true, g_car.ignition.off);
    }
    hurt(n, r.home.ped, r.home.pedHurt);
    if (!r.home.wantedOff && n.has(kSetWantedOff)) n.run(kSetWantedOff, {r.home.ped.a, r.home.ped.b, 0});
    g_tvMode = r.home.tvMode;
    r.inside = 0;
    rim(false);
    replaylink::rimKnown.store(false);
    r.spotOn = r.freeOn = r.tools = false;
    if (!r.file && !r.clipped) { r.partIn = r.show.cut() ? r.show.from() : 0; r.partOut = r.show.cut() ? r.show.to() : 0; }
    g_driftAngle.store(0); g_gLat.store(0); g_gLong.store(0);
    r.taken = r.rolling = false;
    r.tape.interrupt();
    others::cut();
    if (r.ticks > 0) {
        const auto& f = r.follow;
        log(fmt(L"Replay: over. %.0f s, %.0f ticks a second, %.2f ms each (%.2f at most); off the line by %.3f m on average (%.2f at most), turned by %.2f degrees (%.1f at most), put back %d times.",
                r.realRun, r.ticks / std::max(0.1, r.realRun), r.running.mean(), r.running.most, f.mean(), f.worst, f.meanTurn() * 57.3, f.worstTurn * 57.3, f.puts));
        if (r.rainOff.n > 20)
            log(fmt(L"Replay: the weather was set %ls; the rain was off by %.0f%% on average (%.0f%% at most).", r.mixOff ? L"one at a time" : r.mixSet.next ? L"as a mix" : L"by its name", r.rainOff.mean() * 100, r.rainOff.most * 100));
        if (r.inputTicks > 20)
            log(fmt(L"Replay: inputs, as the car took them against the drive (of 1; on average, at worst and when): steering %.3f, %.2f at %.1f s; gas %.3f, %.2f at %.1f s; brake %.3f, %.2f at %.1f s; revs %.0f, %.0f at %.1f s (rpm).",
                    r.steerErr.mean(), r.steerErr.most, r.steerErr.when, r.gasErr.mean(), r.gasErr.most, r.gasErr.when, r.brakeErr.mean(), r.brakeErr.most, r.brakeErr.when,
                    r.revsErr.mean() * 9.5493, r.revsErr.most * 9.5493, r.revsErr.when));
        if (r.frames.count() > 20)
            log(fmt(L"Replay: a picture every %.1f ms in the middle, 95%% within %.1f, 99%% within %.1f, the longest %.1f (%d of them). The other cars take %.2f ms a tick (%.2f at most), the screen %.2f (%.2f).", r.frames.at(0.5), r.frames.at(0.95), r.frames.at(0.99), r.frames.at(1), r.frames.count(), r.traffic.mean(), r.traffic.most, r.screen.mean(), r.screen.most));
        if (r.spinTicks > 10)
            log(fmt(L"Replay: where the driven wheels spun, they turned %.1f m/s faster than the road then, %.1f now (smoke and marks come from that).", r.spinThen / r.spinTicks, r.spinNow / r.spinTicks));
    }
}
// Stopped short: the car stays where it is, unless it is to go home. veh: what is driven now, if anything.
void stop(Natives& n, const Entity& veh, const wchar_t* why, bool goHome) {
    Run& r = g_run;
    if (!r.show.on()) return;
    log(std::wstring(L"Replay: stopped (") + why + L").");
    const Entity car = r.car.valid() && flag(n, kExists, {r.car.a, r.car.b}, veh == r.car) ? r.car : Entity{};
    if (goHome && r.taken && car.valid()) { put(n, car, r.home.at.pos, r.home.at.euler); setSpeed(n, car, {}); }
    restore(n, car);
    loan::giveBack(n);
    r.show = {};
    r.now = {};
    r.fromGallery = false;
}

// The car's inputs of that moment, for this frame and until the next tick.
void give(Natives& n, const State& w) {
    using namespace replaylink;
    steer.store(w.steer); gas.store(w.gas); brake.store(w.brake);
    hand.store(w.is(wb::replay::kHand)); horn.store(w.is(wb::replay::kHorn));
    freed.store(w.is(wb::replay::kFree));
    gear.store(w.gear);
    at.store(GetTickCount64());
    if (n.has(kControlNext)) {
        const uint32_t* const c = controls();
        const double v[kControls] = {w.steer, w.gas, w.brake, w.is(wb::replay::kHand) ? 1.0 : 0.0, w.is(wb::replay::kHorn) ? 1.0 : 0.0};
        for (int i = 0; i < kControls; ++i) n.run(kControlNext, {0, c[i], fcell(v[i])});
    }
}
// The driver's hands off: keys, buttons, sticks and triggers work the replay, not the
// game, as in its pause menu. ViceHook keeps the whole controller from the game (0.31
// and later; all but Options, which opens the pause menu).
void handsOff(Natives& n) {
    static const auto hold = proc<BOOL (*)(HMODULE, const char*, uint32_t)>(GetModuleHandleW(L"ViceHook.dll"), "holdGamePad");
    if (hold) hold(g_module, "Wheel Bridge replay", 0xF3EF | 0xF0000);
    if (g_ui.block) g_ui.block(kBlockKeyboard | kBlockPadNav);
    if (g_blockKey) {
        for (int vk : {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE, VK_BACK, VK_ESCAPE, VK_SHIFT, VK_TAB, VK_DELETE, VK_OEM_MINUS, VK_OEM_PERIOD, VK_OEM_COMMA}) g_blockKey(vk);
        for (const char* k = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"; *k; ++k) g_blockKey(*k);
    }
    if (!n.has(kDisableControl)) return;
    static const uint32_t ids[] = {joaat("INPUT_VEH_EXIT"), joaat("INPUT_ENTER"), joaat("INPUT_PHONE"), joaat("INPUT_VEH_NEXT_RADIO"), joaat("INPUT_VEH_PREV_RADIO"),
                                   joaat("INPUT_NEXT_CAMERA"), joaat("INPUT_LOOK_BEHIND"), joaat("INPUT_VEH_HEADLIGHT"), joaat("INPUT_AIM"), joaat("INPUT_ATTACK"),
                                   joaat("INPUT_CHARACTER_WHEEL"), joaat("INPUT_MULTIPLAYER_INFO"), joaat("INPUT_HUD_SPECIAL"), joaat("INPUT_OPEN_WHEEL_MENU"),
                                   joaat("INPUT_CONTEXT"), joaat("INPUT_CONTEXT_SECONDARY"), joaat("INPUT_VEH_SELECT_NEXT_WEAPON"), joaat("INPUT_SELECT_NEXT_WEAPON"),
                                   joaat("INPUT_SELECT_PREV_WEAPON"), joaat("INPUT_RELOAD"), joaat("INPUT_DUCK"), joaat("INPUT_SPECIAL_ABILITY")};
    for (uint32_t id : ids) n.run(kDisableControl, {0, id, 0});
}
void pressPlain(DWORD k) {
    Run& r = g_run;
    r.keyAt = GetTickCount64();
    switch (k) {
        case VK_RETURN: case VK_SPACE: r.show.pause(); break;
        case VK_LEFT: r.show.seek(-5); break;
        case VK_RIGHT: r.show.seek(5); break;
        case VK_ESCAPE: case VK_BACK: r.show.leave(); break;
        default: break;
    }
}
#include "ReplayLoan.inl"
#include "ReplayTools.inl"

// The road under the car: there? From far away it takes the game a moment, and until
// then nothing may be asked about the ground (that faults under some runtimes).
bool roadThere(Natives& n, const Entity& veh, bool far_) {
    Run& r = g_run;
    const uint64_t now = GetTickCount64();
    if (n.has(kAskRoad)) { uint64_t a, b; vcells(r.put.pos, a, b); n.run(kAskRoad, {a, b}); }
    if (!flag(n, kRoadLoaded, {veh.a, veh.b}, true)) { r.loadedAt = 0; return false; }
    if (!r.loadedAt) r.loadedAt = now;
    if (!far_ || r.put.is(wb::replay::kAir) || !n.has(kGroundZ)) return true;
    if (now - r.loadedAt < 500) return false;
    double z = 0;
    return (tvGround(n, r.put.pos, z) && z > r.put.pos.z - 3 && z < r.put.pos.z + 1) || now - r.loadedAt > 4000;
}
// How the game takes a turning speed, on the black screen (TurnTest), once the road is
// there (before that the car may not move at all). "No effect" is asked again twice.
void turnTest(Natives& n, const Entity& veh, const Pose& p, double dt) {
    Run& r = g_run;
    const Vec up{0, 0, 0.7};                      // off its wheels, and still under any roof
    auto turnIt = [&] {
        setSpeed(n, veh, {0, 0, 0.7});
        uint64_t a, b;
        vcells(wb::replay::TurnTest::ask(), a, b);
        n.run(kSetTurnSpeed, {veh.a, veh.b, a, b});
    };
    if (r.testStep == 1) {
        put(n, veh, r.put.pos + up, r.put.euler);
        if (!wb::replay::TurnTest::facing(r.put.q) && n.has(kSetHeading) && n.has(kGetEntityHeading))
            n.run(kSetHeading, {veh.a, veh.b, fcell(number(n, kGetEntityHeading, {veh.a, veh.b}, 0) + 1.5708)});
        turnIt();
    } else {
        if (r.testStep > 2) r.test.see(r.testWas, p.q, dt);
        r.testWas = p.q;
        if (r.test.seen() < 2 && r.testStep < 12) turnIt();
        else {
            r.axes = r.test.answer();
            r.nones = r.axes == TurnAxes::kNone ? r.nones + 1 : 3;
            r.testStep = 0;
            log(fmt(L"Replay: turning the car by its turning speed: %hs.", wb::replay::kTurnAxesNames[static_cast<int>(r.axes)]));
            put(n, veh, r.put.pos, r.put.euler);
            setSpeed(n, veh, {});
            return;
        }
    }
    ++r.testStep;
}

// Keeps the car on its line. fresh: it was just put there and let go.
void drive(Natives& n, const Entity& veh, const State& want, const Pose& at, const Vec& speed, bool fresh) {
    Run& r = g_run;
    wb::replay::Push p;
    if (fresh) { r.follow.reset(); p.vel = want.vel; p.turn = want.turn; }
    else p = r.follow.step(want, at, r.tick);
    if (p.put) put(n, veh, want.pos, want.euler);
    if (!p.rest) {
        setSpeed(n, veh, p.vel);
        setTurn(n, veh, p.turn, p.put || fresh ? want.q : at.q);
        if (r.axes == TurnAxes::kNone && !p.put && !fresh && r.follow.offTurn > 0.045) setRotation(n, veh, want.euler);
    }
    r.was = p.put || fresh ? want.pos : at.pos;
    r.pushed = p.rest ? speed : p.vel;
}

// Every script tick. True while a replay has the car.
bool tick(Natives& n, const Entity& veh, const Entity& ped, bool driving, float speed) {
    Run& r = g_run;
    if (!r.asked) ask(n);
    const double real = hudSeconds(), realDt = r.real > 0 ? std::clamp(real - r.real, 0.0, 0.25) : 0.0;
    r.real = real;
    uint64_t* const t = n.has(kGameTimer) ? n.run(kGameTimer, {}) : nullptr;
    const double game = r.clock.step(t != nullptr, t ? static_cast<uint32_t>(t[0]) : 0, real, r.rate);
    const int presses = replaylink::presses.load();
    const bool pressed = presses != r.presses;
    r.presses = presses;
    std::vector<DWORD> keys;
    if (!g_galleryOpen.load()) { std::lock_guard<std::mutex> lock(g_keyLock); keys.swap(g_keys); }      // (the gallery takes its own, where it is drawn)

    if (!r.show.on()) {
        r.now = r.show.step(realDt, game, true);      // (the last of the black going away)
        if (loan::tick(n, veh, ped, driving, speed) && !r.show.on()) { g_replayWish.store(0); g_galleryAsked.store(false); if (gallery::held) gallery::hold(n); return false; }
        if (g_galleryAsked.exchange(false)) { if (g_galleryOpen.load()) g_galleryOpen.store(false); else gallery::open(n, speed, false); }
        if ((g_galleryOpen.load() || gallery::held) && gallery::hold(n)) {      // the game stands still behind it
            record(n, veh, driving);                  // (a game may creep on a little even then: the drive stays whole)
            const int wish = g_replayWish.exchange(0);
            const bool leaves = wish == kActReplay || wish == kActReplayLoad || pressed;
            if (!wish && !pressed) return false;
            if ((wish == kActGhostSet || wish == kActGhostLoad || wish == kActGhostAgain) && !ghost::mine()) { r.fromGallery = false; gallery::close(n); }      // off to the start
            if (leaves || wish == kActReplayPage) { gallery::close(n); r.fromGallery = leaves; }
            wanted(n, leaves && !wish ? static_cast<int>(kActReplay) : wish, veh, ped, driving, leaves ? 0 : speed);      // (it stands: that is as good as stopped)
            if (!r.show.on()) {
                if (loan::on()) return false;         // its car is on the way
                if (leaves) { r.fromGallery = false; g_galleryOpen.store(true); gallery::held = true; setRate(n, 0); }       // it said why not
                return false;
            }
        } else {
            if (pressed) begin(n, veh, ped, driving, speed, false);
            if (const int wish = g_replayWish.exchange(0)) wanted(n, wish, veh, ped, driving, speed);
        }
        if (!r.show.on()) {
            const double began = hudSeconds();
            record(n, veh, driving);
            if (driving) r.keeping.add((hudSeconds() - began) * 1000);
            autosave::tick(driving, speed);
            ghost::tick(n, veh, driving, r.clock.now, game);
            return false;
        }
    } else {
        if (pressed) r.show.leave();
        if (g_galleryAsked.exchange(false)) { r.fromGallery = true; r.show.leave(); }       // back to the gallery
        if (const int wish = g_replayWish.exchange(0)) wanted(n, wish, veh, ped, driving, speed);
    }

    // Still the same car, the same driver, and the game not busy with something else?
    if (!driving || !(veh == r.car)) { stop(n, veh, L"nobody drives that car any more", false); return false; }
    if (flag(n, kIsDead, {veh.a, veh.b}, false) || flag(n, kIsDead, {ped.a, ped.b}, false)) { stop(n, veh, L"the car or the driver is gone", false); return false; }
    const uint64_t now = GetTickCount64();
    if (!g_hudBlocked.load() && !flag(n, kCutscene, {}, false)) r.blockedAt = 0;
    else if (!r.blockedAt) r.blockedAt = now;
    else if (now - r.blockedAt > 600) { stop(n, veh, L"the game shows something else", false); return false; }
    Pose at;
    Vec speedNow;
    if (!readPose(n, veh, at) || !readSpeed(n, veh, speedNow)) { stop(n, veh, L"the car can't be read", false); return false; }
    for (DWORD k : keys) press(n, k);
    cameras(n);

    double dt = game;
    if (r.rolling) {
        const double f = r.fine.step(game, wb::cam::length(at.pos - r.was), r.pushed, speedNow);
        dt = std::max(0.0, f - r.fineWas);
        r.fineWas = f;
        if (game > 0) r.tick += (game - r.tick) * 0.2;
    }
    const bool placing = r.show.phase == Show::kPlacing;
    const bool road = (placing || r.show.phase == Show::kReturning) && r.testStep == 0 && roadThere(n, veh, r.show.longWay);
    const bool testing = placing && (r.testStep > 0 || (road && r.nones < 3 && !r.tested && n.has(kSetTurnSpeed)));
    if (testing) { if (r.testStep == 0) { r.testStep = 1; r.test = {}; r.tested = true; } turnTest(n, veh, at, game); }
    const Show::Now go = r.now = r.show.step(realDt, dt, road && !testing && (!placing || others::ready(r.show.t())));
    handsOff(n);
    replaylink::car.store(g_gameCar.fresh(now) && g_gameCar.carOk ? g_gameCar.object : 0);
    // Not at normal speed (paused, slower, at its end, or black while the car is moved): engine,
    // street and radio make no sense then, so nothing is heard, as in the pause menu.
    g_muteWanted.store(r.taken && !go.restore && (go.rate < 0.99 || go.hold || go.put || go.dark > 0.6));

    if (go.put) {                                     // black: to its place
        const State there = film().at(go.t);
        r.put = go.phase == Show::kReturning ? r.home.at : static_cast<const Sample&>(there);
        if (go.phase == Show::kPlacing) r.put.pos = there.pos;
        r.show.longWay = wb::cam::length(r.put.pos - at.pos) > 150;
        r.taken = true; r.rolling = false; r.loadedAt = 0;
        put(n, veh, r.put.pos, r.put.euler);
        setSpeed(n, veh, {});
        r.testStep = 0;
        r.tested = false;
    }
    if (!r.taken) { rim(false); setRate(n, 1); return true; }     // getting dark for the first time: still yours
    setRate(n, go.rate);
    if (go.rate > 1.5 && go.phase == Show::kRunning && r.fastReal < 1.5) {      // some games run no faster than they do
        r.fastReal += realDt; r.fastGame += game;
        if (r.fastReal >= 1.5 && r.fastGame < 1.4 * r.fastReal) { r.show.speed = 0; note("This game doesn't run faster than normal"); log(fmt(L"Replay: asked to run twice as fast, the game ran %.2f times.", r.fastGame / r.fastReal)); }
    }
    const State want = film().at(go.t);
    if (go.phase != Show::kReturning && !go.restore) {
        if (g_cfg.replay.hideMap && n.has(kMinimap)) { n.run(kMinimap, {0}); r.mapHidden = true; }
        if (g_cfg.replay.sky && (go.put || now - r.skyAt >= 250)) { r.skyAt = now; 
            const auto then = filmSkies().at(go.t);
            setSky(n, then, go.put);
            if (const double rain = n.has(kRainNow) ? number(n, kRainNow, {}, -1) : -1; then.rain >= 0 && rain >= 0 && go.phase == Show::kRunning && !go.put && !r.show.runningIn()) r.rainOff.add(std::fabs(rain - then.rain));
        }
        if (!r.file) shapeOf(n, veh, go.t);
        if (go.put || now - r.tankAt >= 250) { r.tankAt = now; setTanks(want.nitro, -1); }
        const double from = hudSeconds();
        emptyRoad(n, veh, ped, go.put);
        others::play(n, go, want.pos, go.put, dt);
        if (!go.put) r.traffic.add((hudSeconds() - from) * 1000);
    } else if (go.put) {                              // home: the others go, and nobody has parked there meanwhile
        others::over(n);
        clear(n, r.home.at.pos, 8);
        others::sweep(n, veh, ped, {r.home.at.pos}, true, true);
    }
    if (go.restore) {
        put(n, veh, r.home.at.pos, r.home.at.euler);
        setSpeed(n, veh, {});
        restore(n, veh);
        loan::giveBack(n);
        if (std::exchange(r.fromGallery, false)) gallery::open(n, 0, true);
        return false;
    }
    photo::tick(go.phase == Show::kRunning && !go.hold && !go.put && go.dark <= 0 && go.rate > 0.9 && !r.show.runningIn() && !g_menuOpen, go.t);
    if (go.hold) {
        rim(false);
        r.rolling = false;
        if (!testing && !r.frozen && !go.put) { put(n, veh, r.put.pos, r.put.euler); setSpeed(n, veh, {}); freeze(n, veh, true); }
        if (go.phase == Show::kPlacing && !testing) { State ready = want; ready.gas = 0; give(n, ready); }
        else { State none; none.gear = r.home.at.gear; none.brake = 1; give(n, none); }
        return true;
    }
    if (r.show.late && !r.told) { r.told = true; log(L"Replay: the road didn't load in time."); toast("Replay: the road there didn't load"); r.show.leave(); }
    const bool still = go.rate <= 0;
    replaylink::rimKnown.store(want.is(wb::replay::kRim));
    rim(want.is(wb::replay::kRim) && driverpose::firstPerson(), want.rim, still ? 0 : (film().at(go.t + 0.04).rim - want.rim) / 0.04 * go.rate);
    if (still) { State rest = want; rest.gas = 0; rest.flags &= static_cast<uint8_t>(~wb::replay::kHorn); give(n, rest); }      // (no revs while it stands)
    else give(n, want);
    if (still) {
        if (!r.frozen) freeze(n, veh, true);
        r.rolling = false;
    } else {
        const bool fresh = !r.rolling;
        if (fresh) {
            if (r.frozen) freeze(n, veh, false);
            r.fine.slack = r.clock.good() ? 0.0012 : 0.010;
            r.fine.set(0); r.fineWas = 0;
        }
        drive(n, veh, want, at, speedNow, fresh);
        r.rolling = true;
        ++r.ticks; r.realRun += realDt;
        if (!fresh) r.frames.add(realDt);
        if (g_gameCar.fresh(now) && g_gameCar.carOk && !r.show.runningIn() && !want.is(wb::replay::kFree)) {
            ++r.inputTicks;
            // In the car's own units: what it makes of a control (steering bent, the first 3% of a pedal skipped).
            r.steerErr.add(std::copysign(std::pow(std::fabs(want.steer), 1.2), want.steer) - g_gameCar.car.steer, go.t);
            r.gasErr.add(wb::gamecar::pedalOf(want.gas) - std::fabs(g_gameCar.car.throttle), go.t);
            r.brakeErr.add(wb::gamecar::pedalOf(want.brake) - g_gameCar.car.brake, go.t);
            if (want.revs > 0 && g_playerGbPub.load() && ageMs(now, g_revsAt.load()) < 300) r.revsErr.add(want.revs - g_engineRadS.load(), go.t);
        }
        if (want.spin > 1.5 && !r.show.runningIn()) { ++r.spinTicks; r.spinThen += want.spin; r.spinNow += spinOf(veh, wb::cam::length(speedNow)); }
    }
    // For the cameras and the telemetry: the car's own movement, as the drive had it.
    const Vec own = wb::replay::rotate(wb::cabin::conj(want.q), want.vel);
    g_camMotion = {want.turn.z * 57.29578, own.x, own.y, real};
    const double flat = std::hypot(own.x, own.y), slide = flat > 5 ? std::fabs(std::atan2(own.x, std::max(0.01, own.y))) * 57.29578 : 0;
    const double gain = (wb::cam::length(film().at(go.t + 0.1).vel) - wb::cam::length(film().at(go.t - 0.1).vel)) / 0.2;
    g_driftAngle.store(slide > 10 && !want.is(wb::replay::kAir) ? static_cast<float>(slide) : 0.0f);
    g_gLat.store(static_cast<float>(std::clamp(want.turn.z * flat / 9.81, -3.0, 3.0)));
    g_gLong.store(static_cast<float>(std::clamp(-gain / 9.81, -3.0, 3.0)));
    return true;
}
bool timed(Natives& n, const Entity& veh, const Entity& ped, bool driving, float speed) {
    const double began = hudSeconds();
    const bool on = tick(n, veh, ped, driving, speed);
    const double took = (hudSeconds() - began) * 1000;
    if (on && g_run.now.dark < 1) g_run.running.add(took);
    if (on && took > 40 && ++g_run.longTicks <= 12) log(fmt(L"Replay: a tick took %.0f ms, at %.1f s, phase %d, %.0f%% dark.", took, g_run.show.t(), static_cast<int>(g_run.show.phase), g_run.now.dark * 100));
    return on;
}
// At once, wherever things are: a reload or the end of the plugin.
void drop(Natives& n) {
    Run& r = g_run;
    if (g_galleryOpen.exchange(false) || gallery::held) gallery::close(n);
    ghost::letGo(n);
    ghost::hide(n);
    autosave::flush();
    if (!r.show.on()) { loan::drop(n); return; }
    const bool near_ = r.taken && wb::cam::length(r.put.pos - r.home.at.pos) < 150 && wb::cam::length(r.was - r.home.at.pos) < 150;
    stop(n, r.car, L"Wheel Bridge is being unloaded", near_);
    loan::drop(n);
}

// ---------------------------------------------------------------------------
// The screen: black where the car is moved, and the bar, which goes by itself while
// the replay runs, so a recording of the screen stays clean.
#include "ReplayBar.inl"
#include "ReplayGallery.inl"
void draw() {
    Run& r = g_run;
    if (!g_ui.ok) return;
    if (g_galleryOpen.load()) { gallery::draw(); return; }
    if (r.now.dark > 0) {
        g_ui.rect(0, 0, 1, 1, static_cast<uint32_t>(std::lround(std::clamp(r.now.dark, 0.0, 1.0) * 255)));
        if (r.show.on() && r.now.dark >= 1 && r.now.hold && (r.show.longWay || others::late())) themeText(others::late() ? "Getting the other cars ready..." : "Loading the road there...", 0.5f, 0.48f, 0.022f, 1, 1, 0.9f);
    }
    if (!r.show.on()) ghost::draw();
    if (!r.show.on() || g_menuOpen) { r.barShown = 0; return; }
    const bool wanted = !r.hidden && (r.tools || r.freeOn || r.show.paused || r.show.ended || GetTickCount64() - r.keyAt < 4000);
    const double real = hudSeconds();
    r.barShown = std::clamp(r.barShown + (wanted ? 1 : -1) * std::clamp(real - r.barAt, 0.0, 0.1) / 0.25, 0.0, 1.0);
    r.barAt = real;
    if (const int m = modeNow(); tvUpright() && !r.spotOn && !r.freeOn && (m == wb::tv::kPhone || m == wb::tv::kPhoneIn) && r.now.dark < 1) {
        const float side = (1 - 9.0f / 16 / std::max(0.6f, windowAspect())) / 2;      // an upright phone
        if (side > 0) { g_ui.rect(0, 0, side, 1, 0xFF); g_ui.rect(1 - side, 0, side, 1, 0xFF); }
    }
    if (r.hidden) { r.barShown = 0; return; }
    if (r.barShown > 0.01) bar(static_cast<float>(r.barShown));
    r.screen.add((hudSeconds() - real) * 1000);
}
}  // namespace replay
