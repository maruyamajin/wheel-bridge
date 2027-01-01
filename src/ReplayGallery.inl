// The replay gallery: every drive there is, on a page of its own over the whole screen, with
// the game standing still behind it, as in its pause menu. Part of Replay.inl; script thread.
// Keys and controller buttons come through g_keys as in a replay; the mouse works too.
namespace gallery {
struct Card {
    std::string name;              // of its file; empty: the last drive, or an earlier one
    int earlier = 0;               // its id (Run::earlier)
    wb::replay::Facts facts;
    bool asked = false, broken = false;
    int photo = -1;
    double bytes = 0;
};
struct Box { float x, y, w, h; int card, act; };       // card -1: a filter, act: which
std::vector<Card> cards;
std::vector<int> view;             // those that are shown, in their order
std::vector<std::string> names;    // g_savedNames as it was when they were made
struct Map { int tex = -1; std::string of; int theme = -1; };
std::vector<Map> maps;             // the pictures of the ways, used again for others
std::vector<Box> boxes;            // what the mouse can hit
enum Filter { kAll, kLiked, kDrifts, kRecent, kFilters };
constexpr const char* kFilterName[kFilters] = {"All", "Favourites", "Drift", "Recent"};
enum Order { kNewest, kLong, kWide, kFast, kOrders };
constexpr const char* kOrderName[kOrders] = {"newest first", "longest first", "widest drift first", "fastest first"};
int filter = 0, order = 0;
bool settingsRead = false;
int sel = 0, act = 0, top = 0;     // sel: in view
enum Place { kCards, kTabs, kPane, kMoments, kPick, kCompare } where = kCards;
bool held = false, naming = false, fresh = false;
std::string typed;
double openedAt = 0, scale = 1;
wb::layout::Input mouse;
float mouseX = -1, mouseY = -1;
uint64_t mouseAt = 0;

struct Loaded {                    // a drive read for its moments, or to compare
    std::string key;
    wb::replay::Tape tape;
    double from = 0, to = 0;
};
std::vector<wb::replay::Moment> moments;
std::string momentsOf = "?";
struct Side { Loaded a, b; std::string nameA, nameB; int cardA = -1; wb::replay::Compared c; int tex = -1, cursor = 0; bool drawn = false, tunedA = false, tunedB = false; } side;

std::string keyOf(const Card& c) { return c.name.empty() ? "#" + std::to_string(c.earlier) : c.name; }
Card* chosen() { return view.empty() ? nullptr : &cards[static_cast<size_t>(view[static_cast<size_t>(std::clamp(sel, 0, int(view.size()) - 1))])]; }
struct Act { std::string name; int what; };
enum { kMine = 100000, kActMoments, kActLike, kActName, kActPick, kActEdit };
std::string titleOf(const Card& c);
std::vector<Act> actsOf(const Card& c) {
    std::vector<Act> a{{"Watch", kActReplayLoad}, {"Watch with the tools", kActEdit}, {"Best moments", kActMoments}, {"Compare with another", kActPick}, {"Race it as a ghost", kActGhostLoad}};
    if (c.name.empty()) a.push_back({"Save it", kActReplaySave});
    else {
        a.push_back({c.facts.liked ? "Not a favourite any more" : "Make it a favourite", kActLike});
        a.push_back({naming ? typed + (GetTickCount64() / 400 % 2 ? "_" : " ") : "Give it a name", kActName});
        a.push_back({GetTickCount64() - g_savedAsked < 5000 ? "Press again: delete this" : "Delete it", kActReplayDelete});
    }
    if (g_ghostOn.load()) a.push_back({"Stop the ghost", kActGhostOff});
    a.push_back({"Replay settings", kActReplayPage});
    return a;
}
// Which are shown, and in which order. The same one stays chosen where it can.
void arrange(const std::string& keep) {
    view.clear();
    SYSTEMTIME now;
    GetLocalTime(&now);
    auto day = [](int y, int m, int d) { FILETIME f{}; SYSTEMTIME t{}; t.wYear = static_cast<WORD>(y); t.wMonth = static_cast<WORD>(m); t.wDay = static_cast<WORD>(d); SystemTimeToFileTime(&t, &f); return static_cast<double>((static_cast<uint64_t>(f.dwHighDateTime) << 32 | f.dwLowDateTime) / 864000000000ull); };
    const double today = day(now.wYear, now.wMonth, now.wDay);
    for (size_t i = 0; i < cards.size(); ++i) {
        const Card& c = cards[i];
        bool in = true;
        if (filter == kLiked) in = c.facts.liked;
        else if (filter == kDrifts) in = c.facts.drifts > 0;
        else if (filter == kRecent && !c.name.empty()) { int y = 0, m = 0, d = 0; in = autosave::named(c.name) || (std::sscanf(c.name.c_str(), "%4d-%2d-%2d", &y, &m, &d) == 3 && today - day(y, m, d) < 7); }
        if (in) view.push_back(static_cast<int>(i));
    }
    if (order) std::stable_sort(view.begin(), view.end(), [](int a, int b) {
        auto v = [](const Card& c) { return order == kLong ? c.facts.length : order == kWide ? c.facts.widest : c.facts.top; };
        return v(cards[static_cast<size_t>(a)]) > v(cards[static_cast<size_t>(b)]);
    });
    int at = -1;
    for (size_t i = 0; i < view.size(); ++i) if (keyOf(cards[static_cast<size_t>(view[i])]) == keep) at = static_cast<int>(i);
    sel = at >= 0 ? at : std::clamp(sel, 0, std::max(0, static_cast<int>(view.size()) - 1));
}
void fill() {
    const std::string was = chosen() ? keyOf(*chosen()) : "#0";
    std::vector<Card> old;
    old.swap(cards);
    names = g_savedNames;
    Run& r = g_run;
    if (const auto part = r.tape.part(g_cfg.replay.minutes * 60); part.ok && r.can) {
        Card c;
        c.asked = true;
        c.facts = wb::replay::factsOf(r.tape, part.from, part.to);
        c.facts.cars = static_cast<int>(others::g_watch.all().size());
        c.facts.model = r.model ? r.model : g_carModel;
        if (!r.photo.empty()) c.photo = photo::texture(r.photo);
        cards.push_back(std::move(c));
    }
    for (const auto& k : r.earlier) {
        Card c;
        c.earlier = k.id; c.asked = true;
        c.facts = reelFacts(k);
        c.photo = photo::texture(savedDir() + fmt(L"~early-%d.png", k.id));
        cards.push_back(std::move(c));
    }
    for (const std::string& n : names) {
        if (n == autosave::kLast && autosave::g_savedDrive == autosave::g_drive && !cards.empty() && cards.front().name.empty() && !cards.front().earlier) continue;      // that one is the first card already
        const auto i = std::find_if(old.begin(), old.end(), [&](const Card& c) { return c.name == n && c.asked && !autosave::named(n); });
        if (i != old.end()) { cards.push_back(std::move(*i)); if (cards.back().photo < 0) cards.back().photo = photo::texture(savedPart(n, L".png")); continue; }
        Card c;
        c.name = n;
        cards.push_back(std::move(c));
    }
    momentsOf = "?";
    arrange(was);
    if (view.empty() && where != kTabs) where = kCards;
}
// One card's facts, read when it is first seen (from the replay itself if they aren't there yet).
void look(Card& c) {
    c.asked = true;
    c.photo = photo::texture(savedPart(c.name, L".png"));
    if (WIN32_FILE_ATTRIBUTE_DATA d; GetFileAttributesExW(savedPath(c.name).c_str(), GetFileExInfoStandard, &d)) c.bytes = d.nFileSizeHigh * 4294967296.0 + d.nFileSizeLow;
    std::string text;
    if (readWhole(savedPart(c.name, L".wbcard"), 1 << 20, text) && wb::replay::readFacts(text, c.facts)) return;
    wb::replay::Reel k;
    if (!readReelFile(c.name, k)) { c.broken = true; return; }
    c.facts = reelFacts(k);
    writeWhole(savedPart(c.name, L".wbcard"), wb::replay::writeFacts(c.facts));
}
// Its own car can be made for it (a saved drive, or an earlier one).
bool comes(const Card& c) { return (!c.name.empty() || c.earlier) && others::able(); }
// The way of a card as a picture; at most one is made a frame. -1: not yet, or not here.
bool painted = false;
using MakeTex = int (*)(const uint32_t*, int, int);
using SetTex = BOOL (*)(int, const uint32_t*, int, int);
MakeTex makeTex() { static const auto f = proc<MakeTex>(GetModuleHandleW(L"ViceHook.dll"), "createTextureFromPixels"); return f; }
SetTex setTex() { static const auto f = proc<SetTex>(GetModuleHandleW(L"ViceHook.dll"), "setTexturePixels"); return f; }
int mapOf(const Card& c) {
    const int theme = static_cast<int>(g_cfg.menuTheme);
    const std::string key = keyOf(c) + "|" + std::to_string(static_cast<int>(c.facts.way * 10));       // (the last drive grows)
    for (size_t i = 0; i < maps.size(); ++i) if (maps[i].of == key && maps[i].theme == theme) {
        std::rotate(maps.begin(), maps.begin() + static_cast<long>(i), maps.begin() + static_cast<long>(i) + 1);
        return maps.front().tex;
    }
    if (painted || !makeTex() || !setTex() || c.facts.line.empty()) return -1;
    painted = true;
    constexpr int w = 384, h = 216;
    const auto px = wb::replay::mapPicture(c.facts, w, h, themeAccent() >> 8);
    Map m;
    if (maps.size() >= 24) { m = maps.back(); maps.pop_back(); }          // the one that wasn't looked at for longest
    if (m.tex < 0 || !setTex()(m.tex, px.data(), w, h)) m.tex = makeTex()(px.data(), w, h);
    m.of = key; m.theme = theme;
    maps.insert(maps.begin(), m);
    return m.tex;
}
void remember(Card& c) { if (!c.name.empty() && c.asked && !c.broken) writeWhole(savedPart(c.name, L".wbcard"), wb::replay::writeFacts(c.facts)); }
bool load(const Card& c, Loaded& l) {
    if (l.key == keyOf(c) && c.name.size()) return true;
    l = {};
    if (!c.name.empty()) {
        wb::replay::Reel k;
        if (!readReelFile(c.name, k)) return false;
        l.tape = std::move(k.tape); l.from = k.in; l.to = k.out;
    } else if (c.earlier) {
        for (const auto& k : g_run.earlier) if (k.id == c.earlier) { l.tape = k.tape; l.from = k.in; l.to = k.out; }
        if (l.tape.empty()) return false;
    } else {
        const auto part = g_run.tape.part(g_cfg.replay.minutes * 60);
        if (!part.ok) return false;
        l.tape = g_run.tape; l.from = part.from; l.to = part.to;
    }
    l.key = keyOf(c);
    return true;
}

// Opens it. again: after a replay that was started here.
void open(Natives& n, float speed, bool again) {
    Run& r = g_run;
    if (g_galleryOpen.load() || r.show.on()) return;
    if (g_hudBlocked.load() || flag(n, kCutscene, {}, false)) { if (!again) toast("Replays: not now"); return; }
    if (!n.has(kSetTimeScale) && std::fabs(speed) > 3) { toast("Replays: stop the car first"); return; }
    if (g_menuOpen) { if (g_menuDirty) { saveMenu(); rememberSaved(); g_menuDirty = false; } g_menuOpen = false; }
    listSaved(picked());
    if (!std::exchange(settingsRead, true)) {
        filter = static_cast<int>(std::clamp(iniLong(L"Replay", L"GalleryFilter", 0), 0L, long(kFilters) - 1));
        order = static_cast<int>(std::clamp(iniLong(L"Replay", L"GalleryOrder", 0), 0L, long(kOrders) - 1));
    }
    naming = false;
    if (!again) { where = kCards; act = 0; }
    else if (where == kCompare || where == kPick) where = kCards;
    fill();
    if (view.empty() && !cards.empty()) { filter = kAll; arrange("#0"); }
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
    held = naming = false;
    side = {};
    setRate(n, 1);
    g_muteWanted.store(false);
}
// Every tick while it is open. False: it has closed.
bool hold(Natives& n) {
    Run& r = g_run;
    const uint64_t now = GetTickCount64();
    if (!g_hudBlocked.load() && !flag(n, kCutscene, {}, false)) r.blockedAt = 0;
    else if (!r.blockedAt) r.blockedAt = now;
    if (r.blockedAt && now - r.blockedAt > 600) g_galleryOpen.store(false);
    if (!g_galleryOpen.load()) { close(n); return false; }
    setRate(n, 0);
    g_muteWanted.store(true);
    handsOff(n);
    return true;
}

void choose(int to) {
    if (view.empty()) return;
    to = std::clamp(to, 0, static_cast<int>(view.size()) - 1);
    if (to != sel) g_savedAsked = 0;                   // (asked about another one)
    sel = to;
    act = 0;
}
void setFilter(int f) {
    const std::string keep = chosen() ? keyOf(*chosen()) : "";
    filter = (f % kFilters + kFilters) % kFilters;
    iniWrite(L"Replay", L"GalleryFilter", std::to_wstring(filter).c_str(), iniFile().c_str());
    arrange(keep);
}
void setOrder(int o) {
    const std::string keep = chosen() ? keyOf(*chosen()) : "";
    order = o % kOrders;
    iniWrite(L"Replay", L"GalleryOrder", std::to_wstring(order).c_str(), iniFile().c_str());
    arrange(keep);
}
// Tells the replay which one is meant; the tick does the rest.
void run(int what) {
    Card* const c = chosen();
    if (!c) return;
    if (!c->name.empty()) for (size_t i = 0; i < g_savedNames.size(); ++i) if (g_savedNames[i] == c->name) g_savedPick = static_cast<double>(i);
    if (c->broken && what != kActReplayDelete && what != kActReplayPage) { toast("That replay can't be read"); return; }
    if (!c->asked) return;
    const bool watch = what == kActReplayLoad || what == kActEdit;
    if (what == kActEdit) { g_run.openTools = true; what = kActReplayLoad; }
    else if (watch) g_run.openTools = false;
    switch (what) {
        case kActLike:
            if (c->name.empty()) { toast("Save it first"); return; }
            c->facts.liked = !c->facts.liked;
            remember(*c);
            { const std::string key = keyOf(*c); toast(c->facts.liked ? "A favourite now" : "Not a favourite any more"); arrange(key); }
            return;
        case kActName: naming = fresh = true; typed = c->facts.title; return;
        case kActMoments: {
            if (momentsOf != keyOf(*c)) {
                Loaded l;
                moments.clear();
                if (load(*c, l)) moments = wb::replay::findMoments(l.tape, l.from, l.to);
                momentsOf = keyOf(*c);
            }
            if (moments.empty()) { toast("No special moment was found in it"); return; }
            where = kMoments; act = 0;
            return;
        }
        case kActPick:
            if (cards.size() < 2) { toast("There is no other drive to compare with"); return; }
            side = {};
            if (!load(*c, side.a)) { toast("That replay can't be read"); return; }
            side.nameA = titleOf(*c);
            where = kPick;
            return;
        default: break;
    }
    g_run.pickEarlier = c->name.empty() ? c->earlier : 0;
    if (c->name.empty() && !c->earlier) what = what == kActReplayLoad ? static_cast<int>(kActReplay) : what == kActGhostLoad ? static_cast<int>(kActGhostSet) : what;
    if (!watch) g_run.clipIn = g_run.clipOut = 0;
    g_replayWish.store(what);
}
void pickSecond() {
    const Card* const c = chosen();
    if (!c) return;
    if (keyOf(*c) == side.a.key) { toast("Choose another one"); return; }
    if (!load(*c, side.b)) { toast("That replay can't be read"); return; }
    side.nameB = titleOf(*c);
    side.c = wb::replay::compare(side.a.tape, side.a.from, side.a.to, side.b.tape, side.b.from, side.b.to);
    if (!side.c.ok()) { toast("They don't share enough of the same road"); side.b = {}; return; }
    side.drawn = false;
    side.tunedA = wb::replay::tunedIn(side.a.tape, side.a.from, side.a.to);
    side.tunedB = wb::replay::tunedIn(side.b.tape, side.b.from, side.b.to);
    side.cursor = 0;
    for (size_t i = 0; i < side.c.at.size(); ++i) if (side.c.first >= 0 && side.c.at[i].ta <= side.c.first) side.cursor = static_cast<int>(i);
    where = kCompare;
}
void nameKey(DWORD k) {
    Card* const c = chosen();
    if (!c || k == VK_ESCAPE) { naming = false; return; }
    if (k == VK_RETURN) {
        naming = false;
        while (!typed.empty() && typed.back() == ' ') typed.pop_back();
        c->facts.title = typed;
        remember(*c);
        return;
    }
    if (k == VK_BACK) { if (fresh) typed.clear(); else if (!typed.empty()) typed.pop_back(); fresh = false; return; }
    BYTE state[256]{};
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000) state[VK_SHIFT] = 0x80;
    if (GetKeyState(VK_CAPITAL) & 1) state[VK_CAPITAL] = 1;
    wchar_t ch[8]{};
    if (ToUnicode(k, MapVirtualKeyW(k, MAPVK_VK_TO_VSC), state, ch, 8, 4) != 1 || ch[0] < 32 || ch[0] > 126) return;
    if (fresh) { typed.clear(); fresh = false; }
    if (typed.size() < wb::replay::kTitleMost) typed += static_cast<char>(ch[0]);
}
void press(DWORD k, int columns) {
    const bool pad = (k & kFromPad) != 0;
    k &= 0xFFFF;
    if (naming && !pad) { nameKey(k); return; }
    if (naming) { naming = false; if (k == VK_BACK) return; }
    const int count = static_cast<int>(view.size());
    if (k == VK_TAB) { setFilter(filter + 1); if (where != kPick) where = kCards; return; }
    if (k == 'O' && (where == kCards || where == kTabs)) { setOrder(order + 1); return; }
    const bool back = k == VK_ESCAPE || k == VK_BACK, yes = k == VK_RETURN || k == VK_SPACE;
    if (where == kTabs) {
        if (k == VK_LEFT) setFilter(filter - 1);
        else if (k == VK_RIGHT) setFilter(filter + 1);
        else if (yes) setOrder(order + 1);
        else if (k == VK_DOWN) where = kCards;
        else if (back) g_galleryOpen.store(false);
        return;
    }
    if (where == kCompare) {
        const int n = static_cast<int>(side.c.at.size());
        if (k == VK_LEFT) side.cursor = std::max(0, side.cursor - 2);
        else if (k == VK_RIGHT) side.cursor = std::min(n - 1, side.cursor + 2);
        else if (yes) {                                // watch the first one from there
            for (size_t i = 0; i < view.size(); ++i) if (keyOf(cards[static_cast<size_t>(view[i])]) == side.a.key) sel = static_cast<int>(i);
            if (chosen() && keyOf(*chosen()) == side.a.key) { const double t = side.c.at[static_cast<size_t>(side.cursor)].ta; g_run.clipIn = std::max(side.a.from, t - 3); g_run.clipOut = side.a.to; run(kActReplayLoad); }
        } else if (back) { where = kPick; side.b = {}; }
        return;
    }
    if (!count) { if (back || yes) { if (where == kPick) where = kCards; else g_galleryOpen.store(false); } else if (k == VK_UP) where = kTabs; return; }
    if (where == kCards || where == kPick) switch (k) {
        case VK_LEFT: if (sel % columns > 0) choose(sel - 1); return;
        case VK_RIGHT: if (sel % columns < columns - 1 && sel + 1 < count) choose(sel + 1); else if (where == kCards) { where = kPane; act = 0; } return;
        case VK_UP: if (sel >= columns) choose(sel - columns); else if (where == kCards) where = kTabs; return;
        case VK_DOWN: if (sel / columns < (count - 1) / columns) choose(sel + columns); return;
        case VK_RETURN: case VK_SPACE: if (where == kPick) pickSecond(); else { where = kPane; act = 0; } return;
        case VK_ESCAPE: case VK_BACK: if (where == kPick) { where = kPane; side = {}; } else g_galleryOpen.store(false); return;
        case VK_DELETE: if (where == kCards && !chosen()->name.empty()) run(kActReplayDelete); return;
        case 'E': if (where == kCards) run(kActEdit); return;
        case 'F': if (where == kCards) run(kActLike); return;
        default: return;
    }
    if (where == kMoments) {
        const int n = static_cast<int>(moments.size());
        act = std::clamp(act, 0, n - 1);
        if (k == VK_UP) act = (act + n - 1) % n;
        else if (k == VK_DOWN) act = (act + 1) % n;
        else if (yes) { const auto& m = moments[static_cast<size_t>(act)]; g_run.clipIn = std::max(0.001, m.from()); g_run.clipOut = m.until(); run(kActReplayLoad); }
        else if (back || k == VK_LEFT) { where = kPane; act = 2; }
        return;
    }
    const auto acts = actsOf(*chosen());
    const int n = static_cast<int>(acts.size());
    act = std::clamp(act, 0, n - 1);
    if (k == VK_UP) act = (act + n - 1) % n;
    else if (k == VK_DOWN) act = (act + 1) % n;
    else if (yes) run(acts[static_cast<size_t>(act)].what);
    else if (back || k == VK_LEFT) { where = kCards; g_savedAsked = 0; }
    else if (k == 'E') run(kActEdit);
    else if (k == 'F') run(kActLike);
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
    if (where == kCompare) {
        if (mouse.pressed & 2) press(VK_BACK, columns);
        for (const Box& b : boxes) if ((mouse.held & 1) && m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h) side.cursor = std::clamp(static_cast<int>((m.x - b.x) / b.w * static_cast<float>(side.c.at.size())), 0, static_cast<int>(side.c.at.size()) - 1);
        return;
    }
    if (mouse.steps) { top = std::clamp(top - (mouse.steps > 0 ? 1 : -1), 0, std::max(0, rows - shown)); choose(std::clamp(sel, top * columns, (top + shown) * columns - 1)); return; }
    if (mouse.pressed & 2) { press(VK_BACK, columns); return; }
    for (const Box& b : boxes) {
        if (m.x < b.x || m.x > b.x + b.w || m.y < b.y || m.y > b.y + b.h) continue;
        if (b.card < 0) { if (mouse.pressed & 1) { if (b.act < kFilters) setFilter(b.act); else setOrder(order + 1); } }
        else if (b.act >= 0) {
            if (moved && (where == kCards || where == kPane)) { where = kPane; act = b.act; }
            else if (moved && where == kMoments) act = b.act;
            if ((mouse.pressed & 1) && where != kPick && where != kTabs) { act = b.act; press(VK_RETURN, columns); }
        } else if (mouse.pressed & 1) {
            const bool same = b.card == sel;
            choose(b.card);
            if (where == kPick) { if (same) pickSecond(); }
            else where = same ? kPane : kCards;
        }
        return;
    }
}

std::string lengthText(double s) { char b[24]; wb::replay::clockText(s, b, sizeof b); return b; }
std::string wayText(double m) { char b[32]; const bool mph = g_cfg.hud.mph; std::snprintf(b, sizeof b, "%.1f %s", m / (mph ? 1609.344 : 1000), mph ? "mi" : "km"); return b; }
// "2026-12-30 03.41.10  2m13s" -> "30 Dec 2026   03:41"
std::string titleOf(const Card& c) {
    if (!c.facts.title.empty()) return c.facts.title;
    if (c.name.empty()) return c.earlier ? "Earlier drive" : "Last drive";
    static const char* const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    if (std::sscanf(c.name.c_str(), "%4d-%2d-%2d %2d.%2d", &y, &mo, &d, &h, &mi) != 5 || mo < 1 || mo > 12) return c.name.substr(0, 26);
    char b[48];
    std::snprintf(b, sizeof b, "%d %s %d   %02d:%02d", d, months[mo - 1], y, h, mi);
    return b;
}
void picture(const Card& c, float x, float y, float w, float h, float k) {
    const int tex = c.photo >= 0 ? c.photo : c.asked && !c.broken ? mapOf(c) : -1;
    if (tex >= 0) g_hudApi.image(tex, x, y, w, h, k);
    else g_ui.rect(x, y, w, h, 0x161B2400u | static_cast<uint32_t>(255 * k));
}
void frame(float x, float y, float w, float h, float d, uint32_t c) {
    const float e = d / windowAspect();
    g_ui.rect(x - e, y - d, w + 2 * e, d, c); g_ui.rect(x - e, y + h, w + 2 * e, d, c);
    g_ui.rect(x - e, y, e, h, c); g_ui.rect(x + w, y, e, h, c);
}
std::string sizeText(double bytes) { char b[24]; std::snprintf(b, sizeof b, bytes < 1048576 ? "%.0f kB" : "%.0f MB", bytes < 1048576 ? bytes / 1024 : bytes / 1048576); return b; }

// Two drives side by side: the time between them and what was done, along the same road.
struct Row { const char* name; double lo, hi; double (*get)(const State&); const char* unit; double times; };
constexpr int kRowCount = 6;
const Row* rowsOf() {
    static const double kPi = 57.29578;
    static Row r[kRowCount] = {
        {"Speed", 0, 60, [](const State& s) { return std::hypot(s.vel.x, s.vel.y); }, "km/h", 3.6},
        {"Steering", -1, 1, [](const State& s) { return double(s.steer); }, "%", 100},
        {"Gas", 0, 1, [](const State& s) { return double(s.gas); }, "%", 100},
        {"Brake", 0, 1, [](const State& s) { return double(s.brake); }, "%", 100},
        {"Angle", 0, 60, [](const State& s) { return wb::replay::slideOf(s); }, "deg", 1},
        {"Engine", 0, 900, [](const State& s) { return double(s.revs); }, "rpm", 9.5493}};
    (void)kPi;
    r[0].times = g_cfg.hud.mph ? 2.236936 : 3.6; r[0].unit = g_cfg.hud.mph ? "mph" : "km/h";
    return r;
}
constexpr uint32_t kSecond = 0x5AD1FF;
void paintSides() {
    side.drawn = true;
    if (!makeTex() || !setTex() || side.c.at.size() < 2) return;
    wb::replay::Canvas c(1200, 630);
    const Row* rows = rowsOf();
    const int each = 90;                               // seven bands: the time between them first
    const auto& at = side.c.at;
    auto x = [&](size_t i) { return 1199.0 * at[i].way / std::max(1.0, at.back().way); };
    double most = 0.5;
    for (const auto& p : at) if (p.ok) most = std::max(most, std::fabs(p.delta));
    for (int b = 0; b <= kRowCount; ++b) c.stroke(0, b * each, 1199, b * each, 0.6, 0xFFFFFF, 0.25);
    c.stroke(0, each * 0.5, 1199, each * 0.5, 0.5, 0xFFFFFF, 0.3);
    for (size_t i = 1; i < at.size(); ++i) {
        if (!at[i].ok || !at[i - 1].ok) { c.stroke(x(i), 4, x(i), 626, 1.2, 0x000000, 0.35); continue; }
        const double y0 = each * (0.5 + 0.42 * at[i - 1].delta / most), y1 = each * (0.5 + 0.42 * at[i].delta / most);
        c.stroke(x(i - 1), y0, x(i), y1, 1.6, at[i].delta > 0 ? 0x35E07A : 0xFF5A4A, 1);
    }
    for (int r = 0; r < kRowCount; ++r) for (int who = 1; who >= 0; --who) {
        const auto& tape = who ? side.b.tape : side.a.tape;
        double wasX = 0, wasY = 0;
        bool on = false;
        for (size_t i = 0; i < at.size(); ++i) {
            if (who && !at[i].ok) { on = false; continue; }
            const double v = rows[r].get(tape.at(who ? at[i].tb : at[i].ta));
            const double y = each * (r + 1) + each * (0.94 - 0.88 * std::clamp((v - rows[r].lo) / (rows[r].hi - rows[r].lo), 0.0, 1.0));
            if (on) c.stroke(wasX, wasY, x(i), y, 1.3, who ? kSecond : themeAccent() >> 8, 0.95);
            wasX = x(i); wasY = y; on = true;
        }
    }
    const auto px = c.pixels();
    static int tex = -1;
    if (tex < 0 || !setTex()(tex, px.data(), c.w, c.h)) tex = makeTex()(px.data(), c.w, c.h);
    side.tex = tex;
}
void drawSides(float k, int hint) {
    auto faded = [&](uint32_t c) { return (c & 0xFFFFFF00) | static_cast<uint32_t>(std::lround((c & 0xFF) * k)); };
    if (!side.drawn) paintSides();
    const float x0 = 0.05f, y0 = 0.185f, w = 0.70f, h = 0.70f;
    const auto& at = side.c.at;
    side.cursor = std::clamp(side.cursor, 0, static_cast<int>(at.size()) - 1);
    const auto& p = at[static_cast<size_t>(side.cursor)];
    g_ui.rect(x0, 0.138f, 0.012f, 0.004f, faded(themeAccent())); themeText(side.nameA, x0 + 0.017f, 0.130f, 0.021f, 0, 0, k);
    g_ui.rect(x0 + 0.24f, 0.138f, 0.012f, 0.004f, faded(kSecond << 8 | 0xFF)); themeText(side.nameB, x0 + 0.257f, 0.130f, 0.021f, 0, 0, k);
    if (side.tex >= 0) g_hudApi.image(side.tex, x0, y0, w, h, k);
    boxes.push_back({x0, y0, w, h, 0, 0});
    const float cx = x0 + w * static_cast<float>(p.way / std::max(1.0, at.back().way));
    g_ui.rect(cx - 0.0006f, y0, 0.0012f, h, faded(0xFFFFFFD0));
    const Row* rows = rowsOf();
    const float band = h / (kRowCount + 1), tx = x0 + w + 0.015f;
    const State a = side.a.tape.at(p.ta), b = side.b.tape.at(p.tb);
    char t[48];
    themeText("Time between", tx, y0 + 0.012f, 0.0165f, 0, 1, k * 0.8f);
    if (p.ok) std::snprintf(t, sizeof t, "%.2f s", std::fabs(p.delta)); else std::snprintf(t, sizeof t, "not here");
    themeText(t, tx, y0 + 0.036f, 0.022f, 0, 0, k);
    if (p.ok) themeText(std::fabs(p.delta) < 0.02 ? "even" : p.delta > 0 ? "the first is ahead" : "the second is ahead", tx, y0 + 0.064f, 0.0155f, 0, 1, k * 0.8f);
    for (int r = 0; r < kRowCount; ++r) {
        const float y = y0 + band * static_cast<float>(r + 1);
        themeText(rows[r].name, tx, y + 0.012f, 0.0165f, 0, 1, k * 0.8f);
        const double va = rows[r].get(a) * rows[r].times, vb = rows[r].get(b) * rows[r].times;
        if (r == 5 && a.revs <= 0 && b.revs <= 0) { themeText("not recorded", tx, y + 0.038f, 0.017f, 0, 1, k * 0.7f); continue; }
        std::snprintf(t, sizeof t, "%.0f", va); themeText(t, tx, y + 0.036f, 0.022f, 0, 0, k);
        if (p.ok) { std::snprintf(t, sizeof t, "%.0f %s", vb, rows[r].unit); themeText(t, tx + 0.065f, y + 0.036f, 0.022f, 0, 1, k); }
        if (r == 5) { std::snprintf(t, sizeof t, "gear %d / %d", int(a.gear), int(b.gear)); themeText(t, tx, y + 0.064f, 0.0155f, 0, 1, k * 0.8f); }
    }
    const std::string told = side.c.first < 0 ? "They were driven much alike." : "They first differ clearly " + lengthText(side.c.first - side.a.from) + " in: " + side.c.why + ".";
    std::snprintf(t, sizeof t, "   %.0f%% of the road is the same.", side.c.shared * 100);
    // A car that was set up differently explains a lot of the time between them.
    const bool ta = side.tunedA, tb = side.tunedB;
    const std::string cars = ta && tb ? "   Both with a car setup." : ta ? "   Only the first had a car setup." : tb ? "   Only the second had a car setup." : "";
    themeText(told + t + cars, x0, 0.900f, 0.019f, 0, 0, k);
    static const char* const kYes[] = {"Enter", "Cross", "A"};
    static const char* const kNo[] = {"Esc", "Circle", "B"};
    keysRow({{"Left / Right", "along the road"}, {kYes[hint], "watch the first one from here"}, {kNo[hint], "choose another"}}, 0.5f, 0.945f, k);
}
void draw() {
    if (!g_galleryOpen.load() || !g_ui.ok) return;
    if (g_savedNames != names) fill();                 // saved or deleted
    painted = false;
    const float a = windowAspect(), k = static_cast<float>(std::clamp((hudSeconds() - openedAt) / 0.15, 0.0, 1.0));
    const float x0 = 0.05f, x1 = 0.95f, y0 = 0.170f, th = 0.172f, tw = th * 16 / 9 / a, px = tw + 0.022f / a, py = th + 0.072f;
    const int columns = std::clamp(static_cast<int>((0.62f + px - tw) / px), 2, 6), shown = 3;
    std::vector<DWORD> keys;
    { std::lock_guard<std::mutex> lock(g_keyLock); keys.swap(g_keys); }
    for (DWORD key : keys) press(key, columns);
    if (!g_galleryOpen.load()) return;
    // One card a frame is read, those on the screen first: never a hitch, and the filters fill up by themselves.
    {
        Card* next = nullptr;
        for (int i = top * columns; i < std::min<int>(static_cast<int>(view.size()), (top + shown) * columns) && !next; ++i) if (Card& c = cards[static_cast<size_t>(view[static_cast<size_t>(i)])]; !c.asked) next = &c;
        for (Card& c : cards) if (!next && !c.asked) next = &c;
        if (next) { look(*next); if (filter != kAll || order != kNewest) arrange(chosen() ? keyOf(*chosen()) : "#0"); }
    }
    const int count = static_cast<int>(view.size()), rows = (count + columns - 1) / columns;
    top = std::clamp(top, std::max(0, sel / columns - shown + 1), std::max(0, sel / columns));
    top = std::clamp(top, 0, std::max(0, rows - shown));
    auto faded = [&](uint32_t c) { return (c & 0xFFFFFF00) | static_cast<uint32_t>(std::lround((c & 0xFF) * k)); };
    boxes.clear();

    g_ui.rect(0, 0, 1, 1, faded(0x080B10F4));
    const char* title = where == kPick ? "COMPARE WITH..." : where == kCompare ? "TWO DRIVES" : "REPLAYS";
    themeText(title, x0, 0.052f, 0.042f, 0, 0, k);
    double bytes = 0;
    for (const Card& c : cards) bytes += c.bytes;
    if (count && where != kCompare) themeText(std::to_string(sel + 1) + " / " + std::to_string(count) + "    " + sizeText(bytes) + " saved", x1, 0.068f, 0.019f, 2, 1, k);
    g_ui.rect(x0, 0.108f, x1 - x0, 0.0018f, faded(0xFFFFFF22));
    const int hint = std::clamp(g_inputHint.load(), 0, 2);
    static const char* const kYes[] = {"Enter", "Cross", "A"};
    static const char* const kNo[] = {"Esc", "Circle", "B"};
    if (where == kCompare) { drawSides(k, hint); mouseTick(rows, shown, columns); return; }

    // The filters.
    float fx = x0;
    for (int f = 0; f < kFilters; ++f) {
        const float w = 0.016f + (menuArt().ok ? glyphWidth(*menuArt().text, kFilterName[f], 0.021f / a) : 0.0095f * static_cast<float>(std::strlen(kFilterName[f])));
        const bool on = f == filter;
        themeText(kFilterName[f], fx, 0.124f, 0.021f, 0, on ? 0 : 1, k * (on ? 1.0f : 0.7f));
        if (on) g_ui.rect(fx, 0.108f, w - 0.016f, where == kTabs ? 0.0045f : 0.0022f, faded(themeAccent()));
        boxes.push_back({fx, 0.112f, w - 0.006f, 0.038f, -1, f});
        fx += w;
    }
    themeText(kOrderName[order], x1, 0.126f, 0.0175f, 2, 1, k * 0.75f);
    boxes.push_back({x1 - 0.13f, 0.112f, 0.13f, 0.038f, -1, kFilters});

    if (!count) {
        const bool any = !cards.empty();
        themeText(any ? "None of them is in here" : "No replays yet", 0.5f, 0.43f, 0.034f, 1, 0, k);
        themeText(any ? (filter == kLiked ? "Choose a saved replay and make it a favourite." : "Choose another filter above.")
                      : g_cfg.replay.keep ? "Drive a little, then open this again. Your last drive is always kept here." : "\"Keep the last minutes\" is off: View > Replay in the settings.", 0.5f, 0.49f, 0.021f, 1, 1, k);
        if (any) keysRow({{"Up", "to the filters"}, {kNo[hint], "back to the game"}}, 0.5f, 0.945f, k); else keysRow({{kNo[hint], "back to the game"}}, 0.5f, 0.945f, k);
        mouseTick(0, shown, columns);
        return;
    }
    const uint64_t here = g_driving.load() ? g_carModel : 0;
    const bool onCards = where == kCards || where == kPick;
    for (int i = top * columns; i < std::min(count, (top + shown) * columns); ++i) {
        const Card& c = cards[static_cast<size_t>(view[static_cast<size_t>(i)])];
        const float x = x0 + px * static_cast<float>(i % columns), y = y0 + py * static_cast<float>(i / columns - top);
        const bool on = i == sel, fits = !c.asked || c.facts.model == here || where == kPick || comes(c);
        picture(c, x, y, tw, th, k * (on ? 1.0f : fits ? 0.72f : 0.4f));
        if (on) frame(x, y, tw, th, onCards ? 0.0042f : 0.0022f, faded(onCards ? themeAccent() : themeDimFill()));
        if (c.asked && !c.broken) {                    // its length, on the picture
            const std::string s = lengthText(c.facts.length);
            const float bw = 0.0075f * static_cast<float>(s.size()) + 0.010f;
            g_ui.rect(x + tw - bw - 0.004f, y + th - 0.034f, bw, 0.027f, faded(0x05070BC8));
            themeText(s, x + tw - bw / 2 - 0.004f, y + th - 0.030f, 0.018f, 1, 0, k);
        }
        if (c.facts.liked) { g_ui.rect(x + 0.004f, y + 0.007f, 0.058f, 0.024f, faded(0x05070BC8)); themeText("Favourite", x + 0.033f, y + 0.011f, 0.0155f, 1, 2, k); }
        else if (c.name.empty()) { g_ui.rect(x + 0.004f, y + 0.007f, 0.054f, 0.024f, faded(0x05070BC8)); themeText("Not saved", x + 0.031f, y + 0.011f, 0.0155f, 1, 1, k); }
        themeText(titleOf(c), x, y + th + 0.010f, 0.020f, 0, on ? 0 : 1, k * (on ? 1.0f : 0.85f));
        std::string under = c.broken ? "Can't be read" : !c.asked ? "..." : wayText(c.facts.way);
        if (c.asked && !c.broken && c.facts.drifts) { char b[32]; std::snprintf(b, sizeof b, "   %.0f deg drift", c.facts.widest); under += b; }
        themeText(under, x, y + th + 0.034f, 0.0165f, 0, 1, k * 0.65f);
        boxes.push_back({x, y, tw, th + 0.05f, i, -1});
    }
    if (rows > shown) {                                // how far down
        const float bx = x0 + px * static_cast<float>(columns) - (px - tw) + 0.010f, bh = py * shown - 0.05f;
        g_ui.rect(bx, y0, 0.002f, bh, faded(0xFFFFFF1E));
        g_ui.rect(bx, y0 + bh * static_cast<float>(top) / static_cast<float>(rows), 0.002f, bh * shown / static_cast<float>(rows), faded(themeAccent()));
    }

    // The one that is chosen: what is known about it, and what can be done.
    const Card& c = *chosen();
    const float x = std::max(0.70f, x0 + px * static_cast<float>(columns) + 0.012f), w = x1 - x;
    float y = y0 - 0.004f;
    themeText(titleOf(c), x, y, 0.026f, 0, 0, k);
    y += 0.040f;
    if (c.broken) { themeText("This file is damaged.", x, y, 0.019f, 0, 1, k); y += 0.030f; }
    else if (c.asked) {
        const auto& f = c.facts;
        char b[64];
        auto fact = [&](const char* name, const std::string& v) { themeText(name, x, y, 0.0178f, 0, 1, k * 0.8f); themeText(v, x1, y, 0.0178f, 2, 0, k); y += 0.0255f; };
        if (!f.title.empty() && c.name.size() > 16 && c.name[0] >= '0' && c.name[0] <= '9') fact("Driven", c.name.substr(0, 10) + "  " + c.name.substr(11, 2) + ":" + c.name.substr(14, 2));
        fact("Length", lengthText(f.length) + "   " + wayText(f.way));
        std::snprintf(b, sizeof b, "%.0f %s", f.top * (g_cfg.hud.mph ? 2.236936 : 3.6), g_cfg.hud.mph ? "mph" : "km/h"); fact("Top speed", b);
        if (f.drifts) std::snprintf(b, sizeof b, "%d, up to %.0f degrees", f.drifts, f.widest); else std::snprintf(b, sizeof b, "None");
        fact("Drifts", b);
        fact("Hits / jumps", std::to_string(f.hits) + " / " + std::to_string(f.jumps));
        fact("Other cars", f.cars ? std::to_string(f.cars) : "None");
        fact("Car", here && f.model == here ? "The one you are in" : comes(c) ? "Comes with the replay" : !here ? "Get in a car first" : "Another kind");
        fact("Car setup", f.tuned ? "Changed" : "Stock");
        fact("Damage", c.name.empty() && !c.earlier ? "Comes when it came" : "Not kept");
        if (c.bytes > 0) fact("File", sizeText(c.bytes));
    }
    const bool can = c.asked && !c.broken && ((here && c.facts.model == here) || comes(c)), race = here && c.asked && !c.broken;
    if (where == kMoments) {
        y += 0.014f;
        themeText("Best moments", x, y, 0.021f, 0, 2, k);
        y += 0.034f;
        act = std::clamp(act, 0, std::max(0, static_cast<int>(moments.size()) - 1));
        const int first = std::clamp(act - 5, 0, std::max(0, static_cast<int>(moments.size()) - 7));
        for (int i = first; i < std::min<int>(static_cast<int>(moments.size()), first + 7); ++i) {
            const auto& m = moments[static_cast<size_t>(i)];
            const bool on = i == act;
            g_ui.rect(x, y, w, 0.049f, faded(on ? themeAccent() : 0xFFFFFF12));
            if (on) g_ui.rect(x + 0.0025f, y + 0.0035f, w - 0.005f, 0.042f, faded(0x0B0F16D8));
            themeText(wb::replay::kMomentNames[m.kind], x + 0.010f, y + 0.007f, 0.0185f, 0, on ? 0 : 1, k);
            themeText(lengthText(m.t), x1 - 0.008f, y + 0.007f, 0.0165f, 2, 1, k * 0.8f);
            themeText(wb::replay::momentText(m, g_cfg.hud.mph), x + 0.010f, y + 0.028f, 0.0155f, 0, 1, k * 0.75f);
            boxes.push_back({x, y, w, 0.049f, sel, i});
            y += 0.053f;
        }
        keysRow({{"Up / Down", "choose"}, {kYes[hint], "watch it"}, {kNo[hint], "back"}}, 0.5f, 0.945f, k);
        mouseTick(rows, shown, columns);
        return;
    }
    const auto acts = actsOf(c);
    act = std::clamp(act, 0, static_cast<int>(acts.size()) - 1);
    y = std::max(y + 0.010f, 0.905f - 0.0415f * static_cast<float>(acts.size()) - 0.022f);
    if (where != kPick) for (size_t i = 0; i < acts.size(); ++i) {
        const int what = acts[i].what;
        const bool on = where == kPane && static_cast<int>(i) == act, weak = what == kActGhostLoad ? !race : !can && (what == kActReplayLoad || what == kActEdit);
        g_ui.rect(x, y, w, 0.0365f, faded(on ? themeAccent() : 0xFFFFFF12));
        if (on) g_ui.rect(x + 0.0025f, y + 0.0035f, w - 0.005f, 0.0295f, faded(0x0B0F16D8));
        themeText(acts[i].name, x + 0.012f, y + 0.0092f, 0.0185f, 0, on ? 0 : 1, k * (weak ? 0.45f : on ? 1.0f : 0.85f));
        boxes.push_back({x, y, w, 0.0365f, sel, static_cast<int>(i)});
        y += 0.0415f;
    }
    if (where != kPick && !can && !c.broken && c.asked) themeText(here ? "Driven in another kind of car: sit in one like it." : "Get in the car first to watch it.", x, y + 0.003f, 0.0155f, 0, 2, k);

    if (naming) keysRow({{"Type", "a name on the keyboard"}, {"Enter", "keep it"}, {"Esc", "leave it"}}, 0.5f, 0.945f, k);
    else if (where == kTabs) keysRow({{"Left / Right", "filter"}, {kYes[hint], "sort"}, {"Down", "to the replays"}, {kNo[hint], "back to the game"}}, 0.5f, 0.945f, k);
    else if (where == kPick) keysRow({{"Arrows", "choose the second drive"}, {kYes[hint], "compare"}, {kNo[hint], "back"}}, 0.5f, 0.945f, k);
    else if (where == kPane) keysRow({{"Up / Down", "choose"}, {kYes[hint], "do it"}, {kNo[hint], "back to the list"}}, 0.5f, 0.945f, k);
    else if (hint == 1) keysRow({{"Cross", "open"}, {"Square", "watch with the tools"}, {"Triangle", "favourite"}, {"Circle", "back to the game"}}, 0.5f, 0.945f, k);
    else if (hint == 2) keysRow({{"A", "open"}, {"X", "watch with the tools"}, {"Y", "favourite"}, {"B", "back to the game"}}, 0.5f, 0.945f, k);
    else keysRow({{"Enter", "open"}, {"E", "watch with the tools"}, {"F", "favourite"}, {"Tab", "filter"}, {"O", "sort"}, {"Esc", "back to the game"}}, 0.5f, 0.945f, k);
    mouseTick(rows, shown, columns);
}
}  // namespace gallery
