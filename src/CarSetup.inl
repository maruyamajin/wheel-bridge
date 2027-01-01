// Car setup in the game: your own car's values through ViceHook, only for this one
// car, and back to stock when it is switched off, when you take another car and
// before Wheel Bridge unloads. Script thread.
namespace carsetup {

struct State {
    Entity car;
    wb::setup::Stock stock;
    double set[5]{};                              // what the car has now, as last written
    double ratio[wb::setup::kMaxGears + 1]{};
    bool touched = false;                         // something of ours is on the car
    bool refused[6]{};                            // ViceHook said no: not tried again in this car
} s;

using Get = BOOL (*)(Entity, uint32_t, float*);
using Set = BOOL (*)(Entity, uint32_t, float);
Get g_get = nullptr;                              // (the tests put their own here)
Set g_set = nullptr;
Get getter() { static const auto f = proc<Get>(GetModuleHandleW(L"ViceHook.dll"), "vehicleHandlingGet"); return g_get ? g_get : f; }
Set setter() { static const auto f = proc<Set>(GetModuleHandleW(L"ViceHook.dll"), "vehicleHandlingSet"); return g_set ? g_set : f; }

void read(const Entity& veh) {
    s = {};
    s.car = veh;
    const auto get = getter();
    if (!get) return;
    float v = 0;
    for (int f = 0; f < 5; ++f) {
        s.stock.have[f] = get(veh, wb::setup::kFields[f], &v) && wb::setup::plausible(f, v);
        s.stock.v[f] = s.set[f] = s.stock.have[f] ? v : 0;
    }
    float count = 0;                              // with reverse, which is number 0
    if (get(veh, wb::setup::kGearCount, &count) && count >= 2 && count <= wb::setup::kMaxGears + 1) {
        s.stock.gears = static_cast<int>(count) - 1;
        for (int g = 1; g <= s.stock.gears; ++g) s.stock.ratio[g] = get(veh, wb::setup::gearField(g), &v) ? v : 0;
        if (!wb::setup::gearsPlausible(s.stock)) s.stock.gears = 0;
        for (int g = 1; g <= s.stock.gears; ++g) s.ratio[g] = s.stock.ratio[g];
    }
}

// Brings the car to these changes. Gears only while it stands (or `now`): a new ratio at speed jolts the engine.
void bring(const double (&change)[wb::setup::kRows], bool gears) {
    const auto set = setter();
    if (!set || !s.car.valid()) return;
    std::wstring said;
    for (int f = 0; f < 5; ++f) {
        if (!s.stock.have[f] || s.refused[f]) continue;
        const double want = wb::setup::target(s.stock, f, change[f]);
        if (std::fabs(want - s.set[f]) < 1e-5) continue;
        if (!set(s.car, wb::setup::kFields[f], static_cast<float>(want))) { s.refused[f] = true; continue; }
        static const wchar_t* const kName[] = {L"brakes", L"brake balance", L"handbrake", L"grip", L"wheelspin"};
        said += fmt(L" %ls %.3f>%.3f", kName[f], s.set[f], want);
        s.set[f] = want;
        s.touched = true;
    }
    if (gears && s.stock.gears && !s.refused[5]) {
        double want[wb::setup::kMaxGears + 1]{};
        wb::setup::gearTargets(s.stock, change, want);
        for (int g = 1; g <= s.stock.gears; ++g) {
            if (std::fabs(want[g] - s.ratio[g]) < 1e-5) continue;
            if (!set(s.car, wb::setup::gearField(g), static_cast<float>(want[g]))) { s.refused[5] = true; break; }
            said += fmt(L" gear %d %.3f>%.3f", g, s.ratio[g], want[g]);
            s.ratio[g] = want[g];
            s.touched = true;
        }
    }
    if (!said.empty()) log(L"Car setup:" + said + L".");
}

// Does the car drive other than it came? (Replays keep this.)
bool changed(const Entity& veh) {
    if (!s.touched || !(veh == s.car)) return false;
    for (int f = 0; f < 5; ++f) if (s.stock.have[f] && std::fabs(s.set[f] - s.stock.v[f]) > 1e-4) return true;
    for (int g = 1; g <= s.stock.gears; ++g) if (std::fabs(s.ratio[g] - s.stock.ratio[g]) > 1e-4) return true;
    return false;
}

void restore() {
    if (!s.touched || !s.car.valid()) return;
    const double none[wb::setup::kRows]{};
    bring(none, true);
    s.touched = false;
    log(L"Car setup: this car is stock again.");
}

// What can't be changed in this car, for the menu's first look at it.
void sayMissing() {
    std::wstring no;
    static const wchar_t* const kName[] = {L"brake strength", L"brake balance", L"handbrake", L"grip", L"wheelspin"};
    for (int f = 0; f < 5; ++f) if (!s.stock.have[f]) no += (no.empty() ? L"" : L", ") + std::wstring(kName[f]);
    if (!s.stock.gears) no += no.empty() ? L"gears" : L", gears";
    log(no.empty() ? fmt(L"Car setup: all of it can be changed in this car (%d gears).", s.stock.gears) : L"Car setup: not in this car: " + no + L".");
}

void tick(const Entity& veh, bool driving, double speed) {
    static const bool online = GetModuleHandleW(L"vimp.asi") != nullptr;      // with other players: everyone's car stays stock
    bool on;
    double change[wb::setup::kRows];
    {
        std::lock_guard<std::mutex> lock(g_cfgLock);
        on = g_cfg.setup.on && !g_modOff.load() && !online;
        std::copy(std::begin(g_cfg.setup.v), std::end(g_cfg.setup.v), change);
    }
    const bool stands = std::fabs(speed) < 0.5;
    if (!on) { if (s.touched && (stands || !driving)) restore(); return; }
    if (!driving || !veh.valid() || g_excludedVehicle) return;                // on foot: the car keeps it
    if (!(veh == s.car)) {
        if (g_ownModel != g_carModel) return;                                 // its own values aren't read yet
        restore();
        read(veh);
        sayMissing();
    }
    bring(change, stands);
}

}  // namespace carsetup

// A gearbox without fixed gears (a CVT) is automatic in any case, unless you chose Manual for the car.
std::atomic<bool> g_cvtCar{false};
void cvtTick(const Entity& veh, bool driving) {
    using Field = BOOL (*)(Entity, const char*, double*);
    static const auto field = proc<Field>(GetModuleHandleW(L"ViceHook.dll"), "gameFieldGet");
    static Entity car;
    if (!driving || !veh.valid()) { car = {}; return; }
    if (veh == car) return;
    car = veh;
    double v = 0;
    const bool cvt = field && field(veh, "vehicle.gearbox.cvt", &v) && v == 1;
    g_cvtCar.store(cvt);
    if (cvt) log(L"Gearbox: this car has no fixed gears (CVT), so it drives as an automatic. Choose Manual under This car gearbox to change that.");
}
