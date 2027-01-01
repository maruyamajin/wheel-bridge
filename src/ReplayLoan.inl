// The car of a saved drive, whatever you sit in: it is made as it was then (model and parts,
// paint and wheels among them), you are put in it for the replay, and your own car waits where
// it stands, out of sight, touching nothing. Afterwards you sit in your own again and the other
// one is gone. Part of Replay.inl; script thread (the car is made by one of the makers).
namespace loan {
using others::StandIn; using others::switchOn;
constexpr uint64_t kOutOfCar = 0x44C88ED01F49E127ull;             // _WARP_PED_OUT_OF_VEHICLE (ped)
enum Phase { kNone, kMaking, kSeating, kLent, kBack };
struct Loan {
    Phase phase = kNone;
    wb::traffic::Track track;
    Entity mine{}, ped{}, theirs{};
    Vec at;
    float turn[3] = {};
    bool onFoot = false;
    double since = 0;
} l;
bool on() { return l.phase != kNone; }
bool possible(Natives& n) { return others::able() && n.has(others::kPutInSeat) && n.has(kSetEntityVisible) && n.has(kFreeze); }
void seat(Natives& n, const Entity& ped, const Entity& car) {
    const int driver = -1;
    uint64_t cell = 0;
    std::memcpy(&cell, &driver, sizeof driver);
    n.run(others::kPutInSeat, {ped.a, ped.b, car.a, car.b, cell});
}
bool there(Natives& n, const Entity& e) { return e.valid() && flag(n, kExists, {e.a, e.b}, false); }
bool place(Natives& n, const Entity& e) {              // where it stands
    float p[3];
    if (!e.valid() || !n.coords(e, p)) return false;
    l.at = {p[0], p[1], p[2]};
    if (Vec t; vecOf(n.run(kGetEntityRot, {e.a, e.b, 2}), t)) { l.turn[0] = float(t.x); l.turn[1] = float(t.y); l.turn[2] = float(t.z); }
    return true;
}
void gone(Natives& n) {
    if (auto& c = others::g_loanCar) { c->need = false; if (!c->busy) others::remove(n, *c); c.reset(); }
    l = {};
}
// The car of r.reel, please. It says why not.
void ask(Natives& n, const Entity& veh, const Entity& ped, bool driving) {
    Run& r = g_run;
    if (on()) { toast("Replay: getting the car of that drive..."); return; }
    if (!r.reel.model || !possible(n)) { toast(driving ? "Replay: sit in the same kind of car first" : "Replay: get in the car you drove"); return; }
    l = {};
    l.onFoot = !driving; l.mine = driving ? veh : Entity{}; l.ped = ped;
    if (!place(n, driving ? veh : ped)) { l = {}; toast("Replay: not now"); return; }
    l.turn[0] = l.turn[1] = 0;
    l.track.model = r.reel.model; l.track.parts = r.reel.parts; l.track.looked = true; l.track.open = false; l.track.nearest = 0;
    wb::traffic::Moment m = wb::traffic::look(0, l.at, {}, wb::replay::turned({}, {0, 0, l.turn[2] / 57.29578}));
    for (int k = 0; k < 3; ++k) m.euler[k] = l.turn[k];
    l.track.see(m, 0);
    auto c = std::make_shared<StandIn>();
    c->role = {&l.track, -1e18, 1e18, -1e18};
    c->need = true; c->needAt = hudSeconds();
    others::g_loanCar = c;
    others::startMakers();
    l.phase = kMaking; l.since = hudSeconds();
    toast("Replay: getting the car of that drive...");
}
// You are back in your own car, or on your feet, where you were.
void giveBack(Natives& n) {
    if (!on() || l.phase == kBack) return;
    if (l.phase == kMaking) { gone(n); return; }
    bool left = false;
    if (!l.onFoot && there(n, l.mine)) {
        if (n.has(others::kCollisionAtAll)) n.run(others::kCollisionAtAll, {l.mine.a, l.mine.b, 1, 1});
        if (n.has(others::kCollision)) n.run(others::kCollision, {l.mine.a, l.mine.b, 1, 0, 1});
        uint64_t a, b;
        vcells(l.at, a, b);
        n.run(kFreeze, {l.mine.a, l.mine.b, 0});
        n.run(kSetCoordsExact, {l.mine.a, l.mine.b, a, b, 0, 0, 0, fcell(0)});
        setRotation(n, l.mine, l.turn);
        switchOn(n, kSetEntityVisible, l.mine, true);
        seat(n, l.ped, l.mine);
        left = true;
    } else if (n.has(kOutOfCar)) {
        uint64_t a, b;
        n.run(kOutOfCar, {l.ped.a, l.ped.b});
        vcells(l.at, a, b);
        n.run(kSetCoordsExact, {l.ped.a, l.ped.b, a, b, 0, 0, 0, fcell(0)});
        left = true;
    }
    if (!left) {                                       // no way out of it: then it is yours
        log(L"Replay: your own car is gone, or you can't be put out of this one: it stays.");
        if (others::g_loanCar) { others::g_loanCar->veh = {}; others::g_loanCar->need = false; others::g_loanCar.reset(); }
        switchOn(n, others::kInvincible, l.theirs, false);
        l = {};
        return;
    }
    l.phase = kBack; l.since = hudSeconds();
}
// Every tick outside a replay. True: it has the seat just now, nothing else should look at the car.
bool tick(Natives& n, const Entity& veh, const Entity& ped, bool driving, float speed) {
    if (!on()) return false;
    Run& r = g_run;
    auto& c = others::g_loanCar;
    const double now = hudSeconds(), waited = now - l.since;
    const auto fail = [&](const char* why) { toast(why); log(L"Replay: the car of that drive: " + widen(why)); r.fromGallery = false; giveBack(n); };
    switch (l.phase) {
        case kMaking: {
            if (!c || c->failed || waited > 30) { fail("Replay: the game couldn't make that car"); break; }
            if (l.onFoot ? driving : (!driving || !(veh == l.mine) || std::fabs(speed) > 3)) { fail("Replay: stop, and stay where you are, for it"); break; }
            if (!c->made) break;
            if (!place(n, l.onFoot ? ped : veh)) { fail("Replay: not now"); break; }
            l.theirs = c->veh;
            if (!l.onFoot) {
                if (n.has(others::kMission)) n.run(others::kMission, {veh.a, veh.b, 1, 1});      // (the game must not tidy it away)
                switchOn(n, kSetEntityVisible, veh, false);
                n.run(kFreeze, {veh.a, veh.b, 1});
                if (n.has(others::kCollisionAtAll)) n.run(others::kCollisionAtAll, {veh.a, veh.b, 0, 1});
            }
            others::place(n, *c, l.at + Vec{0, 0, 0.15}, l.turn);
            others::show(n, *c, true);
            seat(n, ped, l.theirs);
            log(fmt(L"Replay: the car of that drive is there (%.1f s, %d parts); your own waits.", waited, static_cast<int>(l.track.parts.size())));
            l.phase = kSeating; l.since = now;
            break;
        }
        case kSeating:
            if (driving && veh == l.theirs && waited > 0.15) {
                l.phase = kLent;
                begin(n, veh, ped, true, 0, true);
                if (!r.show.on()) { r.fromGallery = false; giveBack(n); }
            } else if (waited > 4) fail("Replay: couldn't sit in that car");
            break;
        case kLent: giveBack(n); break;                // the replay is over
        case kBack: if (waited > 0.1 && (!(veh == l.theirs) || waited > 2)) gone(n); break;
        default: break;
    }
    return on();
}
// At once: Wheel Bridge is being unloaded.
void drop(Natives& n) { if (on()) { giveBack(n); gone(n); } }
}  // namespace loan
