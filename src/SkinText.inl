// Fonts made of one picture per letter, drawn from one sheet. ViceHook keeps 64
// pictures ready to draw; a menu page alone has more letters than that, so they
// were read from disk again each time it was painted. Script thread.
namespace glyphs {
using FromPixels = int (*)(const uint32_t* bgra, int width, int height);
using ImagePart = void (*)(int texture, float sx, float sy, float sw, float sh, float x, float y, float w, float h, float opacity);
FromPixels fromPixels{};      // ViceHook 0.14.3 or newer
ImagePart imagePart{};        // 0.18.1 or newer
struct Sheet {
    int tex = -1;                                         // -1: not ready, letters are drawn one by one
    std::map<uint32_t, wb::png::Sheet::Place> at;
    std::vector<uint32_t> codes; std::vector<wb::png::Image> images;   // while it is being read
    size_t next = 0; bool done = false;
};
std::map<const GlyphFont*, Sheet> sheets;

bool readFile(const std::wstring& path, std::vector<uint8_t>& out) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{}; bool ok = GetFileSizeEx(f, &size) && size.QuadPart > 0 && size.QuadPart < (4 << 20);
    if (ok) { out.resize(static_cast<size_t>(size.QuadPart)); DWORD n = 0; ok = ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &n, nullptr) && n == out.size(); }
    CloseHandle(f);
    return ok;
}
// Every tick: reads letters for at most 2 ms, then hands the finished sheet over.
void tick() {
    if (!fromPixels || !imagePart) return;
    const double start = hudSeconds();
    for (auto& [dir, font] : g_fonts) {
        Sheet& s = sheets[&font];
        if (s.done || !font.ok) continue;
        if (s.codes.empty()) for (const auto& [cp, w] : font.width) { (void)w; if (cp > 32) s.codes.push_back(cp); }
        while (s.next < s.codes.size()) {
            const uint32_t cp = s.codes[s.next++];
            wchar_t name[16]; swprintf_s(name, L"%04X.png", cp);
            std::vector<uint8_t> file; wb::png::Image im;
            if (readFile(dir + name, file) && wb::png::decode(file, im)) { s.at[cp].x = static_cast<int>(s.images.size()); s.images.push_back(std::move(im)); }
            if (hudSeconds() - start > 0.002) return;
        }
        s.done = true;
        wb::png::Sheet sheet;
        if (!s.images.empty() && sheet.pack(s.images)) {
            for (auto& [cp, p] : s.at) p = sheet.at[static_cast<size_t>(p.x)];
            s.tex = fromPixels(sheet.bgra.data(), sheet.w, sheet.h);
        }
        s.images.clear(); s.images.shrink_to_fit();
        return;                                           // one sheet a tick
    }
}
// True: drawn from the sheet.
bool draw(const GlyphFont& f, uint32_t cp, float x, float y, float w, float h, float alpha) {
    const auto s = sheets.find(&f);
    if (s == sheets.end() || s->second.tex < 0) return false;
    const auto p = s->second.at.find(cp);
    if (p == s->second.at.end()) return false;
    const auto& q = p->second;
    imagePart(s->second.tex, static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.w), static_cast<float>(q.h), x, y, w, h, alpha);
    return true;
}
}  // namespace glyphs
