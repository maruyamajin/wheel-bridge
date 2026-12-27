// Reads a DualSense's motion sensors for gyro steering (GyroSteer.h) on a thread of
// its own, only while it is wanted. Opened shared and only read, so the game's own
// use of the controller is not touched. Over USB always; over Bluetooth only when
// the runtime has already asked the controller for its full report.
double hudSeconds();
namespace gyrosteer {
std::atomic<uint64_t> wanted{0}, at{0};        // GetTickCount64: asked for, last sample
std::atomic<float> lean{0};                    // degrees, + right side down
std::atomic<bool> needCable{false};            // for a message, by the script thread
HANDLE thread{};                               // wheel thread

DWORD WINAPI run(void* module) {
    HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    static bool saidNone = false, saidPlain = false, saidOk = false;
    while (done && GetTickCount64() - wanted.load() < 2000) {
        HidCaps caps{}; bool skipped = false;
        HANDLE dev = dualsenseOpen(GENERIC_READ, FILE_FLAG_OVERLAPPED, true, caps, skipped);
        if (dev == INVALID_HANDLE_VALUE || caps.inLen < 64 || caps.inLen > 1024) {
            if (dev != INVALID_HANDLE_VALUE) CloseHandle(dev);
            if (!saidNone) { saidNone = true; log(L"Gyro steering: no DualSense whose sensors can be read."); }
            for (int i = 0; i < 20 && GetTickCount64() - wanted.load() < 2000; ++i) Sleep(100);
            continue;
        }
        std::vector<uint8_t> buf(caps.inLen);
        wb::gyro::Lean how; double last = hudSeconds(); int plain = 0; uint64_t heard = GetTickCount64();
        while (GetTickCount64() - wanted.load() < 2000) {
            OVERLAPPED o{}; o.hEvent = done; ResetEvent(done); DWORD n = 0;
            if (!ReadFile(dev, buf.data(), static_cast<DWORD>(buf.size()), nullptr, &o) && GetLastError() != ERROR_IO_PENDING) break;
            if (WaitForSingleObject(done, 250) != WAIT_OBJECT_0) { CancelIoEx(dev, &o); GetOverlappedResult(dev, &o, &n, TRUE); if (GetTickCount64() - heard > 3000) break; continue; }
            if (!GetOverlappedResult(dev, &o, &n, FALSE)) break;           // unplugged
            heard = GetTickCount64();
            wb::gyro::Sample s;
            if (!wb::gyro::parse(buf.data(), n, s)) {
                if (++plain == 200 && !saidPlain) { saidPlain = true; log(L"Gyro steering: over Bluetooth the controller sends no motion here. Use a USB cable."); needCable.store(true); }
                continue;
            }
            const double t = hudSeconds();
            lean.store(static_cast<float>(how.step(s, t - last))); last = t; at.store(GetTickCount64());
            if (!saidOk) { saidOk = true; log(fmt(L"Gyro steering: reading the controller's motion (report %u bytes).", static_cast<unsigned>(n))); }
        }
        CloseHandle(dev);
        Sleep(200);
    }
    if (done) CloseHandle(done);
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}
// Wheel thread: a DualSense drives and gyro steering is on. True once it is read.
bool want(uint64_t now) {
    wanted.store(now);
    if (thread && WaitForSingleObject(thread, 0) == WAIT_OBJECT_0) { CloseHandle(thread); thread = nullptr; }
    if (!thread) {
        HMODULE self{};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&run), &self)) return false;
        thread = CreateThread(nullptr, 0, run, self, 0, nullptr);
        if (!thread) FreeLibrary(self);
    }
    return ageMs(now, at.load()) < 200;
}
}  // namespace gyrosteer
