// The menu's mouse pointer in a small window of its own. What a plugin draws is
// shown at the game's script rate (25-40 a second), too slow for a pointer; this
// one follows the mouse at the monitor's rate. It only shows while the menu asks
// for it, never takes a click, and ends by itself a moment after.
namespace pointer {
std::atomic<uint64_t> wanted{0}, shownAt{0};       // GetTickCount64
HANDLE thread{};                                   // script thread
bool failed = false;

HWND gameWindow() {
    struct Find { DWORD pid; HWND best; LONG area; } f{GetCurrentProcessId(), nullptr, 0};
    EnumWindows([](HWND w, LPARAM p) -> BOOL {
        auto* f = reinterpret_cast<Find*>(p);
        DWORD pid = 0; GetWindowThreadProcessId(w, &pid);
        RECT r{};
        if (pid == f->pid && IsWindowVisible(w) && !GetWindow(w, GW_OWNER) && !(GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TRANSPARENT) && GetClientRect(w, &r)) {
            const LONG area = (r.right - r.left) * (r.bottom - r.top);
            if (area > f->area) { f->area = area; f->best = w; }
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&f));
    return f.best;
}
// An arrow `size` pixels high: light, with a dark edge. Premultiplied.
void paint(uint32_t* px, int size) {
    static const double ax[] = {0, 0, .225, .37, .50, .355, .66}, ay[] = {0, .94, .73, 1.04, .98, .68, .66};
    auto inside = [&](double x, double y) {
        bool in = false;
        for (int i = 0, j = 6; i < 7; j = i++) if ((ay[i] > y) != (ay[j] > y) && x < (ax[j] - ax[i]) * (y - ay[i]) / (ay[j] - ay[i]) + ax[i]) in = !in;
        return in;
    };
    auto edge = [&](double x, double y) {
        double best = 9;
        for (int i = 0, j = 6; i < 7; j = i++) {
            const double dx = ax[i] - ax[j], dy = ay[i] - ay[j], t = std::clamp(((x - ax[j]) * dx + (y - ay[j]) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
            best = std::min(best, std::hypot(x - ax[j] - dx * t, y - ay[j] - dy * t));
        }
        return best;
    };
    const double scale = size / 1.14, off = 1.5;
    for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
        const double u = (x + .5 - off) / scale, v = (y + .5 - off) / scale, d = edge(u, v) * scale * (inside(u, v) ? -1 : 1);
        const double body = std::clamp(.5 - d - 1.0, 0.0, 1.0), all = std::clamp(.5 - d + 1.0, 0.0, 1.0);
        auto ch = [&](int light, int dark) { return static_cast<uint32_t>(std::lround(light * body + dark * (all - body))); };
        px[y * size + x] = static_cast<uint32_t>(std::lround(255 * all)) << 24 | ch(0xF4, 0x09) << 16 | ch(0xFF, 0x13) << 8 | ch(0xFC, 0x22);
    }
}
bool setPicture(HWND w, int size) {
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits{}; HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); bool ok = false;
    if (bmp && bits) {
        paint(static_cast<uint32_t*>(bits), size);
        HGDIOBJ old = SelectObject(dc, bmp); SIZE s{size, size}; POINT from{0, 0}; BLENDFUNCTION b{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        ok = UpdateLayeredWindow(w, screen, nullptr, &s, dc, &from, 0, &b, ULW_ALPHA) != FALSE;
        SelectObject(dc, old);
    }
    if (bmp) DeleteObject(bmp);
    DeleteDC(dc); ReleaseDC(nullptr, screen);
    return ok;
}
DWORD WINAPI run(void* module) {
    const auto self = static_cast<HINSTANCE>(module);
    WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = self; wc.lpszClassName = L"WheelBridgePointer";
    RegisterClassW(&wc);
    HWND w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, self, nullptr);
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    auto flush = dwm ? reinterpret_cast<HRESULT(WINAPI*)()>(reinterpret_cast<void*>(GetProcAddress(dwm, "DwmFlush"))) : nullptr;
    auto read = mousehud::reader();
    HWND game{}; uint64_t foundAt = 0; int size = 0; bool visible = false;
    while (w && read && GetTickCount64() - wanted.load() < 1500) {
        const uint64_t now = GetTickCount64();
        for (MSG m; PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE);) DispatchMessageW(&m);
        if (!game || now - foundAt > 1000) { game = gameWindow(); foundAt = now; }
        mousehud::Mouse m{sizeof(mousehud::Mouse), 0, 0, FALSE, 0, 0}; RECT r{};
        const bool show = now - wanted.load() < 250 && game && GetClientRect(game, &r) && r.bottom > 0 && read(&m) && m.inside && std::isfinite(m.x) && std::isfinite(m.y);
        if (show) {
            if (const int want = std::clamp(static_cast<int>(r.bottom * 0.026), 20, 64); want != size) { if (!setPicture(w, want)) break; size = want; }
            POINT p{static_cast<LONG>(std::lround(m.x * r.right)) - 1, static_cast<LONG>(std::lround(m.y * r.bottom)) - 1};
            ClientToScreen(game, &p);
            SetWindowPos(w, HWND_TOPMOST, p.x, p.y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);
            visible = true; shownAt.store(now);
        } else if (visible) { ShowWindow(w, SW_HIDE); visible = false; }
        const double t = hudSeconds();
        if (!show || !flush || FAILED(flush()) || hudSeconds() - t < 0.0005) Sleep(show ? 4 : 15);
    }
    if (w) DestroyWindow(w);
    UnregisterClassW(wc.lpszClassName, self);
    if (dwm) FreeLibrary(dwm);
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}
// Script thread, each tick the menu wants a pointer. False: draw it the old way.
bool want() {
    wanted.store(GetTickCount64());
    if (failed) return false;
    if (thread && WaitForSingleObject(thread, 0) == WAIT_OBJECT_0) {
        CloseHandle(thread); thread = nullptr;
        if (!shownAt.load()) { failed = true; return false; }           // it couldn't make its window
    }
    if (!thread) {
        HMODULE self{};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&run), &self)) return false;
        thread = CreateThread(nullptr, 0, run, self, 0, nullptr);
        if (!thread) { FreeLibrary(self); return false; }
    }
    return GetTickCount64() - shownAt.load() < 200;
}
}  // namespace pointer
