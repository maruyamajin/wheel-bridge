// The replay's screen: a thin line across the bottom with everything on it, and a row of
// tools above it when they are asked for. Nothing else covers the picture. Part of Replay.inl.
struct BarArt { int theme = -1; bool tried = false; int icon[kTools] = {}, play = -1, pick = -1, shade = -1; bool ok = false; } g_barArt;
BarArt& barArt() {
    BarArt& a = g_barArt;
    const int theme = static_cast<int>(g_cfg.menuTheme);
    if (a.theme != theme) { a = {}; a.theme = theme; }
    if (a.tried || !g_hudApi.ok) return a;
    a.tried = true;
    auto tex = [&](const std::wstring& name) {
        const std::wstring p = menuArtDir() + name + L".png";
        return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES ? g_hudApi.create(utf8(p).c_str()) : -1;
    };
    a.ok = true;
    for (int i = 0; i < kTools; ++i) { a.icon[i] = tex(L"replay\\" + widen(kTool[i].icon)); a.ok = a.ok && (a.icon[i] >= 0 || i == kToolInside); }
    a.play = tex(L"replay\\play"); a.shade = tex(L"replay\\shade");
    a.pick = tex(theme == 1 ? L"neon\\pick" : L"racing\\pick");
    return a;
}
// Keys and what they do, side by side, the keys in the theme's colour.
void keysRow(std::initializer_list<std::pair<const char*, const char*>> list, float cx, float ky, float shown) {
    const float a = windowAspect();
    MenuArt& m = menuArt();
    const float size = 0.0165f, sx = size / a, gap = 0.015f;
    if (!m.ok) { std::string one; for (const auto& [k, d] : list) one += (one.empty() ? "" : "     ") + std::string(k) + " " + d; themeText(one, cx, ky, size, 1, 1, 0.9f * shown); return; }
    float w = -gap;
    for (const auto& [k, d] : list) w += glyphWidth(*m.accent, k, sx) + 0.004f + glyphWidth(*m.text, d, sx) + gap;
    float hx = cx - w / 2;
    for (const auto& [k, d] : list) {
        drawGlyphText(*m.accent, k, hx, ky, size, sx, 0, shown); hx += glyphWidth(*m.accent, k, sx) + 0.004f;
        drawGlyphText(*m.text, d, hx, ky, size, sx, 0, 0.75f * shown); hx += glyphWidth(*m.text, d, sx) + gap;
    }
}
constexpr uint32_t kMarkColor[] = {0xFF4B3EFF, 0xFFC23AFF, 0xF2F4F8FF};      // a hit, a drift, a jump
// The cameras: your own view, Director, Trackside, Drone, On the car, Wheels; and a place of your own.
constexpr uint32_t kCamColor[] = {0x9AA3B2FF, 0x7C6CFFFF, 0x2FC6E8FF, 0x4BD88AFF, 0xFF8A3AFF, 0xD0E04AFF, 0xFF4FA0FF};

void bar(float shown) {
    const Run& r = g_run;
    const Show& s = r.show;
    const float a = windowAspect(), x0 = 0.05f, x1 = 0.95f, y = 0.945f;
    auto faded = [&](uint32_t rgba, float k) { return (rgba & 0xFFFFFF00) | static_cast<uint32_t>(std::lround((rgba & 0xFF) * std::clamp(k * shown, 0.0f, 1.0f))); };
    BarArt& art = barArt();
    const double from = s.allFrom(), length = std::max(0.1, s.allTo() - from), t = shownT();
    auto at = [&](double v) { return x0 + (x1 - x0) * static_cast<float>(std::clamp((v - from) / length, 0.0, 1.0)); };
    // A soft shadow, so it can be read on snow and at night.
    if (art.shade >= 0) g_hudApi.image(art.shade, 0, 0.78f, 1, 0.22f, 0.85f * shown);
    else g_ui.rect(0, 0.885f, 1, 0.115f, faded(0x000000FF, 0.55f));

    // The line: the drive, what is chosen of it, how far it has come.
    const float thick = 0.0045f, ly = y - thick / 2;
    g_ui.rect(x0, ly, x1 - x0, thick, faded(0xFFFFFFFF, s.cut() ? 0.13f : 0.26f));
    if (s.cut()) g_ui.rect(at(s.from()), ly, at(s.to()) - at(s.from()), thick, faded(0xFFFFFFFF, 0.32f));
    const float head = at(t), first = s.cut() ? at(s.from()) : x0;
    if (head > first) g_ui.rect(first, ly, head - first, thick, faded(themeAccent(), 1));
    // Drifts as long as they were, hits and jumps where they came.
    for (const auto& m : r.marks) {
        const uint32_t c = kMarkColor[m.kind];
        if (m.kind == wb::replay::Mark::kDrift) g_ui.rect(at(m.t), ly - 0.0085f, std::max(0.002f, at(m.to) - at(m.t)), 0.0035f, faded(c, 0.95f));
        else g_ui.rect(at(m.t) - 0.001f, ly - 0.0165f, 0.002f, 0.0135f, faded(c, 1));
    }
    // The moments worth watching: a light line over the rest.
    for (const auto& m : r.moments) g_ui.rect(at(m.t), ly - 0.021f, std::max(0.0025f, at(m.to) - at(m.t)), 0.0025f, faded(0xFFE27AFF, 1));
    // The cameras that were set, under it.
    const auto& cs = cuts();
    for (size_t i = 0; i < cs.size(); ++i) {
        const float a0 = at(cs[i].t), a1 = i + 1 < cs.size() ? at(cs[i + 1].t) : x1;
        g_ui.rect(a0, y + 0.0095f, std::max(0.002f, a1 - a0 - 0.0012f), 0.0045f, faded(kCamColor[cs[i].mode >= wb::replay::kSpot ? 6 : std::clamp(cs[i].mode, 0, 5)], 0.95f));
    }
    // The clip's two ends.
    if (s.cut()) for (int k = 0; k < 2; ++k) {
        const float cx = at(k ? s.to() : s.from()), w = 0.0016f, foot = 0.005f;
        g_ui.rect(cx - w / 2, y - 0.013f, w, 0.026f, faded(themeAccent(), 1));
        for (float cy : {y - 0.013f, y + 0.013f - 0.0022f}) g_ui.rect(k ? cx - foot : cx, cy, foot, 0.0022f, faded(themeAccent(), 1));
    }
    g_ui.rect(head - 0.0011f, y - 0.015f, 0.0022f, 0.030f, faded(0xFFFFFFFF, 1));

    // Left: the time. Right: which camera, and what is special just now.
    char now[16], all[16];
    wb::replay::clockText(t - s.from(), now, sizeof now);
    wb::replay::clockText(s.to() - s.from(), all, sizeof all);
    const float ty = 0.895f;
    const bool blink = !s.paused && !s.ended && (GetTickCount64() / 600) % 2 == 0;
    g_ui.rect(x0, ty + 0.0085f, 0.0065f, 0.0065f * a, faded(0xFF3B30FF, blink ? 1.0f : 0.45f));
    themeText("REPLAY", x0 + 0.012f, ty + 0.0035f, 0.020f, 0, 0, shown);
    themeText(std::string(now) + " / " + all, x0 + 0.075f, ty + 0.0035f, 0.020f, 0, 3, shown);
    const int cam = std::clamp(static_cast<int>(std::lround(g_tvMode)), 0, wb::tv::kModes - 1);
    static const char* const kSlow[] = {"", "Slow motion 1/2, no sound", "Slow motion 1/4, no sound", "Twice as fast, no sound"};
    std::string state = r.freeOn ? "Free camera" : r.spotOn ? "Your camera" : r.inside ? wb::cam::kRecordViews[r.inside - 1].name : cam ? wb::tv::kModeNames[cam] : "Your own view";
    if (s.speed) state = std::string(kSlow[std::clamp(s.speed, 0, 3)]) + "     " + state;
    if (s.loop) state = "Loop     " + state;
    if (s.leaving()) state = "Going back...";
    else if (s.ended) state = "The end     " + state;
    else if (s.paused) state = "Paused     " + state;
    themeText(state, x1, ty + 0.0035f, 0.020f, 2, 0, shown);

    // The middle: what was just done, the tools, or the keys.
    const bool noted = hudSeconds() - g_noteAt < 2.2 && !g_note.empty();
    auto keys = [&](std::initializer_list<std::pair<const char*, const char*>> list, float ky) { keysRow(list, 0.5f, ky, shown); };
    static const char* const kYes[] = {"Enter", "Cross", "A"};
    static const char* const kNo[] = {"Backspace", "Circle", "B"};
    const int h = std::clamp(g_inputHint.load(), 0, 2);
    if (r.freeOn) {
        if (noted) themeText(g_note, 0.5f, 0.862f, 0.021f, 1, 0, shown);
        if (h == 0) keys({{"WASD", "move"}, {"Q / E", "down / up"}, {"Arrows", "look"}, {"Z / X", "zoom"}, {"Shift", "faster"}, {"K", "set it here"}, {"F", "back"}}, ty + 0.006f);
        else keys({{"Sticks", "move, look"}, {"L2 / R2", "down / up"}, {"Up / Down", "zoom"}, {kYes[h], "set it here"}, {kNo[h], "back"}}, ty + 0.006f);
        return;
    }
    if (!r.tools) {
        if (noted) themeText(g_note, 0.5f, ty + 0.0035f, 0.020f, 1, 0, shown);
        else if (s.ended) keys({{kYes[h], "again"}, {"Left", "back"}, {"Up", "tools"}, {kNo[h], "out"}}, ty + 0.006f);
        else keys({{kYes[h], "pause"}, {"Left / Right", "5 s"}, {"Up", "tools"}, {kNo[h], "out"}}, ty + 0.006f);
        return;
    }
    const float size = 0.036f, w = size / a, step = w * 1.32f, gap = w * 0.75f, iy = 0.850f;
    float total = -(step - w);
    for (const ToolInfo& i : kTool) total += step + (i.gap ? gap : 0);
    float ix = 0.5f - total / 2;
    for (int i = 0; i < kTools; ++i) {
        if (kTool[i].gap) ix += gap;
        const bool sel = i == r.tool, lit = (i == kToolLoop && s.loop) || (i == kToolSlow && s.speed) || (i == kToolIn && s.from() > s.allFrom() + 0.01) || (i == kToolOut && s.to() < s.allTo() - 0.01) || (i == kToolGhost && g_ghostOn.load());
        const float grow = sel ? size * 0.24f : 0;
        if (sel) { if (art.pick >= 0) g_hudApi.image(art.pick, ix - grow / a, iy - grow, w + 2 * grow / a, size + 2 * grow, shown); else g_ui.rect(ix - grow / a, iy - grow, w + 2 * grow / a, size + 2 * grow, faded(themeAccent(), 1)); }
        const int icon = i == kToolPlay && (s.paused || s.ended) && art.play >= 0 ? art.play : art.icon[i];
        if (icon >= 0 && art.ok) g_hudApi.image(icon, ix, iy, w, size, (sel ? 1.0f : 0.72f) * shown);
        else themeText(std::string(1, kTool[i].key == ' ' ? '=' : kTool[i].key), ix + w / 2, iy + 0.006f, 0.024f, 1, 0, shown);
        if (lit) g_ui.rect(ix + w * 0.3f, iy + size + 0.003f, w * 0.4f, 0.0028f, faded(themeAccent(), 1));
        ix += step;
    }
    std::string name = noted ? g_note : kTool[r.tool].name;
    if (!noted && r.tool == kToolPlay) name = s.paused || s.ended ? "Play" : "Pause";
    if (!noted && h == 0 && r.tool != kToolLeave) name += r.tool == kToolPlay ? "   (Space)" : std::string("   (") + kTool[r.tool].key + ")";
    themeText(name, 0.5f, 0.805f, 0.021f, 1, 0, shown);
    keys({{"Left / Right", "choose"}, {kYes[h], "do it"}, {"Up", "close"}}, ty + 0.006f);
}
