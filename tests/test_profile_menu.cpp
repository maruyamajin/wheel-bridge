// The Profiles page and the starting guide, in the real plugin code with a
// folder of its own (Windows only). With a path as argument it also writes
// what each screen draws, to look at the layout.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "WheelBridge.cpp"
#include <cassert>
#include <filesystem>
#include <fstream>
static std::vector<std::string> g_drawn, g_tex;
static std::string g_out;
template <class... A> static std::string fmt2(const char* f, A... a) { char b[200]; std::snprintf(b, sizeof(b), f, a...); return b; }
static void tap(DWORD vk) { onKey(vk, 0, 0, FALSE, FALSE, FALSE, FALSE); onKey(vk, 0, 0, FALSE, FALSE, TRUE, TRUE); }
static void draw(const char* shot = nullptr) {
    g_drawn.clear();
    drawMenu();
    if (!shot || g_out.empty()) return;
    std::ofstream f(g_out + shot + ".txt", std::ios::binary);
    for (auto& l : g_drawn) f << l << "\n";
}
static bool sees(const char* t) { for (auto& l : g_drawn) if (l.find(t) != std::string::npos) return true; return false; }
static void go(const char* label) {              // the row with this name on the open page
    for (int i = 0; i < 200; ++i) { if (std::string(g_items[g_menuSel].label) == label) return; tap(VK_DOWN); }
    std::fprintf(stderr, "no row %s\n", label); assert(false);
}
static double get(const char* label) { const int i = itemIndex(label); assert(i >= 0); return g_items[i].kind == ItemKind::Toggle ? *g_items[i].flag : *g_items[i].value * g_items[i].scale; }

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    const auto d = fs::temp_directory_path() / ("wb-prof-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64()));
    fs::create_directories(d);
    if (argc > 2) { g_out = argv[2]; fs::create_directories(d / "WheelBridge"); fs::copy(fs::path(argv[1]) / "menu", d / "WheelBridge/menu", fs::copy_options::recursive); fs::copy(fs::path(argv[1]) / "skins", d / "WheelBridge/skins", fs::copy_options::recursive); }
    fs::copy_file(argc > 1 ? fs::path(argv[1]) / "config/WheelBridge.ini" : fs::path("config/WheelBridge.ini"), d / "WheelBridge.ini");
    g_dir = d.wstring() + L"\\"; g_logPath = g_dir + L"WheelBridge.log";
    g_ui.rect = [](float x, float y, float w, float h, uint32_t c) { g_drawn.push_back(fmt2("R %f %f %f %f %08X", x, y, w, h, c)); };
    g_ui.text = [](const char* t, float x, float y, float s, uint32_t c, int a) { g_drawn.push_back(fmt2("T %f %f %f %08X %d ", x, y, s, c, a) + t); };
    g_ui.ok = true;
    if (argc > 2) {
        g_hudApi.create = [](const char* p) -> int { g_tex.push_back(p); return static_cast<int>(g_tex.size()) - 1; };
        g_hudApi.image = [](int t, float x, float y, float w, float h, float o) { if (t >= 0) g_drawn.push_back(fmt2("I %f %f %f %f %f ", x, y, w, h, o) + g_tex[t]); };
        g_hudApi.ok = true;
    }
    loadConfig(g_cfg);
    if (g_cfg.feelPreset > 0) selectPreset(static_cast<int>(g_cfg.feelPreset));
    loadDefaults(); profiles::load(); buildMenu(); rememberSaved();
    g_cfg.ffb.strength = 42; g_cfg.wheelRotation = 540;      // mine: no profile touches these

    // Every setting of the ready-made ones is a row of the menu, within its range.
    for (int i = 0; i < wb::profile::kReadyCount; ++i) for (const auto& [k, v] : wb::profile::ready(i, 540)) {
        bool found = false;
        for (const Item& it : g_items) if (profiles::keyOf(it) == k) { found = true; assert(it.kind == ItemKind::Toggle ? v == 0 || v == 1 : v >= it.lo && v <= it.hi); }
        if (!found) { std::fprintf(stderr, "no menu row: %s\n", k.c_str()); assert(false); }
    }

    // First start: the guide, Racing, buttons later.
    tap(VK_OEM_5); assert(g_guideStep == 0); draw("guide-0");
    tap(VK_RETURN); tap(VK_RETURN); assert(kGuide[g_guideStep].live == 4); draw("guide-profile");
    tap(VK_RIGHT); tap(VK_RIGHT); assert(g_guideProfile == 2); draw();
    tap(VK_RETURN);
    assert(g_profileActive == "Racing ready" && g_cfg.steering.realRatio && get("Real steering ratio") == 1 && g_cfg.steering.ratio == 7);
    assert(!g_cfg.gear.manual && profiles::manualWaits && g_cfg.ffb.strength == 42 && g_cfg.wheelRotation == 540);
    assert(profiles::mine.empty());                                     // a first start keeps no "last settings"
    assert(std::string(kGuide[g_guideStep].title) == "Force feedback");  // Steering speed passed over: a real ratio
    tap(VK_BACK); assert(kGuide[g_guideStep].live == 4); tap(VK_RETURN);
    while (kGuide[g_guideStep].live != 5) { draw(); tap(VK_RETURN); }
    draw("guide-ask"); tap(VK_RETURN); assert(kGuide[g_guideStep].live == 6); draw("guide-shift");
    auto press = [&](int b) { g_buttonsDown = 0; draw(); g_buttonsDown = 1ull << b; draw(); g_buttonsDown = 0; draw(); };
    tap(VK_RIGHT); assert(g_learning >= 0); draw("guide-learn"); press(5); assert(g_cfg.gear.upButton == 5 && g_learning < 0 && !g_cfg.gear.manual);
    tap(VK_DOWN); tap(VK_RIGHT); press(4); assert(g_cfg.gear.downButton == 4 && g_cfg.gear.manual);   // manual waited for this
    tap(VK_DOWN); tap(VK_RIGHT); tap(VK_ESCAPE); assert(g_learning < 0 && kGuide[g_guideStep].live == 6 && g_cfg.gear.reverseButton < 0);
    tap(VK_UP); tap(VK_UP); tap(VK_LEFT); assert(g_cfg.gear.upButton < 0); tap(VK_RIGHT); press(5);
    tap(VK_RETURN); draw("guide-car"); tap(VK_RIGHT); press(9); assert(g_cfg.carButton[kFnHeadlights] == 9);
    tap(VK_RETURN); draw("guide-view"); tap(VK_DOWN); tap(VK_DOWN); tap(VK_RIGHT); draw(); press(10); assert(g_cfg.buttonSource[0] == 10);
    tap(VK_BACK); tap(VK_BACK); tap(VK_BACK); assert(kGuide[g_guideStep].live == 5); tap(VK_LEFT); tap(VK_RETURN);
    assert(std::string(kGuide[g_guideStep].title) == "Gears"); tap(VK_BACK); assert(kGuide[g_guideStep].live == 5);
    while (g_guideStep >= 0) { draw(); tap(VK_RETURN); }
    assert(!g_menuOpen && iniBool(L"Menu", L"GuideDone", false)); saveMenu(); g_menuDirty = false;

    // The page: first on the front page; one of the ready-made ones and back.
    tap(VK_OEM_5); draw("menu-front"); assert(std::string(g_items[visibleItems().front()].label) == "Profiles");
    g_menuSel = visibleItems().front(); tap(VK_RETURN); draw("profiles-1"); assert(g_hudApi.ok || sees("Racing ready"));
    g_cfg.ffb.damper = 33; g_cfg.ffb.kerbKicks = 77; g_menuDirty = true; draw(); assert(std::string(itemValue(g_items[itemIndex("Racing ready")], false)) == "In use, changed");
    go("Drift ready"); tap(VK_RETURN); draw("profiles-2");
    assert(g_profileActive == "Drift ready" && std::string(g_items[g_menuSel].label) == "Drift ready" && g_cfg.feelPreset == 2 && std::wstring(g_carSection) == L"Preset.Futo");
    assert(!g_cfg.steering.realRatio && g_cfg.ffb.kerbKicks == 40 && g_cfg.ffb.damper == 33 && g_cfg.gear.manual);   // the damper is the wheel's
    assert(profiles::mine.size() == 1 && profiles::mine[0].name == "My last settings");
    assert(itemValue(g_items[g_menuSel], false) == "In use");
    go("My last settings"); tap(VK_RETURN); draw();
    assert(g_cfg.ffb.kerbKicks == 77 && g_cfg.steering.realRatio && g_cfg.feelPreset == 0 && g_profileActive.empty());

    // Your own: many, named, changed, renamed, deleted.
    go("Save my settings as a new profile"); tap(VK_RETURN); assert(profiles::naming); draw("profiles-name");
    for (char ch : std::string("TOUGE")) tap(ch);
    tap(VK_OEM_5); tap(VK_RETURN); draw();
    assert(!profiles::naming && wb::profile::sameName(g_profileActive, "touge") && fs::exists(d / "WheelBridge/profiles" / (g_profileActive + ".ini")) && !fs::exists(d / "WheelBridge/profiles/My profile.ini"));
    const std::string touge = g_profileActive;
    for (int i = 0; i < 40; ++i) { go("Save my settings as a new profile"); tap(VK_RETURN); tap(VK_ESCAPE); draw(); }
    assert(profiles::mine.size() == 42 && g_profileActive == "My profile 40"); draw("profiles-many");
    go(touge.c_str()); g_cfg.ffb.kerbKicks = 5; tap(VK_RETURN); draw(); assert(g_cfg.ffb.kerbKicks == 77);
    g_cfg.ffb.kerbKicks = 10; go("Save changes to it"); tap(VK_RETURN); draw();
    go("My profile 7"); tap(VK_RETURN); draw(); assert(g_cfg.ffb.kerbKicks == 77);
    go(touge.c_str()); tap(VK_RETURN); draw("profiles-3"); assert(g_cfg.ffb.kerbKicks == 10);
    go("Rename it"); tap(VK_RETURN); tap(VK_BACK); for (char ch : std::string("RACING READY")) tap(ch == ' ' ? VK_SPACE : ch); tap(VK_RETURN); draw();
    assert(wb::profile::sameName(g_profileActive, "racing ready 2") && std::string(g_items[g_menuSel].label) == "Rename it");
    go("Delete it"); tap(VK_RETURN); assert(profiles::mine.size() == 42 && itemValue(g_items[g_menuSel], false) == "Press again to delete"); tap(VK_RETURN); draw();
    assert(profiles::mine.size() == 41 && g_profileActive.empty() && !fs::exists(d / "WheelBridge/profiles/racing ready 2.ini") && g_cfg.ffb.kerbKicks == 10);

    // Not while moving; Undo takes a switch back; a restart remembers.
    g_driving = true; g_speedMs = 20; go("Easy drive"); tap(VK_RETURN); assert(g_profileActive.empty()); g_speedMs = 0;
    tap(VK_OEM_5); tap(VK_OEM_5); go("Easy drive"); tap(VK_RETURN); draw();
    assert(g_profileActive == "Easy drive" && !g_cfg.gear.manual && g_cfg.gear.abs == 2 && g_cfg.gear.tc == 2 && g_cfg.ffb.strength == 42);
    runAction(kActUndo); draw(); assert(g_profileActive.empty() && g_cfg.ffb.kerbKicks == 10 && g_cfg.gear.manual);
    go("My profile 3"); tap(VK_RETURN); draw(); tap(VK_OEM_5); saveMenu();
    {   // The button: the next one each press, not while moving or with the menu open, round to the first.
        assert(!g_menuOpen);
        const int from = profiles::find(g_profileActive);
        g_profilePresses = 1; draw(); assert(g_profileActive == profiles::nameOf(from + 1));
        g_speedMs = 20; g_profilePresses = 1; draw(); assert(g_profileActive == profiles::nameOf(from + 1)); g_speedMs = 0;
        g_menuOpen = true; g_profilePresses = 1; draw(); assert(g_profileActive == profiles::nameOf(from + 1)); g_menuOpen = false;
        assert(profiles::use(profiles::count() - 1)); g_profilePresses = 1; draw(); assert(g_profileActive == "Easy drive");
        const int row = itemIndex("Next profile"); assert(row >= 0 && bindIdOf(g_items[row]) == wb::bind::kProfileNext);
        assert(profiles::use(profiles::find("My profile 3"))); saveMenu();
    }
    { std::ofstream bad(d / "WheelBridge/profiles/Bad.ini"); bad << "hello"; std::ofstream bob(d / "WheelBridge/profiles/From Bob.ini"); bob << "Profile=1\nName=Easy drive\nForceFeedback.Strength=100\nSimulation.KerbKicks=900\n"; }
    forgetIniCache(); profiles::load(); buildMenu();
    assert(g_profileActive == "My profile 3" && profiles::mine.size() == 42 && profiles::find("From Bob") >= 0);
    assert(profiles::use(profiles::find("From Bob"))); assert(g_cfg.ffb.kerbKicks == 100 && g_cfg.ffb.strength == 42);
    {   // DualSense effects: only while a DualSense drives, with the game running.
        const uint64_t t = GetTickCount64();
        auto wants = [&] { dsout::update(true, t); return dsout::wanted; };
        g_cfg.dualsense.enabled = true; g_padVid = 0x054C; g_wheelConnected = false; g_hudBlocked = false; g_revsAt = t; g_topRadS = 700; g_engineRadS = 300; g_gearShown = 2;
        assert(wants() && dsout::look.left[0] == 0x21);
        g_wheelConnected = true; g_wheelPaused = false; assert(!wants()); g_wheelPaused = true; assert(wants());
        g_tyreLive = true; g_tyreLock = 0.8f; assert(wants() && dsout::look.left[0] == 0x26); g_tyreLive = false;
        g_revsAt = t - 800; assert(!wants()); g_revsAt = t; g_padVid = 0x045E; assert(!wants()); g_padVid = 0x054C;
        g_cfg.dualsense.enabled = false; assert(!wants());
        dsout::update(false, t); assert(!dsout::wanted); dsout::apply(t);
        assert(itemIndex("DualSense effects") >= 0 && groupIndexOf(itemIndex("DualSense")) == 0);
    }
    {   // The switch: a row on the first page right after the folders, Ctrl + the menu key, kept in the ini.
        g_menuOpen = false; g_guideStep = -1; g_category = g_group = -1; tap(VK_OEM_5); assert(g_menuOpen);
        const auto rows = visibleItems(); int at = -1, folders = 0;
        for (size_t i = 0; i < rows.size(); ++i) { if (g_items[rows[i]].label == g_modLabel) at = int(i); if (isGroup(rows[i])) folders = int(i); }
        assert(at == folders + 1 && !g_modOff && std::string(g_modLabel) == "Wheel Bridge: On" && std::strlen(g_items[rows[at]].help) > 20);
        g_menuSel = rows[at]; draw("menu-switch"); tap(VK_RETURN);
        assert(g_modOff && std::string(g_modLabel) == "Wheel Bridge: Off" && iniBool(L"Menu", L"Off", false));
        draw("menu-switch-off"); tap(VK_OEM_5); assert(!g_menuOpen);
        BYTE keys[256]{}; keys[VK_CONTROL] = 0x80; SetKeyboardState(keys);
        tap(VK_OEM_5); assert(!g_modOff && !g_menuOpen && !iniBool(L"Menu", L"Off", true));
        keys[VK_CONTROL] = 0; SetKeyboardState(keys); tap(VK_OEM_5); assert(g_menuOpen && !g_modOff); tap(VK_OEM_5);
    }
    std::puts("profile menu and guide ok");
    std::error_code ec; fs::remove_all(d, ec);
}
