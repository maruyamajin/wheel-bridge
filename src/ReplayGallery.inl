// The replay gallery: every drive there is, on a page of its own over the whole screen, with
// the game standing still behind it, as in its pause menu. Part of Replay.inl; script thread.
// Keys and controller buttons come through g_keys as in a replay; the mouse works too.
namespace gallery {
struct Card {
    std::string name;              // of its file; empty: the last drive
    wb::replay::Facts facts;
    bool asked = false, broken = false;
    int map = -1, photo = -1;
    bool drawn = false;            // its map is painted
};
struct Box { float x, y, w, h; int card, act; };
std::vector<Card> cards;
std::vector<std::string> names;    // g_savedNames as it was when they were made
std::vector<int> maps;             // textures, used again every time
std::vector<Box> boxes;            // what the mouse can hit
int sel = 0, act = 0, top = 0;
bool pane = false, held = false;
double openedAt = 0, scale = 1;
wb::layout::Input mouse;
float mouseX = -1, mouseY = -1;
uint64_t mouseAt = 0;
int openTheme = -1;

struct Act { const char* name; int what; };
std::vector<Act> actsOf(const Card& c) {
    std::vector<Act> a{{"Watch", c.name.empty() ? kActReplay : kActReplayLoad}, {"Race it as a ghost", c.name.empty() ? kActGhostSet : kActGhostLoad}};
    if (c.name.empty()) a.push_back({"Save it", kActReplaySave});
    else a.push_back({GetTickCount64() - g_savedAsked < 5000 ? "Press again to delete it" : "Delete it", kActReplayDelete});
    if (g_ghostOn.load()) a.push_back({"Stop the ghost", kActGhostOff});
    a.push_back({"Replay settings", kActReplayPage});
    return a;
}
void fill() {
    const std::string was = cards.empty() ? std::string("?") : cards[static_cast<size_t>(std::clamp(sel, 0, int(cards.size()) - 1))].name;
    cards.clear();
    names = g_savedNames;
    Run& r = g_run;
    if (const auto part = r.tape.part(g_cfg.replay.minutes * 60); part.ok && r.can) {
        Card c;
        c.asked = true;
        c.facts = wb::replay::factsOf(r.tape, part.from, part.to);
        c.facts.cars = static_cast<int>(others::g_watch.all().size());
        c.facts.model = g_carModel;
        if (!r.photo.empty()) c.photo = photo::texture(r.photo);
        cards.push_back(std::move(c));
    }
    for (const std::string& n : names) { Card c; c.name = n; cards.push_back(std::move(c)); }
    sel = 0;
    for (size_t i = 0; i < cards.size(); ++i) if (cards[i].name == was) sel = static_cast<int>(i);
    pane = pane && !cards.empty();
}
// One card's facts, read when it is first seen (from the replay itself if they aren't there yet).
void look(Card& c) {
    c.asked = true;
    c.photo = photo::texture(savedPart(c.name, L".png"));
    std::string text;
    if (readWhole(savedPart(c.name, L".wbcard"), 1 << 20, text) && wb::replay::readFacts(text, c.facts)) return;
    wb::replay::Reel k;
    if (!readReelFile(c.name, k)) { c.broken = true; return; }
    c.facts = reelFacts(k);
    writeWhole(savedPart(c.name, L".wbcard"), wb::replay::writeFacts(c.facts));
}
void paint(Card& c, size_t slot) {
    c.drawn = true;
    using Make = int (*)(const uint32_t*, int, int);
    using Set = BOOL (*)(int, const uint32_t*, int, int);
    static const auto make = proc<Make>(GetModuleHandleW(L"ViceHook.dll"), "createTextureFromPixels");
    static const auto set = proc<Set>(GetModuleHandleW(L"ViceHook.dll"), "setTexturePixels");
    if (!make || !set || c.facts.line.empty()) return;
    constexpr int w = 384, h = 216;
    const auto px = wb::replay::mapPicture(c.facts, w, h, themeAccent() >> 8);
    if (maps.size() <= slot) maps.resize(slot + 1, -1);
    if (maps[slot] < 0 || !set(maps[slot], px.data(), w, h)) maps[slot] = make(px.data(), w, h);
    c.map = maps[slot];
}

// Opens it. again: after a replay that was started here.
void open(Natives& n, float speed, bool again) {
    Run& r = g_run;
    if (g_galleryOpen.load() || r.show.on()) return;
    if (g_modOff.load()) { toast("Wheel Bridge is off"); return; }
    if (g_hudBlocked.load() || flag(n, kCutscene, {}, false)) { if (!again) toast("Replays: not now"); return; }
    if (!n.has(kSetTimeScale) && std::fabs(speed) > 3) { toast("Replays: stop the car first"); return; }
    if (g_menuOpen) { if (g_menuDirty) { saveMenu(); rememberSaved(); g_menuDirty = false; } g_menuOpen = false; }
    listSaved(picked());
    if (!again) { sel = top = act = 0; pane = false; cards.clear(); }
    fill();
    scale = std::clamp(number(n, kGetTimeScale, {}, 1), 0.1, 2.0);
    r.home.scale = scale;
    r.blockedAt = 0;
    openedAt = hudSeconds();
    mouse = {};
    held = true;
    { std::lock_guard<std::mutex> lock(g_keyLock); g_keys.clear(); }
    g_galleryOpen.store(true);
}
// The game goes on.
void close(Natives& n) {
    if (!g_galleryOpen.exchange(false) && !held) return;
    held = false;
    setRate(n, 1);
    g_muteWanted.store(false);
}
// Every tick while it is open. False: it has closed.
bool hold(Natives& n) {
    Run& r = g_run;
    const uint64_t now = GetTickCount64();
    if (!g_hudBlocked.load() && !flag(n, kCutscene, {}, false)) r.blockedAt = 0;
    else if (!r.blockedAt) r.blockedAt = now;
    if (g_modOff.load() || (r.blockedAt && now - r.blockedAt > 600)) g_galleryOpen.store(false);
    if (!g_galleryOpen.load()) { close(n); return false; }
    setRate(n, 0);
    g_muteWanted.store(true);
    handsOff(n);
    return true;
}

void choose(int card) {
    if (cards.empty()) return;
    const int to = std::clamp(card, 0, static_cast<int>(cards.size()) - 1);
    if (to != sel) g_savedAsked = 0;                   // (asked about another one)
    sel = to;
    act = 0;
}
void run(int what) {
    if (cards.empty()) return;
    const Card& c = cards[static_cast<size_t>(sel)];
    if (!c.name.empty()) for (size_t i = 0; i < g_savedNames.size(); ++i) if (g_savedNames[i] == c.name) g_savedPick = static_cast<double>(i);
    if (c.broken && what != kActReplayDelete && what != kActReplayPage) { toast("That replay can't be read"); return; }
    g_replayWish.store(what);
}
void press(DWORD k, int columns) {
    k &= 0xFFFF;
    const int count = static_cast<int>(cards.size());
    if (!count) { if (k == VK_ESCAPE || k == VK_BACK || k == VK_RETURN) g_galleryOpen.store(false); return; }
    if (!pane) switch (k) {
        case VK_LEFT: if (sel % columns > 0) choose(sel - 1); return;
        case VK_RIGHT: if (sel % columns < columns - 1 && sel + 1 < count) choose(sel + 1); else { pane = true; act = 0; } return;
        case VK_UP: if (sel >= columns) choose(sel - columns); return;
        case VK_DOWN: if (sel / columns < (count - 1) / columns) choose(sel + columns); return;
        case VK_RETURN: case VK_SPACE: pane = true; act = 0; return;
        case VK_DELETE: if (!cards[static_cast<size_t>(sel)].name.empty()) run(kActReplayDelete); return;
        case VK_ESCAPE: case VK_BACK: g_galleryOpen.store(false); return;
        default: return;
    }
    const auto acts = actsOf(cards[static_cast<size_t>(sel)]);
    const int n = static_cast<int>(acts.size());
    act = std::clamp(act, 0, n - 1);
    switch (k) {
        case VK_UP: act = (act + n - 1) % n; return;
        case VK_DOWN: act = (act + 1) % n; return;
        case VK_RETURN: case VK_SPACE: run(acts[static_cast<size_t>(act)].what); return;
        case VK_LEFT: case VK_ESCAPE: case VK_BACK: pane = false; g_savedAsked = 0; return;
        default: return;
    }
}

struct MouseNow { uint32_t size; float x, y; BOOL inside; uint32_t buttons; int32_t wheel; };
void mouseTick(int rows, int shown, int columns) {
    using Read = BOOL (*)(MouseNow*);
    static const auto read = proc<Read>(GetModuleHandleW(L"ViceHook.dll"), "getMouseState");
    MouseNow m{sizeof(MouseNow), 0, 0, FALSE, 0, 0};
    if (!read || !read(&m) || !m.inside || !std::isfinite(m.x) || !std::isfinite(m.y)) { mouse = {}; return; }
    if (g_ui.block) g_ui.block(kBlockKeyboard | kBlockPadNav | 4u | 8u);
    mouse.sample(m.buttons, m.wheel);
    const bool moved = std::fabs(m.x - mouseX) + std::fabs(m.y - mouseY) > 0.002f;
    if (moved && mouseX >= 0) mouseAt = GetTickCount64();
    if (moved) { mouseX = m.x; mouseY = m.y; }
    if (mouse.pressed || mouse.steps) mouseAt = GetTickCount64();
    if (GetTickCount64() - mouseAt < 4000) pointer::want();        // (goes by itself when a controller is used)
    if (mouse.steps) { top = std::clamp(top - (mouse.steps > 0 ? 1 : -1), 0, std::max(0, rows - shown)); choose(std::clamp(sel, top * columns, (top + shown) * columns - 1)); return; }
    if (mouse.pressed & 2) { press(VK_BACK, 1); return; }
    for (const Box& b : boxes) {
        if (m.x < b.x || m.x > b.x + b.w || m.y < b.y || m.y > b.y + b.h) continue;
        if (b.act >= 0) { if (moved) { pane = true; act = b.act; } if (mouse.pressed & 1) { pane = true; act = b.act; press(VK_RETURN, 1); } }
        else if (mouse.pressed & 1) { const bool same = b.card == sel; choose(b.card); pane = same || pane; }
        return;
    }
}

std::string lengthText(double s) { char b[24]; wb::replay::clockText(s, b, sizeof b); return b; }
std::string wayText(double m) { char b[32]; const bool mph = g_cfg.hud.mph; std::snprintf(b, sizeof b, "%.1f %s", m / (mph ? 1609.344 : 1000), mph ? "mi" : "km"); return b; }
// "2026-12-30 03.41.10  2m13s" -> "30 Dec 2026   03:41"
std::string titleOf(const Card& c) {
    if (c.name.empty()) return "Last drive";
    static const char* const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    if (std::sscanf(c.name.c_str(), "%4d-%2d-%2d %2d.%2d", &y, &mo, &d, &h, &mi) != 5 || mo < 1 || mo > 12) return c.name.substr(0, 26);
    char b[48];
    std::snprintf(b, sizeof b, "%d %s %d   %02d:%02d", d, months[mo - 1], y, h, mi);
    return b;
}
void picture(const Card& c, float x, float y, float w, float h, float k) {
    if (c.photo >= 0) g_hudApi.image(c.photo, x, y, w, h, k);
    else if (c.map >= 0) g_hudApi.image(c.map, x, y, w, h, k);
    else g_ui.rect(x, y, w, h, 0x161B2400u | static_cast<uint32_t>(255 * k));
}
void frame(float x, float y, float w, float h, float d, uint32_t c) {
    const float e = d / windowAspect();
    g_ui.rect(x - e, y - d, w + 2 * e, d, c); g_ui.rect(x - e, y + h, w + 2 * e, d, c);
    g_ui.rect(x - e, y, e, h, c); g_ui.rect(x + w, y, e, h, c);
}
void draw() {
    if (!g_galleryOpen.load() || !g_ui.ok) return;
    if (g_savedNames != names) fill();                 // saved or deleted
    const float a = windowAspect(), k = static_cast<float>(std::clamp((hudSeconds() - openedAt) / 0.15, 0.0, 1.0));
    const float x0 = 0.05f, x1 = 0.95f, y0 = 0.135f, th = 0.185f, tw = th * 16 / 9 / a, px = tw + 0.018f / a * 1.3f, py = th + 0.070f;
    const int columns = std::clamp(static_cast<int>((0.62f + px - tw) / px), 2, 6), shown = 3;
    std::vector<DWORD> keys;
    { std::lock_guard<std::mutex> lock(g_keyLock); keys.swap(g_keys); }
    for (DWORD key : keys) press(key, columns);
    if (!g_galleryOpen.load()) return;
    const int count = static_cast<int>(cards.size()), rows = (count + columns - 1) / columns;
    top = std::clamp(top, std::max(0, sel / columns - shown + 1), std::max(0, sel / columns));
    top = std::clamp(top, 0, std::max(0, rows - shown));
    auto faded = [&](uint32_t c) { return (c & 0xFFFFFF00) | static_cast<uint32_t>(std::lround((c & 0xFF) * k)); };
    if (const int theme = static_cast<int>(g_cfg.menuTheme); theme != openTheme) { openTheme = theme; for (Card& c : cards) c.drawn = false; }
    boxes.clear();

    g_ui.rect(0, 0, 1, 1, faded(0x080B10F4));
    themeText("REPLAYS", x0, 0.052f, 0.042f, 0, 0, k);
    if (count) { char b[32]; std::snprintf(b, sizeof b, "%d / %d", sel + 1, count); themeText(b, x1, 0.066f, 0.022f, 2, 1, k); }
    g_ui.rect(x0, 0.108f, x1 - x0, 0.0018f, faded(0xFFFFFF22));
    g_ui.rect(x0, 0.108f, 0.06f, 0.0018f, faded(themeAccent()));

    const int hint = std::clamp(g_run.hints, 0, 2);
    static const char* const kYes[] = {"Enter", "Cross", "A"};
    static const char* const kNo[] = {"Esc", "Circle", "B"};
    if (!count) {
        themeText("No replays yet", 0.5f, 0.43f, 0.034f, 1, 0, k);
        themeText(g_cfg.replay.keep ? "Drive a little, then open this again. Your last drive is always kept here." : "\"Keep the last minutes\" is off: View > Replay in the settings.", 0.5f, 0.49f, 0.021f, 1, 1, k);
        keysRow({{kNo[hint], "back to the game"}}, 0.5f, 0.945f, k);
        mouseTick(0, shown, columns);
        return;
    }
    // The cards. One a frame is read, one painted: never a hitch.
    bool read = false, painted = false;
    for (int i = top * columns; i < std::min(count, (top + shown) * columns); ++i) {
        Card& c = cards[static_cast<size_t>(i)];
        if (!c.asked && !read) { read = true; look(c); }
        if (c.asked && !c.drawn && !painted && c.photo < 0) { painted = true; paint(c, static_cast<size_t>(i % (columns * shown))); }
    }
    const uint64_t here = g_driving.load() ? g_carModel : 0;
    for (int i = top * columns; i < std::min(count, (top + shown) * columns); ++i) {
        const Card& c = cards[static_cast<size_t>(i)];
        const float x = x0 + px * (i % columns), y = y0 + py * (i / columns - top);
        const bool on = i == sel, fits = c.name.empty() || !c.asked || c.facts.model == here;
        picture(c, x, y, tw, th, k * (on ? 1.0f : fits ? 0.72f : 0.4f));
        if (on) frame(x, y, tw, th, pane ? 0.0022f : 0.0042f, faded(pane ? themeDimFill() : themeAccent()));
        if (c.asked && !c.broken) {                    // its length, on the picture
            const std::string s = lengthText(c.facts.length);
            const float bw = 0.0075f * static_cast<float>(s.size()) + 0.010f;
            g_ui.rect(x + tw - bw - 0.004f, y + th - 0.034f, bw, 0.027f, faded(0x05070BC8));
            themeText(s, x + tw - bw / 2 - 0.004f, y + th - 0.030f, 0.018f, 1, 0, k);
        }
        themeText(titleOf(c), x, y + th + 0.010f, 0.020f, 0, on ? 0 : 1, k * (on ? 1.0f : 0.85f));
        std::string under = c.broken ? "Can't be read" : !c.asked ? "..." : wayText(c.facts.way);
        if (c.asked && !c.broken && c.facts.drifts) under += "   " + std::to_string(c.facts.drifts) + (c.facts.drifts == 1 ? " drift" : " drifts");
        themeText(under, x, y + th + 0.034f, 0.0165f, 0, 1, k * 0.65f);
        boxes.push_back({x, y, tw, th + 0.05f, i, -1});
    }
    if (rows > shown) {                                // how far down
        const float bx = x0 + px * columns - (px - tw) + 0.010f, bh = py * shown - 0.05f;
        g_ui.rect(bx, y0, 0.002f, bh, faded(0xFFFFFF1E));
        g_ui.rect(bx, y0 + bh * top / rows, 0.002f, bh * shown / rows, faded(themeAccent()));
    }

    // The one that is chosen: what is known about it, and what can be done.
    const Card& c = cards[static_cast<size_t>(sel)];
    const float x = std::max(0.70f, x0 + px * columns + 0.012f), w = x1 - x;
    const float ph = std::min(0.235f, w * a * 9 / 16), pw = ph * 16 / 9 / a;
    picture(c, x, y0, pw, ph, k);
    float y = y0 + ph + 0.018f;
    themeText(titleOf(c), x, y, 0.027f, 0, 0, k);
    y += 0.044f;
    if (c.broken) { themeText("This file is damaged.", x, y, 0.019f, 0, 1, k); y += 0.030f; }
    else if (c.asked) {
        const auto& f = c.facts;
        char b[64];
        auto fact = [&](const char* name, const std::string& v) { themeText(name, x, y, 0.0185f, 0, 1, k * 0.8f); themeText(v, x1, y, 0.0185f, 2, 0, k); y += 0.0275f; };
        fact("Length", lengthText(f.length) + "   " + wayText(f.way));
        std::snprintf(b, sizeof b, "%.0f %s", f.top * (g_cfg.hud.mph ? 2.236936 : 3.6), g_cfg.hud.mph ? "mph" : "km/h"); fact("Top speed", b);
        if (f.drifts) std::snprintf(b, sizeof b, "%d, up to %.0f degrees", f.drifts, f.widest); else std::snprintf(b, sizeof b, "None");
        fact("Drifts", b);
        fact("Hits / jumps", std::to_string(f.hits) + " / " + std::to_string(f.jumps));
        fact("Other cars", std::to_string(f.cars));
        if (!c.name.empty()) fact("Car", !here ? "Get in a car first" : f.model == here ? "The one you are in" : "Another one");
    }
    y = std::max(y + 0.012f, 0.62f);
    const auto acts = actsOf(c);
    act = std::clamp(act, 0, static_cast<int>(acts.size()) - 1);
    const bool can = here && (c.name.empty() || (c.asked && !c.broken && c.facts.model == here));
    for (size_t i = 0; i < acts.size(); ++i) {
        const bool on = pane && static_cast<int>(i) == act, weak = i < 2 && !can;
        g_ui.rect(x, y, w, 0.040f, faded(on ? themeAccent() : 0xFFFFFF12));
        if (on) g_ui.rect(x + 0.0025f, y + 0.0035f, w - 0.005f, 0.033f, faded(0x0B0F16D8));
        themeText(acts[i].name, x + 0.012f, y + 0.0105f, 0.020f, 0, on ? 0 : 1, k * (weak ? 0.45f : on ? 1.0f : 0.85f));
        boxes.push_back({x, y, w, 0.040f, sel, static_cast<int>(i)});
        y += 0.046f;
    }
    if (!can && !c.broken && c.asked) themeText(here ? "It was driven in another kind of car: sit in one like it." : "Get in the car first to watch it.", x, y + 0.004f, 0.0165f, 0, 2, k);

    if (pane) keysRow({{"Up / Down", "choose"}, {kYes[hint], "do it"}, {kNo[hint], "back to the list"}}, 0.5f, 0.945f, k);
    else keysRow({{hint ? "D-pad or left stick" : "Arrows", "choose"}, {kYes[hint], "open"}, {kNo[hint], "back to the game"}}, 0.5f, 0.945f, k);
    mouseTick(rows, shown, columns);
}
}  // namespace gallery
