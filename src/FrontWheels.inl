// The car's own four wheel objects, and what the game's hidden steering help does
// to the front ones (HiddenSteer.h). Reads only.
//
// Part 0x32 of a vehicle holds a wheel count at +0x94 and the wheels' addresses
// at +0xA0 (from the game's own wheel lookup; found in three recordings).
namespace frontwheels {
constexpr int kWheelsPart = 0x32;
uint64_t g_part = 0;             // for the recorder
wb::parts::Tables tables;
int g_row = -1;

bool find(uint64_t (&at)[4]) {
    const auto& m = g_link.mem;
    static const auto pattern = proc<void* (*)(const char*, int*)>(GetModuleHandleW(L"ViceHook.dll"), "patternFind");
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
        g_row = r;
        return true;
    }
    return false;
}

#if WB_RESEARCH
// Each car model once: its gearbox, drive, handling and engine data as the game
// holds them, to find what tells a manual car from an automatic one.
// WheelBridge\\research\\cars.txt; nothing leaves this PC.
void writeFacts(uint64_t model, int row, uint64_t engineAt, const wchar_t* file) {
    const auto& m = g_link.mem;
    const auto v = wb::parts::all(m, tables, row);
    std::string out;
    char t[96];
    auto dump = [&](const char* what, uint64_t at, uint64_t size) {
        std::snprintf(t, sizeof(t), "%016llX %s %llX", static_cast<unsigned long long>(model), what, static_cast<unsigned long long>(size));
        out += t;
        for (uint64_t i = 0; i + 8 <= size; i += 8) {
            uint64_t q = 0;
            if (!m.get(at + i, &q, 8)) { out += " ?"; continue; }
            std::snprintf(t, sizeof(t), " %llX", static_cast<unsigned long long>(q)); out += t;
        }
        out += "\n";
    };
    for (int k : {wb::parts::kTransmission, wb::parts::kDrive, wb::parts::kHandling}) {
        if (static_cast<size_t>(k) >= v.size() || !v[k].ok()) continue;
        std::snprintf(t, sizeof(t), "part%02X", k);
        const std::string name = t;
        const uint64_t size = std::min<uint64_t>(v[k].size, 0x800);
        dump(name.c_str(), v[k].at, size);
        for (uint64_t i = 0; i + 8 <= size && i < 0x100; i += 8) {       // what it points at (the shared handling is one of these)
            uint64_t q = 0;
            if (!m.get(v[k].at + i, &q, 8) || !wb::link::plausiblePtr(q)) continue;
            std::snprintf(t, sizeof(t), "%s+%02llX", name.c_str(), static_cast<unsigned long long>(i));
            const std::string to = t;
            dump(to.c_str(), q, 0x600);
        }
    }
    if (engineAt) dump("engine", engineAt, 0x400);
    const std::wstring path = g_dir + L"WheelBridge\\research\\" + file;
    CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
    CreateDirectoryW((g_dir + L"WheelBridge\\research").c_str(), nullptr);
    HANDLE f = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD wrote = 0;
    WriteFile(f, out.data(), static_cast<DWORD>(out.size()), &wrote, nullptr);
    CloseHandle(f);
    log(fmt(L"Car data: model %016llX saved for study (%d KB).", static_cast<unsigned long long>(model), static_cast<int>(out.size() / 1024)));
}
void carFacts(bool driving) {
    static std::vector<uint64_t> done;
    static uint64_t tryAt = 0, model = 0;
    static int tries = 0;
    const uint64_t now = GetTickCount64();
    if (!driving || !g_carModel || !g_gameCar.engineOk || now - tryAt < 2000 || std::find(done.begin(), done.end(), g_carModel) != done.end()) return;
    tryAt = now;
    if (model != g_carModel) { model = g_carModel; tries = 0; }
    uint64_t w[4];
    if (!find(w)) { if (++tries >= 5) done.push_back(g_carModel); return; }
    done.push_back(g_carModel);
    writeFacts(g_carModel, g_row, g_gameCar.engineAt, L"cars.txt");
}

// The other cars around you, each model once, without driving them: the gearbox
// hook sees every running car near you, its registers say where it stands, and
// the game's list of vehicles says which model that is.
void trafficFacts(Natives& n, const Entity& ped) {
    using List = int (*)(int, Entity*, int);
    static auto list = proc<List>(GetModuleHandleW(L"ViceHook.dll"), "worldGetAll");
    static std::vector<uint64_t> done;
    static uint64_t due = 0;
    static bool read = false;
    static int said = 0;
    static std::vector<uint8_t*> skip;
    const uint64_t now = GetTickCount64();
    if (now < due || !list || !g_link.path.valid() || !g_thunkRegs.load() || !n.has(kGetEntityCoords) || !n.has(kGetEntityModel) || g_hudBlocked.load()) return;
    due = now + 1000;
    if (!read) {                                          // the ones saved before
        read = true;
        std::ifstream f(std::filesystem::path(g_dir + L"WheelBridge\\research\\traffic.txt"));
        std::string line;
        while (std::getline(f, line)) {
            const uint64_t k = std::strtoull(line.substr(0, 16).c_str(), nullptr, 16);
            if (k && (done.empty() || done.back() != k)) done.push_back(k);
        }
        said = static_cast<int>(done.size());
        log(fmt(L"Traffic study: %d car models saved so far.", said));
    }
    g_watchOn.store(true);
    if (!tables.ok()) { uint64_t w[4]; if (g_driving.load()) find(w); return; }   // the game's tables: found from your own car first
    WatchedGb seen[32];
    int count = 0;
    while (g_watchLock.test_and_set(std::memory_order_acquire)) {}
    count = g_watchCount;
    std::memcpy(seen, g_watch, sizeof(WatchedGb) * static_cast<size_t>(count));
    g_watchLock.clear(std::memory_order_release);
    Entity cars[128]{};
    const int total = std::min(128, list(1, cars, 128));
    for (int i = 0; i < count; ++i) {
        if (ageMs(now, seen[i].seenAt) > 200) continue;
        float at[3], p[3];
        if (!wb::link::evalPath(g_link.mem, seen[i].regs, g_link.path, at)) continue;
        Entity car{};
        int close = 0;
        for (int k = 0; k < total; ++k)
            if (cars[k].valid() && n.coords(cars[k], p) && wb::link::dist3(at, p) < 1.5f) { car = cars[k]; ++close; }
        if (close != 1) continue;
        uint64_t* const r = n.run(kGetEntityModel, {car.a, car.b});
        const uint64_t model = r ? r[0] : 0;
        if (std::find(skip.begin(), skip.end(), seen[i].gb) != skip.end()) continue;
        if (!model || std::find(done.begin(), done.end(), model) != done.end()) continue;
        const auto rows = wb::parts::rowsOf(g_link.mem, tables, wb::parts::kTransmission, reinterpret_cast<uint64_t>(seen[i].gb) - wb::parts::kGearboxAt);
        int row = -1, good = 0;
        for (int q : rows) {
            const auto v = wb::parts::all(g_link.mem, tables, q);
            if (v.size() > static_cast<size_t>(wb::parts::kHandling) && v[wb::parts::kDrive].ok() && v[wb::parts::kHandling].ok()) { row = q; ++good; }
        }
        if (good != 1) {                                  // an old row too: another car of the same model will do
            if (skip.size() > 200) skip.clear();
            skip.push_back(seen[i].gb);
            return;                                       // (the search is long: one a second)
        }
        done.push_back(model);
        writeFacts(model, row, 0, L"traffic.txt");
        if (static_cast<int>(done.size()) >= said + 5) {
            said = static_cast<int>(done.size());
            char msg[64]; std::snprintf(msg, sizeof(msg), "Traffic study: %d car models", said);
            toast(msg);
        }
        return;                                           // one a second is plenty
    }
    (void)ped;
}
#endif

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
