// The gallery's pictures: one of every replay, taken while it is watched, from the game's own
// frame (ViceHook's captureScreen, without anything that is drawn over it). A thread of its own
// makes it small. Without that, or before it was watched, the gallery shows the way it went.
// Part of Replay.inl; script thread but for shrink().
namespace photo {
constexpr int kWide = 640, kHigh = 360;
struct Job { std::wstring from, to; HMODULE self; };
std::atomic<bool> busy{false};

int texture(const std::wstring& path) { return g_hudApi.ok && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES ? g_hudApi.create(utf8(path).c_str()) : -1; }

// Windows' own picture code (GDI+), loaded when it is first needed.
bool shrink(const std::wstring& from, const std::wstring& to) {
    HMODULE m = LoadLibraryW(L"gdiplus.dll");
    if (!m) return false;
    struct Start { uint32_t version; void* debug; BOOL noThread, noCodecs; } in{1, nullptr, FALSE, FALSE};
    const auto start = proc<int(WINAPI*)(ULONG_PTR*, const Start*, void*)>(m, "GdiplusStartup");
    const auto end = proc<void(WINAPI*)(ULONG_PTR)>(m, "GdiplusShutdown");
    const auto open = proc<int(WINAPI*)(const wchar_t*, void**)>(m, "GdipCreateBitmapFromFile");
    const auto make = proc<int(WINAPI*)(int, int, int, int, void*, void**)>(m, "GdipCreateBitmapFromScan0");
    const auto drop = proc<int(WINAPI*)(void*)>(m, "GdipDisposeImage");
    const auto wide = proc<int(WINAPI*)(void*, UINT*)>(m, "GdipGetImageWidth"), high = proc<int(WINAPI*)(void*, UINT*)>(m, "GdipGetImageHeight");
    const auto pen = proc<int(WINAPI*)(void*, void**)>(m, "GdipGetImageGraphicsContext");
    const auto penDrop = proc<int(WINAPI*)(void*)>(m, "GdipDeleteGraphics");
    const auto fine = proc<int(WINAPI*)(void*, int)>(m, "GdipSetInterpolationMode");
    const auto draw = proc<int(WINAPI*)(void*, void*, int, int, int, int, int, int, int, int, int, const void*, void*, void*)>(m, "GdipDrawImageRectRectI");
    const auto save = proc<int(WINAPI*)(void*, const wchar_t*, const CLSID*, const void*)>(m, "GdipSaveImageToFile");
    ULONG_PTR token = 0;
    bool ok = start && end && open && make && drop && wide && high && pen && penDrop && fine && draw && save && start(&token, &in, nullptr) == 0;
    if (ok) {
        static const CLSID png = {0x557CF406, 0x1A04, 0x11D3, {0x9A, 0x73, 0x00, 0x00, 0xF8, 0x1E, 0xF3, 0x2E}};
        void *big = nullptr, *small_ = nullptr, *g = nullptr;
        UINT w = 0, h = 0;
        ok = open(from.c_str(), &big) == 0 && wide(big, &w) == 0 && high(big, &h) == 0 && w >= 64 && h >= 36 && make(kWide, kHigh, 0, 0x26200A, nullptr, &small_) == 0 && pen(small_, &g) == 0;
        if (ok) {                                      // the middle of it, 16:9
            const int cw = static_cast<int>(std::min<double>(w, h * 16.0 / 9)), ch = static_cast<int>(std::min<double>(h, w * 9.0 / 16));
            fine(g, 7);
            ok = draw(g, big, 0, 0, kWide, kHigh, (static_cast<int>(w) - cw) / 2, (static_cast<int>(h) - ch) / 2, cw, ch, 2, nullptr, nullptr, nullptr) == 0;
        }
        if (g) penDrop(g);
        const std::wstring part = to + L".tmp";
        ok = ok && save(small_, part.c_str(), &png, nullptr) == 0;
        if (small_) drop(small_);
        if (big) drop(big);
        end(token);
        if (ok) ok = MoveFileExW(part.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
        else DeleteFileW(part.c_str());
    }
    FreeLibrary(m);
    return ok;
}
DWORD WINAPI work(void* p) {
    HMODULE self;
    {
        const std::unique_ptr<Job> j(static_cast<Job*>(p));
        self = j->self;
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        if (!shrink(j->from, j->to)) log(L"Replay: its picture for the gallery could not be made.");
        DeleteFileW(j->from.c_str());
        busy.store(false);
    }
    FreeLibraryAndExitThread(self, 0);
}
// Every tick of a replay. to: where its picture goes; when: the moment to take it.
struct Shot { int id = 0; bool done = false; double when = 0; std::wstring to; } shot;
void begin(const std::wstring& to, double when) { shot = {}; shot.to = to; shot.when = when; shot.done = to.empty() || GetFileAttributesW(to.c_str()) != INVALID_FILE_ATTRIBUTES; }
void tick(bool clean, double t) {
    static const auto ask = proc<int (*)(const char*, BOOL)>(GetModuleHandleW(L"ViceHook.dll"), "captureScreen");
    static const auto state = proc<int (*)(int)>(GetModuleHandleW(L"ViceHook.dll"), "captureScreenState");
    if (shot.done) return;
    if (!ask || !state) { shot.done = true; return; }
    const std::wstring raw = savedDir() + L"~shot.png";
    if (!shot.id) {
        if (!clean || t < shot.when || busy.load()) return;
        CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
        CreateDirectoryW(savedDir().c_str(), nullptr);
        shot.id = ask(utf8(raw).c_str(), FALSE);
        if (!shot.id) shot.done = true;
        return;
    }
    const int s = state(shot.id);
    if (s == 0) return;
    shot.done = true;
    if (s < 0) return;
    auto job = std::make_unique<Job>(Job{raw, shot.to, nullptr});
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&work), &job->self)) return;
    busy.store(true);
    const HMODULE self = job->self;
    if (const HANDLE h = CreateThread(nullptr, 0, work, job.get(), 0, nullptr)) { job.release(); CloseHandle(h); }
    else { busy.store(false); FreeLibrary(self); }
}
}  // namespace photo
