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
    if (shot && g_menuOpen) g_menuOpenedAt = hudSeconds() - 1;      // (past its fading in)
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
    tap(VK_OEM_5); draw("menu-front"); assert(isModSwitch(visibleItems().front()) && std::string(g_items[visibleItems()[1]].label) == "Profiles" && !isModSwitch(g_menuSel));
    g_menuSel = visibleItems()[1]; tap(VK_RETURN); draw("profiles-1"); assert(g_hudApi.ok || sees("Racing ready"));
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
    {   // No text is left with a place that nobody knows, for any device; the last one pressed decides.
        for (int h = 0; h < 3; ++h) {
            g_inputHint = h;
            for (const Item& it : g_items) if (it.help) { const std::string t = named(it.help); if (t.find('{') != t.npos) std::fprintf(stderr, "%s: %s\n", it.label, t.c_str()); assert(t.find('{') == t.npos); }
            for (const auto& st : kGuide) { const GuidePreview pv(st); for (const char* l : pv.lines) if (l) assert(named(l).find('{') == std::string::npos); assert(named(pv.keys).find('{') == std::string::npos); }
        }
        g_menuOpen = false; g_guideStep = -1; g_category = g_group = -1; g_inputHint = 1; tap(VK_OEM_5); assert(g_inputHint == 0);
        DIJOYSTATE2 gs{}; for (auto& v : gs.rgdwPOV) v = 0xFFFFFFFF; g_padVid = 0x054C; const uint64_t t = GetTickCount64();
        padMenuTick(&gs, t); assert(g_inputHint == 0); gs.rgbButtons[4] = 0x80; padMenuTick(&gs, t + 10); assert(g_inputHint == 1); draw("menu-pad-sony");
        tap(VK_SHIFT); assert(g_inputHint == 0); padMenuTick(&gs, t + 20); assert(g_inputHint == 0);          // (held on: not pressed again)
        gs.rgbButtons[4] = 0; padMenuTick(&gs, t + 30); g_padVid = 0x045E; gs.rgdwPOV[0] = 18000; padMenuTick(&gs, t + 40); assert(g_inputHint == 2);
        go("Replay gallery"); g_inputHint = 2; draw("menu-pad-xbox"); openMenuPage("Steering"); g_inputHint = 1; draw("menu-pad-page");
        padMenuTick(nullptr, t); { std::lock_guard<std::mutex> lock(g_padKeyLock); g_padKeys.clear(); }
        g_category = g_group = -1; g_menuOpen = true; tap(VK_OEM_5); assert(!g_menuOpen); g_padVid = 0;
    }
    {   // The switch: on top of the first page, like a phone's. Off: the rest is greyed and passed over, but for the replays.
        g_menuOpen = false; g_guideStep = -1; g_category = g_group = -1; g_menuSel = 0; tap(VK_OEM_5); assert(g_menuOpen && !isModSwitch(g_menuSel) && !greyed(g_menuSel));
        const auto rows = visibleItems(); assert(isModSwitch(rows[0]) && !g_modOff && std::strlen(g_items[rows[0]].help) > 20);
        int gaps = 0; for (size_t k = 0; k < rows.size(); ++k) gaps += gapBefore(rows, int(k)); assert(gaps == 2);
        draw("menu-on"); tap(VK_UP); assert(isModSwitch(g_menuSel)); draw("menu-switch");
        tap(VK_RIGHT); assert(!g_modOff); tap(VK_LEFT); assert(g_modOff && iniBool(L"Menu", L"Off", false)); tap(VK_LEFT); assert(g_modOff); draw("menu-switch-off");
        int lit = 0; for (int r : rows) lit += !greyed(r); assert(lit == 2);
        tap(VK_DOWN); assert(std::string(g_items[g_menuSel].label) == "Replay gallery"); draw("menu-off-replays"); tap(VK_DOWN); assert(isModSwitch(g_menuSel)); tap(VK_UP); assert(!isModSwitch(g_menuSel));
        g_menuSel = rows[1]; tap(VK_RETURN); assert(g_category < 0 && g_group < 0 && g_modOff);          // (a greyed row does nothing)
        g_menuSel = g_groupFirst; tap(VK_RETURN); assert(g_group < 0);
        for (int r : rows) if (!isModSwitch(r) && !greyed(r)) g_menuSel = r;
        g_galleryAsked = false; tap(VK_RETURN); assert(g_galleryAsked && !g_menuOpen); g_galleryAsked = false;     // the gallery opens
        g_menuSel = rows[1]; tap(VK_OEM_5); assert(g_menuOpen && isModSwitch(g_menuSel));                // opened again: on the switch
        openMenuPage("Replay"); assert(g_category >= 0 && !greyed(g_menuSel)); draw(); tap(VK_BACK); assert(g_category < 0 && g_group < 0 && isModSwitch(g_menuSel));
        tap(VK_RETURN); assert(!g_modOff && !iniBool(L"Menu", L"Off", true)); tap(VK_RETURN); assert(g_modOff); tap(VK_OEM_5); assert(!g_menuOpen);
        BYTE keys[256]{}; keys[VK_CONTROL] = 0x80; SetKeyboardState(keys);
        tap(VK_OEM_5); assert(!g_modOff && !g_menuOpen && !iniBool(L"Menu", L"Off", true));
        keys[VK_CONTROL] = 0; SetKeyboardState(keys); tap(VK_OEM_5); assert(g_menuOpen && !g_modOff); tap(VK_OEM_5);
    }
    {   // The ghost race: its settings, the countdown, the race and its end
        openMenuPage("Replay"); for (int row : visibleItems()) if (std::string(g_items[row].label) == "How you start") g_menuSel = row;
        assert(std::string(g_items[g_menuSel].label) == "How you start"); g_menuOpenedAt = hudSeconds() - 1; for (int i = 0; i < 40; ++i) draw(); g_ghostOn = true; for (int row : visibleItems()) if (std::string(g_items[row].label) == "Distance to the ghost") g_menuSel = row; for (int i = 0; i < 40; ++i) draw(); draw("ghost-menu"); g_ghostOn = false; g_menuOpen = false; g_category = g_group = -1;
        using namespace replay; wb::replay::Tape t; t.keep = 100; double y = 0;
        for (int i = 0; i <= 2400; ++i) { wb::replay::Sample s; s.t = i / 40.0; s.vel = {0, 38, 0}; y += 38 / 40.0; s.pos = {0, y, 0}; s.gear = 4; t.add(s, 0.001); }
        static Natives n; assert(ghost::set(n, t, 2, 58, 1, {})); auto& b = ghost::b; auto& g = ghost::g; b.rolling = true; b.stage.phase = wb::battle::Stage::kCounting; b.now = {}; b.now.number = 3;
        const auto shoot = [](const char* name) { g_drawn.clear(); ghost::draw(); assert(!g_drawn.empty()); if (!g_out.empty()) { std::ofstream f(g_out + name + ".txt", std::ios::binary); for (auto& l : g_drawn) f << l << "\n"; } };
        shoot("ghost-count"); b.stage.stop(); b.now = {};
        g.race.go(100); for (double s = 0; s < 21; s += 0.025) { const auto a = t.at(std::min(60.0, g.race.startT() + s * 1.02)); g.race.step(100 + s, a.pos, a.vel); } assert(g.race.sector == 1); g.sectors = 1; g.sectorAt = hudSeconds();
        b.signs = {{{true, 0.44, 0.47, -1, 42}, "42 m", 0xFF5A4AFF}, {{false, 0, 0, 1, 210}, "Finish 210 m", 0xFFFFFFFF}}; shoot("ghost-race");
        g.race.result = 53.1; g.race.before = 54; g.race.halt(); g.resultAt = hudSeconds(); b.yours = 2; b.ghosts = 1; b.signs.clear(); shoot("ghost-won"); ghost::off(n); assert(!g_ghostOn);
    }
    {   // Car setup: kept for each car, nothing kept without one, in the game only while it is on
        using namespace wb::setup;
        static std::map<uint32_t, float> car1{{0x16AA4AD2u, .45f}, {0xDE308644u, .58f}, {0x69876089u, .5f}, {0x6FAD1258u, 1.f}, {0x320358FFu, .7f}, {0xF74439D3u, 7.f}};
        const float r[] = {-3.06f, 2.36f, 1.44f, 1.1f, .86f, .69f, .58f}; for (int g = 0; g < 7; ++g) car1[0x1A356EF1u + g] = r[g];
        static std::map<uint64_t, std::map<uint32_t, float>> cars{{1, car1}, {2, car1}}; const auto stock = car1;
        
        carsetup::g_get = [](Entity e, uint32_t k, float* v) -> BOOL { auto& c = cars[e.a]; if (!c.count(k)) return FALSE; *v = c[k]; return TRUE; };
        carsetup::g_set = [](Entity e, uint32_t k, float v) -> BOOL { if (!cars[e.a].count(k)) return FALSE; cars[e.a][k] = v; return TRUE; };
        const Entity A{1, 1}, B{2, 1};
        const auto enter = [](uint64_t model) { g_carModel = model; ownLoad(model); };
        enter(0xAAA); g_cfg.setup.on = true; g_cfg.setup.v[kBrakes] = 20; g_cfg.setup.v[kGear2] = 20;
        g_menuDirty = true; saveMenu(); rememberSaved();
        assert(iniDouble(L"Cars", L"Brakes.0000000000000AAA", 0) == 20 && iniDouble(L"CarSetup", L"Brakes", -1) == -1 && iniDouble(L"CarSetup", L"On", 0) == 1);
        carsetup::tick(A, true, 0); assert(std::fabs(cars[1][0x16AA4AD2u] - .54f) < 1e-5f && std::fabs(cars[1][0x1A356EF3u] - 1.2f) < 1e-4f && cars[2] == stock);
        g_cfg.setup.v[kGear2] = 0; g_cfg.setup.v[kBrakes] = -10;                    // at speed: the brakes now, the gear when it stands
        carsetup::tick(A, true, 20); assert(std::fabs(cars[1][0x16AA4AD2u] - .405f) < 1e-5f && std::fabs(cars[1][0x1A356EF3u] - 1.2f) < 1e-4f);
        carsetup::tick(A, true, 0); assert(cars[1][0x1A356EF3u] == stock.at(0x1A356EF3u));
        carsetup::tick(Entity{}, false, 0); assert(cars[1][0x16AA4AD2u] != stock.at(0x16AA4AD2u));        // got out: it keeps it
        enter(0xBBB); assert(g_cfg.setup.v[kBrakes] == 0);                          // another model has its own
        g_cfg.setup.v[kGrip] = -20; carsetup::tick(B, true, 0); assert(cars[1] == stock && std::fabs(cars[2][0x6FAD1258u] - .8f) < 1e-5f);
        setModOff(true); carsetup::tick(Entity{}, false, 0); assert(cars[2] == stock); setModOff(false);
        carsetup::tick(B, true, 0); assert(cars[2] != stock); g_cfg.setup.on = false; carsetup::tick(B, true, 9); assert(cars[2] != stock);
        carsetup::tick(B, true, 0); assert(cars[2] == stock);                       // switched off: back once it stands
        enter(0xAAA); assert(g_cfg.setup.v[kBrakes] == 20);                         // as it was saved
        g_cfg.setup.on = true; carsetup::tick(A, true, 0); carsetup::restore(); assert(cars[1] == stock);  // before an unload
        g_category = itemIndex("Car setup"); g_group = groupIndexOf(g_category); g_menuOpen = true; g_menuSel = itemIndex("Brake strength"); draw("car-setup");
        if (g_out.empty()) assert(sees("Brake strength") && sees("+20%") && sees("Stock"));      // (the picture theme draws letters)
        runAction(kActSetupStock); assert(isStock(g_cfg.setup.v)); g_menuOpen = false;
        g_cvtCar.store(true); g_transmission = 0; assert(!manualForModel(true)); g_transmission = 1; assert(g_profileModel ? manualForModel(false) : true); g_cvtCar.store(false); g_transmission = 0;
    }
    std::puts("profile menu and guide ok");
    std::error_code ec; fs::remove_all(d, ec);
}
