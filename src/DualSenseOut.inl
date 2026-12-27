// Sends DualSense.h to the controller, on the LED thread, while the DualSense
// drives. Opened shared, as every runtime opens it too (VODKA and larp their own
// way, the others through SDL), and written only when something changes.
// The first DualSense, opened shared. `skippedBt`: one is there, but on Bluetooth.
HANDLE dualsenseOpen(DWORD access, DWORD flags, bool allowBt, HidCaps& caps, bool& skippedBt) {
    static HMODULE hid = LoadLibraryW(L"hid.dll");
    static auto getPreparsed = proc<HidGetPreparsed>(hid, "HidD_GetPreparsedData");
    static auto freePreparsed = proc<HidFreePreparsed>(hid, "HidD_FreePreparsedData");
    static auto getCaps = proc<HidGetCaps>(hid, "HidP_GetCaps");
    if (!getPreparsed || !freePreparsed || !getCaps) return INVALID_HANDLE_VALUE;
    HDEVINFO set = SetupDiGetClassDevsW(&kHidClass, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (set == INVALID_HANDLE_VALUE) return INVALID_HANDLE_VALUE;
    HANDLE dev = INVALID_HANDLE_VALUE;
    SP_DEVICE_INTERFACE_DATA itf{}; itf.cbSize = sizeof(itf);
    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(set, nullptr, &kHidClass, i, &itf) && dev == INVALID_HANDLE_VALUE; ++i) {
        DWORD need = 0;
        SetupDiGetDeviceInterfaceDetailW(set, &itf, nullptr, 0, &need, nullptr);
        if (need < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W) || need > 4096) continue;
        std::vector<uint8_t> buf(need);
        auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buf.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(set, &itf, detail, need, nullptr, nullptr)) continue;
        std::wstring path = detail->DevicePath;
        for (auto& ch : path) ch = static_cast<wchar_t>(towlower(ch));
        // USB: vid_054c&pid_0ce6; Bluetooth: vid&0002054c_pid&0ce6.
        if (path.find(L"054c") == std::wstring::npos || (path.find(L"0ce6") == std::wstring::npos && path.find(L"0df2") == std::wstring::npos)) continue;
        HANDLE h = CreateFileW(detail->DevicePath, access, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, flags, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        void* pre = nullptr;
        caps = {};
        if (getPreparsed(h, &pre) && pre) {
            if (getCaps(pre, &caps) != 0x00110000) caps.outLen = 0;   // HIDP_STATUS_SUCCESS
            freePreparsed(pre);
        }
        const bool bt = caps.outLen >= 78;
        if (caps.outLen < 48 || (bt && !allowBt)) { skippedBt = skippedBt || bt; CloseHandle(h); continue; }
        dev = h;
    }
    SetupDiDestroyDeviceInfoList(set);
    return dev;
}
namespace dsout {
std::mutex lock;
bool wanted = false;                 // the wheel thread's word: a DualSense drives and this is on
bool overBluetooth = false, triggersOn = false, lightsOn = false;
wb::dualsense::Look look;

// LED thread only from here.
HANDLE dev = INVALID_HANDLE_VALUE;
size_t outLen = 0;
bool bluetooth = false, fresh = false, saidNone = false, saidBt = false, saidFail = false, saidOk = false;
uint64_t lastTry = 0, lastSend = 0;
wb::dualsense::Look sent;

void close() { if (dev != INVALID_HANDLE_VALUE) { CloseHandle(dev); dev = INVALID_HANDLE_VALUE; } }

bool open(uint64_t now, bool allowBt) {
    if (dev != INVALID_HANDLE_VALUE) return true;
    if (lastTry && now - lastTry < 5000) return false;
    lastTry = now;
    bool skippedBt = false;
    HidCaps caps{};
    dev = dualsenseOpen(GENERIC_WRITE, 0, allowBt, caps, skippedBt);
    if (dev != INVALID_HANDLE_VALUE) { outLen = caps.outLen; bluetooth = outLen >= 78; fresh = true; }
    if (dev == INVALID_HANDLE_VALUE) {
        if (skippedBt && !saidBt) { saidBt = true; log(L"DualSense effects: the controller is on Bluetooth. Use a cable, or turn on DualSense > Over Bluetooth (test)."); }
        else if (!skippedBt && !saidNone) { saidNone = true; log(L"DualSense effects: no DualSense that can be written to (another program may hold it for itself)."); }
        return false;
    }
    log(fmt(L"DualSense effects: using the controller over %ls (report %u bytes).", bluetooth ? L"Bluetooth" : L"USB", static_cast<unsigned>(outLen)));
    return true;
}

bool send(const wb::dualsense::Look& l, bool triggers, bool lights) {
    const auto r = wb::dualsense::report(l, bluetooth, outLen, triggers, lights, fresh);
    DWORD n = 0;
    if (!WriteFile(dev, r.data(), static_cast<DWORD>(r.size()), &n, nullptr)) {
        if (!saidFail) { saidFail = true; log(fmt(L"DualSense effects: the controller did not take them (error %lu); trying again later.", GetLastError())); }
        close();
        return false;
    }
    if (!saidOk) { saidOk = true; log(L"DualSense effects: the first ones went out."); }
    fresh = false;
    return true;
}

void apply(uint64_t now) {
    static bool hadTriggers = false, hadLights = false;
    bool want, bt, trig, light;
    wb::dualsense::Look l;
    { std::lock_guard<std::mutex> g(lock); want = wanted; bt = overBluetooth; trig = triggersOn; light = lightsOn; l = look; }
    if (dev != INVALID_HANDLE_VALUE && (!want || (bluetooth && !bt) || (hadTriggers && !trig) || (hadLights && !light))) {
        send(wb::dualsense::Look{}, hadTriggers, hadLights);         // let go: loose triggers, the usual blue
        close();
        hadTriggers = hadLights = false;
        lastTry = 0;
    }
    if (!want || (!trig && !light) || !open(now, bt)) return;
    // Again each second: the runtime sets the triggers too, now and then.
    if (now - lastSend < 30 || (!fresh && l == sent && now - lastSend < 1000)) return;
    lastSend = now;
    if (!send(l, trig, light)) return;
    sent = l; hadTriggers = trig; hadLights = light;
}
void end() {
    if (dev == INVALID_HANDLE_VALUE) return;
    bool trig, light;
    { std::lock_guard<std::mutex> g(lock); trig = triggersOn; light = lightsOn; }
    send(wb::dualsense::Look{}, trig, light);
    close();
}

// Wheel thread: what it should show now.
void update(bool driving, uint64_t now) {
    static wb::dualsense::Feel feel;
    const Config::DualSense& c = g_cfg.dualsense;
    const bool drives = c.enabled && driving && g_padVid.load() == wb::dualsense::kVid && (!g_wheelConnected.load() || g_wheelPaused.load()) &&
                        !g_hudBlocked.load() && ageMs(now, g_revsAt.load()) < 700;   // the engine stands still: paused, or a menu
    wb::dualsense::Car car;
    if (drives) {
        const double top = g_topRadS.load();
        if (now - g_revsAt.load() < 500 && top > 1) car.revs = std::clamp(g_engineRadS.load() / top, 0.0, 1.2);
        car.shiftAt = std::clamp(shiftPoint(g_cfg) / 100.0, 0.5, 1.0);
        if (g_tyreLive.load()) { car.lock = g_tyreLock.load(); car.spin = g_tyreSpin.load(); }
        car.abs = ageMs(now, g_absAt.load()) < 100;
        car.gear = g_gearShown.load();
    }
    const auto l = feel.step(car, {c.triggers, c.lights}, now);
    std::lock_guard<std::mutex> g(lock);
    wanted = drives; overBluetooth = c.bluetooth; triggersOn = c.triggers > 0; lightsOn = c.lights;
    if (drives) look = l;
}
}  // namespace dsout
