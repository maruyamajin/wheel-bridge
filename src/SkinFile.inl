// A skin: what skin.ini says, checked, with the problems put in words for the
// person making it. The language is SkinKit.h's; docs/MAKE-A-SPEEDOMETER.md.
struct HudLayer {
    enum Kind { kImage, kFrames, kText, kNeedle, kArc, kBar, kLights, kTicks, kBox, kLine, kCircle } kind = kImage;
    std::string name;                        // "Layer7", for messages
    wb::skin::Formula value, visible, altWhen;
    std::string format;                      // one printf number; or pieces
    std::vector<wb::skin::Piece> pieces;     // Text={...}
    bool optional = false;                   // a missing image is fine (e.g. a portrait you add yourself)
    bool blend = true;                       // numbered frames: cross-fade the two nearest (smooth needles)
    bool portrait = false;                   // SeeThrough=1: drawn at the portrait opacity setting
    float bob = 0, hop = 0, shake = 0, pulse = 0;  // motion (canvas px / % size), see drawHud
    float opacity = 1.0f;                    // the layer's own opacity (Opacity= in skin.ini, 0..100)
    std::wstring font, altFont;              // glyph-image fonts for text (folders), empty = ViceHook's text
    int face = -1;                           // a font file or an installed font (ViceHook's createFont)
    std::vector<std::string> names;          // frame or text names by index
    std::vector<std::wstring> paths;         // image files (kImage: 1, kFrames: Count or names)
    std::vector<int> tex;                    // -2 not loaded yet, -1 missing
    double scale = 1.0, offset = 0.0;
    float x = 0, y = 0, w = 0, h = 0, size = 32;
    uint32_t color = 0xFFFFFFFF, altColor = 0xFF3020FF, back = 0;
    int align = 1;
    // Shapes.
    double lo = 0, hi = 1, smooth = 0, shown = 0; bool started = false;   // the value's range, eased
    double from = -135, to = 135, altFrom = 2;                              // angles; the part in AltColor (0..1, 2 = none)
    float radius = 0, thick = 0, length = 0, tail = 0, width = 0, tip = 0, x2 = 0, y2 = 0, corner = 0, slant = 0, gap = 0, numberRadius = 0;
    int count = 0; bool round = false, reveal = false;
    wb::skin::Way way = wb::skin::Way::Right;
};
struct HudSkin {
    std::wstring name, dir;
    float width = 400, height = 400;
    std::vector<HudLayer> layers;
    std::vector<std::string> problems;       // for the maker: the log, and the screen while Speedometer is open
    size_t loadCursor = 0;                   // textures are loaded a few per tick
    bool loaded = false;
};
HudSkin g_skin;
std::vector<std::wstring> g_skinNames;       // folders found under WheelBridge\skins

// Newer ViceHook drawing calls: all optional.
struct SkinApi {
    void (*poly)(const float*, int, uint32_t){};                                   // 0.11
    void (*textFont)(const char*, float, float, float, uint32_t, int, int){};     // 0.11
    int (*createFont)(const char*, int, BOOL){};                                   // 0.15
    void (*release)(int){};                                                         // 0.11
    void (*clipBegin)(float, float, float, float){}; void (*clipEnd)(){};          // 0.24
} g_skinApi;

std::wstring skinsDir() { return g_dir + L"WheelBridge\\skins\\"; }

void findSkins() {
    g_skinNames.clear();
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((skinsDir() + L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
        const std::wstring ini = skinsDir() + fd.cFileName + L"\\skin.ini";
        // Hidden=1 in [Skin]: kept on disk (other skins may use its images) but not offered in the menu.
        if (GetFileAttributesW(ini.c_str()) != INVALID_FILE_ATTRIBUTES &&
            GetPrivateProfileIntW(L"Skin", L"Hidden", 0, ini.c_str()) == 0)
            g_skinNames.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(g_skinNames.begin(), g_skinNames.end());
}

std::wstring skinString(const std::wstring& ini, const std::wstring& sec, const wchar_t* key, const wchar_t* def = L"") {
    wchar_t buf[1024];
    GetPrivateProfileStringW(sec.c_str(), key, def, buf, 1024, ini.c_str());
    return buf;
}
double skinNumber(const std::wstring& ini, const std::wstring& sec, const wchar_t* key, double def) {
    const std::wstring v = skinString(ini, sec, key);
    if (v.empty()) return def;
    wchar_t* end = nullptr;
    const double d = wcstod(v.c_str(), &end);
    return end != v.c_str() ? d : def;
}
std::vector<std::string> splitNames(const std::string& all) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : all) {
        if (ch == ',') { out.push_back(cur); cur.clear(); }
        else if (ch != ' ' || !cur.empty()) cur += ch;
    }
    if (!all.empty()) out.push_back(cur);
    return out;
}
// skin.ini as UTF-8, however it was saved (Notepad offers all of these).
bool skinText(const std::wstring& path, std::string& out) {
    std::vector<uint8_t> b;
    if (!glyphs::readFile(path, b)) return false;
    if (b.size() >= 2 && b[0] == 0xFF && b[1] == 0xFE) {
        std::wstring w((b.size() - 2) / 2, L'\0'); std::memcpy(w.data(), b.data() + 2, w.size() * 2); out = utf8(w); return true;
    }
    out.assign(b.begin(), b.end());
    const int n = static_cast<int>(out.size());
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, out.data(), n, nullptr, 0) > 0) return true;
    const int len = MultiByteToWideChar(CP_ACP, 0, out.data(), n, nullptr, 0);
    std::wstring w(static_cast<size_t>(std::max(0, len)), L'\0');
    if (len > 0) MultiByteToWideChar(CP_ACP, 0, out.data(), n, w.data(), len);
    out = utf8(w);
    return true;
}
std::wstring wideOf(const std::string& s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(std::max(0, n)), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

void loadSkin(const std::wstring& name) {
    using namespace wb::skin;
    g_skin = {};
    g_skin.name = name;
    g_skin.dir = skinsDir() + name + L"\\";
    std::string text;
    if (!skinText(g_skin.dir + L"skin.ini", text)) {
        log(L"Speedometer: skin '" + name + L"' not found (" + g_skin.dir + L"skin.ini).");
        return;
    }
    const File f = File::parse(std::move(text));
    auto& bad = g_skin.problems;
    for (const auto& s : f.twice) bad.push_back("[" + s + "] is there twice: only the first counts");
    if (!f.has("skin")) bad.push_back("[Skin] is missing");
    auto side = [&](const char* key) {
        const double v = f.number("skin", key, 400);
        if (v >= 10 && v <= 8000) return static_cast<float>(v);
        bad.push_back(std::string("[Skin] ") + key + " must be 10 to 8000"); return 400.0f;
    };
    g_skin.width = side("Width"); g_skin.height = side("Height");
    for (const auto& [sec, keys] : f.sections) {
        const int n = sec.rfind("layer", 0) == 0 ? std::atoi(sec.c_str() + 5) : 0;
        if (sec != "skin" && (n < 1 || n > 300)) bad.push_back("[" + sec + "]: layers are called [Layer1] to [Layer300]");
    }
    for (int i = 1; i <= 300; ++i) {
        const std::string sec = "layer" + std::to_string(i);
        if (!f.has(sec)) continue;
        HudLayer L;
        L.name = "Layer" + std::to_string(i);
        auto say = [&](const std::string& m) { bad.push_back(L.name + ": " + m); };
        auto num = [&](const char* key, double def) { return static_cast<float>(f.number(sec, key, def)); };
        auto formula = [&](const char* key) {
            Formula o = Formula::parse(f.text(sec, key));
            if (!o.error().empty()) say(std::string(key) + ": " + o.error());
            return o;
        };
        auto paint = [&](const char* key, uint32_t def) {
            const std::string v = f.text(sec, key); uint32_t c = def;
            if (!v.empty() && !color(v, c)) { say(std::string(key) + "=" + v + " isn't a colour (use RRGGBB or RRGGBBAA)"); c = def; }
            return c;
        };
        const std::string image = f.text(sec, "Image"), frames = f.text(sec, "Frames"), words = f.text(sec, "Text"), names = f.text(sec, "Names"), type = File::lower(f.text(sec, "Type"));
        static const std::map<std::string, HudLayer::Kind> kinds = {{"needle", HudLayer::kNeedle}, {"arc", HudLayer::kArc}, {"bar", HudLayer::kBar}, {"lights", HudLayer::kLights}, {"ticks", HudLayer::kTicks},
            {"box", HudLayer::kBox}, {"line", HudLayer::kLine}, {"circle", HudLayer::kCircle}, {"image", HudLayer::kImage}, {"frames", HudLayer::kFrames}, {"text", HudLayer::kText}};
        if (!type.empty()) {
            const auto k = kinds.find(type);
            if (k == kinds.end()) { say("Type=" + type + " isn't one (image, frames, text, needle, arc, bar, lights, ticks, box, line, circle)"); continue; }
            L.kind = k->second;
        } else if (!image.empty()) L.kind = HudLayer::kImage;
        else if (!frames.empty()) L.kind = HudLayer::kFrames;
        else if (!words.empty() || !names.empty()) L.kind = HudLayer::kText;
        else { say("nothing to draw (give it a Type, an Image, Frames or Text)"); continue; }
        const bool shape = L.kind >= HudLayer::kNeedle;
        L.value = formula("Value"); L.visible = formula("Visible"); L.altWhen = formula("AltWhen");
        L.optional = f.number(sec, "Optional", 0) != 0;
        L.blend = f.number(sec, "Blend", 1) != 0;
        L.opacity = static_cast<float>(std::clamp(f.number(sec, "Opacity", 100), 0.0, 100.0) / 100.0);
        L.portrait = f.number(sec, "SeeThrough", 0) != 0;
        L.bob = num("Bob", 0); L.hop = num("Hop", 0); L.shake = num("Shake", 0); L.pulse = num("Pulse", 0);
        L.names = splitNames(names);
        L.scale = f.number(sec, "Scale", 1); L.offset = f.number(sec, "Offset", 0);
        L.lo = f.number(sec, "Min", 0); L.hi = f.number(sec, "Max", 1); L.smooth = std::clamp(f.number(sec, "Smooth", 0), 0.0, 5000.0);
        if (L.lo == L.hi) say("Min and Max are the same");
        L.x = num("X", 0); L.y = num("Y", 0);
        const bool sized = L.kind == HudLayer::kImage || L.kind == HudLayer::kFrames;
        L.w = num("W", sized ? g_skin.width : 0); L.h = num("H", sized ? g_skin.height : 0);
        L.size = num("Size", L.kind == HudLayer::kTicks ? 18 : 32);
        L.color = paint("Color", 0xFFFFFFFF); L.altColor = paint("AltColor", 0xFF3020FF); L.back = paint("BackColor", 0);
        const std::string align = File::lower(f.text(sec, "Align", "center"));
        L.align = align == "left" ? 0 : align == "right" ? 2 : 1;
        if (align != "left" && align != "right" && align != "center") say("Align is left, center or right");
        L.from = std::clamp(f.number(sec, "StartAngle", -135), -720.0, 720.0); L.to = std::clamp(f.number(sec, "EndAngle", 135), -720.0, 720.0);
        if (!f.text(sec, "AltFrom").empty()) L.altFrom = f.number(sec, "AltFrom", 200) / 100.0;
        L.radius = num("Radius", 0); L.thick = num("Thickness", 0); L.length = num("Length", 0); L.tail = num("Tail", 0); L.width = num("Width", 4); L.tip = num("TipWidth", L.width);
        L.x2 = num("X2", 0); L.y2 = num("Y2", 0); L.corner = num("Corner", 0); L.slant = num("Slant", 0); L.gap = num("Gap", 4); L.numberRadius = num("NumberRadius", 0);
        L.count = static_cast<int>(std::clamp(f.number(sec, "Count", static_cast<double>(L.names.size())), 0.0, 2000.0)); L.round = f.number(sec, "Round", 0) != 0;
        if (const std::string d = f.text(sec, "Direction"); !d.empty()) { if (!way(d, L.way)) say("Direction is right, left, up or down"); L.reveal = true; }
        // Fonts: a folder of letters, a font file in the skin's folder, or an installed font.
        const bool writes = L.kind == HudLayer::kText || L.kind == HudLayer::kTicks;
        const std::string font = f.text(sec, "Font"), other = f.text(sec, "AltFont"), installed = f.text(sec, "FontName");
        const int weight = f.number(sec, "Bold", 0) != 0 ? 700 : 0; const BOOL italic = f.number(sec, "Italic", 0) != 0;
        const std::string low = File::lower(font); const bool file = low.size() > 4 && (low.compare(low.size() - 4, 4, ".ttf") == 0 || low.compare(low.size() - 4, 4, ".otf") == 0);
        if (writes && (file || !installed.empty())) {
            if (!g_skinApi.createFont || !g_skinApi.textFont) say("fonts need a newer ViceHook");
            else if ((L.face = g_skinApi.createFont(file ? utf8(g_skin.dir + wideOf(font)).c_str() : installed.c_str(), weight, italic)) < 0) say("font " + (file ? font : installed) + " can't be used");
        } else if (!font.empty()) L.font = g_skin.dir + wideOf(font) + L"\\";
        if (!other.empty()) L.altFont = g_skin.dir + wideOf(other) + L"\\";
        // What each kind can't do without.
        auto need = [&](float v, const char* key) { if (v <= 0) say(std::string(key) + " is missing"); };
        switch (L.kind) {
            case HudLayer::kImage:
                if (image.empty()) { say("Image is missing"); continue; }
                L.paths.push_back(g_skin.dir + wideOf(image));
                if (L.reveal && L.value.empty()) say("Direction needs a Value");
                if (L.reveal && !g_skinApi.clipBegin) say("Direction on a picture needs ViceHook 0.24 or newer");
                break;
            case HudLayer::kFrames:
                if (!safeFrames(frames, !L.names.empty())) { say(L.names.empty() ? "Frames needs one %d, like needle_%03d.png" : "Frames with Names needs one %s, like gear_%s.png"); continue; }
                if (L.count < 1) say("Count is missing");
                for (int k = 0; k < L.count; ++k) {
                    char buf[512];
                    if (!L.names.empty()) std::snprintf(buf, sizeof(buf), frames.c_str(), k < static_cast<int>(L.names.size()) ? L.names[k].c_str() : "");
                    else std::snprintf(buf, sizeof(buf), frames.c_str(), k);
                    L.paths.push_back(g_skin.dir + wideOf(buf));
                }
                break;
            case HudLayer::kText:
                if (words.find('{') != std::string::npos) { std::string e; L.pieces = splitText(words, e); if (!e.empty()) say("Text: " + e); }
                else if (!safeFormat(words.empty() ? "%.0f" : words, L.format)) { say("Text can hold one number like %.0f, or {speed}"); L.format = "?"; }
                break;
            case HudLayer::kNeedle: need(L.length, "Length"); if (L.value.empty()) say("Value is missing"); break;
            case HudLayer::kArc: need(L.radius, "Radius"); need(L.thick, "Thickness"); break;
            case HudLayer::kBar: need(L.w, "W"); need(L.h, "H"); if (L.value.empty()) say("Value is missing"); break;
            case HudLayer::kLights: need(L.w, "W"); need(L.h, "H"); L.count = std::min(L.count, 100); if (L.count < 1) say("Count is missing"); if (L.value.empty()) say("Value is missing"); break;
            case HudLayer::kTicks: need(L.radius, "Radius"); L.count = std::min(L.count, 200); if (L.count < 2) say("Count must be 2 or more"); break;
            case HudLayer::kBox: need(L.w, "W"); need(L.h, "H"); break;
            case HudLayer::kCircle: need(L.radius, "Radius"); break;
            case HudLayer::kLine: break;
        }
        if (shape && !g_skinApi.poly) say("shapes need ViceHook 0.11 or newer");
        for (const auto& k : f.unused(sec)) say("\"" + k + "\" isn't a setting");
        L.tex.assign(L.paths.size(), -2);
        g_skin.layers.push_back(std::move(L));
    }
    if (g_skin.layers.empty()) bad.push_back("no layer to draw");
    size_t images = 0;
    for (const auto& L : g_skin.layers) images += L.paths.size();
    log(fmt(L"Speedometer: skin '%ls', %d layer(s), %d image(s).", name.c_str(), static_cast<int>(g_skin.layers.size()), static_cast<int>(images)));
    for (const auto& p : bad) log(L"Speedometer: skin.ini: " + wideOf(p) + L".");
}

// While the Speedometer page is open: saved files of the skin show at once, and
// new skin folders appear in the list, without a restart.
void watchSkins() {
    static uint64_t looked = 0; static std::wstring who; static uint64_t newest = 0; static size_t files = 0;
    const uint64_t now = GetTickCount64();
    if (now - looked < 700) return;
    looked = now;
    WIN32_FIND_DATAW fd{}; uint64_t last = 0; size_t count = 0;
    HANDLE h = FindFirstFileW((g_skin.dir + L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        ++count; last = std::max(last, uint64_t(fd.ftLastWriteTime.dwHighDateTime) << 32 | fd.ftLastWriteTime.dwLowDateTime);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (who == g_skin.name && (last != newest || count != files)) {
        if (g_skinApi.release) for (const auto& L : g_skin.layers) for (int t : L.tex) if (t >= 0) g_skinApi.release(t);
        loadSkin(std::wstring(g_skin.name));
        toast(g_skin.problems.empty() ? "Skin loaded again" : "Skin loaded again, with problems");
    }
    who = g_skin.name; newest = last; files = count;
    const auto had = g_skinNames;
    findSkins();
    if (g_skinNames != had) {
        for (size_t i = 0; i < g_skinNames.size(); ++i) if (g_skinNames[i] == g_skin.name) g_cfg.hud.skinIndex = static_cast<double>(i);
        for (Item& it : g_items) if (it.value == &g_cfg.hud.skinIndex) it.hi = std::max(0.0, static_cast<double>(g_skinNames.size()) - 1);
    }
}

void loadSkinTextures(int n) {
    if (g_skin.loaded || !g_hudApi.ok) return;
    size_t k = 0;
    for (auto& L : g_skin.layers) {
        for (size_t f = 0; f < L.tex.size(); ++f, ++k) {
            if (k < g_skin.loadCursor) continue;
            if (n-- <= 0) return;
            L.tex[f] = g_hudApi.create(utf8(L.paths[f]).c_str());
            if (L.tex[f] < 0 && f == 0 && !L.optional) {
                log(L"Speedometer: image missing: " + L.paths[f]);
                g_skin.problems.push_back(L.name + ": picture " + utf8(L.paths[f].substr(g_skin.dir.size())) + " not found");
            }
            ++g_skin.loadCursor;
        }
    }
    g_skin.loaded = true;
}
