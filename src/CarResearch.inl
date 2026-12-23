// One guided drive that records everything the game keeps for your car
// (research builds only): Tools > Car research run. The screen says what to do
// and it ends by itself. It writes WheelBridge\research\parts-*.bin (format in
// VehicleParts.h) for what is still to be found: the tyres' temperature and wear, damage per wheel, and the names of the driver's
// inputs. Reads only, but for the last steps: hands off, the game is asked to
// steer and to pull the handbrake, by its own script function
// (SET_CONTROL_VALUE_NEXT_FRAME) and by the driver-input function ViceHook's
// vehiclePedal uses.
namespace carresearch {
using wb::parts::Recorder;

enum Step { kOff, kFind, kStill, kBurnout, kPark, kInputs, kRolling, kCrash, kDone, kSteps };
const char* const kPrompt[kSteps] = {
    "", "DRIVE A FEW METRES",
    "1/5   STAND STILL FOR 3 SECONDS",
    "2/5   BURNOUT: HOLD BRAKE AND FULL THROTTLE",
    "3/5   PARK AND LET GO OF EVERYTHING",
    "3/5   HANDS OFF: THE GAME STEERS BY ITSELF",
    "4/5   DRIVE STRAIGHT AT 40 KM/H: HANDBRAKE TEST",
    "5/5   HIT A WALL WITH THE FRONT LEFT CORNER",
    "SAVED. TELL CLAUDE: CHECK"};
const unsigned kLimitS[kSteps] = {0, 60, 25, 45, 60, 90, 60, 60, 0};   // a step is left after this long

// The names asked for (joaat), INPUT_... by the script function, the others by
// the driver-input function, where throttle and brake are known. Parked first;
// the handbrake's rolling, since the game holds a parked car with it.
const char* const kNames[] = {"INPUT_VEH_MOVE_LR", "INPUT_VEH_BRAKE", "INPUT_VEH_STEER", "INPUT_VEH_STEER_LR", "INPUT_VEH_STEERING", "INPUT_VEH_CAR_MOVE_LR",
                              "INPUT_VEH_DRIVE_LR", "INPUT_MOVE_LR", "INPUT_SCRIPT_LEFT_AXIS_X",
                              "brake", "steer", "steering", "steer_left_right", "steer_lr", "steer_x", "steer_left", "steer_right", "steering_angle",
                              "steering_wheel", "turn", "wheel", "clutch", "nitro", "nitrous", "boost", "horn", "gear_up", "gear_down", "lean", "yaw",
                              "INPUT_VEH_HANDBRAKE", "handbrake", "hand_brake", "parking_brake", "e_brake"};
constexpr int kNameCount = static_cast<int>(std::size(kNames)), kParkedNames = kNameCount - 5;
// The game's controls whose value is recorded with every sample (read only).
const char* const kControls[] = {
    "INPUT_VEH_MOVE_LR", "INPUT_VEH_MOVE_UD", "INPUT_VEH_MOVE_LEFT_ONLY", "INPUT_VEH_MOVE_RIGHT_ONLY", "INPUT_VEH_STEER", "INPUT_VEH_STEER_LR",
    "INPUT_VEH_STEERING", "INPUT_VEH_CAR_MOVE_LR", "INPUT_VEH_DRIVE_LR", "INPUT_VEH_ACCELERATE", "INPUT_VEH_BRAKE", "INPUT_VEH_REVERSE",
    "INPUT_VEH_HANDBRAKE", "INPUT_VEH_NITRO", "INPUT_VEH_NITROUS", "INPUT_VEH_NOS", "INPUT_VEH_BOOST", "INPUT_VEH_ROCKET_BOOST", "INPUT_VEH_TRANSFORM",
    "INPUT_VEH_HORN", "INPUT_VEH_HEADLIGHT", "INPUT_VEH_DUCK", "INPUT_VEH_LOOK_BEHIND", "INPUT_VEH_CIN_CAM", "INPUT_VEH_NEXT_RADIO", "INPUT_VEH_CLUTCH",
    "INPUT_VEH_GEAR_UP", "INPUT_VEH_GEAR_DOWN", "INPUT_VEH_SHIFT_UP", "INPUT_VEH_SHIFT_DOWN", "INPUT_VEH_EXIT", "INPUT_VEH_LEAN_LR", "INPUT_VEH_JUMP",
    "INPUT_MOVE_LR", "INPUT_MOVE_UD", "INPUT_LOOK_LR", "INPUT_LOOK_UD", "INPUT_LOOK_BEHIND", "INPUT_SPRINT", "INPUT_ATTACK", "INPUT_AIM",
    "INPUT_SCRIPT_LEFT_AXIS_X", "INPUT_SCRIPT_LEFT_AXIS_Y", "INPUT_SCRIPT_RIGHT_AXIS_X", "INPUT_SCRIPT_LT", "INPUT_SCRIPT_RT", "INPUT_SCRIPT_LS",
    "INPUT_SCRIPT_RS", "INPUT_SCRIPT_LB", "INPUT_SCRIPT_RB"};
constexpr uint64_t kControlNormal = 0xACD84A9C13C36472ull, kSetControlNext = 0x045C4FA1175DA798ull;
constexpr char kInputPattern[] = "48 83 EC 38 8B 44 24 60 4D 8B 10 4C 8D 44 24 30 44 89 4C 24 20 41 89 C1 4D 89 10 E8 ? ? ? ? 90 48 83 C4 38 C3";

struct Seen { double steer = 0, deg = 0, gas = 0, brake = 0, hand = 0, nitro = 0; };
struct Run {
    int step = kOff;
    uint64_t startAt = 0, stepAt = 0, seenAt = 0, sampleAt = 0, flushAt = 0, tickAt = 0, okSince = 0;
    FILE* f = nullptr;
    std::wstring path;
    Recorder rec;
    wb::parts::Tables tables;
    uint8_t* gearbox = nullptr;
    int row = -1;
    uint64_t control = 0;
    double progress = 0;             // seconds of what the step asks for
    float bodyWas = -1;
    // The input test.
    int name = 0;
    uint64_t nameAt = 0;
    Seen base, most;
    void* input = nullptr;
    int samples = 0;
    uint64_t bytes = 0;
} run;

void note(const std::wstring& text) {
    log(L"Car research: " + text);
    if (run.f) run.rec.note(static_cast<uint32_t>(GetTickCount64() - run.startAt), utf8(text).c_str());
}
void flush() {
    if (!run.f || run.rec.out.empty()) return;
    std::fwrite(run.rec.out.data(), 1, run.rec.out.size(), run.f);
    std::fflush(run.f);
    run.bytes += run.rec.out.size();
    run.rec.out.clear();
    run.flushAt = GetTickCount64();
}
void to(int step) {
    run.step = step;
    run.stepAt = GetTickCount64();
    run.okSince = 0;
    run.progress = 0;
    note(fmt(L"step %d: %hs", step, kPrompt[step]));
}
void finish(const std::wstring& why) {
    note(why);
    flush();
    if (run.f) {
        std::fclose(run.f);
        run.f = nullptr;
        log(fmt(L"Car research: saved %ls (%d samples, %llu KB).", run.path.c_str(), run.samples, static_cast<unsigned long long>(run.bytes / 1024)));
    }
    run.step = kDone;
    run.stepAt = GetTickCount64();
}
void toggle() {
    if (run.step != kOff && run.step != kDone) { finish(L"stopped from the menu"); toast("Car research stopped and saved"); return; }
    run = Run{};
    run.step = kFind;
    run.startAt = run.stepAt = run.seenAt = GetTickCount64();
    log(L"Car research: started.");
    toast("Close the menu and do what the top line says");
}

// A game function called under a net: a fault in it brings us back here.
CONTEXT g_backTo;
volatile LONG g_caught = 0;
volatile DWORD g_guarded = 0;
LONG CALLBACK catchFault(EXCEPTION_POINTERS* e) {
    if (g_guarded != GetCurrentThreadId() || e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
    g_guarded = 0;
    g_caught = 1;
    *e->ContextRecord = g_backTo;
    return EXCEPTION_CONTINUE_EXECUTION;
}
#ifdef _MSC_VER
__declspec(noinline)
#else
__attribute__((noinline))
#endif
bool sendInput(void* fn, uint64_t control, uint32_t action, float value, int ms) {
    using Send = int64_t (*)(uint8_t*, uint64_t, const float*, int, int);
    if (!fn || !control) return false;
    alignas(16) float pair[4] = {value, 0.0f, 0.0f, 0.0f};
    void* const net = AddVectoredExceptionHandler(1, catchFault);
    g_caught = 0;
    RtlCaptureContext(&g_backTo);
    if (!g_caught) {
        g_guarded = GetCurrentThreadId();
        reinterpret_cast<Send>(fn)(reinterpret_cast<uint8_t*>(control), static_cast<uint64_t>(action) << 32, pair, 1, ms);
        g_guarded = 0;
    }
    if (net) RemoveVectoredExceptionHandler(net);
    return !g_caught;
}

// Does this look like one of the car's wheels? (ViceHook's vehicleWheels, MIT)
// Its radius and drive share have to be exactly ones ViceHook reads for this car.
struct KnownWheel { float radius, rotation, load, driveShare; uint32_t driven; };
KnownWheel g_known[8];
int g_knownCount = 0;
void knowWheels(const Entity& veh) {
    using Wheels = int (*)(Entity, KnownWheel*, int);
    static const auto wheels = proc<Wheels>(GetModuleHandleW(L"ViceHook.dll"), "vehicleWheels");
    g_knownCount = wheels ? std::clamp(wheels(veh, g_known, 8), 0, 8) : 0;
}
bool wheelAt(const uint8_t* p) {
    bool known = false;
    for (int i = 0; i < g_knownCount; ++i) known = known || (!std::memcmp(p + 0xA7C, &g_known[i].radius, 4) && !std::memcmp(p + 8, &g_known[i].driveShare, 4));
    if (!known) return false;
    auto f = [&](int off) { float v; std::memcpy(&v, p + off, 4); return v; };
    const float radius = f(0xA7C), grip = f(0xB08), load = f(0xBBC), share = f(8), turn = f(0x14);
    return radius > 0.15f && radius < 1.5f && grip > 0.0f && grip < 10.0f && load > -1.0f && load < 200000.0f &&
           share > -0.001f && share < 1.001f && std::isfinite(turn) && std::fabs(turn) < 3000.0f;
}

// Everything to record: the car's parts, its object, its engine, its wheels
// and what the parts point at.
bool collect() {
    const auto& m = g_link.mem;
    const HMODULE hook = GetModuleHandleW(L"ViceHook.dll");
    static const auto find = proc<void* (*)(const char*, int*)>(hook, "patternFind");
    static const auto image = proc<void* (*)(size_t*)>(hook, "getGameImage");
    int count = 0;
    void* const getter = find ? find(wb::parts::kGetterPattern, &count) : nullptr;
    if (!getter || count != 1) { note(fmt(L"the part getter isn't in this game (%d matches).", count)); return false; }
    if (!wb::parts::readTables(m, reinterpret_cast<uint64_t>(getter), run.tables)) { note(L"its tables don't look right."); return false; }
    run.gearbox = g_playerGbPub.load();
    const uint64_t trans = reinterpret_cast<uint64_t>(run.gearbox) - wb::parts::kGearboxAt;
    // Rows of vehicles that are gone can still name our gearbox: ours has our engine too.
    auto rows = wb::parts::rowsOf(m, run.tables, wb::parts::kTransmission, trans);
    const auto withEngine = wb::parts::rowsOf(m, run.tables, wb::parts::kDrive, g_gameCar.engineAt - wb::gamecar::kDriveBack);
    const size_t named = rows.size();
    rows.erase(std::remove_if(rows.begin(), rows.end(), [&](int r) { return std::find(withEngine.begin(), withEngine.end(), r) == withEngine.end(); }), rows.end());
    if (rows.empty()) { note(fmt(L"no vehicle row has this gearbox and engine (%d have the gearbox; %u kinds).", static_cast<int>(named), run.tables.kinds)); return false; }
    // Several left: the fullest one (a removed vehicle's row is partly cleared).
    std::vector<wb::parts::Part> v;
    int most = -1;
    bool sameControl = true;
    uint64_t control = 0;
    for (int r : rows) {
        auto p = wb::parts::all(m, run.tables, r);
        const int have = static_cast<int>(std::count_if(p.begin(), p.end(), [](const wb::parts::Part& x) { return x.ok(); }));
        const uint64_t c = p[wb::parts::kControl].at;
        if (control && c != control) sameControl = false;
        control = c;
        if (have > most) { most = have; run.row = r; v = std::move(p); }
    }
    if (rows.size() > 1) note(fmt(L"%d rows fit, %ls input part.", static_cast<int>(rows.size()), sameControl ? L"all with the same" : L"with different"));
    run.control = sameControl ? v[wb::parts::kControl].at : 0;   // the input function only on a part that is surely ours
    uint64_t engine = 0;
    if (v[wb::parts::kDrive].ok()) m.get(v[wb::parts::kDrive].at + wb::parts::kEngineAt, &engine, 8);
    note(fmt(L"row %d of %u kinds; the drive's engine %ls the car object's (%llX).", run.row, run.tables.kinds,
             engine && engine == g_gameCar.engineAt ? L"is" : L"IS NOT", static_cast<unsigned long long>(engine)));
    size_t imageSize = 0;
    const uint64_t imageAt = image ? reinterpret_cast<uint64_t>(image(&imageSize)) : 0;
    std::vector<Recorder::Block> blocks;
    auto inside = [&](uint64_t q) { for (const auto& b : blocks) if (q >= b.at && q < b.at + b.bytes) return true; return false; };
    std::wstring list;
    for (uint32_t k = 0; k < v.size(); ++k) {
        if (!v[k].ok()) continue;
        blocks.push_back({1, static_cast<int32_t>(k), v[k].at, static_cast<uint32_t>(std::min<uint64_t>(v[k].size, 0x8000) & ~3ull)});
        list += fmt(L" %02X:%llX+%llX", k, static_cast<unsigned long long>(v[k].at), static_cast<unsigned long long>(v[k].size));
    }
    const size_t parts = blocks.size();
    note(fmt(L"%u parts (kind:address+size):", static_cast<unsigned>(parts)) + list);
    // The parts' own bytes, to look through.
    std::vector<std::vector<uint8_t>> bytes(parts);
    for (size_t i = 0; i < parts; ++i) {
        bytes[i].assign(blocks[i].bytes, 0);
        wb::link::forEachRun(m, blocks[i].at, 0, static_cast<int>(blocks[i].bytes),
                             [&](int off, const uint8_t* p, int n) { std::memcpy(bytes[i].data() + off, p, static_cast<size_t>(n)); });
    }
    // The wheels: objects a part points at, or inside a part.
    constexpr uint32_t kWheelBytes = 0x1400;
    std::vector<uint64_t> wheels;
    std::set<uint64_t> seen;
    std::vector<uint8_t> one(kWheelBytes);
    for (size_t i = 0; i < parts && wheels.size() < 8; ++i) {
        for (size_t k = 0; k + 8 <= bytes[i].size() && wheels.size() < 8; k += 8) {
            uint64_t q; std::memcpy(&q, bytes[i].data() + k, 8);
            if (!wb::link::plausiblePtr(q) || (q >= imageAt && q < imageAt + imageSize) || !seen.insert(q).second) continue;
            if (m.get(q, one.data(), 0xBC0) && wheelAt(one.data())) {
                wheels.push_back(q);
                note(fmt(L"wheel %d at %llX, pointed at by part %02X+%X.", static_cast<int>(wheels.size()) - 1, static_cast<unsigned long long>(q), blocks[i].id, static_cast<unsigned>(k)));
            }
        }
    }
    if (wheels.empty())
        for (size_t i = 0; i < parts && wheels.size() < 8; ++i)
            for (size_t k = 0; k + 0xBC0 <= bytes[i].size() && wheels.size() < 8; k += 16)
                if (wheelAt(bytes[i].data() + k)) {
                    wheels.push_back(blocks[i].at + k);
                    note(fmt(L"wheel %d inside part %02X+%X.", static_cast<int>(wheels.size()) - 1, blocks[i].id, static_cast<unsigned>(k)));
                }
    if (wheels.empty()) {   // one pointer further away
        const std::vector<uint64_t> near1(seen.begin(), seen.end());
        uint64_t deep[0x60];
        const uint64_t until = GetTickCount64() + 1500;
        for (const uint64_t at : near1) {
            if (wheels.size() >= 8 || GetTickCount64() > until) break;
            if (!m.get(at, deep, sizeof(deep))) continue;
            for (size_t k = 0; k < std::size(deep) && wheels.size() < 8; ++k) {
                const uint64_t q = deep[k];
                if (!wb::link::plausiblePtr(q) || (q >= imageAt && q < imageAt + imageSize) || !seen.insert(q).second) continue;
                if (m.get(q, one.data(), 0xBC0) && wheelAt(one.data())) {
                    wheels.push_back(q);
                    note(fmt(L"wheel %d at %llX, behind %llX+%X.", static_cast<int>(wheels.size()) - 1, static_cast<unsigned long long>(q),
                             static_cast<unsigned long long>(at), static_cast<unsigned>(k * 8)));
                }
            }
        }
    }
    if (wheels.empty()) note(fmt(L"no wheel objects found (ViceHook reads %d wheels).", g_knownCount));
    for (size_t w = 0; w < wheels.size(); ++w) blocks.push_back({5, static_cast<int32_t>(w), wheels[w], kWheelBytes});
    blocks.push_back({2, 0, g_gameCar.object - 0x200, 0x1400});
    blocks.push_back({3, 0, g_gameCar.engineAt, 0x600});
    for (int off : {0x58, 0x60}) {
        uint64_t q = 0;
        if (m.get(g_gameCar.engineAt + static_cast<uint64_t>(off), &q, 8) && wb::link::plausiblePtr(q)) blocks.push_back({4, off, q, 0x400});
    }
    // What the parts point at, 0x200 bytes each (id: kind << 16 | offset).
    int behind = 0;
    for (size_t i = 0; i < parts && behind < 500; ++i)
        for (size_t k = 0; k + 8 <= std::min<size_t>(bytes[i].size(), 0x1000) && behind < 500; k += 8) {
            uint64_t q; std::memcpy(&q, bytes[i].data() + k, 8);
            uint8_t probe;
            if (!wb::link::plausiblePtr(q) || (q & 7) || (q >= imageAt && q < imageAt + imageSize) || inside(q) || !m.get(q, &probe, 1)) continue;
            blocks.push_back({6, static_cast<int32_t>((static_cast<uint32_t>(blocks[i].id) << 16) | static_cast<uint32_t>(k)), q, 0x200});
            ++behind;
        }
    uint64_t total = 0;
    for (const auto& b : blocks) total += b.bytes;
    run.rec.setBlocks(blocks);
    note(fmt(L"recording %u blocks, %llu KB, 10 times a second (only what changes is written).", static_cast<unsigned>(blocks.size()),
             static_cast<unsigned long long>(total / 1024)));
    int hits = 0;
    run.input = find(kInputPattern, &hits);
    if (hits != 1) run.input = nullptr;
    return true;
}

bool open() {
    CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
    CreateDirectoryW((g_dir + L"WheelBridge\\research").c_str(), nullptr);
    SYSTEMTIME st;
    GetLocalTime(&st);
    run.path = g_dir + fmt(L"WheelBridge\\research\\parts-%04d%02d%02d-%02d%02d%02d.bin", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    run.f = _wfopen(run.path.c_str(), L"wb");
    if (!run.f) { log(L"Car research: could not create " + run.path + L"."); return false; }
    run.rec.start();
    const float kg = g_carKg.load();
    note(fmt(L"car model %016llX, %.0f kg, idle %.0f, redline %.0f rpm, rated %.0f N m.", static_cast<unsigned long long>(g_carModel), double(kg),
             g_gameCar.idle * 9.5493, g_gameCar.redline * 9.5493, g_gameCar.engine.ratedTorque));
    return collect();
}

// The car's handling as ViceHook gives it, for the notes.
void handling(const Entity& veh) {
    using Read = BOOL (*)(Entity, uint32_t, float*);
    static const auto read = proc<Read>(GetModuleHandleW(L"ViceHook.dll"), "vehicleHandlingGet");
    if (!read) return;
    struct { const wchar_t* name; uint32_t field; } const fields[] = {
        {L"mass", 0x4BC594CBu}, {L"top speed", 0xB52D7A76u}, {L"speed cap", 0x03F0E258u}, {L"turn cap", 0xA53EB712u}, {L"upshift", 0x138D6563u},
        {L"grip", 0x6FAD1258u}, {L"brake force", 0x16AA4AD2u}, {L"brake bias", 0xDE308644u}, {L"traction bias", 0x5AE5DD39u},
        {L"low-speed traction loss", 0x320358FFu}, {L"steering lock", 0x4E509B0Du}, {L"handbrake force", 0x69876089u}, {L"wheel mass", 0x80EFA1C7u}};
    std::wstring text = L"handling:";
    for (const auto& x : fields) { float v = 0; text += read(veh, x.field, &v) ? fmt(L" %ls %.4g;", x.name, double(v)) : fmt(L" %ls -;", x.name); }
    float gears = 0;
    if (read(veh, 0xF74439D3u, &gears) && gears >= 1 && gears <= 12)
        for (int g = 0; g < static_cast<int>(gears); ++g) { float v = 0; if (read(veh, 0x1A356EF1u + static_cast<uint32_t>(g), &v)) text += fmt(L" g%d %.3f", g, double(v)); }
    note(text);
}

float floatNative(Natives& n, uint64_t id, const Entity& veh) {
    float v = -1;
    if (n.has(id)) if (const uint64_t* r = n.run(id, {veh.a, veh.b})) std::memcpy(&v, r, 4);
    return std::isfinite(v) ? v : -1.0f;
}

Seen look() {
    const GameCar& g = g_gameCar;
    Seen s;
    s.steer = g.car.steer; s.deg = g.car.wheelDeg; s.gas = g.car.throttle; s.brake = g.car.brake;
    s.hand = g.car.handbrake ? 1 : 0; s.nitro = g.engineOk ? g.engine.nitroPower : 0;
    return s;
}

// One frame of one name at a value; false when the driver-input function faulted.
bool ask(Natives& n, const char* name, float value) {
    const uint32_t id = wb::parts::joaat(name);
    if (std::strncmp(name, "INPUT_", 6) != 0) return sendInput(run.input, run.control, id, value, 100);
    uint64_t cell = 0;
    std::memcpy(&cell, &value, 4);
    if (n.has(kSetControlNext)) n.run(kSetControlNext, {0, id, cell});
    return true;
}

// Each name in turn, once all is quiet: asked for 0.5 s at 0.6 (parked) or
// 0.3 s at full (the handbrake, rolling), then watched for 0.35 s more.
void inputs(Natives& n, uint64_t now, double speed) {
    const bool rolling = run.step == kRolling;
    while (run.name < kNameCount && std::strncmp(kNames[run.name], "INPUT_", 6) != 0 && (!run.input || !run.control)) ++run.name;   // that way isn't there
    if (!rolling && std::fabs(speed) > 1.5) { note(fmt(L"input test: the car moved at '%hs'; on to the next step.", kNames[run.name])); run.name = kParkedNames; }
    if (run.name >= (rolling ? kNameCount : kParkedNames)) {
        run.nameAt = 0;
        to(rolling ? kCrash : kRolling);
        return;
    }
    const Seen is = look();
    if (!run.nameAt) {
        const bool quiet = g_gameCar.carOk && std::fabs(is.steer) < (rolling ? 0.3 : 0.03) && is.brake < 0.05 &&
                           (rolling ? is.hand == 0 && std::fabs(speed) > 7 && std::fabs(speed) < 28 : is.gas < 0.05);
        if (!quiet) { run.okSince = 0; return; }
        if (!run.okSince) run.okSince = now;
        if (now - run.okSince < 250) return;
        run.nameAt = now; run.base = is; run.most = {};
    }
    const uint64_t t = now - run.nameAt;
    const uint32_t id = wb::parts::joaat(kNames[run.name]);
    if (t < (rolling ? 300u : 500u) && !ask(n, kNames[run.name], rolling ? 1.0f : 0.6f)) {
        run.input = nullptr;   // the names left for it are skipped
        note(fmt(L"input test: the driver-input function faulted at '%hs' (caught); not used again.", kNames[run.name]));
        run.nameAt = run.okSince = 0;
        return;
    }
    if (g_gameCar.carOk) {
        const Seen s = is;
        auto more = [](double& a, double v, double b) { if (std::fabs(v - b) > std::fabs(a)) a = v - b; };
        more(run.most.steer, s.steer, run.base.steer); more(run.most.deg, s.deg, run.base.deg); more(run.most.gas, s.gas, run.base.gas);
        more(run.most.brake, s.brake, run.base.brake); more(run.most.hand, s.hand, run.base.hand); more(run.most.nitro, s.nitro, run.base.nitro);
    }
    if (t < (rolling ? 650u : 850u)) return;
    const Seen& m = run.most;
    const Seen& b = run.base;
    const int verdict = !g_gameCar.carOk ? -1 : wb::parts::judgeInput(wb::parts::inputFor(kNames[run.name]), {m.steer, m.brake, double(m.hand), m.nitro, m.gas},
        {is.steer - b.steer, is.brake - b.brake, double(is.hand - b.hand), is.nitro - b.nitro, is.gas - b.gas});
    note(fmt(L"input '%hs' (%08X): %ls steering %+.2f, front wheels %+.1f deg, throttle %+.2f, brake %+.2f, handbrake %+.0f, nitro %+.2f.",
             kNames[run.name], id, verdict > 0 ? L"WORKS:" : verdict < 0 ? L"can't say (something else moved);" : L"nothing;", m.steer, m.deg, m.gas, m.brake, m.hand, m.nitro));
    ++run.name;
    run.nameAt = run.okSince = 0;
}

// Once a session: the code of the game's wheel-by-tag function (its first bytes
// are ViceHook's), to read where a car keeps its wheels. Reads only.
void wheelCode() {
    static bool done = false;
    if (done || !g_gameCar.carOk) return;
    done = true;
    static const auto find = proc<void* (*)(const char*, int*)>(GetModuleHandleW(L"ViceHook.dll"), "patternFind");
    int count = 0;
    const uint64_t at = find ? reinterpret_cast<uint64_t>(find("41 89 D0 41 8D 40 E2", &count)) : 0;
    uint8_t code[384];
    if (!at || !g_link.mem.get(at, code, sizeof(code))) { log(fmt(L"Wheel code: not found (%d).", count)); return; }
    for (int k = 0; k < 3; ++k) {
        std::wstring hex;
        for (int i = 0; i < 128; ++i) hex += fmt(L"%02X", code[k * 128 + i]);
        log(fmt(L"Wheel code (%d found) %llX+%03X: ", count, static_cast<unsigned long long>(at), k * 128) + hex);
    }
}

void tick(Natives& n, const Entity& veh, bool driving, double speed) {
    if (driving) wheelCode();
    Run& r = run;
    if (r.step == kOff) return;
    const uint64_t now = GetTickCount64();
    if (r.step == kDone) { if (now - r.stepAt > 10000) r.step = kOff; return; }
    if (!driving) { if (now - r.seenAt > 3000) finish(L"you left the car."); return; }
    r.seenAt = now;
    const double dt = r.tickAt ? std::min(0.25, (now - r.tickAt) / 1000.0) : 0.0;
    r.tickAt = now;
    const GameCar& car = g_gameCar;
    if (r.step == kFind) {
        if (car.carOk && car.engineOk) {
            knowWheels(veh);
            if (!open()) { finish(L"couldn't start."); return; }
            handling(veh);
            std::wstring known = L"controls the game knows by name (pads 0 1 2):";   // asked for 0, so nothing is pressed
            for (const char* c : kControls) {
                std::string pads;
                for (uint64_t pad = 0; pad < 3; ++pad) {
                    const uint64_t* r2 = n.has(kSetControlNext) ? n.run(kSetControlNext, {pad, wb::parts::joaat(c), 0}) : nullptr;
                    if (r2 && (r2[0] & 0xFF)) pads += static_cast<char>('0' + pad);
                }
                if (!pads.empty()) known += fmt(L" %hs(%hs)", c, pads.c_str());
            }
            note(known);
            to(kStill);
        } else if (now - r.stepAt > kLimitS[kFind] * 1000ull) finish(L"the car's object or engine couldn't be read.");
        return;
    }
    if (g_playerGbPub.load() != r.gearbox && car.carOk && car.engineOk) {
        note(L"the game moved the car's parts.");
        if (!collect()) { finish(L"its new parts couldn't be read."); return; }
    }
    const float body = floatNative(n, 0x81CC3E91BDEEC47Aull, veh);
    // The steps.
    auto held = [&](bool ok, uint64_t ms) { if (!ok) r.okSince = 0; else if (!r.okSince) r.okSince = now; return ok && now - r.okSince >= ms; };
    bool next = now - r.stepAt > kLimitS[r.step] * 1000ull;
    if (next) note(L"that step took too long: going on.");
    switch (r.step) {
        case kStill: next = held(std::fabs(speed) < 0.2, 3000) || next; break;
        case kBurnout: {
            double spin = 0;   // the fastest wheel over the ground (rad/s, 3 is 1 m/s)
            if (g_tyres.live) for (int w = 0; w < 4; ++w) spin = std::max(spin, std::fabs(g_tyres.latest.spin[w]) - std::fabs(g_tyres.latest.road[w]));
            if (spin > 15.0 && std::fabs(speed) < 10.0) r.progress += dt;
            next = r.progress > 10.0 || next;
            break;
        }
        case kCrash:
            if (r.bodyWas < 0) r.bodyWas = body;
            next = held(body >= 0 && r.bodyWas - body > 0.02 * std::max(1.0f, r.bodyWas), 2500) || next;
            break;
        case kPark: next = held(std::fabs(speed) < 0.1 && car.carOk && car.car.throttle < 0.02 && car.car.brake < 0.02 && std::fabs(car.car.steer) < 0.03, 2000) || next; break;
        case kInputs: case kRolling: {
            const int was = r.step;
            if (next) {   // no quiet moment in all that time
                if (was == kRolling) to(kCrash);
                else { r.name = kParkedNames; r.nameAt = 0; to(kRolling); }
            } else inputs(n, now, speed);
            if (r.step == kDone) return;
            next = false;
            break;
        }
        default: break;
    }
    // A sample, ten times a second.
    if (now - r.sampleAt >= 100) {
        r.sampleAt = now;
        std::vector<float> s = {float(r.step), float(speed), float(car.car.throttle), float(car.car.brake), float(car.car.steer), car.car.handbrake ? 1.f : 0.f,
                                float(car.car.wheelDeg), float(car.engine.speed), float(car.engine.torque), float(car.engine.boost), float(car.engine.nitroPower),
                                float(car.engine.temperature), body, floatNative(n, 0xBC4DDF7E6F240053ull, veh), floatNative(n, 0x92AF6741E1A564CAull, veh)};
        for (int w = 0; w < 4; ++w) s.push_back(g_tyres.live ? float(g_tyres.latest.spin[w]) : 0.f);
        for (int w = 0; w < 4; ++w) s.push_back(g_tyres.live ? float(g_tyres.latest.road[w]) : 0.f);
        s.push_back(n.has(0x03F9F3B7C0AFD657ull) && n.flag(0x03F9F3B7C0AFD657ull, veh) ? 1.f : 0.f);   // in a burnout
        s.push_back((r.step == kInputs || r.step == kRolling) && r.nameAt ? float(r.name) : -1.f);   // the name asked for
        for (const char* c : kControls) {
            const uint64_t* v = n.has(kControlNormal) ? n.run(kControlNormal, {0, wb::parts::joaat(c)}) : nullptr;
            float x = 0;
            if (v) std::memcpy(&x, v, 4);
            s.push_back(std::isfinite(x) ? x : 0.f);
        }
        r.rec.sample(g_link.mem, static_cast<uint32_t>(now - r.startAt), s);
        ++r.samples;
    }
    if (r.rec.out.size() > (1u << 20) || now - r.flushAt > 2000) flush();
    if (next) to(r.step + 1);
    else if (now - r.startAt > 720000) finish(L"twelve minutes are up.");
}

// The line on screen.
void draw() {
    const Run& r = run;
    if (r.step == kOff || !g_ui.ok || g_menuOpen || g_hudBlocked.load()) return;
    char line[160];
    const double left = r.step == kBurnout ? std::max(0.0, 10.0 - r.progress) : 0.0;
    const GameCar& car = g_gameCar;
    const char* hint = r.step < kPark || r.step >= kCrash || !car.carOk ? "" :
                       r.step != kRolling && std::fabs(g_speedMs.load()) > 0.3f ? "   (STOP)" :
                       !r.nameAt && std::fabs(car.car.steer) > (r.step == kRolling ? 0.3 : 0.03) ? "   (WHEEL STRAIGHT)" :
                       !r.nameAt && r.step != kRolling && (car.car.throttle > 0.02 || car.car.brake > 0.02) ? "   (OFF THE PEDALS)" : "";
    if (left > 0) std::snprintf(line, sizeof(line), "%s   %.0f s", kPrompt[r.step], left);
    else if (*hint) std::snprintf(line, sizeof(line), "%s%s", kPrompt[r.step], hint);
    else std::snprintf(line, sizeof(line), "%s", kPrompt[r.step]);
    g_ui.rect(0.5f - 0.24f, 0.075f, 0.48f, 0.046f, 0x0E1116D8);
    g_ui.text(line, 0.5f, 0.086f, 0.022f, r.step == kDone ? 0x6CE38AFF : 0xFFD54AFF, 1);
}
}  // namespace carresearch
