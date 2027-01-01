// Everything made from the car's own engine readings (gameCarTick): the fuel
// gauge and warning lights, the torque curve with the shift point it gives, the
// trip computer, how hard the engine works (for the wheel) and the turbo sounds.
// Script thread, except turboThread.

struct EngineDash {
    Entity car{};
    uint64_t at = 0;
    // For the speedometer: the last good reading in this car stands.
    bool fuelKnown = false, hot = false;
    uint64_t fuelAt = 0, engineAt = 0, gearAt = 0;   // last good readings
    double fuel = 0, tank = 0, shown = 1;        // litres; shown: 0..1, eased
    // The torque curve and the gears.
    wb::TorqueCurve curve;
    std::wstring key;                            // [Learned] TorqueCurve.<model>.<rated>
    std::string saved;
    bool turbo = false;                          // the curve is one on full boost
    double rated = 0, redline = 0;
    int gears = 0;                               // forward
    double ratio[13] = {}, best[13] = {};        // by gear, 1..gears
    uint64_t gearsAt = 0, bestAt = 0, savedAt = 0;
    bool loggedShift = false, loggedPoints = false;
    wb::shifts::Points points;                   // the speeds the game's own automatic shifts at
    int gearWas = -1, autoSaid = 0;
    double revsWas = 0, rate = 0, readAt = 0;
} g_dash;                                        // script thread
wb::TripComputer g_trip;                         // script thread
bool g_tripLoaded = false;

constexpr double kFuelLow = 0.12;                // of the tank

void saveTrip() {
    static std::string last;
    const std::string s = g_trip.save();
    if (!g_tripLoaded || s == last) return;
    last = s;
    iniWrite(L"Learned", L"Trip", std::wstring(s.begin(), s.end()).c_str(), iniFile().c_str());
}
void saveCurve() {
    EngineDash& d = g_dash;
    if (d.key.empty() || (!d.curve.learned() && !d.turbo)) return;
    const std::string s = (d.turbo ? "T " : "N ") + d.curve.save();
    if (s == d.saved) return;
    d.saved = s;
    iniWrite(L"Learned", d.key.c_str(), std::wstring(s.begin(), s.end()).c_str(), iniFile().c_str());
}
void saveEngineDash() { saveCurve(); saveTrip(); }

// The gear ratios of this car as ViceHook gives them (0.29.2 or newer), first gear first.
void readGears(const Entity& veh) {
    using Read = BOOL (*)(Entity, uint32_t, float*);
    static const auto read = proc<Read>(GetModuleHandleW(L"ViceHook.dll"), "vehicleHandlingGet");
    EngineDash& d = g_dash;
    d.gears = 0;
    float count = 0;                             // with reverse, which is number 0
    if (!read || !read(veh, 0xF74439D3u, &count) || !(count >= 3 && count <= 13)) return;
    const int n = static_cast<int>(count) - 1;
    for (int g = 1; g <= n; ++g) {
        float v = 0;
        if (!read(veh, 0x1A356EF1u + static_cast<uint32_t>(g), &v) || !(v > 0.05f && v < 100.0f)) return;
        if (g > 1 && !(v < d.ratio[g - 1])) return;       // each gear longer than the last, or it isn't understood
        d.ratio[g] = v;
    }
    d.gears = n;
}

// Where the game's own automatic shifts, from the gearbox part your car holds.
void readShiftPoints() {
    EngineDash& d = g_dash;
    d.points = {};
    const auto& m = g_link.mem;
    const uint64_t gb = reinterpret_cast<uint64_t>(g_playerGbPub.load());
    if (!gb || !g_link.readsOk) return;
    const uint64_t part = gb - wb::parts::kGearboxAt;
    uint64_t ratios = 0, ups = 0, downs = 0;
    uint32_t count = 0, upCount = 0;
    using namespace wb::shifts;
    if (!m.get(part + kRatiosAt, &ratios, 8) || !m.get(part + kCountAt, &count, 4) || !m.get(part + kUpAt, &ups, 8) ||
        !m.get(part + kUpCountAt, &upCount, 4) || !m.get(part + kDownAt, &downs, 8)) return;
    if (count < 3 || count > static_cast<uint32_t>(kMost) || !wb::link::plausiblePtr(ratios) || !wb::link::plausiblePtr(ups) || !wb::link::plausiblePtr(downs)) return;
    float r[kMost] = {}, u[kMost] = {}, w[kMost] = {};
    if (!m.get(ratios, r, 4 * count) || !m.get(ups, u, 4 * count) || !m.get(downs, w, 4 * count)) return;
    d.points = read(count, upCount, r, u, w, g_gameCar.redline);
    if (d.points.gears && !d.loggedPoints) {
        d.loggedPoints = true;
        const double rpm = g_gameCar.redline * 9.5493;
        std::wstring s = L"Shift points: the game's automatic shifts at, in rpm:";
        for (int g = 1; g < d.points.gears; ++g) s += fmt(L" %d>%d %.0f (back at %.0f)", g, g + 1, d.points.up[g] * rpm, d.points.down[g] * rpm);
        log(s + fmt(L"; redline %.0f.", rpm));
    }
}

void engineDashTick(const Entity& veh, bool driving, double speed) {
    EngineDash& d = g_dash;
    const GameCar& g = g_gameCar;
    const uint64_t now = GetTickCount64();
    const double t = hudSeconds();
    if (!g_tripLoaded) {
        const std::wstring v = iniString(L"Learned", L"Trip", L"");
        g_trip.load(utf8(v));
        g_tripLoaded = true;
    }
    if (!driving || !veh.valid()) {
        if (d.car.valid()) saveEngineDash();
        d = {};
        g_trip.newCar();
        g_autoShift.store(0);
        g_engineLoadAt.store(0);
        g_turboAt.store(0);
        g_engineHeard.at.store(0);
        return;
    }
    if (!(veh == d.car)) {
        if (d.car.valid()) saveEngineDash();
        d = {};
        d.car = veh;
        g_trip.newCar();
        g_autoShift.store(0);
    }
    const double dt = d.readAt > 0 ? t - d.readAt : 0.0;
    d.readAt = t;

    if (g.tanksOk && g.tanks.tank > 0) { d.fuelKnown = true; d.fuelAt = now; d.fuel = g.tanks.fuel; d.tank = g.tanks.tank; }
    else if (now - d.fuelAt > 2000) d.fuelKnown = false;      // a short gap is bridged, then the gauge goes
    if (!g.engineOk && now - d.engineAt > 2000) d.hot = false;
    if (g.engineOk) {
        d.engineAt = now;
        const double limit = g_cfg.hud.overheatAt;
        d.hot = g.engine.temperature >= limit - (d.hot ? 5.0 : 0.0);
    }
    if (!replaylink::on.load()) g_trip.step(dt, speed, g.tanksOk && g.tanks.tank > 0 ? g.tanks.fuel : -1.0);

    // The learned shift point is for the gear it was worked out in: kept through
    // a gear change, gone in reverse, longer in neutral or without readings
    // (the light then uses Shift light at).
    if (g.engineOk && g.named && g.gearNamed && g.gear >= 1) d.gearAt = now;
    else if ((g.gearNamed && g.gear == 0) || now - d.gearAt > 600) g_autoShift.store(0);
    if (!g.engineOk || !g.named) return;         // the wheel and the sounds notice the readings are old
    const auto& e = g.engine;
    // Which curve: the model and its engine, so a tuned one learns its own.
    if (d.key.empty() && g_carModel) {
        d.key = fmt(L"TorqueCurve.%016llX.%.0f", static_cast<unsigned long long>(g_carModel), e.ratedTorque);
        d.rated = e.ratedTorque; d.redline = g.redline;
        d.saved = utf8(iniString(L"Learned", d.key.c_str(), L""));
        if (d.saved.size() > 2 && d.curve.load(d.saved.substr(2)) && d.saved[0] == 'T') {
            d.turbo = true;
            g_gameCar.turbo.remember();          // so its boost gauge and sounds are there from the start
            g_gameCar.loggedTurbo = true;
        }
    } else if (!d.key.empty() && std::fabs(e.ratedTorque - d.rated) > 1.0) {   // tuned while you sat in it
        saveCurve();
        d.key.clear(); d.saved.clear(); d.curve.reset(); d.turbo = false; d.loggedShift = false;
        std::fill(std::begin(d.best), std::end(d.best), 0.0);
        return;
    }
    if (g.turbo.fitted() && !d.turbo) { d.turbo = true; d.curve.reset(); saveCurve(); }     // until now it was taken off boost too; known from now on, also next time
    const double revs = g.redline > 1 ? e.speed / g.redline : 0.0;
    if (!d.key.empty() && e.throttle > 0.97 && e.torque > 0 && !e.nitro() && e.revLimit < 1.01 && (!d.turbo || e.boost > 0.95) && revs < 1.0)
        d.curve.add(revs, e.torque / e.ratedTorque);

    // The shift light's point in this gear.
    if (!d.gearsAt || now - d.gearsAt > 5000) { d.gearsAt = now; readGears(veh); readShiftPoints(); }
    // Do those numbers hold? The game's own automatic at full throttle says so.
    if (g.gearNamed && g.gear != d.gearWas) {
        if (d.points.gears && !g_manualActive.load() && e.throttle > 0.95 && d.gearWas >= 1 && g.gear == d.gearWas + 1 && d.autoSaid < 12) {
            ++d.autoSaid;
            log(fmt(L"Shift points: the automatic went %d>%d at %.0f rpm; its number is %.0f.", d.gearWas, g.gear,
                    std::max(d.revsWas, revs) * g.redline * 9.5493, d.points.up[d.gearWas] * g.redline * 9.5493));
        }
        d.gearWas = g.gear;
    }
    if (now - d.bestAt > 1000) {
        d.bestAt = now;
        for (int k = 1; k <= d.gears; ++k)       // in top gear: a warning at the end of the revs
        {
            d.best[k] = k < d.gears ? wb::bestUpshift(d.curve, d.ratio[k + 1] / d.ratio[k]) : wb::kLastShift;
            if (d.best[k] <= 0 && d.points.gears == d.gears) d.best[k] = d.points.light(k);   // not learned yet: where the game itself would shift
        }
        if (!d.loggedShift && d.gears > 1 && d.curve.learned() >= 8 && d.best[1] > 0 && d.best[d.gears - 1] > 0) {
            d.loggedShift = true;
            std::wstring s = L"Shift light: this car's best upshifts, in rpm:";
            for (int k = 1; k < d.gears; ++k) s += fmt(L" %d>%d %.0f", k, k + 1, d.best[k] * g.redline * 9.5493);
            log(s + fmt(L" (redline %.0f; power is highest at %.0f).", g.redline * 9.5493, d.curve.peakPowerAt() * g.redline * 9.5493));
        }
    }
    if (dt > 0.001 && dt < 0.2) d.rate += ((revs - d.revsWas) / dt - d.rate) * (1 - std::exp(-dt / 0.1));
    d.revsWas = revs;
    if (g.gearNamed && g.gear >= 1 && d.gears > 1) g_autoShift.store(g.gear <= d.gears ? static_cast<float>(100.0 * wb::shiftLightAt(d.best[g.gear], d.rate)) : 0.0f);

    if (now - d.savedAt > 20000) { if (d.savedAt) saveEngineDash(); d.savedAt = now; }

    g_engineLoad.store(static_cast<float>(e.torque / e.ratedTorque));
    g_engineLoadAt.store(now);

    // Your own pedal: the car's input, which the rev limiter leaves alone. A
    // short gap in its readings is bridged.
    static wb::BlowOff blow;
    static wb::HeldBoost hold;
    static double pedal = 0; static uint64_t pedalAt = 0;
    if (g.carOk) { pedal = g.car.throttle; pedalAt = now; }
    else if (now - pedalAt > 500) pedal = e.throttle;
    const double boost = hold.step(std::clamp(dt, 0.0, 0.2), pedal, e.throttle, e.boost, revs, g.gearNamed ? g.gear : -1);
    const bool heard = g.turbo.fitted() && !g_hudBlocked.load() && !g_menuOpen && !g_phoneUp.load();
    if (const double s = blow.step(std::clamp(dt, 0.0, 0.2), hold.letGo() ? 0.0 : e.throttle, boost); s > 0 && heard) {
        g_turboBlow.store(static_cast<float>(s));
        if (g_cfg.feelLog) log(fmt(L"Turbo: blow-off %.2f.", s));
    }
    g_turboBoost.store(static_cast<float>(boost));
    g_turboRevs.store(static_cast<float>(revs));
    if (heard) g_turboAt.store(now);

    // Our own engine sound. (An electric car has no idle, and nothing to hear.)
    auto& h = g_engineHeard;
    h.redline.store(static_cast<float>(g.redline)); h.revs.store(static_cast<float>(e.speed));
    h.throttle.store(static_cast<float>(std::clamp(double(e.throttle), 0.0, 1.0)));
    h.load.store(static_cast<float>(e.ratedTorque > 1 ? std::clamp(e.torque / e.ratedTorque, 0.0, 1.0) : 0.0));
    const int want = static_cast<int>(std::lround(g_cfg.engineKind));
    h.kind.store(want ? want : static_cast<int>(wb::engine::choose(g.redline * 9.5493, e.ratedTorque)));
    h.inside.store(g_heardInside);
    if (g.idle > 30 && !g_hudBlocked.load() && !g_phoneUp.load()) h.at.store(now);
}

// "Reset trip" in the menu.
void resetTrip() { g_trip.reset(); g_tripLoaded = true; saveTrip(); toast("Trip counter reset"); }

// For skins (hudValue): true when `v` is one of these.
bool engineDashValue(const std::string& v, bool demo, double& out) {
    const EngineDash& d = g_dash;
    if (v == "fuel_on") out = g_cfg.hud.fuelGauge && (demo || d.fuelKnown) ? 1 : 0;
    else if (v == "fuel_level") out = demo ? 0.62 : d.shown;
    else if (v == "fuel_low") out = g_cfg.hud.fuelGauge && !demo && d.fuelKnown && d.tank > 0 && d.fuel / d.tank < kFuelLow ? 1 : 0;
    else if (v == "fuel_litres") out = demo ? 31 : d.fuel;
    else if (v == "overheat") out = !demo && d.hot && (GetTickCount64() / 400) % 2 == 0 ? 1 : 0;
    else if (v == "engine_temp") out = demo ? 88 : g_gameCar.engine.temperature;
    else if (v == "boost") out = demo || !g_gameCar.turbo.fitted() ? 0 : g_gameCar.engine.boost;
    else return false;
    return true;
}
// Once per drawn frame: the gauge glides to a new reading (filling up, another car).
void easeFuel(double dt) {
    EngineDash& d = g_dash;
    const double want = d.tank > 0 ? std::clamp(d.fuel / d.tank, 0.0, 1.0) : 1.0;
    d.shown += (want - d.shown) * (dt > 0 ? 1.0 - std::exp(-std::min(dt, 0.1) / 0.4) : 1.0);
}

// Telemetry: the trip computer (100 x 100 units).
template <class Text> void drawTrip(Text T) {
    const bool mi = g_cfg.hud.mph;
    const double per = mi ? wb::kKmPerMile : 1.0;
    char b[40];
    T("TRIP", 50, 4, 11);
    std::snprintf(b, sizeof(b), g_trip.km / per < 100 ? "%.2f" : "%.1f", g_trip.km / per);
    T(b, 42, 17, 23);
    T(mi ? "MI" : "KM", 85, 26, 11);
    const long m = std::lround(g_trip.seconds / 60.0);
    std::snprintf(b, sizeof(b), "%ld:%02ld   %.0f %s", m / 60, m % 60, g_trip.averageKmh() / per, mi ? "MPH" : "KM/H");
    T(b, 50, 45, 11);
    const double use = g_trip.per100km();
    if (use < 0) std::snprintf(b, sizeof(b), "FUEL -");
    else if (mi) std::snprintf(b, sizeof(b), "%.1f MPG", wb::milesPerGallon(use));
    else std::snprintf(b, sizeof(b), "%.0f L/100 KM", use);
    T(b, 50, 61, 11);
    const double range = g_trip.rangeKm();
    if (range < 0) std::snprintf(b, sizeof(b), "RANGE -");
    else std::snprintf(b, sizeof(b), "RANGE %.0f %s", range / per, mi ? "MI" : "KM");
    T(b, 50, 78, 11);
}

// Telemetry: the dyno sheet (180 x 100 units): torque and power as they were
// measured on this car, over its revs, and where the engine is now.
template <class Rect, class Text> void drawDyno(Rect R, Text T, uint32_t accent) {
    const EngineDash& d = g_dash;
    const wb::TorqueCurve& c = d.curve;
    char b[64];
    const double rpm = d.redline * 9.5493, atNm = c.peakTorqueAt(), atHp = c.peakPowerAt();
    if (c.learned() < 3 || rpm < 1) {
        T("DYNO", 90, 4, 11);
        T(g_gameCar.engineOk ? "FULL THROTTLE THROUGH THE REVS" : "-", 90, 46, 9);
        return;
    }
    const double nm = c.at(atNm) * d.rated, hp = c.at(atHp) * d.rated * atHp * d.redline / 745.7;
    // A peak counts once the curve comes down on both sides of it, or was driven to the end.
    auto put = [&](const char* unit, double value, double where, float x) {
        const bool sure = c.learned() >= 8 && c.at(where - 0.04) > 0 && (c.at(where + 0.04) > 0 || where > 0.94);
        if (sure) std::snprintf(b, sizeof(b), "%.0f %s @ %.0f", value, unit, std::round(where * rpm / 100) * 100);
        else std::snprintf(b, sizeof(b), "%.0f %s SO FAR", value, unit);
        T(b, x, 5, 10);
    };
    put("HP", hp, atHp, 47);
    put("NM", nm, atNm, 134);
    const float x0 = 8, w = 164, y0 = 86, h = 62;
    for (int k = 1; k <= 4; ++k) R(x0, y0 - h * k / 4, w, 0.4f, 0x3A4050FF);
    for (int k = 0; k <= static_cast<int>(rpm / 1000); ++k) R(x0 + static_cast<float>(k * 1000 / rpm) * w, y0, 0.6f, 3, 0x5A6070FF);
    R(x0, y0, w, 0.6f, 0x5A6070FF);
    auto line = [&](auto value, double top, uint32_t colour) {
        float was = -1;
        for (int k = 0; k <= 82; ++k) {
            const double x = k / 82.0, v = c.at(x);
            if (v < 0) { was = -1; continue; }
            const float y = y0 - h * static_cast<float>(value(v, x) / top);
            const float a = was < 0 ? y : std::min(y, was), z = was < 0 ? y : std::max(y, was);
            R(x0 + static_cast<float>(x) * w - 1, a - 0.7f, 2.05f, z - a + 1.4f, colour);
            was = y;
        }
    };
    line([](double v, double) { return v; }, c.at(atNm) * 1.05, 0xE8ECF2FF);
    line([](double v, double x) { return v * x; }, c.at(atHp) * atHp * 1.05, accent);
    if (g_gameCar.engineOk) R(x0 + static_cast<float>(std::clamp(d.revsWas, 0.0, 1.0)) * w - 0.4f, y0 - h, 0.8f, h, 0xFFFFFF90);
    std::snprintf(b, sizeof(b), "%.0f", rpm);
    T(b, 166, 90, 7);
}

// ---------------------------------------------------------------------------
// The turbo sounds' own thread: it only exists while they're turned on, and
// only has the sound device open while there is something to hear.
HANDLE g_turboThread = nullptr;                  // wheel thread
std::atomic<bool> g_turboStop{false};

struct WaveOut {
    static constexpr int kBuffers = 6, kSamples = 512;   // 70 ms at 44.1 kHz: rides out a busy moment in the game
    HMODULE dll{};
    decltype(&waveOutOpen) open_{}; decltype(&waveOutClose) close_{}; decltype(&waveOutReset) reset_{}; decltype(&waveOutWrite) write_{};
    decltype(&waveOutPrepareHeader) prepare_{}; decltype(&waveOutUnprepareHeader) unprepare_{};
    HWAVEOUT dev{};
    HANDLE ready{};
    WAVEHDR head[kBuffers]{};
    int16_t data[kBuffers][kSamples * 2]{};
    bool load() {
        if (dll) return write_ != nullptr;
        dll = LoadLibraryExW(L"winmm.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll) return false;
        open_ = proc<decltype(open_)>(dll, "waveOutOpen"); close_ = proc<decltype(close_)>(dll, "waveOutClose");
        reset_ = proc<decltype(reset_)>(dll, "waveOutReset"); prepare_ = proc<decltype(prepare_)>(dll, "waveOutPrepareHeader");
        unprepare_ = proc<decltype(unprepare_)>(dll, "waveOutUnprepareHeader");
        if (open_ && close_ && reset_ && prepare_ && unprepare_) write_ = proc<decltype(write_)>(dll, "waveOutWrite");
        ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        return write_ && ready;
    }
    bool start() {
        WAVEFORMATEX f{};
        f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = 44100; f.wBitsPerSample = 16;
        f.nBlockAlign = 4; f.nAvgBytesPerSec = 44100 * 4;
        if (!load() || open_(&dev, WAVE_MAPPER, &f, reinterpret_cast<DWORD_PTR>(ready), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { dev = nullptr; return false; }
        for (int i = 0; i < kBuffers; ++i) {
            head[i] = {};
            head[i].lpData = reinterpret_cast<LPSTR>(data[i]);
            head[i].dwBufferLength = sizeof(data[i]);
            if (prepare_(dev, &head[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) { stop(); return false; }
            head[i].dwFlags |= WHDR_DONE;
        }
        return true;
    }
    void stop() {
        if (!dev) return;
        reset_(dev);
        for (auto& x : head) if (x.dwFlags & WHDR_PREPARED) unprepare_(dev, &x, sizeof(WAVEHDR));
        close_(dev);
        dev = nullptr;
    }
};

DWORD WINAPI turboThread(LPVOID module) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    static WaveOut out;                          // one thread at a time
    wb::TurboSynth synth;
    static wb::engine::Synth motor;
    uint64_t quietAt = 0, triedAt = 0;
    bool logged = false;
    float mono[WaveOut::kSamples], both[WaveOut::kSamples * 2];
    while (!g_turboStop.load() && (g_turboVolume.load() > 0 || g_engineHeard.volume.load() > 0)) {
        const uint64_t now = GetTickCount64(), at = g_turboAt.load();
        const auto& h = g_engineHeard;
        const uint64_t ran = h.at.load();
        const bool runs = ran && ageMs(now, ran) < 300 && h.volume.load() > 0 && !g_stalled.load();
        const bool blows = at && ageMs(now, at) < 300 && g_turboVolume.load() > 0, on = blows || runs;
        // The revs from the gearbox, which are read far more often than the script runs.
        const double rad = ageMs(now, g_revsAt.load()) < 200 && g_engineRadS.load() > 1 ? g_engineRadS.load() : h.revs.load();
        motor.set(static_cast<wb::engine::Kind>(h.kind.load()), rad * 9.5493, h.redline.load() > 1 ? rad / h.redline.load() : 0, h.throttle.load(), h.load.load(),
                  runs ? h.volume.load() : 0.0, h.inside.load(), h.crackle.load());
        synth.set(g_turboBoost.load(), g_turboRevs.load(), blows ? g_turboVolume.load() : 0.0);
        if (const float s = g_turboBlow.exchange(0.0f); s > 0) synth.blowOff(s);
        if (!out.dev) {
            quietAt = 0;
            if (!on || (triedAt && now - triedAt < 3000) || !out.start()) {
                if (on && (!triedAt || now - triedAt >= 3000)) {
                    triedAt = now;
                    if (!logged) { logged = true; log(L"Turbo sounds: the sound device didn't open; trying again every 3 s."); }
                }
                Sleep(50);
                continue;
            }
            triedAt = now;
        }
        bool failed = false;
        for (int i = 0; i < WaveOut::kBuffers && !failed; ++i) {
            if (!(out.head[i].dwFlags & WHDR_DONE)) continue;
            synth.render(mono, WaveOut::kSamples);
            for (int k = 0; k < WaveOut::kSamples; ++k) both[2 * k] = both[2 * k + 1] = mono[k];
            if (!motor.silent()) motor.render(both, WaveOut::kSamples);
            for (int k = 0; k < WaveOut::kSamples * 2; ++k) out.data[i][k] = static_cast<int16_t>(std::lround(std::clamp(both[k], -1.0f, 1.0f) * 32000.0f));
            out.head[i].dwFlags &= ~WHDR_DONE;
            failed = out.write_(out.dev, &out.head[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR;
        }
        if (!synth.silent() || !motor.silent()) quietAt = 0;
        else if (!quietAt) quietAt = now;
        if (failed || (quietAt && now - quietAt > 5000 && !on)) { out.stop(); continue; }
        WaitForSingleObject(out.ready, 100);
    }
    out.stop();
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}

// Wheel thread, every pass, as the SimHub sender.
void ensureTurboThread() {
    if (g_turboThread) {
        if (WaitForSingleObject(g_turboThread, 0) != WAIT_OBJECT_0) return;
        CloseHandle(g_turboThread);
        g_turboThread = nullptr;
    }
    if (!(g_turboVolume.load() > 0 && g_turboAt.load()) && !(g_engineHeard.volume.load() > 0 && g_engineHeard.at.load())) return;    // on, and a car for it driven
    HMODULE self{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&turboThread), &self)) return;
    g_turboStop.store(false);
    g_turboThread = CreateThread(nullptr, 0, turboThread, self, 0, nullptr);
    if (!g_turboThread) FreeLibrary(self);
}
void stopTurboThread() {
    g_turboStop.store(true);
    if (!g_turboThread) return;
    if (WaitForSingleObject(g_turboThread, 2000) == WAIT_OBJECT_0) { CloseHandle(g_turboThread); g_turboThread = nullptr; }
    else log(L"Turbo sounds: the player is still finishing; it ends on its own.");
}
