// The ghost (ReplayEdit.h, GhostRace; GhostBattle.h) in the game. Script thread; part of
// Replay.inl. A see-through copy of your car drives a drive of yours again. You start beside
// its first moment after a countdown, standing or at its speed, or drive there and cross its
// line. Nothing moves it: it is put on its line every tick, whoever runs into it.
namespace others { std::shared_ptr<StandIn> g_ghostCar; }
namespace ghost {
using others::StandIn; using others::Track; using others::Ref; using others::Point;
using others::kSetAlpha;
using wb::battle::Stage;
constexpr uint64_t kGetFinalCamRot = 0x7A22D9359FD97A42ull;       // (order)
constexpr uint32_t kDotFriendly = 0xFAAB68A9u, kDotObjective = 0x1857A152u, kDotRed = 0x4A03AC42u;      // ViceHook's map markers
struct MapCalls {
    int (*addFor)(Ref, uint32_t) = nullptr;
    int (*add)(Point, uint32_t) = nullptr;
    BOOL (*remove)(int) = nullptr;
    BOOL (*colour)(int, uint32_t) = nullptr;
};
MapCalls& map() {
    static MapCalls c = [] {
        MapCalls k;
        const HMODULE m = GetModuleHandleW(L"ViceHook.dll");
        k.addFor = proc<decltype(k.addFor)>(m, "mapMarkerAddForEntity"); k.add = proc<decltype(k.add)>(m, "mapMarkerAdd");
        k.remove = proc<decltype(k.remove)>(m, "mapMarkerRemove"); k.colour = proc<decltype(k.colour)>(m, "mapMarkerColour");
        return k;
    }();
    return c;
}
struct Sign { wb::battle::Spot at; std::string text; uint32_t color = 0; };
struct Ghost {
    wb::replay::GhostRace race, whole;                 // whole: with the start and the finish it came with
    Track track;
    uint64_t model = 0;
    std::vector<uint32_t> parts;
    std::vector<std::pair<double, int>> gears;         // the gear it was in, where that changed
    int alpha = -1;
    double renewFrom = 0, renewTo = 0, renewA = 0, renewB = 0;      // a faster run: the new ghost, when a little more is on the tape
    double resultAt = -100, sectorAt = -100, againAt = 0;
    int sectors = 0;
    bool told = false, over = false;
    wb::battle::Contact contact;
    bool solid = false;
} g;
struct Battle {                                        // what lasts from one ghost to the next
    Stage stage;
    Stage::Now now;
    bool wanted = false, rolling = false, carHeld = false;
    Entity car{};
    Vec homePos;
    float homeTurn[3] = {};
    int yours = 0, ghosts = 0;
    double real = 0, blackAt = 0;
    int onMap = 0, finishOnMap = 0;
    Entity mapCar{};
    Vec finishAt;
    std::vector<Sign> signs;
} b;

void unmark() {
    for (int* id : {&b.onMap, &b.finishOnMap}) { if (*id && map().remove) map().remove(*id); *id = 0; }
}
// The start is off: the car is yours again, wherever it stands.
void letGo(Natives& n) {
    if (b.carHeld && b.car.valid() && flag(n, kExists, {b.car.a, b.car.b}, false)) freeze(n, b.car, false);
    if (b.carHeld) g_run.frozen = false;
    b.carHeld = b.wanted = false;
    b.stage.stop();
    b.now = {};
}
void hide(Natives& n) {                                // (a script still making it deletes it itself)
    auto& c = others::g_ghostCar;
    if (c) { c->need = false; others::remove(n, *c); }
    others::g_notThis = {};
    g.alpha = -1; g.solid = false; g.contact = {};
    b.signs.clear();
    unmark();
    g.race.halt();
}
void off(Natives& n) {
    letGo(n);
    hide(n);
    others::g_ghostCar.reset();
    g = {};
    b = {};
    g_ghostOn.store(false);
}
bool set(Natives& n, const wb::replay::Tape& tape, double from, double to, uint64_t model, std::vector<uint32_t> parts, double a = 0, double z = 0) {
    wb::replay::GhostRace race;
    if (!race.set(tape, from, to, a, z)) return false;
    hide(n);
    g = {};
    g.race = g.whole = race; g.model = model; g.parts = std::move(parts);
    g.track.model = model; g.track.parts = g.parts; g.track.looked = true; g.track.open = false; g.track.nearest = 0;
    for (size_t i = tape.before(from); i < tape.size() && tape[i].t <= to + 0.1; ++i) {
        const Sample& s = tape[i];
        wb::traffic::Moment m = wb::traffic::look(s.t, s.pos, s.vel, s.q);
        for (int k = 0; k < 3; ++k) m.euler[k] = s.euler[k];
        g.track.see(m, 0);
        if (g.gears.empty() || g.gears.back().second != s.gear) g.gears.push_back({s.t, s.gear});
    }
    others::g_ghostCar = std::make_shared<StandIn>();
    others::g_ghostCar->role = {&g.track, -1e18, 1e18, -1e18};
    g_ghostOn.store(true);
    return true;
}
int gearAt(double t) { int gear = -1; for (const auto& k : g.gears) if (k.first <= t + 0.05) gear = k.second; return gear; }
bool mine() { return g_cfg.replay.ghostStart > wb::battle::kRolling + 0.5; }      // you drive to the start yourself
// A ghost somebody chose: off to the start, as soon as no replay and no gallery is in the way.
void challenge() { b.yours = b.ghosts = 0; b.wanted = !mine(); }
void again() { if (g_ghostOn.load()) { b.wanted = !mine(); if (mine()) toast("Cross the start line to race again"); } }
std::vector<uint32_t> partsOf(const Entity& veh) {
    std::vector<uint32_t> p(1024);
    const int count = others::hook().parts ? others::hook().parts(others::Ref{veh.a, veh.b}, p.data(), 1024) : 0;
    p.resize(static_cast<size_t>(count > 0 && count <= 1024 ? count : 0));
    return p;
}
std::string timeText(double s) {
    char t[24];
    std::snprintf(t, sizeof t, "%d:%05.2f", static_cast<int>(s) / 60, std::fmod(std::max(0.0, s), 60.0));
    return t;
}
// A short tone for the countdown, made here.
void beep(bool go) {
    if (!g_cfg.replay.ghostSound) return;
    static const auto play = [] {
        const HMODULE m = LoadLibraryExW(L"winmm.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return m ? proc<BOOL(WINAPI*)(LPCWSTR, HMODULE, DWORD)>(m, "PlaySoundW") : nullptr;
    }();
    if (!play) return;
    static std::string tones[2];                       // (they stay: the system plays from here)
    std::string& w = tones[go];
    if (w.empty()) {
        constexpr int kRate = 22050;
        const int count = static_cast<int>(kRate * (go ? 0.55 : 0.16));
        auto put = [&](uint32_t v, int bytes) { for (int i = 0; i < bytes; ++i) w += static_cast<char>(v >> (8 * i)); };
        w = "RIFF"; put(static_cast<uint32_t>(36 + count * 2), 4); w += "WAVEfmt "; put(16, 4); put(1, 2); put(1, 2); put(kRate, 4); put(kRate * 2, 4); put(2, 2); put(16, 2);
        w += "data"; put(static_cast<uint32_t>(count * 2), 4);
        for (int i = 0; i < count; ++i) {
            const double t = i / double(kRate), left = (count - i) / double(kRate), v = std::min({1.0, t / 0.004, left / 0.04});
            put(static_cast<uint16_t>(static_cast<int16_t>(std::lround(5200 * v * std::sin(2 * 3.14159265 * (go ? 1046.5 : 523.25) * t)))), 2);
        }
    }
    play(reinterpret_cast<LPCWSTR>(w.data()), nullptr, 0x0004 | 0x0001 | 0x0002);      // from memory, at once, no default sound
}

// To the start, and the countdown. True: the car isn't yours yet.
bool stage(Natives& n, const Entity& veh, double real, double clock) {
    Run& r = g_run;
    if (std::exchange(b.wanted, false) && !b.stage.on()) {
        b.rolling = g_cfg.replay.ghostStart > 0.5;
        b.stage.begin(b.rolling);
        b.car = veh;
        g.race.halt();
        g.againAt = 0; g.over = false; g.resultAt = -100;
    }
    if (!b.stage.on()) return false;
    const wb::replay::State first = g.track.where(g.race.startT());
    // Another kind of car may sit higher on its wheels: let down from a hand's breadth.
    const Vec start = first.pos + Vec{0, 0, others::modelOf(n, veh) == g.model ? 0.0 : 0.25};
    const auto& c = others::g_ghostCar;
    const bool placing = b.stage.phase == Stage::kPlacing;
    const bool ready = placing && roadThere(n, veh, r.show.longWay) && (!c || !others::able() || c->made || c->failed);
    b.now = b.stage.step(real, ready);
    if (b.now.put) {
        float p[3];
        if (!n.coords(veh, p)) { letGo(n); return false; }
        b.homePos = {p[0], p[1], p[2]};
        if (Vec e; vecOf(n.run(kGetEntityRot, {veh.a, veh.b, 2}), e)) { b.homeTurn[0] = float(e.x); b.homeTurn[1] = float(e.y); b.homeTurn[2] = float(e.z); }
        r.show.longWay = wb::cam::length(first.pos - b.homePos) > 150;
        hide(n);
        r.put = static_cast<const Sample&>(first);
        r.loadedAt = 0;
        b.blackAt = hudSeconds();
        put(n, veh, start, first.euler);
        setSpeed(n, veh, {});
        clear(n, first.pos, 40);
        others::sweep(n, veh, n.driverOf(veh), {first.pos}, true, true);
    }
    if (b.now.gaveUp) {
        letGo(n);
        put(n, veh, b.homePos, b.homeTurn);
        setSpeed(n, veh, {});
        toast("Ghost: the road there didn't load");
        return false;
    }
    if (b.now.hold && !b.now.put && !b.carHeld) { put(n, veh, start, first.euler); setSpeed(n, veh, {}); freeze(n, veh, true); b.carHeld = true; }
    if (b.now.beep) beep(b.now.go);
    if (b.now.go) {
        if (std::exchange(b.carHeld, false)) freeze(n, veh, false);
        g.race.go(clock);
        g.sectors = 0;
        log(fmt(L"Ghost: a %ls start at %.0f km/h; %.2f s to beat.", b.rolling ? L"rolling" : L"standing", b.rolling ? wb::cam::length(first.vel) * 3.6 : 0.0, g.race.length()));
    }
    if (b.now.push) setSpeed(n, veh, g.track.where(g.race.startT() + (b.now.go ? 0 : g.race.elapsed())).vel);      // until the wheels turn
    r.now.dark = std::max(r.now.dark, b.now.dark);
    return b.stage.on() && b.stage.phase != Stage::kPushing;
}

// Can it be touched? Only while there is nothing of you inside it.
void touch(Natives& n, StandIn& s, const wb::replay::State& w, const Entity& veh, bool racing) {
    bool want = false;
    if (g_cfg.replay.ghostSolid && racing && s.shown) {
        static uint64_t of = 0;
        static wb::tv::Body body;
        if (const uint64_t both = g.model * 31 + g_carModel; of != both && n.has(kModelDimensions) && g_carModel) {
            of = both;
            alignas(16) float lo[8] = {}, hi[8] = {};
            body = {};
            bool any = false;
            for (uint64_t model : {g_carModel, g.model}) {      // the larger of the two
                n.run(kModelDimensions, {model, reinterpret_cast<uint64_t>(lo), reinterpret_cast<uint64_t>(hi)});
                const wb::tv::Body m{std::max(-lo[0], hi[0]), hi[1], lo[1], hi[2], lo[2]};
                if (!m.ok()) continue;
                if (!std::exchange(any, true)) body = m;
                else { body.side = std::max(body.side, m.side); body.front = std::max(body.front, m.front); body.rear = std::min(body.rear, m.rear); }
            }
        }
        Pose p;
        if (readPose(n, veh, p)) {
            const auto back = wb::cabin::conj(w.q);
            const Vec ahead = wb::replay::rotate(back, wb::replay::rotate(p.q, {0, 1, 0}));
            want = g.contact.step(wb::battle::Contact::air(wb::replay::rotate(back, p.pos - w.pos), std::atan2(ahead.x, ahead.y), body.side, (body.front - body.rear) / 2));
        }
    } else g.contact = {};
    if (want == g.solid) return;
    g.solid = want;
    const uint64_t on = want ? 1 : 0;
    if (n.has(others::kCollisionAtAll)) n.run(others::kCollisionAtAll, {s.veh.a, s.veh.b, on, 1});
    if (n.has(others::kCollision)) n.run(others::kCollision, {s.veh.a, s.veh.b, on, 0, 1});
}

// Where it is, on the map and in the picture.
void point(Natives& n, const Vec& me, bool seen) {
    const auto& c = others::g_ghostCar;
    const Entity car = seen && c ? c->veh : Entity{};
    if (b.onMap && (!g_cfg.replay.ghostMap || !(car == b.mapCar))) { if (map().remove) map().remove(b.onMap); b.onMap = 0; }
    if (!b.onMap && g_cfg.replay.ghostMap && car.valid() && map().addFor && !(car == b.mapCar && b.onMap < 0)) {
        b.onMap = map().addFor(Ref{car.a, car.b}, kDotFriendly);
        b.mapCar = car;
        if (b.onMap && map().colour) map().colour(b.onMap, kDotRed);
    }
    const bool racing = g.race.state == wb::replay::GhostRace::kRacing;
    const Vec goal = racing || b.stage.on() ? g.race.endAt() : g.race.startAt();      // the finish, or the start to drive to
    const bool flagged = g_cfg.replay.ghostMap && (racing || b.stage.on() || mine());
    if (b.finishOnMap && (!flagged || wb::cam::length(goal - b.finishAt) > 1)) { if (map().remove) map().remove(b.finishOnMap); b.finishOnMap = 0; }
    if (!b.finishOnMap && flagged && map().add) {
        b.finishAt = goal;
        b.finishOnMap = map().add(Point{static_cast<float>(goal.x), static_cast<float>(goal.y), static_cast<float>(goal.z), 0}, kDotObjective);
    }
    b.signs.clear();
    if (!g_cfg.replay.ghostMark || !n.has(kGetFinalCamCoord) || !n.has(kGetFinalCamRot)) return;
    Vec eye, turn;
    if (!vecOf(n.run(kGetFinalCamCoord, {}), eye) || !vecOf(n.run(kGetFinalCamRot, {2}), turn)) return;
    const double fov = number(n, kGetFinalCamFov, {}, 50), aspect = windowAspect();
    auto sign = [&](const Vec& at, const char* name, uint32_t color, double from) {
        const double away = wb::cam::length(at - me);
        if (away < from) return;
        char t[48];
        std::snprintf(t, sizeof t, "%s%.0f m", name, away);
        b.signs.push_back({wb::battle::spotOf(at + Vec{0, 0, 1.7}, eye, turn, fov, aspect), t, color});
    };
    if (racing && seen) sign(g.track.where(g.race.startT() + g.race.elapsed()).pos, "", 0xFF5A4AFF, 6);
    if (racing && wb::cam::length(goal - me) < 300) sign(goal, "Finish ", 0xFFFFFFFF, 3);
    if (!racing && mine() && !b.stage.on()) sign(goal, "Start ", 0xFFFFFFFF, 3);
}

// Every tick without a replay. clock: the game's, seconds; dt: since the last tick.
void tick(Natives& n, const Entity& veh, bool driving, double clock, double dt) {
    using Race = wb::replay::GhostRace;
    const double realNow = hudSeconds(), real = b.real > 0 ? realNow - b.real : 0;
    b.real = realNow;
    if (g.race.state == Race::kOff) return;
    float p[3];
    Vec vel;
    if (driving && b.stage.on() && veh == b.car && g_hudBlocked.load()) return;      // the pause menu: it waits there
    const bool here = driving && !g_hudBlocked.load() && n.coords(veh, p) && readSpeed(n, veh, vel);
    if (!here || (b.stage.on() && !(veh == b.car))) { letGo(n); hide(n); return; }
    Run& r = g_run;
    const bool held = stage(n, veh, real, clock);
    if (b.now.put || b.now.go) { if (!n.coords(veh, p) || !readSpeed(n, veh, vel)) return; }
    const Vec pos{p[0], p[1], p[2]};
    const auto e = held ? Race::kNothing : g.race.step(clock, pos, vel);
    if (e == Race::kStarted) { g.sectors = 0; g.over = false; beep(true); }
    if (g.race.state == Race::kRacing && g.race.sector > g.sectors) { g.sectors = g.race.sector; g.sectorAt = realNow; }
    if (e == Race::kFinished) {
        const double by = g.race.result - g.race.before;
        g.resultAt = realNow; g.over = true;
        ++(by < 0 ? b.yours : b.ghosts);
        beep(true);
        log(fmt(L"Ghost: you %.2f s, the ghost %.2f s; %d : %d.", g.race.result, g.race.before, b.yours, b.ghosts));
        if (by < -0.005 && !g_cfg.replay.ghostStays && r.tape.size() > 2) {        // your run is the new ghost
            const double v0 = std::max(2.0, wb::cam::length(r.tape.at(r.tape.end() - g.race.result).vel)), v1 = std::max(2.0, wb::cam::length(vel));
            g.renewB = r.tape.end(); g.renewA = g.renewB - g.race.result;
            g.renewFrom = std::max(r.tape.start(), g.renewA - 4.2 / v0);
            g.renewTo = g.renewB + 4.2 / v1;
            if (g.renewA < r.tape.start()) g.renewTo = 0;
        }
    } else if (e == Race::kGone) { toast(mine() ? "Ghost: off its line. Cross the start again" : "Ghost: off its line"); g.over = true; }
    if (g.renewTo > 0 && r.tape.end() >= g.renewTo) {
        const Ghost was = g;
        g.renewTo = 0;
        if (was.renewFrom >= r.tape.start() && set(n, r.tape, was.renewFrom, was.renewTo, was.model, std::vector<uint32_t>(was.parts), was.renewA, was.renewB)) {
            g.race.result = was.race.result; g.race.before = was.race.before; g.resultAt = was.resultAt; g.told = was.told; g.over = was.over; g.againAt = was.againAt;
        }
    }
    if (g.over && g_cfg.replay.ghostAgain && !mine()) {                    // the next one by itself, when the last is settled
        if (g.againAt <= 0) g.againAt = realNow + 5;
        else if (realNow >= g.againAt && g.renewTo <= 0) { g.againAt = 0; g.over = false; b.wanted = true; }
    }
    if (g_cfg.replay.ghostEmpty && (b.stage.on() || g.race.state == Race::kRacing)) for (uint64_t id : kDensity) if (n.has(id) && id != kParkedDensity) n.run(id, {fcell(0)});
    // The car itself: near its start, or while it drives.
    const bool racing = g.race.state == Race::kRacing;
    auto& c = others::g_ghostCar;
    if (!c || !others::able()) { point(n, pos, false); return; }
    const double t = racing ? g.race.startT() + g.race.elapsed() : g.race.startT();
    c->need = racing ? t < g.race.endT() + 0.2 : wb::cam::length(g.race.startAt() - pos) < 160 && !b.now.put;
    if (!c->need) { if (!c->busy) others::remove(n, *c); others::g_notThis = {}; g.alpha = -1; g.solid = false; g.contact = {}; point(n, pos, false); return; }
    others::startMakers();
    if (!c->made) {
        if (c->failed && !g.told) { g.told = true; toast("Ghost: the game made no car. The times still count"); }
        point(n, pos, false);
        return;
    }
    others::g_notThis = c->veh;
    StandIn& s = *c;
    if (!s.gliding) others::glide(n, s);
    const wb::replay::State w = g.track.where(t + (racing ? std::clamp(dt, 0.0, 0.1) : 0));      // where it is when the picture is drawn
    // Close by it fades: you never look through a wall of it. Where you can hit it, it stays plain to see.
    const double away = wb::cam::length(w.pos - pos);
    const int alpha = static_cast<int>(std::lround(std::clamp((away - 2.5) / 6, g.solid ? 0.5 : 0.12, 1.0) * 150 / 15)) * 15;
    const bool inside = away < 2 && (b.stage.on() || racing);              // at the start it stands where you stand
    if (s.shown == inside) others::show(n, s, !inside);
    if (alpha != g.alpha && n.has(kSetAlpha)) {
        g.alpha = alpha;
        n.run(kSetAlpha, {s.veh.a, s.veh.b, static_cast<uint64_t>(alpha), 0});
    }
    others::place(n, s, w.pos, w.euler);
    setSpeed(n, s.veh, racing ? w.vel : Vec{});
    touch(n, s, w, veh, racing);
    point(n, pos, true);
}

// The start, the marks, and how you do against it.
void drawStart() {
    const auto& now = b.now;
    if (!b.stage.on()) return;
    if (now.dark >= 1 && hudSeconds() - b.blackAt > 1.5 && b.stage.phase == Stage::kPlacing) themeText("Loading the road there...", 0.5f, 0.48f, 0.022f, 1, 1, 0.9f);
    if (!now.number) return;
    char t[96];
    std::snprintf(t, sizeof t, "%d", now.number);
    themeText(t, 0.5f, 0.24f, 0.17f, 1, 2, 1);
    themeText("Ghost " + timeText(g.race.length()), 0.5f, 0.45f, 0.028f, 1, 0, 1);
    const wb::replay::State first = g.track.where(g.race.startT());
    const double v = wb::cam::length(first.vel) * 3.6;
    if (b.rolling && v > 3) {
        if (const int gear = gearAt(g.race.startT()); gear > 0) std::snprintf(t, sizeof t, "You start at %.0f km/h. Take gear %d", v, gear);
        else std::snprintf(t, sizeof t, "You start at %.0f km/h", v);
    } else if (!b.rolling && v > 20) std::snprintf(t, sizeof t, "The ghost passes here at %.0f km/h", v);
    else return;
    themeText(t, 0.5f, 0.485f, 0.022f, 1, 0, 1);
}
void drawSigns() {
    static const auto poly = proc<void (*)(const float*, int, uint32_t)>(GetModuleHandleW(L"ViceHook.dll"), "drawPoly");
    const float a = windowAspect();
    for (const Sign& s : b.signs) {
        float x = static_cast<float>(s.at.x), y = static_cast<float>(s.at.y);
        const bool in = s.at.seen;
        if (!in) { x = s.at.side < 0 ? 0.05f : 0.95f; y = 0.42f + 0.05f * static_cast<float>(&s - b.signs.data()); }
        const float h = 0.016f, w = h / a;
        if (poly) {
            const float side = static_cast<float>(s.at.side);
            const float down[6] = {x - w * 0.7f, y - h, x + w * 0.7f, y - h, x, y}, aside[6] = {x + side * w * 1.3f, y, x + side * w * 0.3f, y - h * 0.7f, x + side * w * 0.3f, y + h * 0.7f};
            poly(in ? down : aside, 3, s.color);
        } else g_ui.rect(in ? x - w * 0.3f : x + static_cast<float>(s.at.side) * w * 0.8f, y - h * 0.6f, w * 0.6f, h * 0.6f, s.color);
        themeText(!in && !poly ? (s.at.side < 0 ? "< " + s.text : s.text + " >") : s.text, x, in ? y - h - 0.026f : y - 0.011f, 0.02f, in ? 1 : s.at.side < 0 ? 0 : 2, 0, 0.95f);
    }
}
void draw() {
    using Race = wb::replay::GhostRace;
    if (g.race.state == Race::kOff || g_menuOpen || g_hudBlocked.load()) return;
    drawStart();
    if (b.now.dark > 0.5) return;
    drawSigns();
    const double at = hudSeconds(), since = at - g.resultAt;
    const bool racing = g.race.state == Race::kRacing, result = since < 6 && !b.stage.on();
    if (racing && g.race.elapsed() < 1 && !mine()) themeText("GO", 0.5f, 0.26f, 0.13f, 1, 2, static_cast<float>(1 - g.race.elapsed()));
    if (!racing && !result) return;
    const float a = windowAspect(), w = 0.20f, x = 0.5f - w / 2, y = 0.085f, cap = w * a * 40.0f / 800.0f;
    MenuArt& art = menuArt();
    if (art.ok && art.helptop >= 0) {
        g_hudApi.image(art.helptop, x, y, w, cap, 0.92f);
        g_hudApi.image(art.body, x, y + cap, w, 0.064f - 2 * cap, 0.92f);
        g_hudApi.image(art.bottom, x, y + 0.064f - cap, w, cap, 0.92f);
    } else g_ui.rect(x, y, w, 0.064f, 0x0E1116DC);
    const double by = racing ? g.race.delta() : g.race.result - g.race.before;
    char t[64];
    std::snprintf(t, sizeof t, "%+.2f", by);
    const uint32_t color = by <= 0 ? 0x35E07AFF : 0xFF5A4AFF;
    g_ui.rect(x + 0.012f, y + 0.016f, 0.003f, 0.032f, color);
    themeText(t, x + 0.022f, y + 0.015f, 0.034f, 0, 0, 1);
    themeText(timeText(racing ? g.race.elapsed() : g.race.result), x + w - 0.012f, y + 0.012f, 0.019f, 2, 0, 1);
    themeText(racing ? "Ghost " + timeText(g.race.length()) : by < 0 ? "New best run" : "Ghost was faster", x + w - 0.012f, y + 0.035f, 0.0155f, 2, 1, 0.9f);
    if (racing && g.sectors > 0 && at - g.sectorAt < 4) {
        std::snprintf(t, sizeof t, "Sector %d  %+.2f", g.sectors, g.race.sectorDelta);
        themeText(t, 0.5f, y + 0.070f, 0.022f, 1, 0, 1);
    } else if (!racing) {
        std::snprintf(t, sizeof t, "You %d : %d Ghost", b.yours, b.ghosts);
        themeText(t, 0.5f, y + 0.070f, 0.022f, 1, 0, 1);
    }
}
}  // namespace ghost
