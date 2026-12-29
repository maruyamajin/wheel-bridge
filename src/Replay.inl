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
constexpr uint64_t kControlNext = 0x045C4FA1175DA798ull;          // SET_CONTROL_VALUE_NEXT_FRAME (0, control, value)
constexpr uint64_t kCutscene = 0x5729033625EDA6F2ull;
constexpr uint64_t kEngineRuns = 0xD33613CFE552CF8Aull;           // (vehicle)

enum { kSteer, kGas, kBrake, kHandbrake, kNitroHorn, kControls };
const uint32_t* controls() {
    static const uint32_t k[kControls] = {joaat("INPUT_VEH_MOVE_LR"), joaat("INPUT_VEH_ACCELERATE"), joaat("INPUT_VEH_BRAKE"),
                                          joaat("INPUT_VEH_HANDBRAKE"), joaat("INPUT_VEH_HORN")};
    return k;
}

struct Home {                      // how it was before
    Sample at;
    Entity ped{};
    bool carHurt = true, pedHurt = true, wantedOff = false, engineOff = false;
    double scale = 1, tvMode = 0;
};
struct Run {
    wb::replay::GameTime clock;
    wb::replay::Tape tape;
    wb::replay::Show show;
    wb::replay::Follower follow;
    wb::replay::FineTime fine;
    wb::replay::TurnTest test;
    Show::Now now;
    Home home;
    Entity car{};                  // whose drive is on the tape
    Sample put;                    // where the car was put last
    bool asked = false, can = false, taken = false, frozen = false, rolling = false, told = false, tested = false;
    int presses = 0, testStep = 0, nones = 0, gearWas = -1;      // nones: how often the turn test said "no effect" (3: it is settled)
    double real = 0, tick = 0.03, fineWas = 0, rate = 1;
    Vec was, pushed;               // where the car was a tick ago, and the speed it was given
    wb::cabin::Quat testWas;
    TurnAxes axes = TurnAxes::kUnknown;
    uint64_t loadedAt = 0, blockedAt = 0, keyAt = 0, startedAt = 0;
    // For the log.
    int ticks = 0, inputTicks = 0;
    double realRun = 0, steerOff = 0, gasOff = 0;
} g_run;
std::mutex g_keyLock;
std::vector<DWORD> g_keys;         // pressed since the last tick (onKey)

bool active() { return g_run.show.on(); }
bool moving() { return g_run.show.on() && g_run.taken && (g_run.now.hold || g_run.now.put); }     // on the black screen: nothing to film yet
double pace() { return g_run.show.on() && g_run.taken ? g_run.now.rate : 1.0; }
Vec line(double t, Vec* heading) {
    const Run& r = g_run;
    const State s = r.tape.at(std::min(r.show.t() + t, r.show.to()));
    if (heading) {
        const Vec flat{s.vel.x, s.vel.y, 0};
        *heading = wb::cam::length(flat) > 0.5 ? wb::cam::unit(flat) : wb::cam::unit(wb::replay::rotate(s.q, {0, 1, 0}));
    }
    return s.pos;
}
Vec speed() { return g_run.tape.at(g_run.show.t()).vel; }
void leave() { g_run.show.leave(); }
void key(DWORD k, bool repeat) {
    if (repeat && k != VK_LEFT && k != VK_RIGHT) return;
    std::lock_guard<std::mutex> lock(g_keyLock);
    if (g_keys.size() < 16) g_keys.push_back(k);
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
void record(Natives& n, const Entity& veh, bool driving) {
    Run& r = g_run;
    if (!g_cfg.replay.keep) { if (r.tape.size()) r.tape.clear(); return; }
    Pose p;
    Sample s;
    if (!r.can || !driving || g_hudBlocked.load() || !readPose(n, veh, p) || !readSpeed(n, veh, s.vel)) { r.tape.interrupt(); return; }
    if (!(veh == r.car)) { r.tape.clear(); r.car = veh; r.gearWas = 1; }
    r.tape.keep = g_cfg.replay.minutes * 60 + 20;
    s.t = r.clock.now;
    s.pos = p.pos; s.q = p.q;
    if (Vec e; vecOf(n.run(kGetEntityRot, {veh.a, veh.b, 2}), e)) { s.euler[0] = float(e.x); s.euler[1] = float(e.y); s.euler[2] = float(e.z); }
    else { r.tape.interrupt(); return; }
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
    // The gear, and whether the engine was free of the wheels.
    const bool revs = g_playerGbPub.load() && ageMs(now, g_revsAt.load()) < 300;
    const int gear = revs ? g_gearShown.load() : g_gameCar.fresh(now) && g_gameCar.gearNamed ? g_gameCar.gear : -1;
    if (gear >= 0) r.gearWas = gear;
    s.gear = static_cast<int8_t>(r.gearWas);
    if (revs) s.revs = g_engineRadS.load();
    if (revs && gear < 0) s.flags |= wb::replay::kFree;
    if (!padDrives() && g_manualActive.load() && (g_clutchIn.load() || g_neutral.load() || g_stalled.load())) s.flags |= wb::replay::kFree;
    if (!padDrives()) { s.flags |= wb::replay::kRim; s.rim = wb::probe::g_wheelDeg.load(); }
    if (r.tape.add(s, r.clock.good() ? 0.0012 : 0.010) == wb::replay::Tape::kNew) log(L"Replay: the car was moved; the drive before that is gone.");
}

// ---------------------------------------------------------------------------
// The replay.
void hurt(Natives& n, const Entity& e, bool on) { if (e.valid() && n.has(kSetCanBeHurt)) n.run(kSetCanBeHurt, {e.a, e.b, on ? 1u : 0u}); }

void begin(Natives& n, const Entity& veh, const Entity& ped, bool driving, float speed) {
    Run& r = g_run;
    if (!g_cfg.replay.keep) { toast("Replay: switch on \"Keep the last minutes\" first"); return; }
    if (!r.can) { toast("Replay: not in this game build"); return; }
    if (!driving) { toast("Replay: get in the car you drove"); return; }
    if (std::fabs(speed) > 3) { toast("Replay: stop the car first"); return; }
    if (g_hudBlocked.load() || flag(n, kCutscene, {}, false)) { toast("Replay: not now"); return; }
    if (flag(n, kIsDead, {veh.a, veh.b}, false)) { toast("Replay: this car is wrecked"); return; }
    const auto part = r.tape.part(g_cfg.replay.minutes * 60);
    Pose p;
    if (!(veh == r.car) || !part.ok || !readPose(n, veh, p)) { toast("Replay: drive a little first"); return; }
    Home h;
    h.at = r.tape[r.tape.size() - 1];
    h.at.pos = p.pos; h.at.q = p.q;
    if (Vec e; vecOf(n.run(kGetEntityRot, {veh.a, veh.b, 2}), e)) { h.at.euler[0] = float(e.x); h.at.euler[1] = float(e.y); h.at.euler[2] = float(e.z); }
    h.ped = ped;
    h.carHurt = flag(n, kCanBeHurt, {veh.a, veh.b}, true);
    h.pedHurt = flag(n, kCanBeHurt, {ped.a, ped.b}, true);
    h.wantedOff = flag(n, kIsWantedOff, {ped.a, ped.b}, false);
    h.scale = std::clamp(number(n, kGetTimeScale, {}, 1), 0.1, 2.0);
    h.engineOff = !flag(n, kEngineRuns, {veh.a, veh.b}, true);
    h.tvMode = g_tvMode;
    r.home = h;
    r.tape.interrupt();
    r.taken = r.rolling = r.told = false;
    r.testStep = 0; r.tested = false;
    r.follow = {};
    r.ticks = r.inputTicks = 0; r.realRun = r.steerOff = r.gasOff = 0;
    r.blockedAt = 0;
    r.keyAt = r.startedAt = GetTickCount64();
    { std::lock_guard<std::mutex> lock(g_keyLock); g_keys.clear(); }
    hurt(n, veh, false); hurt(n, ped, false);
    if (!h.wantedOff && n.has(kSetWantedOff)) n.run(kSetWantedOff, {ped.a, ped.b, 1});
    if (h.engineOff && n.engineControl) n.engineOn(veh, true, true, false);
    g_cruiseOn.store(false);
    if (g_tvMode == 0) g_tvMode = g_cfg.replay.camera;
    r.show.begin(r.tape.start(), part.from, part.to);
    replaylink::at.store(0);
    replaylink::on.store(true);
    log(fmt(L"Replay: %.0f s of driving, %d moments kept (%.0f a second), from %.0f m away; the clock is %ls.", part.length(), static_cast<int>(r.tape.size()),
            r.tape.size() / std::max(1.0, r.tape.end() - r.tape.start()), wb::cam::length(r.tape.at(part.from).pos - h.at.pos), r.clock.good() ? L"the game's timer" : L"the PC's"));
}

// Everything as it was. The car is home already, or stays where it is.
void restore(Natives& n, const Entity& veh) {
    Run& r = g_run;
    replaylink::on.store(false);
    setRate(n, 1);
    if (veh.valid()) {
        if (r.frozen) freeze(n, veh, false);
        hurt(n, veh, r.home.carHurt);
        if (r.home.engineOff && n.engineControl) n.engineOn(veh, false, true, g_car.ignition.off);
    }
    hurt(n, r.home.ped, r.home.pedHurt);
    if (!r.home.wantedOff && n.has(kSetWantedOff)) n.run(kSetWantedOff, {r.home.ped.a, r.home.ped.b, 0});
    g_tvMode = r.home.tvMode;
    r.taken = r.rolling = false;
    r.tape.interrupt();
    if (r.ticks > 0) {
        const auto& f = r.follow;
        log(fmt(L"Replay: over. %.0f s, %.0f ticks a second; off the line by %.3f m on average (%.2f at most), turned by %.2f degrees (%.1f at most), put back %d times.",
                r.realRun, r.ticks / std::max(0.1, r.realRun), f.mean(), f.worst, f.meanTurn() * 57.3, f.worstTurn * 57.3, f.puts));
        if (r.inputTicks > 20)
            log(fmt(L"Replay: the car took the inputs with %.3f of steering and %.3f of throttle difference on average.", r.steerOff / r.inputTicks, r.gasOff / r.inputTicks));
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
    r.show = {};
    r.now = {};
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
// The driver's hands off: keys and buttons work the replay, not the game.
void handsOff(Natives& n) {
    if (g_ui.block) g_ui.block(kBlockKeyboard | kBlockPadNav);
    if (g_blockKey) for (int vk : {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE, VK_BACK, VK_ESCAPE}) g_blockKey(vk);
    if (!n.has(kDisableControl)) return;
    static const uint32_t ids[] = {joaat("INPUT_VEH_EXIT"), joaat("INPUT_ENTER"), joaat("INPUT_PHONE"), joaat("INPUT_VEH_NEXT_RADIO"), joaat("INPUT_VEH_PREV_RADIO"),
                                   joaat("INPUT_NEXT_CAMERA"), joaat("INPUT_LOOK_BEHIND"), joaat("INPUT_VEH_HEADLIGHT"), joaat("INPUT_AIM"), joaat("INPUT_ATTACK"),
                                   joaat("INPUT_CHARACTER_WHEEL"), joaat("INPUT_MULTIPLAYER_INFO"), joaat("INPUT_HUD_SPECIAL"), joaat("INPUT_OPEN_WHEEL_MENU"),
                                   joaat("INPUT_CONTEXT"), joaat("INPUT_CONTEXT_SECONDARY"), joaat("INPUT_VEH_SELECT_NEXT_WEAPON"), joaat("INPUT_SELECT_NEXT_WEAPON"),
                                   joaat("INPUT_SELECT_PREV_WEAPON"), joaat("INPUT_RELOAD"), joaat("INPUT_DUCK"), joaat("INPUT_SPECIAL_ABILITY")};
    for (uint32_t id : ids) n.run(kDisableControl, {0, id, 0});
}
void press(DWORD k) {
    Run& r = g_run;
    r.keyAt = GetTickCount64();
    switch (k) {
        case VK_RETURN: case VK_SPACE: r.show.pause(); break;
        case VK_LEFT: r.show.seek(-5); break;
        case VK_RIGHT: r.show.seek(5); break;
        case VK_UP: g_tvPresses.fetch_add(1); break;
        case VK_DOWN: r.show.nextSpeed(1); break;
        case VK_ESCAPE: case VK_BACK: r.show.leave(); break;
        default: break;
    }
}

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
    { std::lock_guard<std::mutex> lock(g_keyLock); keys.swap(g_keys); }

    if (!r.show.on()) {
        r.now = r.show.step(realDt, game, true);      // (the last of the black going away)
        if (pressed) begin(n, veh, ped, driving, speed);
        if (!r.show.on()) { record(n, veh, driving); return false; }
    } else if (pressed) r.show.leave();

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
    for (DWORD k : keys) press(k);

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
    const Show::Now go = r.now = r.show.step(realDt, dt, road && !testing);
    handsOff(n);

    if (go.put) {                                     // black: to its place
        const State there = r.tape.at(go.t);
        r.put = go.phase == Show::kReturning ? r.home.at : static_cast<const Sample&>(there);
        if (go.phase == Show::kPlacing) r.put.pos = there.pos;
        r.show.longWay = wb::cam::length(r.put.pos - at.pos) > 150;
        r.taken = true; r.rolling = false; r.loadedAt = 0;
        put(n, veh, r.put.pos, r.put.euler);
        setSpeed(n, veh, {});
        r.testStep = 0;
        r.tested = false;
    }
    if (!r.taken) { setRate(n, 1); return true; }     // getting dark for the first time: still yours
    setRate(n, go.rate);
    const State want = r.tape.at(go.t);
    if (go.restore) {
        put(n, veh, r.home.at.pos, r.home.at.euler);
        setSpeed(n, veh, {});
        restore(n, veh);
        return false;
    }
    if (go.hold) {
        r.rolling = false;
        if (!testing && !r.frozen && !go.put) { put(n, veh, r.put.pos, r.put.euler); setSpeed(n, veh, {}); freeze(n, veh, true); }
        if (go.phase == Show::kPlacing && !testing) give(n, want);
        else { State none; none.gear = r.home.at.gear; none.brake = 1; give(n, none); }
        return true;
    }
    if (r.show.late && !r.told) { r.told = true; log(L"Replay: the road didn't load in time."); toast("Replay: the road there didn't load"); r.show.leave(); }
    give(n, want);
    const bool still = go.rate <= 0;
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
        if (g_gameCar.fresh(now) && g_gameCar.carOk && !r.show.runningIn() && !want.is(wb::replay::kFree)) {
            ++r.inputTicks;
            r.steerOff += std::fabs(std::copysign(std::pow(std::fabs(want.steer), 1.2), want.steer) - g_gameCar.car.steer);
            r.gasOff += std::fabs(std::max(want.gas, want.brake) - std::max(g_gameCar.car.throttle, g_gameCar.car.brake));
        }
    }
    // For the cameras: the car's own movement, as the drive had it.
    const Vec own = wb::replay::rotate(wb::cabin::conj(want.q), want.vel);
    g_camMotion = {want.turn.z * 57.29578, own.x, own.y, real};
    return true;
}
// At once, wherever things are: a reload or the end of the plugin.
void drop(Natives& n) {
    Run& r = g_run;
    if (!r.show.on()) return;
    const bool near_ = r.taken && wb::cam::length(r.put.pos - r.home.at.pos) < 150 && wb::cam::length(r.was - r.home.at.pos) < 150;
    stop(n, r.car, L"Wheel Bridge is being unloaded", near_);
}

// ---------------------------------------------------------------------------
// The screen: black where the car is moved, and the bar.
void draw() {
    Run& r = g_run;
    if (!g_ui.ok) return;
    if (r.now.dark > 0) {
        g_ui.rect(0, 0, 1, 1, static_cast<uint32_t>(std::lround(std::clamp(r.now.dark, 0.0, 1.0) * 255)));
        if (r.show.on() && r.now.dark >= 1 && r.now.hold && r.show.longWay) themeText("Loading the road there...", 0.5f, 0.48f, 0.022f, 1, 1, 0.9f);
    }
}
}  // namespace replay
