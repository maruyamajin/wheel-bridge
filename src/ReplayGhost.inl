// The ghost (ReplayEdit.h, GhostRace) in the game. Script thread; part of Replay.inl. A
// see-through copy of your car that nothing touches drives a drive of yours again, from
// the moment you cross its start. It is made by the same scripts as the other cars.
namespace others { std::shared_ptr<StandIn> g_ghostCar; }
namespace ghost {
using others::StandIn; using others::Track;
constexpr uint64_t kSetAlpha = 0xE2618458F20896D4ull;             // SET_ENTITY_ALPHA (entity, 0..255, 0)
struct Ghost {
    wb::replay::GhostRace race;
    Track track;
    uint64_t model = 0;
    std::vector<uint32_t> parts;
    int alpha = -1;
    double renewFrom = 0, renewTo = 0;                 // a faster run: the new ghost, when a little more is on the tape
    double shownAt = 0, resultAt = -100;
    bool told = false;
} g;

void hide(Natives& n) {                                // (a script still making it deletes it itself)
    auto& c = others::g_ghostCar;
    if (c) { c->need = false; others::remove(n, *c); }
    others::g_notThis = {};
    g.alpha = -1;
    if (g.race.state == wb::replay::GhostRace::kRacing) g.race.state = wb::replay::GhostRace::kWaiting;
}
void off(Natives& n) {
    hide(n);
    others::g_ghostCar.reset();
    g = {};
    g_ghostOn.store(false);
}
bool set(Natives& n, const wb::replay::Tape& tape, double from, double to, uint64_t model, std::vector<uint32_t> parts) {
    wb::replay::GhostRace race;
    if (!race.set(tape, from, to)) return false;
    hide(n);
    g = {};
    g.race = race; g.model = model; g.parts = std::move(parts);
    g.track.model = model; g.track.parts = g.parts; g.track.looked = true; g.track.open = false; g.track.nearest = 0;
    for (size_t i = tape.before(from); i < tape.size() && tape[i].t <= to + 0.1; ++i) {
        const Sample& s = tape[i];
        wb::traffic::Moment m = wb::traffic::look(s.t, s.pos, s.vel, s.q);
        for (int k = 0; k < 3; ++k) m.euler[k] = s.euler[k];
        g.track.see(m, 0);
    }
    others::g_ghostCar = std::make_shared<StandIn>();
    others::g_ghostCar->role = {&g.track, -1e18, 1e18, -1e18};
    g_ghostOn.store(true);
    return true;
}
std::vector<uint32_t> partsOf(const Entity& veh) {
    std::vector<uint32_t> p(1024);
    const int count = others::hook().parts ? others::hook().parts(others::Ref{veh.a, veh.b}, p.data(), 1024) : 0;
    p.resize(static_cast<size_t>(count > 0 && count <= 1024 ? count : 0));
    return p;
}
std::string timeText(double s) {
    char b[24];
    std::snprintf(b, sizeof b, "%d:%05.2f", static_cast<int>(s) / 60, std::fmod(std::max(0.0, s), 60.0));
    return b;
}

// Every tick without a replay. clock: the game's, seconds; dt: since the last tick.
void tick(Natives& n, const Entity& veh, bool driving, double clock, double dt) {
    using Race = wb::replay::GhostRace;
    if (g.race.state == Race::kOff) return;
    float p[3];
    Vec vel;
    const bool here = driving && !g_hudBlocked.load() && n.coords(veh, p) && readSpeed(n, veh, vel);
    if (!here) { hide(n); return; }
    const Vec pos{p[0], p[1], p[2]};
    Run& r = g_run;
    const auto e = g.race.step(clock, pos, vel);
    if (e == Race::kFinished) {
        const double by = g.race.result - g.race.before;
        g.resultAt = hudSeconds();
        log(fmt(L"Ghost: you %.2f s, the ghost %.2f s.", g.race.result, g.race.before));
        if (by < -0.005 && r.tape.size() > 2) {        // your run is the new ghost
            const double v0 = std::max(2.0, wb::cam::length(r.tape.at(r.tape.end() - g.race.result).vel)), v1 = std::max(2.0, wb::cam::length(vel));
            g.renewFrom = r.tape.end() - g.race.result - 4.2 / v0;
            g.renewTo = r.tape.end() + 4.2 / v1;
        }
    } else if (e == Race::kGone) toast("Ghost: off its line. Cross the start again");
    if (g.renewTo > 0 && r.tape.end() >= g.renewTo) {
        const double from = g.renewFrom, to = g.renewTo, result = g.race.result, before = g.race.before, at = g.resultAt;
        g.renewTo = 0;
        const bool told = g.told;
        if (from >= r.tape.start() && set(n, r.tape, from, to, g.model, std::vector<uint32_t>(g.parts))) { g.race.result = result; g.race.before = before; g.resultAt = at; g.told = told; }
    }
    // The car itself: near its start, or while it drives.
    auto& c = others::g_ghostCar;
    if (!c || !others::able()) return;
    const bool racing = g.race.state == Race::kRacing;
    const double t = racing ? g.race.startT() + g.race.elapsed() : g.race.startT();
    c->need = racing ? t < g.race.endT() + 0.2 : wb::cam::length(g.race.startAt() - pos) < 160;
    if (!c->need) { if (!c->busy) others::remove(n, *c); others::g_notThis = {}; g.alpha = -1; return; }
    others::startMakers();
    if (!c->made) {
        if (c->failed && !g.told) { g.told = true; toast("Ghost: the game made no car. The times still count"); }
        return;
    }
    others::g_notThis = c->veh;
    StandIn& s = *c;
    if (!s.gliding) others::glide(n, s);
    const wb::replay::State w = g.track.where(t + (racing ? std::clamp(dt, 0.0, 0.1) : 0));      // where it is when the picture is drawn
    // Close by it fades: you never look through a wall of it.
    const int alpha = static_cast<int>(std::lround(std::clamp((wb::cam::length(w.pos - pos) - 2.5) / 6, 0.12, 1.0) * 150 / 15)) * 15;
    if (!s.shown) others::show(n, s, true);
    if (alpha != g.alpha && n.has(kSetAlpha)) {
        g.alpha = alpha;
        n.run(kSetAlpha, {s.veh.a, s.veh.b, static_cast<uint64_t>(alpha), 0});
    }
    others::place(n, s, w.pos, w.euler);
    setSpeed(n, s.veh, racing ? w.vel : Vec{});
}

// How you do against it, at the top of the screen.
void draw() {
    using Race = wb::replay::GhostRace;
    if (g.race.state == Race::kOff || g_menuOpen || g_hudBlocked.load()) return;
    const double since = hudSeconds() - g.resultAt;
    const bool racing = g.race.state == Race::kRacing, result = since < 6;
    if (!racing && !result) return;
    const float a = windowAspect(), w = 0.20f, x = 0.5f - w / 2, y = 0.085f, cap = w * a * 40.0f / 800.0f;
    MenuArt& art = menuArt();
    if (art.ok && art.helptop >= 0) {
        g_hudApi.image(art.helptop, x, y, w, cap, 0.92f);
        g_hudApi.image(art.body, x, y + cap, w, 0.064f - 2 * cap, 0.92f);
        g_hudApi.image(art.bottom, x, y + 0.064f - cap, w, cap, 0.92f);
    } else g_ui.rect(x, y, w, 0.064f, 0x0E1116DC);
    const double by = racing ? g.race.delta() : g.race.result - g.race.before;
    char b[24];
    std::snprintf(b, sizeof b, "%+.2f", by);
    const uint32_t color = by <= 0 ? 0x35E07AFF : 0xFF5A4AFF;
    g_ui.rect(x + 0.012f, y + 0.016f, 0.003f, 0.032f, color);
    themeText(b, x + 0.022f, y + 0.015f, 0.034f, 0, 0, 1);
    themeText(timeText(racing ? g.race.elapsed() : g.race.result), x + w - 0.012f, y + 0.012f, 0.019f, 2, 0, 1);
    themeText(racing ? "Ghost " + timeText(g.race.length()) : by < 0 ? "New best run" : "Ghost was faster", x + w - 0.012f, y + 0.035f, 0.0155f, 2, 1, 0.9f);
}
}  // namespace ghost
