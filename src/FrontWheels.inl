// The car's own four wheel objects, and what the game's hidden steering help does
// to the front ones (HiddenSteer.h). Reads only.
//
// Part 0x32 of a vehicle holds a wheel count at +0x94 and the wheels' addresses
// at +0xA0 (from the game's own wheel lookup; found in three recordings).
namespace frontwheels {
constexpr int kWheelsPart = 0x32;
uint64_t g_part = 0;             // for the recorder

bool find(uint64_t (&at)[4]) {
    const auto& m = g_link.mem;
    static const auto pattern = proc<void* (*)(const char*, int*)>(GetModuleHandleW(L"ViceHook.dll"), "patternFind");
    static wb::parts::Tables tables;
    static int state = 0;        // 0 not looked, 1 found, 2 not in this game
    uint8_t* const gearbox = g_playerGbPub.load();
    if (state == 2 || !gearbox || !g_gameCar.engineAt) return false;
    if (state == 0) {
        int count = 0;
        void* const getter = pattern ? pattern(wb::parts::kGetterPattern, &count) : nullptr;
        state = getter && count == 1 && wb::parts::readTables(m, reinterpret_cast<uint64_t>(getter), tables) ? 1 : 2;
        if (state == 2) { log(L"Front wheels: the game's part tables weren't found."); return false; }
    }
    const auto rows = wb::parts::rowsOf(m, tables, wb::parts::kTransmission, reinterpret_cast<uint64_t>(gearbox) - wb::parts::kGearboxAt);
    const auto withEngine = wb::parts::rowsOf(m, tables, wb::parts::kDrive, g_gameCar.engineAt - wb::gamecar::kDriveBack);
    for (int r : rows) {
        if (std::find(withEngine.begin(), withEngine.end(), r) == withEngine.end()) continue;
        const auto v = wb::parts::all(m, tables, r);
        if (v.size() <= static_cast<size_t>(kWheelsPart) || !v[kWheelsPart].ok()) continue;
        uint32_t count = 0;
        if (!m.get(v[kWheelsPart].at + 0x94, &count, 4) || count != 4 || !m.get(v[kWheelsPart].at + 0xA0, at, sizeof(at))) continue;
        float probe = 0;
        bool all = true;
        for (uint64_t w : at) all = all && wb::link::plausiblePtr(w) && m.get(w + wb::hidden::kWheelAngle, &probe, 4) && std::isfinite(probe) && std::fabs(probe) < 1.6f;
        if (!all) continue;
        g_part = v[kWheelsPart].at;
        return true;
    }
    return false;
}

void tick(bool driving, double speed) {
    static uint64_t wheel[4]{}, tryAt = 0, logAt = 0;
    static uint8_t* gearbox = nullptr;
    static bool have = false, said = false;
    static int misses = 0;
    static wb::hidden::Check check;
    static double most = 0;
    if (!driving || g_cfg.undoHelp <= 0) { have = false; misses = 0; check = {}; said = false; return; }
    const uint64_t now = GetTickCount64();
    const GameCar& car = g_gameCar;
    if (!car.carOk || !car.engineOk || misses >= 5) return;
    if (!have || g_playerGbPub.load() != gearbox) {
        if (now - tryAt < 1500 || std::fabs(speed) < 1) return;
        tryAt = now;
        have = find(wheel);
        gearbox = g_playerGbPub.load();
        if (!have) { if (++misses == 5) log(L"Undo the steering help: this car's wheels weren't found; off."); return; }
        misses = 0;
    }
    float a = 0, b = 0;
    if (!g_link.mem.get(wheel[0] + wb::hidden::kWheelAngle, &a, 4) || !g_link.mem.get(wheel[1] + wb::hidden::kWheelAngle, &b, 4) ||
        !std::isfinite(a) || !std::isfinite(b) || std::fabs(a) > 1.4f || std::fabs(b) > 1.4f) { have = false; return; }
    const double wheels = (a + b) * 0.5 * 57.29578, asked = car.car.wheelDeg;      // both + right
    const CamMotion m = g_camMotion;
    const double slide = m.vForward > 2 ? std::atan2(m.vRight, m.vForward) * 57.29578 : 0.0;
    check.see(asked, wheels, slide, speed);
    if (check.refused()) { misses = 5; log(fmt(L"Undo the steering help: what was read doesn't look like the front wheels (%d good, %d bad); off.", check.good, check.bad)); return; }
    if (!check.trusted()) return;
    if (!said) { said = true; log(L"Undo the steering help: reading this car's front wheels."); }
    g_helpCar.store(static_cast<float>(asked));
    g_helpWheels.store(static_cast<float>(wheels));
    g_helpAt.store(now);
    g_helpSeq.fetch_add(1);
    most = std::max(most, std::fabs(asked - wheels));
    if (now - logAt > 10000) {
        logAt = now;
        log(fmt(L"Undo the steering help: asked %.1f deg, the wheels turn %.1f (slide %.0f); adding %.2f; most taken away %.1f deg.",
                asked, wheels, slide, double(g_helpAdd.load()), most));
        most = 0;
    }
}
}  // namespace frontwheels
