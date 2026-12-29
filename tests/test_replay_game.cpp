// A replay in the real plugin code, start to end (Windows only): the script's own
// loop runs against a small game with a car that drives by its inputs, a clock, a
// road that takes a moment to load, and cameras.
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

// ---------------------------------------------------------------------------
// The game.
enum Arrives { kBoth, kByControl, kByPad, kNothing };           // which of our two ways reaches it
struct SimCam { V pos, offset, target; bool hung = false, relative = false; double fov = 0; };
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
    double clock = 18 * 3600; uint32_t weather = 0xAA01, forced = 0; bool map = true; int cleared = 0, crowded = 0;
    std::mt19937 rng{4};
} w;
static const Entity kPed{1, 2}, kCar{7, 8};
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
    // Every leap of the car has to be hidden.
    if (wb::cam::length(w.car.pos - w.lastPos) > 0.6 + 80 * dt) { ++w.jumps; if (w.blackBefore < 0.999 || w.black < 0.999) ++w.seenJumps; }
    w.lastPos = w.car.pos;
}
static double g_barAlpha = 0, g_barNow = 0;                      // of the word REPLAY: drawn in the last tick, and in this one
static void simWait(DWORD) {
    w.blackBefore = w.black; w.black = w.blackNow; w.blackNow = 0; g_barAlpha = g_barNow; g_barNow = 0;
    ++w.ticks;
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
static double fArg(size_t i) { float f; std::memcpy(&f, &args.at(i), 4); return f; }
static void retVec(const V& v) { const float f[4] = {float(v.x), float(v.y), float(v.z), 0}; std::memcpy(ret, f, 16); }
static void retF(double v) { const float f = float(v); std::memcpy(ret, &f, 4); }
static void out(uint64_t p, const V& v) { assert(p % 16 == 0); const float f[4] = {float(v.x), float(v.y), float(v.z), 0}; std::memcpy(reinterpret_cast<void*>(p), f, 16); }
static V camPos(const SimCam& c) { return !c.hung ? c.pos : w.car.pos + (c.relative ? replaycar::rotate(w.car.q, c.offset) : c.offset); }
static wb::cam::Euler angles() {
    using replaycar::rotate;
    return wb::cam::toEuler({rotate(w.car.q, {1, 0, 0}), rotate(w.car.q, {0, 1, 0}), rotate(w.car.q, {0, 0, 1})});
}
constexpr double kD = wb::cam::kDeg;
static uint64_t* fCall();
static std::map<uint64_t, std::function<void()>> natives() {
    using replaycar::rotate;
    std::map<uint64_t, std::function<void()>> m;
    auto car = [](size_t i) { assert(args.at(i) == kCar.a && args.at(i + 1) == kCar.b); };
    auto isCar = [](size_t i) { return args.at(i) == kCar.a && args.at(i + 1) == kCar.b; };
    m[kPlayerPedId] = [] { ret[0] = kPed.a; ret[1] = kPed.b; };
    m[kIsPedSittingInAnyVehicle] = [] { ret[0] = w.inCar; };
    m[kIsPedOnFoot] = [] { ret[0] = !w.inCar; };
    m[kGetVehiclePedIsUsing] = [] { if (w.inCar) { ret[0] = kCar.a; ret[1] = kCar.b; } };
    m[kGetPedInVehicleSeat] = [] { if (w.inCar) { ret[0] = kPed.a; ret[1] = kPed.b; } };
    m[kGetEntityModel] = [] { ret[0] = 0x77; };
    m[kGetEntitySpeed] = [] { retF(wb::cam::length(w.car.vel)); };
    m[kGetEntityCoords] = [=] { retVec(isCar(0) ? w.car.pos : w.car.pos + V{-0.4, 0, 0.3}); };
    m[kGetEntitySpeedVector] = [=] { car(0); assert(args.size() == 3); retVec(args[2] ? rotate(wb::cabin::conj(w.car.q), w.car.vel) : w.car.vel); };
    m[kGetEntityHeading] = [] { retF(angles().yaw * kD); };
    m[kGetOffsetInWorld] = [=] { car(0); retVec(w.car.pos + rotate(w.car.q, vecArg(2))); };
    m[kGetOffsetGivenWorld] = [=] { car(0); retVec(rotate(wb::cabin::conj(w.car.q), vecArg(2) - w.car.pos)); };
    m[kGetEntityRot] = [=] { car(0); assert(args.size() == 3 && args[2] == 2); const auto e = angles(); retVec({e.pitch * kD, e.roll * kD, e.yaw * kD}); };
    m[rp::kSetRotation] = [=] { car(0); assert(args.size() == 6 && args[4] == 2); const V e = vecArg(2); w.car.q = wb::replay::fromBasis(wb::cam::fromEuler({e.x / kD, e.y / kD, e.z / kD})); w.car.w = {}; };
    m[rp::kSetHeading] = [=] { car(0); auto e = angles(); w.car.q = wb::replay::fromBasis(wb::cam::fromEuler({e.pitch, e.roll, fArg(2) / kD})); };
    m[rp::kSetCoordsExact] = [=] { car(0); assert(args.size() == 8); w.car.pos = vecArg(2); w.car.vel = {}; };
    m[kSetEntityVelocity] = [=] { car(0); assert(args.size() == 4); const V v = vecArg(2); assert(wb::cam::length(v) < 200); w.car.vel = v; };
    m[rp::kSetTurnSpeed] = [=] { car(0); assert(args.size() == 4); const V v = vecArg(2); assert(wb::cam::length(v) < 60);
        if (w.turns == wb::replay::TurnAxes::kWorld) w.car.w = v; else if (w.turns == wb::replay::TurnAxes::kCar) w.car.w = rotate(w.car.q, v); };
    m[rp::kFreeze] = [=] { car(0); w.car.frozen = args.at(2) != 0; };
    m[rp::kRoadLoaded] = [=] { car(0); ret[0] = loaded(); };
    m[rp::kAskRoad] = [] { assert(args.size() == 2); };
    m[rp::kGameTimer] = [] { ret[0] = static_cast<uint32_t>(w.ms); };
    m[rp::kSetTimeScale] = [] { w.scale = fArg(0); assert(w.scale >= 0 && w.scale <= 1.5); };
    m[rp::kGetTimeScale] = [] { retF(w.scale); };
    m[rp::kCanBeHurt] = [=] { ret[0] = isCar(0) ? w.carHurt : w.pedHurt; };
    m[rp::kSetCanBeHurt] = [=] { (isCar(0) ? w.carHurt : w.pedHurt) = args.at(2) != 0; };
    m[rp::kIsWantedOff] = [] { ret[0] = w.wantedOff; };
    m[rp::kSetWantedOff] = [] { w.wantedOff = args.at(2) != 0; };
    m[rp::kIsDead] = [] { ret[0] = w.dead; };
    m[rp::kExists] = [] { ret[0] = 1; };
    m[rp::kCutscene] = [] { ret[0] = w.cutscene; };
    m[kIsScreenFadedOut] = [] { ret[0] = w.fading; };
    m[rp::kEngineRuns] = [] { ret[0] = w.engine; };
    m[kSetVehicleEngineOn] = [=] { car(0); w.engine = args.at(2) != 0; };
    m[rp::kDisableControl] = [] { assert(args.size() == 3); w.disabled.insert(uint32_t(args[1])); };
    m[rp::kControlNow] = [] { const uint32_t h = uint32_t(args.at(1)); const auto& i = w.human;
        retF(h == hashOf("INPUT_VEH_MOVE_LR") ? i.steer : h == hashOf("INPUT_VEH_ACCELERATE") ? i.gas : h == hashOf("INPUT_VEH_BRAKE") ? i.brake : h == hashOf("INPUT_VEH_HANDBRAKE") ? double(i.hand) : h == hashOf("INPUT_VEH_HORN") ? double(w.humanHorn) : 0.0); };
    m[rp::kControlNext] = [] { assert(args.size() == 3 && args[0] == 0); w.next[uint32_t(args[1])] = float(fArg(2)); ret[0] = 1; };
    m[rp::kClockHours] = [] { ret[0] = uint64_t(w.clock) / 3600; };
    m[rp::kClockMinutes] = [] { ret[0] = uint64_t(w.clock) / 60 % 60; };
    m[rp::kClockSeconds] = [] { ret[0] = uint64_t(w.clock) % 60; };
    m[rp::kSetClock] = [] { assert(args.size() == 4 && args[0] < 24 && args[1] < 60 && args[2] < 60); w.clock = double(args[0] * 3600 + args[1] * 60 + args[2]); };
    m[rp::kWeatherNow] = [] { ret[0] = w.forced ? w.forced : w.weather; };
    m[rp::kSetWeather] = [] { assert(args.size() == 7 && fArg(4) >= 0); w.forced = uint32_t(args[0]); };
    m[rp::kReleaseWeather] = [] { w.forced = 0; };
    m[rp::kMinimap] = [] { w.map = args.at(0) != 0; };
    m[rp::kClearArea] = [] { assert(args.size() == 4 && args[3] == 0 && fArg(2) > 5 && fArg(2) < 120); ++w.cleared; };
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
    m[kPointCamAtEntity] = [=] { car(1); cam().target = vecArg(3); };
    m[kSetCamFov] = [=] { cam().fov = fArg(1); };
    m[kRenderScriptCams] = [] { w.scripted = args[0] != 0; };
    m[kIsCamRendering] = [] { ret[0] = w.scripted && w.onScreen == int(args[0]); };
    m[kIsGameplayCamRendering] = [] { ret[0] = !w.scripted; };
    m[kGetFinalCamCoord] = [] { retVec(w.cams.count(w.onScreen) ? camPos(w.cams[w.onScreen]) : w.car.pos); };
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
static uint64_t* fCall() { std::memset(ret, 0, sizeof ret); if (w.missing.count(fn)) { SAY("called though missing: %llX\n", static_cast<unsigned long long>(fn)); assert(false); } const auto i = kNatives.find(fn); if (i == kNatives.end()) { std::fprintf(stderr, "not expected: %llX\n", static_cast<unsigned long long>(fn)); assert(false); } i->second(); return ret; }
static std::vector<std::string> written;
static void dRect(float x, float y, float cx, float cy, uint32_t rgba) { if (x == 0 && y == 0 && cx == 1 && cy == 1) w.blackNow = (rgba & 0xFF) / 255.0; }
static void dText(const char* s, float, float, float, uint32_t c, int) { if (written.size() < 4000) written.push_back(s); if (!std::strcmp(s, "REPLAY")) g_barNow = (c & 0xFF) / 255.0; }
static bool wrote(const char* part) { for (const auto& s : written) if (s.find(part) != std::string::npos) return true; return false; }
static void dReg(void*) {}
static void dBlock(uint32_t) {}
static void dKey(int) {}
static unsigned dVersion() { return 31u << 8; }
static FARPROC hookFunction(const char* name) {
    static const std::map<std::string, void*> k = {
        {"nativeInit", reinterpret_cast<void*>(fInit)}, {"nativePush64", reinterpret_cast<void*>(fPush)}, {"nativeCall", reinterpret_cast<void*>(fCall)}, {"nativeExists", reinterpret_cast<void*>(fExists)},
        {"drawRect", reinterpret_cast<void*>(dRect)}, {"drawText", reinterpret_cast<void*>(dText)}, {"keyboardHandlerRegister", reinterpret_cast<void*>(dReg)}, {"keyboardHandlerUnregister", reinterpret_cast<void*>(dReg)},
        {"blockGameInput", reinterpret_cast<void*>(dBlock)}, {"blockGameKey", reinterpret_cast<void*>(dKey)}, {"getHookVersion", reinterpret_cast<void*>(dVersion)}};
    const auto i = k.find(name);
    return i == k.end() ? nullptr : reinterpret_cast<FARPROC>(i->second);
}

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
static void press(int vk) { onKey(vk, 0, 0, FALSE, FALSE, FALSE, FALSE); onKey(vk, 0, 0, FALSE, FALSE, TRUE, TRUE); }
static void askAgain() { rp::g_run.axes = wb::replay::TurnAxes::kUnknown; rp::g_run.nones = 0; }
static void replayKey() { replaylink::presses.fetch_add(1); }
static void option(const wchar_t* key, bool on) { iniWrite(L"Replay", key, on ? L"1" : L"0", iniFile().c_str()); }      // (read again by every loop)
static void unload() { loop([] { onPluginUnload(); g_stopWorker.store(false); return false; }); }      // as Insert does, between two ticks
static replaycar::Driver g_driver;
static void driveFor(double seconds) {                              // drives, then stops and waits
    const double until = g_simT + seconds;
    w.driver = [until](double dt) -> replaycar::Input {
        if (g_simT < until) return g_driver.drive(w.car, dt);
        const double v = replaycar::dot(w.car.vel, replaycar::rotate(w.car.q, {0, 1, 0}));
        return {0, 0, std::fabs(v) > 0.3 ? 0.7 : 1.0, false, false};
    };
    runFor(seconds + 6);
    assert(wb::cam::length(w.car.vel) < 0.5);
}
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
    g_afterStub = stub; g_playerGb = nullptr; g_playerGbPub.store(nullptr); g_driving.store(false); replaylink::gear.store(-1);
}

int main() {
    initPaths();
    g_dir = L"replay-test-files\\"; CreateDirectoryW(g_dir.c_str(), nullptr); g_logPath = g_dir + L"WheelBridge.log"; DeleteFileW(g_logPath.c_str());
    DeleteFileW((g_dir + L"WheelBridge.ini").c_str());
    kNatives = natives();
    g_wait = simWait;
    iniWrite(L"Menu", L"GuideDone", L"1", iniFile().c_str());
    g_pad = reinterpret_cast<decltype(g_pad)>(0x10);                // the virtual controller, as the game sees it
    g_sdl.setAxis = [](SDLJoystick*, int a, int16_t v) -> bool { w.axes[a] = a == kLeftTrigger || a == kRightTrigger ? (v + 32768) / 65535.0f : v / 32767.0f; return true; };
    g_sdl.setButton = [](SDLJoystick*, int b, bool d) -> bool { w.buttons[b] = d; return true; };
    w.car.ground = replaycar::hills; w.car.pos = {0, 10, replaycar::hills(0, 10) + 0.6}; w.loadedAt = w.lastPos = w.car.pos; g_driver.top = 26;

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
        press(VK_UP); runFor(1); assert(g_tvMode == 2 && w.scripted); press(VK_UP); runFor(1); assert(g_tvMode == 3 && w.scripted);
        press(VK_RETURN); g_seen = {}; { const double end = g_simT + 3; loop([&] { look(); return g_simT < end; }); } SAY("after the pause: frozen %d, off %.3f, %.2f s on, put %d\n", w.car.frozen, g_seen.worst, r.show.t() - t, r.follow.puts); assert(!w.car.frozen && g_seen.worst < 0.12 && r.show.t() > t + 2.5);
        press(VK_DOWN); const double t2 = r.show.t(); g_seen = {}; { const double end = g_simT + 6; loop([&] { look(); return g_simT < end; }); }
        assert(std::fabs(w.scale - 0.5) < 1e-6 && std::fabs(r.show.t() - t2 - 3) < 0.2 && g_seen.worst < 0.12);
        press(VK_DOWN); runFor(1); assert(std::fabs(w.scale - 0.25) < 1e-6); press(VK_DOWN); runFor(0.5); assert(w.scale == 1);
        const double t3 = r.show.t(); press(VK_LEFT); press(VK_LEFT); runFor(2); assert(r.show.t() < t3 - 7 && w.seenJumps == 0);
        const double t4 = r.show.t(); press(VK_RIGHT); runFor(2); assert(r.show.t() > t4 + 4 && w.seenJumps == 0);
        replayKey(); runFor(3); assert(!rp::active() && asBefore(home, homeQ));
        assert(w.disabled.count(hashOf("INPUT_VEH_EXIT")) && !w.disabled.count(hashOf("INPUT_VEH_ACCELERATE")) && !w.disabled.count(hashOf("INPUT_VEH_HORN")));
    }
    {   // the bar: there at the start and after a key, gone by itself, and staying while it is paused
        const auto bar = [&](double wait) { runFor(wait); return g_barAlpha; };
        written.clear(); g_tvMode = 0; start(1.5); assert(wrote("REPLAY") && wrote("Director") && wrote("Enter pause") && wrote("0:0"));
        assert(bar(6) < 0.05); written.clear(); press(VK_DOWN); assert(bar(1) > 0.9 && wrote("Slow motion 1/2")); assert(bar(6) < 0.05);
        press(VK_RETURN); assert(bar(20) > 0.9 && wrote("Paused")); written.clear(); g_menuOpen = true; runFor(1); assert(!wrote("REPLAY")); g_menuOpen = false;
        press(VK_RETURN); press(VK_DOWN); press(VK_DOWN); for (int i = 0; i < 40; ++i) { press(VK_RIGHT); runFor(0.7); } runFor(6); written.clear(); runFor(0.5); assert(wrote("The end"));
        press(VK_BACK); runFor(4); assert(!rp::active()); written.clear(); runFor(1); assert(!wrote("REPLAY"));
        w.car.pos = home; w.car.q = homeQ; w.car.vel = w.car.w = {}; runFor(1);
    }
    {   // the light and the weather of then, and yours again after it
        const double before = w.clock; const uint32_t weather = w.weather; const auto& r = rp::g_run; int looked = 0, mapped = 0;
        w.clock = 3 * 3600; w.weather = 0xBB02; replayKey(); const double end = g_simT + 25;          // it is night by now, and raining
        loop([&] { if (rp::active() && r.show.phase == Show::kRunning && !r.show.runningIn()) { const auto s = r.skies.at(r.show.t()); assert(s.ok() && wb::replay::apart(int(w.clock), s.seconds()) < 200 && (w.forced ? w.forced : w.weather) == s.weather && s.weather == weather); mapped += w.map; ++looked; } return g_simT < end; });
        assert(looked > 300 && mapped < looked / 20 && w.cleared > 10 && w.crowded > 300); press(VK_BACK); runFor(4);
        assert(!rp::active() && std::fabs(w.clock - 3 * 3600) < 200 && w.forced == 0 && w.weather == 0xBB02 && w.map); (void)before; w.weather = weather;
        option(L"TimeAndWeather", false); option(L"HideMinimap", false); start(5); assert(wb::replay::apart(int(w.clock), 3 * 3600) < 600 && w.forced == 0 && w.map); press(VK_BACK); runFor(4); assert(!rp::active() && w.map);
        option(L"TimeAndWeather", true); option(L"HideMinimap", true);
    }
    {   // any keys, at any moment
        std::mt19937 rng(11); static const int keys[] = {VK_RETURN, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_SPACE, 'K', VK_BACK};
        for (int round = 0; round < 25; ++round) {
            const V at = w.car.pos; const auto q = w.car.q; start(0.05 + (rng() % 100) * 0.02); const double end = g_simT + 6; int left = 3;
            loop([&] { if (rng() % 12 == 0) { const int k = keys[rng() % 8]; if (k != VK_BACK || --left < 0) press(k); } return g_simT < end; });
            if (rp::active()) { press(VK_ESCAPE); runFor(4); }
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
    SAY("replay in the game ok\n");
}
