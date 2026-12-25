// Does the game turn the front wheels more than it says (research builds only)?
// Records the four wheel objects next to the car's own steering for a few minutes
// of driving, by itself, once a session: WheelBridge\research\steer-*.bin (the
// format of VehicleParts.h). Reads only.
//
// The wheels: part 0x32 of a vehicle holds a count at +0x94 and the four
// addresses at +0xA0 (from the code of the game's own wheel lookup, and found in
// both parts recordings of 2026-12-23).
namespace steerstudy {
using wb::parts::Recorder;
constexpr int kWheelsPart = 0x32;
constexpr double kSeconds = 180;
struct Run {
    int state = 0;                 // 0 waiting, 1 recording, 2 done
    int tries = 0;
    FILE* f = nullptr;
    Recorder rec;
    uint8_t* gearbox = nullptr;
    uint64_t startAt = 0, tryAt = 0, sampleAt = 0, flushAt = 0, bytes = 0;
    double seconds = 0, slide = 0;
    int samples = 0;
    std::wstring path;
} run;
void flush() {
    if (!run.f || run.rec.out.empty()) return;
    std::fwrite(run.rec.out.data(), 1, run.rec.out.size(), run.f);
    std::fflush(run.f);
    run.bytes += run.rec.out.size();
    run.rec.out.clear();
    run.flushAt = GetTickCount64();
}
bool wheels() {
    const auto& m = g_link.mem;
    static const auto find = proc<void* (*)(const char*, int*)>(GetModuleHandleW(L"ViceHook.dll"), "patternFind");
    static wb::parts::Tables tables;
    static bool have = false;
    if (!have) {
        int count = 0;
        void* const getter = find ? find(wb::parts::kGetterPattern, &count) : nullptr;
        have = getter && count == 1 && wb::parts::readTables(m, reinterpret_cast<uint64_t>(getter), tables);
        if (!have) { log(L"Steering study: the game's part tables weren't found."); return false; }
    }
    run.gearbox = g_playerGbPub.load();
    auto rows = wb::parts::rowsOf(m, tables, wb::parts::kTransmission, reinterpret_cast<uint64_t>(run.gearbox) - wb::parts::kGearboxAt);
    const auto withEngine = wb::parts::rowsOf(m, tables, wb::parts::kDrive, g_gameCar.engineAt - wb::gamecar::kDriveBack);
    for (int r : rows) {
        if (std::find(withEngine.begin(), withEngine.end(), r) == withEngine.end()) continue;
        const auto v = wb::parts::all(m, tables, r);
        if (v.size() <= static_cast<size_t>(kWheelsPart) || !v[kWheelsPart].ok()) continue;
        uint32_t count = 0;
        uint64_t at[4]{};
        uint8_t probe[0x1000];
        if (!m.get(v[kWheelsPart].at + 0x94, &count, 4) || count != 4 || !m.get(v[kWheelsPart].at + 0xA0, at, sizeof(at))) continue;
        std::vector<Recorder::Block> blocks;
        for (int w = 0; w < 4; ++w) {
            if (!wb::link::plausiblePtr(at[w]) || !m.get(at[w], probe, sizeof(probe))) break;
            blocks.push_back({5, w, at[w], 0x1400});
        }
        if (blocks.size() != 4) continue;
        blocks.push_back({2, 0, g_gameCar.object - 0x200, 0x1400});
        blocks.push_back({1, kWheelsPart, v[kWheelsPart].at, 0x400});
        run.rec.setBlocks(blocks);
        return true;
    }
    log(fmt(L"Steering study: this car's wheels weren't found (%d rows).", static_cast<int>(rows.size())));
    return false;
}
void finish(const wchar_t* why) {
    flush();
    if (run.f) std::fclose(run.f);
    run.f = nullptr;
    run.state = 2;
    log(fmt(L"Steering study: %ls Saved %ls (%d samples, %.0f s driven, %.0f s sliding, %llu KB).", why, run.path.c_str(), run.samples,
            run.seconds, run.slide, static_cast<unsigned long long>(run.bytes / 1024)));
    toast("Steering recording saved. Tell Claude: check");
}
void tick(Natives& n, const Entity& veh, bool driving, double speed) {
    Run& r = run;
    const uint64_t now = GetTickCount64();
    if (r.state == 2) return;
    if (!driving) { if (r.state == 1 && r.seconds > 60) finish(L"left the car."); return; }
    const GameCar& car = g_gameCar;
    if (!car.carOk || !car.engineOk || !g_playerGbPub.load()) return;
    if (r.state == 0 || g_playerGbPub.load() != r.gearbox) {
        if (std::fabs(speed) < 5 || now - r.tryAt < 3000) return;
        r.tryAt = now;
        if (r.state == 0) r.rec.start();
        if (!wheels()) { if (++r.tries >= 5) { r.state = 2; log(L"Steering study: given up for this session."); } return; }
        if (r.state == 0) {
            CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
            CreateDirectoryW((g_dir + L"WheelBridge\\research").c_str(), nullptr);
            SYSTEMTIME st;
            GetLocalTime(&st);
            r.path = g_dir + fmt(L"WheelBridge\\research\\steer-%04d%02d%02d-%02d%02d%02d.bin", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
            r.f = _wfopen(r.path.c_str(), L"wb");
            if (!r.f) { r.state = 2; log(L"Steering study: could not create " + r.path + L"."); return; }
            r.state = 1;
            r.startAt = now;
            log(L"Steering study: recording the front wheels.");
            toast("Recording the front wheels: drive 3 minutes, with some slides");
        }
        r.rec.note(static_cast<uint32_t>(now - r.startAt), utf8(fmt(L"car %016llX, %.0f kg", static_cast<unsigned long long>(g_carModel), double(g_carKg.load()))).c_str());
    }
    if (now - r.sampleAt < 30 || std::fabs(speed) < 3) return;
    const double dt = std::min(0.1, (now - r.sampleAt) / 1000.0);
    r.sampleAt = now;
    float lx = 0, ly = 0, lz = 0;
    if (!n.dynamics || !n.localVelocity(veh, lx, ly, lz)) return;
    std::vector<float> sig = {float(speed), lx, ly, float(g_camMotion.yawLeft), float(car.car.steer), float(car.car.wheelDeg), float(car.car.throttle), float(car.car.brake),
                              car.car.handbrake ? 1.f : 0.f, wb::probe::g_wheelDeg.load(), g_wheelPaused.load() ? 1.f : 0.f};
    for (int w = 0; w < 4; ++w) sig.push_back(g_tyres.live ? float(g_tyres.latest.lat[w]) : 0.f);
    for (int w = 0; w < 4; ++w) sig.push_back(g_tyres.live ? float(g_tyres.latest.load[w]) : 0.f);
    r.rec.sample(g_link.mem, static_cast<uint32_t>(now - r.startAt), sig);
    ++r.samples;
    r.seconds += dt;
    if (std::fabs(lx) > 0.12 * std::fabs(ly) && ly > 5) r.slide += dt;
    if (r.rec.out.size() > (1u << 20) || now - r.flushAt > 3000) flush();
    if (r.bytes > 150ull << 20) finish(L"the file is full.");
    else if (r.seconds > kSeconds * 2 || (r.seconds > kSeconds && r.slide > 15)) finish(L"enough.");
}
}  // namespace steerstudy
