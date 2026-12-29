// The game's sound off while a replay stands still, is in slow motion or moves the car, as in its own pause menu. Windows'
// volume mixer does it, for this process only. Wheel thread; it is asked for by the
// script thread (g_muteWanted). Only what was not muted before is switched on again.
// Windows remembers a muted program, so the ini says it while it lasts ([Replay]
// Muted): were the game to stop just then, the next start switches the sound on.
std::atomic<bool> g_muteWanted{false};
std::atomic<bool> g_muteLeft{false};           // muted when the game stopped last time
namespace gamemute {
std::vector<ISimpleAudioVolume*> g_held;
bool g_on = false;

// each(volume) for every sound of this process.
template <class F> bool eachSound(F&& each) {
    static const auto ole = LoadLibraryW(L"ole32.dll");
    static const auto init = proc<HRESULT(WINAPI*)(void*, DWORD)>(ole, "CoInitializeEx");
    static const auto uninit = proc<void(WINAPI*)()>(ole, "CoUninitialize");
    static const auto make = proc<HRESULT(WINAPI*)(REFCLSID, IUnknown*, DWORD, REFIID, void**)>(ole, "CoCreateInstance");
    if (!init || !uninit || !make) return false;
    static bool ready = false;                 // (this thread's; it stays so until the thread ends)
    if (!ready) { const HRESULT h = init(nullptr, COINIT_MULTITHREADED); if (FAILED(h) && h != RPC_E_CHANGED_MODE) return false; ready = true; }
    IMMDeviceEnumerator* all = nullptr;
    IMMDeviceCollection* outs = nullptr;
    UINT count = 0;
    if (FAILED(make(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&all))) || !all) return false;
    if (SUCCEEDED(all->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &outs)) && outs) { outs->GetCount(&count); }
    for (UINT i = 0; i < count; ++i) {
        IMMDevice* dev = nullptr;
        IAudioSessionManager2* man = nullptr;
        IAudioSessionEnumerator* list = nullptr;
        int n = 0;
        if (SUCCEEDED(outs->Item(i, &dev)) && dev && SUCCEEDED(dev->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&man))) && man &&
            SUCCEEDED(man->GetSessionEnumerator(&list)) && list && SUCCEEDED(list->GetCount(&n)))
            for (int k = 0; k < n; ++k) {
                IAudioSessionControl* one = nullptr;
                IAudioSessionControl2* two = nullptr;
                ISimpleAudioVolume* volume = nullptr;
                DWORD pid = 0;
                if (SUCCEEDED(list->GetSession(k, &one)) && one && SUCCEEDED(one->QueryInterface(__uuidof(IAudioSessionControl2), reinterpret_cast<void**>(&two))) && two &&
                    SUCCEEDED(two->GetProcessId(&pid)) && pid == GetCurrentProcessId() &&
                    SUCCEEDED(one->QueryInterface(__uuidof(ISimpleAudioVolume), reinterpret_cast<void**>(&volume))) && volume) { each(volume); volume->Release(); }
                if (two) two->Release();
                if (one) one->Release();
            }
        if (list) list->Release();
        if (man) man->Release();
        if (dev) dev->Release();
    }
    if (outs) outs->Release();
    all->Release();
    return true;
}
void set(bool on) {
    if (on == g_on) return;
    g_on = on;
    if (on) {
        iniWrite(L"Replay", L"Muted", L"1", iniFile().c_str());
        const bool ok = eachSound([](ISimpleAudioVolume* v) {
            BOOL was = TRUE;
            if (SUCCEEDED(v->GetMute(&was)) && !was && SUCCEEDED(v->SetMute(TRUE, nullptr))) { v->AddRef(); g_held.push_back(v); }
        });
        static bool said = false;
        if (!said) { said = true; log(ok && !g_held.empty() ? fmt(L"Replay: the game's sound is off while it isn't at normal speed (%d parts).", static_cast<int>(g_held.size())) : std::wstring(L"Replay: the game's sound could not be switched off.")); }
    } else {
        for (ISimpleAudioVolume* v : g_held) { v->SetMute(FALSE, nullptr); v->Release(); }
        g_held.clear();
        iniWrite(L"Replay", L"Muted", nullptr, iniFile().c_str());
    }
}
// Every round of the wheel thread. on: false once nothing may stay muted.
void step(bool on, uint64_t now) {
    static uint64_t until = 0, next = 0;
    if (g_muteLeft.exchange(false)) { until = now + 60000; next = 0; }       // (the game's sound may only begin later)
    if (until && now >= next) {
        next = now + 2000;
        int found = 0;
        eachSound([&](ISimpleAudioVolume* v) { ++found; v->SetMute(FALSE, nullptr); });
        if (found || now > until) { until = 0; if (found) { iniWrite(L"Replay", L"Muted", nullptr, iniFile().c_str()); log(L"Replay: the game stopped while its sound was off; it is on again."); } }
    }
    set(on);
}
}  // namespace gamemute

