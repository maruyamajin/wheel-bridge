// The TV cameras in the real plugin code, with a small world standing in for the
// game (Windows only): hills, trees, a tunnel, and a car that drives for minutes.
#ifdef NDEBUG
#undef NDEBUG
#endif
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
static double g_simT = 100;
static ULONGLONG simTick() { return static_cast<ULONGLONG>(g_simT * 1000); }
static BOOL simCounter(LARGE_INTEGER* t) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); t->QuadPart = static_cast<LONGLONG>(g_simT * double(f.QuadPart)); return TRUE; }
#define GetTickCount64 simTick
#define QueryPerformanceCounter simCounter
#include "WheelBridge.cpp"
#include <cassert>
#include <map>
#include <set>
using V = wb::cam::Vec;
struct SimCam { V pos, offset, target; bool hung = false, relative = false, active = false; double fov = 0; };
static std::map<int, SimCam> cams; static int nextCam = 10, onScreen = -1; static bool scripted = false;
static std::set<uint64_t> missing;
static int shakes = 0; static bool shakesWork = true;
static bool turnsAnyway = false, camsFail = false, aiming = false, tunnelNow = false;
static V carPos{0, 0, 0}, carVel{0, 20, 0}; static double heading = 0;      // radians, left positive
static int rays = 0, grounds = 0, calls = 0; static unsigned alignedOk = 1;
static double hill(double x, double y) { return 5 * std::sin(x / 90) + 4 * std::cos(y / 70); }
static bool tree(double x, double y) { const int gx = int(std::floor(x / 9)), gy = int(std::floor(y / 9)); return ((gx * 73856093) ^ (gy * 19349663)) % 7 == 0; }
static V toWorld(const V& l) { return carPos + V{std::cos(heading) * l.x - std::sin(heading) * l.y, std::sin(heading) * l.x + std::cos(heading) * l.y, l.z}; }
static V toLocal(const V& w) { const V d = w - carPos; return {std::cos(heading) * d.x + std::sin(heading) * d.y, -std::sin(heading) * d.x + std::cos(heading) * d.y, d.z}; }
static V camPos(const SimCam& c) { return !c.hung ? c.pos : c.relative || turnsAnyway ? toWorld(c.offset) : carPos + c.offset; }
static bool blocked(const V& a, const V& b) {
    const double l = wb::cam::length(b - a); const int n = std::max(2, int(l / 0.7));
    for (int i = 1; i < n; ++i) {
        const V p = a + (b - a) * (double(i) / n), q = toLocal(p);
        if (p.z < hill(p.x, p.y) - 0.05) return true;
        if (tunnelNow && (std::fabs(q.x) > 5 || p.z > hill(p.x, p.y) + 4.8)) return true;
        const double cx = (std::floor(p.x / 9) + 0.5) * 9, cy = (std::floor(p.y / 9) + 0.5) * 9;
        if (tree(p.x, p.y) && std::hypot(p.x - cx, p.y - cy) < 0.6 && p.z < hill(p.x, p.y) + 9 && std::fabs(q.x) > 4) return true;
    }
    return false;
}
static uint64_t fn; static std::vector<uint64_t> args; alignas(16) static uint64_t ret[4];
static void fInit(uint64_t id) { fn = id; args.clear(); }
static void fPush(uint64_t v) { args.push_back(v); }
static int fExists(uint64_t id) { return !missing.count(id); }
static V vecArg(size_t i) { float f[4]; std::memcpy(f, &args[i], 16); return {f[0], f[1], f[2]}; }
static double fArg(size_t i) { float f; std::memcpy(&f, &args[i], 4); return f; }
static void retVec(const V& v) { float f[4] = {float(v.x), float(v.y), float(v.z), 0}; std::memcpy(ret, f, 16); }
static void put(uint64_t p, const V& v) { if (p % 16) alignedOk = 0; float f[4] = {float(v.x), float(v.y), float(v.z), 0}; std::memcpy(reinterpret_cast<void*>(p), f, 16); }
static uint64_t* fCall() {
    ++calls; std::memset(ret, 0, sizeof(ret));
    assert(!missing.count(fn));
    auto cam = [&]() -> SimCam& { const int id = int(int32_t(args[0])); assert(cams.count(id)); return cams[id]; };
    auto veh = [&](size_t i) { assert(args[i] == 7 && args[i + 1] == 8); };
    switch (fn) {
        case kCreateCamWithParams: { assert(args.size() == 8); if (camsFail) { ret[0] = 0xFFFFFFFF; break; } SimCam c; c.pos = vecArg(1); c.fov = fArg(5); c.active = args[6]; cams[nextCam] = c; ret[0] = nextCam++; break; }
        case kDestroyCam: assert(cams.erase(int(args[0])) == 1); if (onScreen == int(args[0])) onScreen = -1; break;
        case kDoesCamExist: ret[0] = cams.count(int(args[0])); break;
        case kSetCamActive: cam().active = args[1]; if (args[1]) onScreen = int(args[0]); break;
        case kSetCamActiveWithInterp: assert(args.size() == 5 && args[0] != args[1] && cams.count(int(args[1]))); cam().active = true; onScreen = int(args[0]); break;
        case kAttachCamToEntity: { assert(args.size() == 6); veh(1); auto& c = cam(); c.hung = true; c.offset = vecArg(3); c.relative = args[5]; break; }
        case kPointCamAtEntity: assert(args.size() == 6); veh(1); cam().target = vecArg(3); break;
        case kSetCamFov: cam().fov = fArg(1); assert(cam().fov >= 6.9 && cam().fov <= 61); break;
        case kSetCamMotionBlur: cam(); break;
        case kRenderScriptCams: scripted = args[0]; break;
        case kIsCamRendering: ret[0] = scripted && onScreen == int(args[0]); break;
        case kIsGameplayCamRendering: ret[0] = !scripted; break;
        case kIsCinematicCamRendering: break;
        case kIsAimCamActive: ret[0] = aiming; break;
        case kGetEntityCoords: retVec(carPos); break;
        case kGetEntitySpeedVector: veh(0); retVec(carVel); break;
        case kGetOffsetInWorld: retVec(toWorld(vecArg(2))); break;
        case kGetOffsetGivenWorld: retVec(toLocal(vecArg(2))); break;
        case kGetFinalCamCoord: if (cams.count(onScreen)) retVec(camPos(cams[onScreen])); break;
        case kShakeCam: assert(args.size() == 3 && fArg(2) > 0 && fArg(2) < 2 && uint32_t(args[1]) == joaat("HAND_SHAKE")); cam(); ++shakes; break;
        case kCamShakes: ret[0] = shakesWork && cams.count(int(args[0])); break;
        case kSetCamNearClip: cam(); break;
        case kPointOnRoad: ret[0] = std::fabs(toLocal(vecArg(0)).x) < 4; break;
        case kModelDimensions: put(args[1], {-0.93, -2.1, -0.52}); put(args[2], {0.93, 2.15, 0.82}); break;
        case kGroundZ: { ++grounds; const V p = vecArg(0); const double g = hill(p.x, p.y); const bool over = tunnelNow && p.z > g + 5;
            if (p.z < g) break;
            put(args[2], {over ? g + 40 : g, 0, 0}); put(args[3], {0, 0, 1}); ret[0] = over ? p.z > g + 40 : 1; break; }
        case kRayProbe: assert(args.size() == 8); veh(5); ++rays; ret[0] = blocked(vecArg(0), vecArg(2)) ? 6 : 5; break;
        case kRayResult: { assert(args.size() == 6 && (args[0] == 5 || args[0] == 6)); for (int k = 1; k < 5; ++k) if (args[k] % 16) alignedOk = 0; *reinterpret_cast<uint64_t*>(args[1]) = args[0] == 6; put(args[2], {}); put(args[3], {}); put(args[4], {}); ret[0] = 2; break; }
        default: std::fprintf(stderr, "not expected: %llX\n", static_cast<unsigned long long>(fn)); assert(false);
    }
    return ret;
}
static int seatLooks = 0;
struct Result { int shots = 0; double hidden = 0, longestHidden = 0, dark = 0; int mostCalls = 0, mostRays = 0; };
static Result drive(Natives& n, int mode, double seconds, double v, double tick, double tunnelFrom = 1e9, double tunnelTo = 1e9) {
    Result r; double hid = 0; const int from = g_tv.shots; const Entity veh{7, 8}; double t = 0;
    g_tvMode = mode;
    for (; t < seconds; t += tick) {
        g_simT += tick;
        const double turn = v > 0 ? 0.45 * std::sin(t * 0.6) * std::min(1.0, 16 / v) : 0;
        heading += turn * tick; carVel = {-std::sin(heading) * v, std::cos(heading) * v, 0};
        const double z = carPos.z; carPos = carPos + carVel * tick; carPos.z = hill(carPos.x, carPos.y) + 0.52; carVel.z = v > 0 ? (carPos.z - z) / tick : 0;
        tunnelNow = t > tunnelFrom && t < tunnelTo;
        g_camMotion = {turn * 57.29578, 0, v, hudSeconds()};
        calls = rays = 0;
        const int want = tvWanted(); assert(want == mode || g_tvMode == 0);
        tvTick(n, veh, want, !aiming, carPos);
        r.mostCalls = std::max(r.mostCalls, calls); r.mostRays = std::max(r.mostRays, rays);
        assert(cams.size() <= 2 && alignedOk);
        if (g_tv.rendering) {
            assert(scripted && cams.count(onScreen) && onScreen == g_tv.cam);
            const V at = camPos(cams[onScreen]);
            assert(wb::cam::length(at - carPos) < 165 && at.z > hill(at.x, at.y) - 0.3);
            const bool gone = g_tv.shot.kind != wb::tv::kMount && g_tv.shot.kind != wb::tv::kSeat && blocked(at, carPos + V{0, 0, 1.17});
            hid = gone ? hid + tick : 0; if (gone) r.hidden += tick; r.longestHidden = std::max(r.longestHidden, hid);
        } else r.dark += tick;
    }
    r.shots = g_tv.shots - from;
    std::printf("mode %d, %2.0f m/s, %2.0f ms: %3d shots, hidden %4.1f of %.0f s (longest %.2f), no picture %.2f s, at most %d calls, %d rays a tick\n",
                mode, v, tick * 1000, r.shots, r.hidden, seconds, r.longestHidden, r.dark, r.mostCalls, r.mostRays);
    return r;
}
int main() {
    initPaths();
    Natives n; n.init = fInit; n.push = fPush; n.call = fCall; n.exists = fExists; n.ok = true;
    g_carModel = 0x1234; g_cfg.cam.enabled = true;
    for (int mode = 1; mode < wb::tv::kModes; ++mode) for (double v : {0.0, 9.0, 25.0, 60.0}) for (double tick : {0.017, 0.05}) {
        const Result r = drive(n, mode, 150, v, tick);
        if (mode == wb::tv::kPhoneIn) { assert(r.shots == 1 && r.dark < 0.1 && g_tv.look - seatLooks > 30 && r.mostCalls < 30); seatLooks = g_tv.look; tvHide(n); continue; }      // one camera, turned from one thing to the next
        assert(r.shots >= (mode == wb::tv::kPhone ? 6 : 8) && r.shots < 90 && r.dark < 0.7 && r.longestHidden < 1.5 && r.hidden < 25 && r.mostCalls < 60 && r.mostRays <= 7);
    }
    {   // the phone: shaken by the game where it can, by us where it can't; the game never told to aim far off the car
        assert(shakes > 20 && g_tv.shaken == 1); tvHide(n); shakesWork = false; g_tv.shaken = -1; g_tv.shookAt = 0; const int was = shakes; drive(n, wb::tv::kPhone, 20, 20, 0.03); assert(g_tv.shaken == 0 && shakes - was <= 2);
        g_cfg.cam.phoneShake = 0; shakesWork = true; g_tv.shaken = -1; tvHide(n); const int none = shakes; drive(n, wb::tv::kPhone, 10, 20, 0.03); assert(shakes == none); g_cfg.cam.phoneShake = 100; tvHide(n);
    }
    {   // a tunnel: something is always on, and it goes on after it
        const Result r = drive(n, wb::tv::kTrackside, 90, 20, 0.03, 20, 50); assert(r.dark == 0 && r.longestHidden < 1.6);
        const Result d = drive(n, wb::tv::kDrone, 90, 20, 0.03, 20, 50); assert(d.dark == 0);
    }
    {   // aiming, then back; off; leaving nothing behind
        aiming = true; drive(n, 1, 1, 20, 0.03); assert(cams.empty() && !scripted && !g_tv.rendering); aiming = false;
        drive(n, 1, 3, 20, 0.03); assert(scripted);
        tvHide(n); assert(cams.empty() && !scripted); tvHide(n);
    }
    {   // an engine that turns the drone's offset with the car: noticed, and put right
        turnsAnyway = true; g_tv.relative = false; heading = 2.0; drive(n, wb::tv::kDrone, 40, 20, 0.03); assert(g_tv.relative);
        const double off = wb::cam::length(camPos(cams[onScreen]) - (carPos + g_tv.offset)); assert(off < 4);
        turnsAnyway = false; g_tv.relative = false;
    }
    {   // a build without some of the calls: still a picture, never a call it lacks
        for (uint64_t gone : {kRayProbe, kGroundZ, kPointOnRoad, kModelDimensions, kSetCamActiveWithInterp, kGetFinalCamCoord, kGetEntitySpeedVector, kIsCamRendering}) {
            missing = {gone}; tvHide(n); g_tv.veh = {}; const Result r = drive(n, 1, 60, 20, 0.03); assert(r.shots >= 5 && r.dark < 0.7);
        }
        missing.clear();
    }
    {   // the game gives no camera: it says so once and stops
        tvHide(n); camsFail = true; drive(n, wb::tv::kOnCar, 1, 20, 0.03); assert(g_tvMode == 0 && cams.empty() && !scripted); camsFail = false;
    }
    {   // a cutscene's camera takes the screen: ours goes
        drive(n, 1, 5, 20, 0.03); const int was = onScreen; onScreen = -1; g_simT += 0.03; bool off = false;
        for (int i = 0; i < 100 && !off; ++i) { g_simT += 0.03; onScreen = -1; tvTick(n, {7, 8}, 1, true, carPos); off = g_tvMode == 0; } (void)was; assert(off && cams.empty() && !scripted);
    }
    {   // the button goes round
        g_tvMode = 0; for (int i = 1; i <= wb::tv::kModes; ++i) { ++g_tvPresses; assert(tvWanted() == i % wb::tv::kModes); }
    }
    std::puts("tv cameras in the game ok");
}
