// Every skin drawn, and manual gears with the DualSense, in the real plugin
// code (Windows only). Arguments: the repository, and a folder for what each
// skin draws (to look at, or to compare two versions).
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "WheelBridge.cpp"
#include <cassert>
#include <filesystem>
#include <fstream>
namespace fs = std::filesystem;
static std::vector<std::string> g_drawn, g_tex;
template <class... A> static std::string fmt2(const char* f, A... a) { char b[300]; std::snprintf(b, sizeof(b), f, a...); return b; }
static void write(const std::string& p) { std::ofstream f(p, std::ios::binary); for (auto& l : g_drawn) f << l << "\n"; }
#ifndef OLD_SKINS
static std::vector<int> g_sheets;
static void put(const fs::path& p, const std::string& t) { fs::create_directories(p.parent_path()); std::ofstream(p, std::ios::binary) << t; }

static void gears() {
    alignas(16) uint8_t gb[512]{}, stack[1024]{}; float ratio[] = {-3.5f, 3.5f, 2.5f, 1.93f, 1.53f, 1.21f, 1.0f};
    auto* r = reinterpret_cast<wb::hook::Regs*>(stack + 256);
    auto run = [&](int engaged) {
        gbInt(gb, kGbCount) = 7; gbInt(gb, kGbFirst) = 1; gbInt(gb, kGbReverse) = 0; gbInt(gb, kGbHighest) = 6; gbInt(gb, kGbLowest) = 0; gbInt(gb, kGbEngaged) = engaged;
        *reinterpret_cast<float**>(gb + kGbRatios) = ratio; r->ret = 0x1234;
        const float engine = 400, top = 860; std::memcpy(const_cast<uint8_t*>(wb::hook::stackArg(r, 4)), &engine, 4); std::memcpy(stack + 256 - 0x68 + 0x30, &top, 4);
        padGearCore(r, gb);
    };
    auto limits = [&](int lo, int hi) { return gbInt(gb, kGbLowest) == lo && gbInt(gb, kGbHighest) == hi && r->ret == 0x5678; };
    g_afterStub = 0x5678; g_overRevLimit = 1.15f; g_speedMs = 20; g_padR2 = 1; g_padL2 = 0; g_padFresh = true;
    run(3); assert(limits(3, 3) && g_gearShown == 3);                       // goes on in 3rd
    g_padShift = 1; run(3); assert(limits(4, 4) && g_gearShown == 4); run(4); assert(limits(4, 4));
    g_padShift = -3; run(4); assert(limits(0, 1) && g_gearShown == 1);      // 1st leaves the game its reverse
    g_padShift = 1; run(1); assert(limits(2, 2));
    g_speedMs = 0; g_padR2 = 0; g_padL2 = 1; run(2); assert(limits(0, 1)); run(0); assert(limits(0, 1) && g_gearShown == 0);
    g_padFresh = true; g_padL2 = 0; g_speedMs = 30; run(5); assert(limits(5, 5) && g_gearFromGame);
    g_driving = false; g_cfg = Config{}; assert(!g_cfg.dualsense.manual);   // off unless switched on
}
static bool problem(const char* t) { for (auto& p : g_skin.problems) if (p.find(t) != std::string::npos) return true; return false; }
static void makers(const fs::path& d) {
    const fs::path s = d / "WheelBridge/skins/mine/skin.ini";
    put(s, "[Skin]\nWidth=5\n[Layer1]\nType=nedle\n[Layer2]\nType=needle\nLenght=5\nValue=speeed\n[Layer3]\nText=%s %n\n[Layer4]\nFrames=a_%s%s.png\nCount=3\n[Layer5]\nImage=none.png\n[Layer6]\nType=arc\nColor=red\n[Layer6]\n[Layer7]\nX=1\n[Lair8]\nX=1\n[Layer9]\nText={speed\n");
    loadSkin(L"mine"); loadSkinTextures(1000);
    for (const char* t : {"Width must be", "Layer1: Type=nedle", "Layer2: \"lenght\"", "Layer2: Length is missing", "Layer2: Value: there is no value called speeed", "Layer3: Text can hold", "Layer4: Frames needs", "none.png not found",
                          "Color=red", "Radius is missing", "[Layer6] is there twice", "Layer7: nothing", "[lair8]", "Layer9: Text: a }"}) if (!problem(t)) { std::fprintf(stderr, "missing: %s\n", t); for (auto& p : g_skin.problems) std::fprintf(stderr, "  %s\n", p.c_str()); assert(false); }
    drawSkin({0, 0, .001f, .001f, 1, .016}); drawSkinProblems();
    // Names in any language, however the file is saved.
    put(s, "\xEF\xBB\xBF[Skin]\n[Layer1]\nText=\xE9\x80\x9F\xE5\xBA\xA6 {speed_kmh:1}\n"); loadSkin(L"mine"); assert(g_skin.problems.empty());
    g_hudState.demo = false; g_speedMs = 10; g_drawn.clear(); drawSkin({0, 0, .001f, .001f, 1, .016}); assert(g_drawn.size() == 1 && g_drawn[0].find("\xE9\x80\x9F\xE5\xBA\xA6 36.0") != std::string::npos);
    // Every way to draw: nothing leaves its limits, whatever the numbers.
    std::string all = "[Skin]\n"; int n = 0;
    for (const char* t : {"needle", "arc", "bar", "lights", "ticks", "box", "line", "circle"}) for (const char* e : {"", "Direction=up\nSlant=9\nRound=1\nCorner=99\n", "Direction=left\nThickness=9999\nStartAngle=9999\nCount=2000\n", "Max=-5\nGap=-50\nWidth=-3\nCorner=-4\n"})
        all += "[Layer" + std::to_string(++n) + "]\nType=" + t + "\nX=100\nY=100\nRadius=50\nThickness=5\nLength=30\nW=80\nH=20\nX2=9\nCount=5\nValue=rpm_frac*1.3-0.1\nNames=a,b\nBackColor=FFFFFF30\nAltFrom=60\n" + e;
    put(s, all); loadSkin(L"mine"); assert(static_cast<int>(g_skin.layers.size()) == n);
    for (double f : {0.0, .5, 1.0, -9.0, 1e300}) { g_hudState.rpmFrac = f; drawSkin({0, 0, .001f, .001f, 1, .016}); }
    g_hudState = HudState{};
    // Every value reads, live and in the preview, and stays in the range the guide gives.
    for (bool demo : {false, true}) for (const auto& v : wb::skin::kValues) { g_hudState.demo = demo; const double x = hudValue(v.name); assert(std::isfinite(x)); if (demo && x > v.hi + 1e-6 && std::string(v.name) != "redline") { std::fprintf(stderr, "%s %f\n", v.name, x); assert(false); } }
    for (const char* w : wb::skin::kWords) (void)skinWord(w);
    g_hudState.demo = false;
}
#endif
int main(int argc, char** argv) {
    assert(argc > 2);
    const auto d = fs::temp_directory_path() / ("wb-skin-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64()));
    fs::create_directories(d / "WheelBridge"); fs::copy(fs::path(argv[1]) / "skins", d / "WheelBridge/skins", fs::copy_options::recursive);
    if (argc > 3) fs::copy(argv[3], d / "WheelBridge/skins", fs::copy_options::recursive | fs::copy_options::skip_existing);
    g_dir = d.wstring() + L"\\"; g_logPath = g_dir + L"WheelBridge.log";
    g_ui.rect = [](float x, float y, float w, float h, uint32_t c) { g_drawn.push_back(fmt2("R %f %f %f %f %08X", x, y, w, h, c)); };
    g_ui.text = [](const char* t, float x, float y, float s, uint32_t c, int a) { g_drawn.push_back(fmt2("T %f %f %f %08X %d ", x, y, s, c, a) + t); };
    g_ui.ok = true;
    g_hudApi.create = [](const char* p) -> int { if (GetFileAttributesW(fs::u8path(p).wstring().c_str()) == INVALID_FILE_ATTRIBUTES) return -1; g_tex.push_back(p); return static_cast<int>(g_tex.size()) - 1; };
    g_hudApi.image = [](int t, float x, float y, float w, float h, float o) { if (t >= 0) g_drawn.push_back(fmt2("I %.4f %.4f %.4f %.4f %.2f ", x, y, w, h, o) + g_tex[t].substr(g_tex[t].find("skins"))); };
    g_hudApi.ok = true;
#ifndef OLD_SKINS
    g_skinApi.poly = [](const float* xy, int n, uint32_t c) { assert(n >= 3 && n <= 64); std::string l = fmt2("P %08X", c); for (int i = 0; i < n * 2; ++i) { assert(std::isfinite(xy[i]) && std::fabs(xy[i]) < 1e6); l += fmt2(" %f", xy[i]); } g_drawn.push_back(l); };
    g_skinApi.textFont = [](const char* t, float x, float y, float s, uint32_t c, int a, int) { g_ui.text(t, x, y, s, c, a); };
    g_skinApi.createFont = [](const char*, int, BOOL) { return 64; };
    g_skinApi.clipBegin = [](float, float, float, float) {}; g_skinApi.clipEnd = [] {};
#endif
    findSkins(); assert(g_skinNames.size() >= 5);
    g_driving = true; g_cfg.hud.enabled = true; g_cfg.hud.autoDim = false; g_speedMs = 38; g_gearShown = 4; g_cfg.hud.animatePortrait = false; g_cfg.hud.fuelGauge = true;
    for (const auto& n : g_skinNames) {
        g_cfg.hud.skin = n; for (size_t i = 0; i < g_skinNames.size(); ++i) if (g_skinNames[i] == n) g_cfg.hud.skinIndex = double(i);
        for (int k = 0; k < 90; ++k) { g_drawn.clear(); g_hudState.nextBlink = 1e12; g_engineRadS = 600; g_topRadS = 860; g_revsAt = GetTickCount64(); drawHud(); Sleep(12); }
        assert(!g_drawn.empty()); write(std::string(argv[2]) + "skin-" + utf8(n) + ".txt");
#ifndef OLD_SKINS
        for (auto& p : g_skin.problems) std::printf("%s: %s\n", utf8(n).c_str(), p.c_str());
        if (n.rfind(L"starter", 0) == 0) {
            assert(g_skin.problems.empty());
            const float k = std::min(1152 / g_skin.width, 648 / g_skin.height);
            g_hudState = HudState{}; g_hudState.demo = true; g_hudState.time = 41.4; g_hudState.rpmFrac = .9; g_hudState.shownSpeed = 168; g_drawn.clear();
            drawSkin({.5f - g_skin.width * k / 2560, .5f - g_skin.height * k / 1440, k / 1280, k / 720, 1, .016});
            write(std::string(argv[2]) + "big-" + utf8(n) + ".txt"); g_hudState = HudState{};
        }
#endif
    }
#ifndef OLD_SKINS
    // The letters of each font become one picture.
    glyphs::fromPixels = [](const uint32_t* p, int w, int h) { uint32_t any = 0; for (int i = 0; i < w * h; ++i) any |= p[i]; assert(any); g_sheets.push_back(w * h); return 7000 + int(g_sheets.size()); };
    static int parts = 0; glyphs::imagePart = [](int t, float, float, float, float, float, float, float, float, float) { assert(t > 7000); ++parts; };
    GlyphFont& f = glyphFont(skinsDir() + L"fonts\\fredoka-white\\"); int ticks = 0;
    while (std::any_of(g_fonts.begin(), g_fonts.end(), [](auto& kv) { return kv.second.ok && !glyphs::sheets[&kv.second].done; })) { glyphs::tick(); assert(++ticks < 5000); }
    g_drawn.clear(); drawGlyphText(f, "Wheel Bridge", 0, 0, .02f, .02f, 0, 1); assert(parts == 11 && g_drawn.empty());
    std::printf("fonts: %d sheets in %d ticks\n", int(g_sheets.size()), ticks);
    glyphs::fromPixels = nullptr; glyphs::imagePart = nullptr;
    makers(d); gears();
    {   // The pointer's window: follows the mouse, hides, ends by itself, starts again.
        HWND w = CreateWindowExW(0, L"STATIC", L"game", WS_POPUP | WS_VISIBLE, 100, 50, 800, 600, nullptr, nullptr, nullptr, nullptr); assert(w);
        mousehud::reader() = [](mousehud::Mouse* m) -> BOOL { m->x = .5f; m->y = .25f; m->inside = TRUE; return TRUE; };
        for (int round = 0; round < 2; ++round) {
            for (int i = 0; i < 100 && !pointer::want(); ++i) { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(20); }
            HWND p = FindWindowW(L"WheelBridgePointer", nullptr); RECT r{}; if (p) GetWindowRect(p, &r); if (!p || r.left != 499) std::fprintf(stderr, "pointer: %s %ld %ld shown %d\n", p ? "window" : "none", r.left, r.top, int(pointer::shownAt.load() != 0));
            assert(p && GetWindowRect(p, &r) && r.left == 499 && r.top == 199 && IsWindowVisible(p));
            for (int i = 0; i < 60 && FindWindowW(L"WheelBridgePointer", nullptr); ++i) Sleep(50);
            assert(!FindWindowW(L"WheelBridgePointer", nullptr)); WaitForSingleObject(pointer::thread, 2000);
        }
        DestroyWindow(w);
    }
    { std::vector<uint32_t> px(37 * 37); pointer::paint(px.data(), 37); int solid = 0; for (uint32_t v : px) { const unsigned a = v >> 24; assert(((v >> 16) & 255) <= a && (v & 255) <= a); solid += a == 255; } assert(solid > 200); std::ofstream(std::string(argv[2]) + "pointer.raw", std::ios::binary).write(reinterpret_cast<char*>(px.data()), long(px.size() * 4)); }
#endif
    {   // The guide names every value and word.
        std::ifstream f(fs::path(argv[1]) / "docs/MAKE-A-SPEEDOMETER.md", std::ios::binary); const std::string t{std::istreambuf_iterator<char>(f), {}};
        for (const auto& v : wb::skin::kValues) if (t.find("| `" + std::string(v.name) + "` |") == std::string::npos) { std::fprintf(stderr, "not in the guide: %s\n", v.name); assert(false); }
        for (const char* w : wb::skin::kWords) assert(t.find("`{" + std::string(w) + "}`") != std::string::npos);
    }
    std::error_code ec; fs::remove_all(d, ec);
    std::puts("skins and pad gears passed");
}
