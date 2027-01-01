#pragma once

// A small game for the replay's tests (Windows only): the plugin's own script loop runs
// against it. A car that drives by its inputs, other cars, a clock, a road that takes a
// moment to load, cameras, and ViceHook's calls. Used by tests/test_replay_game.cpp,
// tests/test_replay_cars.cpp and tests/test_radar.cpp.
#ifdef NDEBUG
#undef NDEBUG
#endif
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <cstring>
#include <vector>
static double g_simT = 100;
static ULONGLONG simTick() { return static_cast<ULONGLONG>(g_simT * 1000); }
static BOOL simCounter(LARGE_INTEGER* t) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); t->QuadPart = static_cast<LONGLONG>(g_simT * double(f.QuadPart)); return TRUE; }
static const HMODULE kHook = reinterpret_cast<HMODULE>(0x51510000);
static HMODULE simModule(LPCWSTR name) { return name && !lstrcmpiW(name, L"ViceHook.dll") ? kHook : name && !lstrcmpiW(name, L"SDL3.dll") ? nullptr : (GetModuleHandleW)(name); }
static FARPROC hookFunction(const char* name);
static FARPROC simProc(HMODULE m, const char* name) { return m == kHook ? hookFunction(name) : (GetProcAddress)(m, name); }
static HANDLE noThreads(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD) { return nullptr; }     // no wheel, no devices
#define GetTickCount64 simTick
#define QueryPerformanceCounter simCounter
#define GetModuleHandleW simModule
#define GetProcAddress simProc
#define CreateThread noThreads
#include "WheelBridge.cpp"
#undef CreateThread
#undef GetProcAddress
#undef GetModuleHandleW
#include "replay_car.h"
#include <cassert>
#include <functional>
#include <map>
#include <random>
#include <set>
using V = wb::cam::Vec;
using wb::replay::Show;
namespace rp = replay;
#define SAY(...) do { std::printf(__VA_ARGS__); std::fflush(stdout); } while (0)
namespace {

// ---------------------------------------------------------------------------
// The game.
enum Arrives { kBoth, kByControl, kByPad, kNothing };           // which of our two ways reaches it
struct SimCam { V pos, offset, target, angles; bool hung = false, relative = false, angled = false; double fov = 0; };
struct Other {                                                   // another car
    Entity e; uint64_t model = 0; replaycar::Car car; Entity driver{};
    std::function<replaycar::Input(replaycar::Car&, double)> drive;      // somebody at the wheel
    std::set<uint32_t> parts;
    bool ours = false, mission = false, listed = true, visible = true, solid = true, pulled = true, safe = false, siren = false, brakeLights = false, engine = true, passes = false, handbrake = false, towed = false, awake = false; int alpha = 255;
    int lights = 0; double steer = 0, born = 0;                  // steer: + left, as SET_VEHICLE_STEER_BIAS has it
};
struct SomePed { Entity e; uint64_t model = 0; bool ours = false, mission = false, visible = true, safe = false, deaf = false; uint64_t in = 0; };
static struct World {
    replaycar::Car car;
    double ms = 5000, scale = 1, fps = 60;
    int tickLeast = 1, tickMost = 2;
    bool hitches = false, inCar = true, dead = false, cutscene = false, fading = false;
    Arrives arrives = kBoth;
    wb::replay::TurnAxes turns = wb::replay::TurnAxes::kWorld;
    bool carHurt = true, pedHurt = true, wantedOff = false, engine = true;
    double loadS = 2.5;                                          // how long a far road takes
    V loadedAt; double loadT = 0;
    std::map<uint32_t, float> next, now;                         // SET_CONTROL_VALUE_NEXT_FRAME
    std::set<uint32_t> disabled;
    replaycar::Input human; bool humanHorn = false;
    std::function<replaycar::Input(double)> driver;
    std::map<int, SimCam> cams; int nextCam = 10, onScreen = -1; bool scripted = false;
    float axes[kPadAxisCount] = {}; bool buttons[kPadButtonCount] = {};
    int groundAsked = 0, groundTooSoon = 0, frames = 0, ticks = 0;
    double black = 0, blackBefore = 0;                           // drawn last tick, and the one before
    double blackNow = 0;
    int jumps = 0, seenJumps = 0;
    V lastPos;
    std::set<uint64_t> missing, unknown;
    double clock = 18 * 3600; uint32_t weather = 0xAA01, forced = 0, nextWeather = 0xAA01, mixFrom = 0, mixTo = 0; float mix = 0, mixed = 0; bool mixes = true; bool map = true; int cleared = 0, crowded = 0;
    bool carVisible = true, carSolid = true, carOurs = false; int seats = 0;      // the car you sit in
    std::map<uint64_t, Other> others; std::map<uint64_t, SomePed> peds; uint64_t nextEntity = 1000;
    struct Body { double health = 1000, dirt = 0.1, fuel = 40; int dents = 0; } body;      // the shape of your car
    std::map<uint32_t, Body> records; uint32_t nextRecord = 0; int shapesPut = 0; bool noRecords = false, shapesFail = false;
    int spawnTicks = 5, made = 0, calls = 0, callsNow = 0, mostCalls = 0, partsPut = 0, partsTaken = 0;
    bool asleep = false, deaf = false;                              // the cars a plugin makes: they only move once they are woken, or never
    bool spawnFails = false, pedFails = false, emptyBrakes = false;     // emptyBrakes: a car with nobody in it stands on its brakes
    std::mt19937 rng{4};
} w;
static const Entity kPed{1, 2};
static Entity kCar{7, 8};                                      // the one you sit in
static uint64_t g_myModel = 0x77; static std::set<uint32_t> g_myParts{1001, 2002, 3003};
constexpr uint64_t kBikeModel = 0xB1CEB1CEB1CEull;
static Other& addCar(const V& at, double yaw, uint64_t model, bool driven) {
    const uint64_t a = w.nextEntity++;
    Other& o = w.others[a];
    o.e = {a, a * 31 + 5}; o.model = model; o.born = g_simT; o.car.ground = replaycar::hills;
    o.car.pos = {at.x, at.y, replaycar::hills(at.x, at.y) + 0.6}; o.car.q = wb::replay::turned({}, {0, 0, yaw});
    for (uint32_t p = 1; p <= 40; ++p) o.parts.insert(p * 1000 + uint32_t(model % 7));
    if (driven) { const uint64_t d = w.nextEntity++; SomePed& p = w.peds[d]; p.e = {d, d * 31 + 5}; p.model = 0xD000 + model % 5; p.in = a; o.driver = p.e; }
    return o;
}
static Other* otherOf(uint64_t a, uint64_t b) { const auto o = w.others.find(a); return o != w.others.end() && o->second.e.b == b ? &o->second : nullptr; }
static SomePed* pedOf(uint64_t a, uint64_t b) { const auto o = w.peds.find(a); return o != w.peds.end() && o->second.e.b == b ? &o->second : nullptr; }
static replaycar::Car* bodyOf(uint64_t a, uint64_t b) { if (a == kCar.a && b == kCar.b) return &w.car; Other* o = otherOf(a, b); return o ? &o->car : nullptr; }
static uint32_t hashOf(const char* s) { return joaat(s); }
struct Done {};
static std::function<void()> onTick;                             // the test's own part, before every script tick

static bool loaded() { return wb::cam::length(w.car.pos - w.loadedAt) < 400; }
static void frame(double real) {
    using namespace replaycar;
    g_simT += real;
    const double dt = real * std::max(0.01, w.scale);
    w.ms += dt * 1000; ++w.frames;
    w.clock = std::fmod(w.clock + dt * 30, 86400.0); if (w.frames % 97 == 0) w.map = true;      // (the game's own scripts put the map back now and then)
    // Which inputs reach the car: the plugin's by name, then the pad's, then the human's.
    w.now = w.next; w.next.clear();
    Input in = w.driver ? w.driver(dt) : w.human;
    w.human = in;
    const bool replayPad = replaylink::on.load();
    if (replayPad && (w.arrives == kBoth || w.arrives == kByPad)) {
        const double s = w.axes[kLeftX], a = std::fabs(s);
        in = {}; in.steer = a > 0.21 ? std::copysign((a - 0.21) / 0.79, s) : 0; in.gas = w.axes[kRightTrigger]; in.brake = w.axes[kLeftTrigger]; in.hand = w.buttons[0];
    } else if (replayPad) in = {};
    if (w.arrives == kBoth || w.arrives == kByControl) {
        auto get = [&](const char* n, double& v) { auto i = w.now.find(hashOf(n)); if (i != w.now.end()) v = i->second; };
        double hand = in.hand; get("INPUT_VEH_MOVE_LR", in.steer); get("INPUT_VEH_ACCELERATE", in.gas); get("INPUT_VEH_BRAKE", in.brake); get("INPUT_VEH_HANDBRAKE", hand); in.hand = hand > 0.5;
    }
    w.human = in;                                                // what GET_CONTROL_NORMAL gives
    Input got = in; got.steer = std::copysign(std::pow(std::fabs(in.steer), 1.2), in.steer);
    if (!w.engine) got.gas = 0;
    if (loaded()) w.car.step(got, dt);
    else if (!w.car.frozen) { w.car.vel.z -= 9.81 * dt; w.car.pos = w.car.pos + w.car.vel * dt; }      // no road: it falls
    if (!loaded() && (w.loadT += real) > w.loadS) { w.loadedAt = w.car.pos; w.loadT = 0; }
    if (loaded()) { if (wb::cam::length(w.car.pos - w.loadedAt) > 200) w.loadedAt = w.car.pos; w.loadT = 0; }
    for (auto& [id, o] : w.others) {
        if (o.car.frozen || (o.ours && (w.deaf || (w.asleep && !o.awake)))) { o.car.vel = o.car.w = {}; continue; }
        if (o.towed) { o.car.pos = w.car.pos - rotate(w.car.q, {0, 7, 0}); o.car.q = w.car.q; o.car.vel = w.car.vel; o.car.w = w.car.w; continue; }
        if (!o.ours && !o.drive && g_simT - o.born > 2 && wb::cam::length(o.car.vel) < 0.03) { o.car.vel = o.car.w = {}; continue; }      // (parked)
        if (!o.solid) {                                          // it touches nothing: it goes on as it was pushed
            if (o.pulled) o.car.vel.z -= 9.81 * dt;
            o.car.pos = o.car.pos + o.car.vel * dt; o.car.q = turned(o.car.q, o.car.w * dt);
            continue;
        }
        Input it;
        if (o.drive) it = o.drive(o.car, dt);
        else if (o.ours) { it.steer = -o.steer; it.brake = w.emptyBrakes ? 1 : 0; it.hand = o.handbrake; }      // nobody at the pedals
        else it.brake = 1;
        o.car.step(it, dt);
    }
    // Every leap of the car has to be hidden.
    if (wb::cam::length(w.car.pos - w.lastPos) > 0.6 + 80 * dt) { ++w.jumps; if (w.blackBefore < 0.999 || w.black < 0.999) ++w.seenJumps; }
    w.lastPos = w.car.pos;
}
static double g_barAlpha = 0, g_barNow = 0;                      // of the word REPLAY: drawn in the last tick, and in this one
// The plugin's other scripts, each in a fiber of its own, as ViceHook runs them.
struct SideScript { void (*main)(); void* fiber; double wake; };
static std::vector<SideScript> g_scripts;
static void* g_mainFiber = nullptr;
static size_t g_running = ~size_t(0);
static void WINAPI scriptFiber(void* p) { reinterpret_cast<void (*)()>(p)(); assert(!"a script ended"); }
static void addScript(HMODULE, void (*main)()) { g_scripts.push_back({main, nullptr, 0}); }
static void endScripts() { for (SideScript& s : g_scripts) if (s.fiber) DeleteFiber(s.fiber); g_scripts.clear(); }
static void simWait(DWORD ms) {
    if (g_running != ~size_t(0)) { g_scripts[g_running].wake = g_simT + ms / 1000.0; SwitchToFiber(g_mainFiber); return; }     // one of the others waits
    if (!g_mainFiber) g_mainFiber = ConvertThreadToFiber(nullptr);
    for (size_t i = 0; i < g_scripts.size(); ++i) {
        if (g_simT < g_scripts[i].wake) continue;
        if (!g_scripts[i].fiber) g_scripts[i].fiber = CreateFiber(1 << 20, scriptFiber, reinterpret_cast<void*>(g_scripts[i].main));
        g_running = i; SwitchToFiber(g_scripts[i].fiber); g_running = ~size_t(0);
    }
    w.blackBefore = w.black; w.black = w.blackNow; w.blackNow = 0; g_barAlpha = g_barNow; g_barNow = 0;
    ++w.ticks; w.calls = w.callsNow; w.mostCalls = std::max(w.mostCalls, w.calls); w.callsNow = 0;
    for (int k = w.tickLeast + int(w.rng() % (w.tickMost - w.tickLeast + 1)); k > 0; --k) frame(w.hitches && w.rng() % 200 == 0 ? 0.11 : 1 / w.fps);
    if (onTick) onTick();
    // The wheel thread's part: the virtual controller.
    replayToPad(simTick());
}

// ---------------------------------------------------------------------------
// ViceHook.
static uint64_t fn; static std::vector<uint64_t> args; alignas(16) static uint64_t ret[4];
static void fInit(uint64_t id) { fn = id; args.clear(); }
static void fPush(uint64_t v) { args.push_back(v); }
static V vecArg(size_t i) { float f[4]; std::memcpy(f, &args.at(i + 1) - 1, 16); return {f[0], f[1], f[2]}; }
[[maybe_unused]] static double g_radio = 1;
static double fArg(size_t i) { float f; std::memcpy(&f, &args.at(i), 4); return f; }
static void retVec(const V& v) { const float f[4] = {float(v.x), float(v.y), float(v.z), 0}; std::memcpy(ret, f, 16); }
static void retF(double v) { const float f = float(v); std::memcpy(ret, &f, 4); }
static void out(uint64_t p, const V& v) { assert(p % 16 == 0); const float f[4] = {float(v.x), float(v.y), float(v.z), 0}; std::memcpy(reinterpret_cast<void*>(p), f, 16); }
static V camPos(const SimCam& c) { return !c.hung ? c.pos : w.car.pos + (c.relative ? replaycar::rotate(w.car.q, c.offset) : c.offset); }
static wb::cam::Euler anglesOf(const wb::cabin::Quat& q) {
    using replaycar::rotate;
    return wb::cam::toEuler({rotate(q, {1, 0, 0}), rotate(q, {0, 1, 0}), rotate(q, {0, 0, 1})});
}
static wb::cam::Euler angles() { return anglesOf(w.car.q); }
constexpr double kD = wb::cam::kDeg;
static uint64_t* fCall();
static std::map<uint64_t, std::function<void()>> natives() {
    using replaycar::rotate;
    std::map<uint64_t, std::function<void()>> m;
    auto car = [](size_t i) { assert((args.at(i) == kCar.a && args.at(i + 1) == kCar.b) || (w.seats && otherOf(args.at(i), args.at(i + 1)))); };      // (the one you just got out of: for the rest of that tick)
    auto isCar = [](size_t i) { return args.at(i) == kCar.a && args.at(i + 1) == kCar.b; };
    m[kPlayerPedId] = [] { ret[0] = kPed.a; ret[1] = kPed.b; };
    m[kIsPedSittingInAnyVehicle] = [] { ret[0] = w.inCar; };
    m[kIsPedOnFoot] = [] { ret[0] = !w.inCar; };
    m[kGetVehiclePedIsUsing] = [] { if (w.inCar) { ret[0] = kCar.a; ret[1] = kCar.b; } };
    m[kGetPedInVehicleSeat] = [=] { assert(args.size() == 3 && uint32_t(args[2]) == 0xFFFFFFFFu); if (isCar(0)) { if (w.inCar) { ret[0] = kPed.a; ret[1] = kPed.b; } } else if (Other* o = otherOf(args[0], args[1])) { ret[0] = o->driver.a; ret[1] = o->driver.b; } };
    m[kGetEntityModel] = [=] { if (Other* o = otherOf(args[0], args[1])) ret[0] = o->model; else if (SomePed* p = pedOf(args[0], args[1])) ret[0] = p->model; else ret[0] = args[0] == kCar.a ? g_myModel : 0; };
    m[kGetEntitySpeed] = [] { retF(wb::cam::length(w.car.vel)); };
    // (the other cars know only what a replay asks of them; one that is gone answers with zeros)
    m[kGetEntityCoords] = [=] { if (isCar(0)) retVec(w.car.pos); else if (Other* o = otherOf(args[0], args[1])) retVec(o->car.pos); else if (args[0] < 1000) retVec(w.car.pos + V{-0.4, 0, 0.3}); };
    m[kGetEntitySpeedVector] = [=] { assert(args.size() == 3); if (const auto* c = bodyOf(args[0], args[1])) retVec(args[2] ? rotate(wb::cabin::conj(c->q), c->vel) : c->vel); };
    m[kGetEntityHeading] = [] { retF(angles().yaw * kD); };
    m[kGetOffsetInWorld] = [=] { if (const auto* c = bodyOf(args.at(0), args.at(1))) retVec(c->pos + rotate(c->q, vecArg(2))); };
    m[kGetOffsetGivenWorld] = [=] { car(0); const auto* c = bodyOf(args[0], args[1]); retVec(rotate(wb::cabin::conj(c->q), vecArg(2) - c->pos)); };
    m[kGetEntityRot] = [=] { assert(args.size() == 3 && args[2] == 2); if (const auto* c = bodyOf(args[0], args[1])) { const auto e = anglesOf(c->q); retVec({e.pitch * kD, e.roll * kD, e.yaw * kD}); } };
    m[rp::kSetRotation] = [=] { auto* c = bodyOf(args.at(0), args.at(1)); assert(c && args.size() == 6 && args[4] == 2); const V e = vecArg(2); c->q = wb::replay::fromBasis(wb::cam::fromEuler({e.x / kD, e.y / kD, e.z / kD})); c->w = {}; };
    m[rp::kSetHeading] = [=] { car(0); auto e = angles(); w.car.q = wb::replay::fromBasis(wb::cam::fromEuler({e.pitch, e.roll, fArg(2) / kD})); };
    m[rp::kSetCoordsExact] = [=] { auto* c = bodyOf(args.at(0), args.at(1)); assert(c && !c->frozen && args.size() == 8); c->pos = vecArg(2); c->vel = {}; };
    m[kSetEntityVelocity] = [=] { auto* c = bodyOf(args.at(0), args.at(1)); assert(c && args.size() == 4); const V v = vecArg(2); assert(wb::cam::length(v) < 200); c->vel = v; };
    m[rp::kSetTurnSpeed] = [=] { auto* c = bodyOf(args.at(0), args.at(1)); assert(c && args.size() == 4); const V v = vecArg(2); assert(wb::cam::length(v) < 60);
        if (w.turns == wb::replay::TurnAxes::kWorld) c->w = v; else if (w.turns == wb::replay::TurnAxes::kCar) c->w = rotate(c->q, v); };
    m[rp::kFreeze] = [=] { auto* c = bodyOf(args.at(0), args.at(1)); assert(c); c->frozen = args.at(2) != 0; };
    m[rp::kRoadLoaded] = [=] { car(0); ret[0] = loaded(); };
    m[rp::kAskRoad] = [] { assert(args.size() == 2); };
    m[rp::kGameTimer] = [] { ret[0] = static_cast<uint32_t>(w.ms); };
    m[rp::kSetTimeScale] = [] { w.scale = fArg(0); assert(w.scale >= 0 && w.scale <= 2); };
    m[rp::kGetTimeScale] = [] { retF(w.scale); };
    m[rp::kCanBeHurt] = [=] { ret[0] = isCar(0) ? w.carHurt : w.pedHurt; };
    m[rp::kSetCanBeHurt] = [=] { (isCar(0) ? w.carHurt : w.pedHurt) = args.at(2) != 0; };
    m[rp::kIsWantedOff] = [] { ret[0] = w.wantedOff; };
    m[rp::kSetWantedOff] = [] { w.wantedOff = args.at(2) != 0; };
    m[rp::kIsDead] = [] { ret[0] = w.dead; };
    m[rp::kExists] = [] { ret[0] = args.at(0) < 1000 || otherOf(args[0], args[1]) || pedOf(args[0], args[1]); };
    m[rp::kCutscene] = [] { ret[0] = w.cutscene; };
    m[kIsScreenFadedOut] = [] { ret[0] = w.fading; };
    m[rp::kEngineRuns] = [] { if (Other* o = otherOf(args.at(0), args.at(1))) ret[0] = o->engine; else ret[0] = w.engine; };
    m[kSetVehicleEngineOn] = [=] { if (Other* o = otherOf(args.at(0), args.at(1))) o->engine = args.at(2) != 0; else { car(0); w.engine = args.at(2) != 0; } };
    m[rp::kDisableControl] = [] { assert(args.size() == 3); w.disabled.insert(uint32_t(args[1])); };
    m[rp::kControlNow] = [] { const uint32_t h = uint32_t(args.at(1)); const auto& i = w.human;
        retF(h == hashOf("INPUT_VEH_MOVE_LR") ? i.steer : h == hashOf("INPUT_VEH_ACCELERATE") ? i.gas : h == hashOf("INPUT_VEH_BRAKE") ? i.brake : h == hashOf("INPUT_VEH_HANDBRAKE") ? double(i.hand) : h == hashOf("INPUT_VEH_HORN") ? double(w.humanHorn) : 0.0); };
    m[rp::kControlNext] = [] { assert(args.size() == 3 && args[0] == 0); w.next[uint32_t(args[1])] = float(fArg(2)); ret[0] = 1; };
    m[rp::kClockHours] = [] { ret[0] = uint64_t(w.clock) / 3600; };
    m[rp::kClockMinutes] = [] { ret[0] = uint64_t(w.clock) / 60 % 60; };
    m[rp::kClockSeconds] = [] { ret[0] = uint64_t(w.clock) % 60; };
    m[rp::kSetClock] = [] { assert(args.size() == 4 && args[0] < 24 && args[1] < 60 && args[2] < 60); w.clock = double(args[0] * 3600 + args[1] * 60 + args[2]); };
    m[rp::kWeatherNow] = [] { ret[0] = w.forced ? w.forced : w.mixFrom ? w.mixFrom : w.weather; };
    m[rp::kSetWeather] = [] { assert(args.size() == 7 && fArg(4) >= 0); w.forced = uint32_t(args[0]); w.mixFrom = w.mixTo = 0; };
    m[rp::kWeatherMix] = [] { assert(args.size() == 3); const bool own = !w.forced && !w.mixFrom;
        *reinterpret_cast<uint32_t*>(args[0]) = w.forced ? w.forced : own ? w.weather : w.mixFrom; *reinterpret_cast<uint32_t*>(args[1]) = w.forced ? w.forced : own ? w.nextWeather : w.mixTo; *reinterpret_cast<float*>(args[2]) = w.forced ? 0 : own ? w.mix : w.mixed; };
    m[rp::kSetWeatherMix] = [] { assert(args.size() == 4 && args[0] && args[1] && fArg(2) >= 0 && fArg(2) <= 1); if (!w.mixes) return; w.forced = 0; w.mixFrom = uint32_t(args[0]); w.mixTo = uint32_t(args[1]); w.mixed = float(fArg(2)); };
    m[rp::kReleaseWeather] = [] { w.forced = 0; };      // (it doesn't let go of a mix)
    m[rp::kMinimap] = [] { w.map = args.at(0) != 0; };
    m[rp::kClearArea] = [] { assert(args.size() == 4 && args[3] == 0 && fArg(2) > 5 && fArg(2) < 120); ++w.cleared;       // (traffic goes, a script's cars and parked ones stay)
        const V at = vecArg(0); for (auto i = w.others.begin(); i != w.others.end();) { if (!i->second.mission && i->second.drive && wb::cam::length(i->second.car.pos - at) < fArg(2)) { w.peds.erase(i->second.driver.a); i = w.others.erase(i); } else ++i; } };
    m[rp::kBodyHealth] = [=] { car(0); retF(w.body.health); };
    m[rp::kKeepShape] = [=] { car(0); assert(args.size() == 2); if (!w.noRecords) { w.records[++w.nextRecord] = w.body; ret[0] = w.nextRecord; } };
    m[rp::kPutShape] = [=] { car(0); assert(args.size() == 4 && args[3] == 0 && w.carHurt); const auto i = w.records.find(uint32_t(args[2])); assert(i != w.records.end()); ++w.shapesPut; if (!w.shapesFail) w.body = i->second; ret[0] = 1; };
    m[rp::kForgetShape] = [] { assert(args.size() == 1 && w.records.erase(uint32_t(args[0])) == 1); };
    // The other cars, and those the replay makes.
    namespace ot = rp::others;
    auto ours = [] { Other* o = otherOf(args.at(0), args.at(1)); assert(o && o->ours); return o; };
    m[ot::kIsCarModel] = [] { ret[0] = args.at(0) != kBikeModel; };
    for (uint64_t id : ot::kOtherModels) m[id] = [id] { ret[0] = id == ot::kOtherModels[0] && args.at(0) == kBikeModel; };
    m[ot::kHolds] = [] { assert(args.size() == 4 && args[0] == kCar.a); Other* o = otherOf(args[2], args[3]); ret[0] = o && o->towed; };
    m[ot::kAttached] = [] { assert(args.size() == 4 && args[2] == kCar.a); ret[0] = 0; };
    m[ot::kSirenOn] = [] { Other* o = otherOf(args.at(0), args.at(1)); ret[0] = o && o->siren; };
    m[ot::kSetSiren] = [=] { ours()->siren = args.at(2) != 0; };
    m[ot::kCarsNearPed] = [] { assert(args.at(0) == kPed.a && *reinterpret_cast<uint64_t*>(args.at(2)) == 0); alignas(16) static uint8_t array[0x28 + 16 * 64];
        uint32_t n = 0, size = 16; for (auto& [id, o] : w.others) if (n < 64 && wb::cam::length(o.car.pos - w.car.pos) < 55) std::memcpy(array + 0x28 + 16 * n++, &o.e, 16);
        std::memcpy(array + 8, &n, 4); std::memcpy(array + 16, &size, 4); *reinterpret_cast<uint64_t*>(args[2]) = reinterpret_cast<uint64_t>(array); };
    m[ot::kMission] = [] { assert(args.size() == 4); if (args[0] == kCar.a) {} else if (Other* o = otherOf(args[0], args[1])) o->mission = true; else if (SomePed* p = pedOf(args[0], args[1])) p->mission = true; else assert(false); };
    m[ot::kIsMission] = [] { Other* o = otherOf(args.at(0), args.at(1)); ret[0] = o && o->mission; };
    m[ot::kDelete] = [] { assert(args.at(0) % 16 == 0); const auto* c = reinterpret_cast<uint64_t*>(args[0]); if (Other* o = otherOf(c[0], c[1])) { assert(o->mission); w.others.erase(c[0]); } else { SomePed* p = pedOf(c[0], c[1]); assert(p && p->mission); if (Other* v = p->in ? otherOf(p->in, p->in * 31 + 5) : nullptr) v->driver = {}; w.peds.erase(c[0]); } };
    m[ot::kInvincible] = [] { if (Other* o = otherOf(args.at(0), args.at(1))) o->safe = args.at(2) != 0; else { SomePed* p = pedOf(args[0], args[1]); assert(p); p->safe = args.at(2) != 0; } };
    m[ot::kCollision] = [=] { assert(args.size() == 5); Other* o = otherOf(args[0], args[1]); assert(o); o->solid = args[2] != 0; };
    m[ot::kCollisionAtAll] = [=] { assert(args.size() == 4); if (args[0] == kCar.a) { w.carSolid = args[2] != 0; return; } if (Other* o = otherOf(args[0], args[1]); o && !o->ours) { assert(o->mission); o->solid = args[2] != 0; return; } ours()->solid = args[2] != 0; };
    m[ot::kGravity] = [=] { ours()->pulled = args.at(2) != 0; };
    m[ot::kPassThrough] = [] { Other* o = otherOf(args.at(0), args.at(1)); assert(o && args.size() == 5 && args[2] == kCar.a && args[3] == kCar.b); o->passes = true; };
    m[ot::kHandbrake] = [=] { ours()->handbrake = args.at(2) != 0; };
    m[ot::kSteerBias] = [=] { const double v = fArg(2); assert(v >= -1 && v <= 1); ours()->steer = v; };
    m[ot::kBrakeLights] = [=] { ours()->brakeLights = args.at(2) != 0; };
    m[kSetVehicleLights] = [=] { ours()->lights = int(args.at(2)); };
    m[ot::kDeaf] = [] { SomePed* p = pedOf(args.at(0), args.at(1)); assert(p); p->deaf = args.at(2) != 0; };
    m[ot::kPutInSeat] = [] { assert(args.size() == 5 && uint32_t(args[4]) == 0xFFFFFFFFu);
        if (args[0] == kPed.a) {                      // you: that car is yours now, and the one you left is one of the others
            Other* to = otherOf(args[2], args[3]); assert(to && !to->driver.valid() && w.inCar); Other left = *to; const uint64_t gone = to->e.a;
            left.e = kCar; left.car = w.car; left.model = g_myModel; left.parts = g_myParts; left.visible = w.carVisible; left.solid = w.carSolid; left.ours = w.carOurs; left.mission = true;
            kCar = to->e; w.car = to->car; g_myModel = to->model; g_myParts = to->parts; w.carVisible = to->visible; w.carSolid = to->solid; w.carOurs = to->ours; w.lastPos = w.car.pos; ++w.seats;
            w.others.erase(gone); w.others[left.e.a] = left; return;
        }
        SomePed* p = pedOf(args[0], args[1]); Other* o = otherOf(args[2], args[3]); assert(p && o && !o->driver.valid()); p->in = o->e.a; o->driver = p->e; };
    m[kSetEntityVisible] = [] { const bool on = args.at(2) != 0; if (args[0] == kCar.a) w.carVisible = on; else if (Other* o = otherOf(args[0], args[1])) o->visible = on; else if (SomePed* p = pedOf(args[0], args[1])) p->visible = on; else assert(args[0] == kPed.a); };
    m[kIsEntityVisible] = [] { ret[0] = 1; };
    for (uint64_t id : rp::kDensity) m[id] = [] { assert(args.size() == 1 && fArg(0) == 0); ++w.crowded; };
    m[kIsEntityInAir] = [] { ret[0] = w.car.onGround == 0; };
    // The cameras (tests/test_tv_game.cpp has them in full).
    auto cam = []() -> SimCam& { const int id = int(int32_t(args.at(0))); assert(w.cams.count(id)); return w.cams[id]; };
    m[kCreateCamWithParams] = [] { SimCam c; c.pos = vecArg(1); c.fov = fArg(5); w.cams[w.nextCam] = c; ret[0] = w.nextCam++; };
    m[kDestroyCam] = [] { assert(w.cams.erase(int(args[0])) == 1); if (w.onScreen == int(args[0])) w.onScreen = -1; };
    m[kDoesCamExist] = [] { ret[0] = w.cams.count(int(args[0])); };
    m[kSetCamActive] = [=] { cam(); if (args[1]) w.onScreen = int(args[0]); };
    m[kSetCamActiveWithInterp] = [=] { cam(); w.onScreen = int(args[0]); };
    m[kAttachCamToEntity] = [=] { car(1); auto& c = cam(); c.hung = true; c.offset = vecArg(3); c.relative = args.at(5) != 0; };
    m[rp::kRadioVolume] = [] { assert(args.size() == 4 && args[0] == kCar.a); g_radio = fArg(2); };
    m[kPlaceCam] = [=] { assert(args.size() == 4); cam().pos = vecArg(1); };
    m[kSetCamRotation] = [=] { assert(args.size() == 5); cam().angles = vecArg(1); cam().angled = true; };
    m[ot::kDynamic] = [] { assert(args.size() == 3); };
    m[ot::kWake] = [] { assert(args.size() == 2); if (Other* o = otherOf(args[0], args[1])) o->awake = true; };
    m[ot::kPressBrake] = [] { assert(args.size() == 3); };
    m[rp::ghost::kSetAlpha] = [] { assert(args.size() == 4); if (const auto p = w.peds.find(args[0]); p != w.peds.end() && p->second.ours) return; Other* o = otherOf(args[0], args[1]); if (pedOf(args[0], args[1])) return; assert(o); o->alpha = int(args[2]); };
    m[kPointCamAtEntity] = [=] { car(1); cam().target = vecArg(3); };
    m[kSetCamFov] = [=] { cam().fov = fArg(1); };
    m[kRenderScriptCams] = [] { w.scripted = args[0] != 0; };
    m[kIsCamRendering] = [] { ret[0] = w.scripted && w.onScreen == int(args[0]); };
    m[kIsGameplayCamRendering] = [] { ret[0] = !w.scripted; };
    m[kGetFinalCamCoord] = [] { retVec(w.cams.count(w.onScreen) ? camPos(w.cams[w.onScreen]) : w.car.pos); };
    m[rp::ghost::kGetFinalCamRot] = [] { assert(args.size() == 1 && args[0] == 2); const V f = replaycar::rotate(w.car.q, {0, 1, 0}); retVec({0, 0, std::atan2(-f.x, f.y) * 57.29578}); };
    m[kGetFinalCamFov] = [] { retF(50); };
    m[kPointOnRoad] = [] {};
    m[kGroundZ] = [] { ++w.groundAsked; if (!loaded()) ++w.groundTooSoon; const V p = vecArg(0); const double g = w.car.ground(p.x, p.y); if (p.z < g) return; out(args.at(2), {g, 0, 0}); out(args.at(3), {0, 0, 1}); ret[0] = 1; };
    m[kRayProbe] = [] { ret[0] = 5; };
    m[kRayResult] = [] { *reinterpret_cast<uint64_t*>(args.at(1)) = 0; ret[0] = 2; };
    m[kGetEntityHealth] = [] { ret[0] = 200; };
    m[kGetPedMaxHealth] = [] { ret[0] = 200; };
    return m;
}
static std::map<uint64_t, std::function<void()>> kNatives;
static BOOL fExists(uint64_t id) { if (!kNatives.count(id)) { w.unknown.insert(id); return FALSE; } return !w.missing.count(id); }
static uint64_t* fCall() { ++w.callsNow; std::memset(ret, 0, sizeof ret); if (w.missing.count(fn)) { SAY("called though missing: %llX\n", static_cast<unsigned long long>(fn)); assert(false); } const auto i = kNatives.find(fn); if (i == kNatives.end()) { std::fprintf(stderr, "not expected: %llX\n", static_cast<unsigned long long>(fn)); assert(false); } i->second(); return ret; }
static std::vector<std::string> written;
static void dRect(float x, float y, float cx, float cy, uint32_t rgba) { if (x == 0 && y == 0 && cx == 1 && cy == 1) w.blackNow = (rgba & 0xFF) / 255.0; }
static void dText(const char* s, float, float, float, uint32_t c, int) { if (written.size() < 4000) written.push_back(s); if (!std::strcmp(s, "REPLAY")) g_barNow = (c & 0xFF) / 255.0; }
[[maybe_unused]] static bool wrote(const char* part) { for (const auto& s : written) if (s.find(part) != std::string::npos) return true; return false; }
static void dReg(void*) {}
static void dBlock(uint32_t) {}
static void dKey(int) {}
static unsigned dVersion() { return 31u << 8; }
// ViceHook's calls for other cars.
using rp::others::Ref; using rp::others::Point;
static int hAll(int kind, Entity* out, int cap) { assert(kind == 1); int n = 0; if (n < cap) out[n] = kCar; ++n; for (auto& [id, o] : w.others) if (o.listed) { if (n < cap) out[n] = o.e; ++n; } return n; }
static int hParts(Ref v, uint32_t* out, int cap) { Other* o = otherOf(v.a, v.b); if (!o && v.a != kCar.a) return -1; int n = 0; for (uint32_t p : o ? o->parts : g_myParts) { if (n < cap) out[n] = p; ++n; } return n; }
static BOOL hAddPart(Ref v, uint32_t part) { Other* o = otherOf(v.a, v.b); assert(o && o->ours); for (auto i = o->parts.begin(); i != o->parts.end();) i = *i / 1000 == part / 1000 ? o->parts.erase(i) : std::next(i); o->parts.insert(part); ++w.partsPut; return TRUE; }      // (one part a slot)
static BOOL hRemovePart(Ref v, uint32_t part) { Other* o = otherOf(v.a, v.b); assert(o && o->ours); ++w.partsTaken; return o->parts.erase(part) ? TRUE : FALSE; }
static bool someTicks(int n) { assert(g_running != ~size_t(0)); for (int i = 0; i < n; ++i) g_wait(0); return true; }               // (only a script of its own may wait)
static BOOL hMakeCar(uint64_t model, Point p, float heading, Ref* out) {
    assert(reinterpret_cast<uintptr_t>(&p) % 16 == 0 && model != kBikeModel); someTicks(w.spawnTicks + int(w.rng() % 4)); if (w.spawnFails) return FALSE;
    Other& o = addCar({p.x, p.y, 0}, heading, model, false); o.car.pos.z = p.z; o.ours = o.mission = true; o.engine = false; ++w.made;
    o.parts.clear(); for (uint32_t k = 1; k <= 45; ++k) o.parts.insert(k * 1000 + 9);
    *out = {o.e.a, o.e.b}; return TRUE;
}
static BOOL hMakePed(uint64_t model, Point, float, Ref* out) { someTicks(w.spawnTicks); if (w.pedFails) return FALSE; const uint64_t a = w.nextEntity++; SomePed& p = w.peds[a]; p.e = {a, a * 31 + 5}; p.model = model; p.ours = true; *out = {p.e.a, p.e.b}; return TRUE; }
static uint64_t g_heldFrame = 0; static BOOL dHold(HMODULE, const char*, uint32_t mask) { assert(mask == 0xFF3EFu + 0u); g_heldFrame = w.frames; return TRUE; }
static BOOL hOwner(Ref v, const char* who) { assert(otherOf(v.a, v.b) && who); return TRUE; }
}  // namespace
static FARPROC hookFunction(const char* name) {
    static const std::map<std::string, void*> k = {
        {"nativeInit", reinterpret_cast<void*>(fInit)}, {"nativePush64", reinterpret_cast<void*>(fPush)}, {"nativeCall", reinterpret_cast<void*>(fCall)}, {"nativeExists", reinterpret_cast<void*>(fExists)},
        {"drawRect", reinterpret_cast<void*>(dRect)}, {"drawText", reinterpret_cast<void*>(dText)}, {"keyboardHandlerRegister", reinterpret_cast<void*>(dReg)}, {"keyboardHandlerUnregister", reinterpret_cast<void*>(dReg)},
        {"worldGetAll", reinterpret_cast<void*>(hAll)}, {"getVehicleParts", reinterpret_cast<void*>(hParts)}, {"addVehiclePart", reinterpret_cast<void*>(hAddPart)}, {"removeVehiclePart", reinterpret_cast<void*>(hRemovePart)},
        {"spawnVehicle", reinterpret_cast<void*>(hMakeCar)}, {"spawnPed", reinterpret_cast<void*>(hMakePed)}, {"scriptRegisterAdditionalThread", reinterpret_cast<void*>(addScript)}, {"entityOwnerSet", reinterpret_cast<void*>(hOwner)},
        {"blockGameInput", reinterpret_cast<void*>(dBlock)}, {"blockGameKey", reinterpret_cast<void*>(dKey)}, {"holdGamePad", reinterpret_cast<void*>(dHold)}, {"getHookVersion", reinterpret_cast<void*>(dVersion)}};
    const auto i = k.find(name);
    return i == k.end() ? nullptr : reinterpret_cast<FARPROC>(i->second);
}
namespace {

// ---------------------------------------------------------------------------
// The plugin's loop, with the test's own steps in it.
static void loop(const std::function<bool()>& step) {              // until step says it is over
    onTick = [&] { if (!step()) throw Done{}; };
    try { scriptMain(); } catch (const Done&) {}
    onTick = nullptr;
}
static void runFor(double seconds, const std::function<void()>& each = {}) {
    const double end = g_simT + seconds;
    loop([&] { if (each) each(); return g_simT < end; });
}
[[maybe_unused]] static void press(int vk) { onKey(vk, 0, 0, FALSE, FALSE, FALSE, FALSE); onKey(vk, 0, 0, FALSE, FALSE, TRUE, TRUE); }
[[maybe_unused]] static void askAgain() { rp::g_run.axes = wb::replay::TurnAxes::kUnknown; rp::g_run.nones = 0; }
[[maybe_unused]] static void replayKey() { replaylink::presses.fetch_add(1); }
static void option(const wchar_t* key, bool on) { iniWrite(L"Replay", key, on ? L"1" : L"0", iniFile().c_str()); }      // (read again by every loop)
[[maybe_unused]] static void unload() { loop([] { onPluginUnload(); g_stopWorker.store(false); return false; }); endScripts(); rp::others::g_crew.makers = 0; }      // as Insert does, between two ticks
static replaycar::Driver g_driver;
[[maybe_unused]] static void driveFor(double seconds) {                              // drives, then stops and waits
    const double until = g_simT + seconds;
    w.driver = [until](double dt) -> replaycar::Input {
        if (g_simT < until) return g_driver.drive(w.car, dt);
        const double v = replaycar::dot(w.car.vel, replaycar::rotate(w.car.q, {0, 1, 0}));
        return {0, 0, std::fabs(v) > 0.3 ? 0.7 : 1.0, false, false};
    };
    runFor(seconds + 6);
    assert(wb::cam::length(w.car.vel) < 0.5);
}
static void setUp(const wchar_t* folder) {
    initPaths();
    g_dir = folder; CreateDirectoryW(g_dir.c_str(), nullptr); g_logPath = g_dir + L"WheelBridge.log"; DeleteFileW(g_logPath.c_str());
    DeleteFileW((g_dir + L"WheelBridge.ini").c_str());
    kNatives = natives();
    g_wait = simWait;
    iniWrite(L"Menu", L"GuideDone", L"1", iniFile().c_str());
    g_pad = reinterpret_cast<decltype(g_pad)>(0x10);                // the virtual controller, as the game sees it
    g_sdl.setAxis = [](SDLJoystick*, int a, int16_t v) -> bool { w.axes[a] = a == kLeftTrigger || a == kRightTrigger ? (v + 32768) / 65535.0f : v / 32767.0f; return true; };
    g_sdl.setButton = [](SDLJoystick*, int b, bool d) -> bool { w.buttons[b] = d; return true; };
    w.car.ground = replaycar::hills; w.car.pos = {0, 10, replaycar::hills(0, 10) + 0.6}; w.loadedAt = w.lastPos = w.car.pos; g_driver.top = 26;
}
}  // namespace
