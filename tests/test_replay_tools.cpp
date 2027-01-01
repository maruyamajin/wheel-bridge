// What can be done with a replay, in the real plugin code (Windows only): the tools and
// their keys, cameras set along the way, the clip and the loop, the free camera, saving
// and loading, and the ghost.
#include "replay_world.h"
namespace ot = rp::others;
using wb::cam::length;

static const auto& R = rp::g_run;
static void start(double seconds = 3) { replayKey(); runFor(seconds); assert(rp::active() && R.show.phase == Show::kRunning && !R.show.runningIn()); }
static void leave() { press(VK_BACK); if (rp::active() && !R.show.leaving() && R.show.phase != Show::kReturning) { runFor(0.2); if (!R.show.leaving()) press(VK_BACK); } runFor(4); assert(!rp::active() && w.cams.empty() && !w.scripted && w.scale == 1 && !w.car.frozen); }
static void toPlace(double t) { rp::g_run.show.seek(t - rp::shownT()); runFor(2.0); assert(R.show.phase == Show::kRunning); }
static int ours() { int n = 0; for (auto& [id, o] : w.others) n += o.ours; for (auto& [id, p] : w.peds) n += p.ours; return n; }
static const SimCam& screen() { assert(w.scripted && w.cams.count(w.onScreen)); return w.cams[w.onScreen]; }
static void menu(int action) { g_replayWish.store(action); runFor(0.3); }

int main() {
    { std::error_code e; std::filesystem::remove_all("replay-tools-files", e); }
    setUp(L"replay-tools-files\\");
    option(L"OtherCars", false);
    option(L"Autosave", false);
    driveFor(60);
    const V home = w.car.pos;
    {   // the row of tools, with the arrows and Enter as on a controller or a wheel
        written.clear(); start(); assert(!R.tools); press(VK_UP); runFor(0.2); assert(R.tools && R.tool == rp::kToolPlay && wrote("Pause"));
        press(VK_RETURN); runFor(0.3); assert(R.show.paused); const double t = R.show.t(); press(VK_RIGHT); press(VK_RIGHT); runFor(0.3); assert(R.tool == rp::kToolSlow && R.show.t() == t);      // (they choose, they don't wind)
        press(VK_RETURN); runFor(0.2); assert(R.show.speed == 1); for (int i = 0; i < rp::kTools; ++i) { press(VK_LEFT); runFor(0.05); } runFor(0.2); assert(R.tool == rp::kToolSlow);
        runFor(2.4); written.clear(); press(VK_BACK); runFor(0.3); assert(!R.tools && rp::active() && !R.show.leaving() && wrote("tools")); press(VK_RETURN); press(83); press(83); press(83); runFor(0.3); assert(!R.show.paused && R.show.speed == 0);
        press('H'); runFor(1); written.clear(); runFor(0.5); assert(!wrote("REPLAY")); press('P'); press(VK_RETURN); runFor(0.6); written.clear(); runFor(0.3); assert(!wrote("REPLAY") && R.show.paused); press('H'); press(VK_RETURN); runFor(0.5);
        leave();
    }
    {   // marks: this drive had its handbrake corners; to the next one and back
        start(); SAY("%d marks\n", int(R.marks.size())); auto& marks = rp::g_run.marks; marks = {{wb::replay::Mark::kDrift, 15, 17, 30}, {wb::replay::Mark::kHit, 30, 30, 9}};
        written.clear(); press('D'); runFor(2); assert(std::fabs(R.show.t() - 15) < 1.2 && wrote("Drift, 30 degrees")); press('D'); runFor(2); assert(std::fabs(R.show.t() - 30) < 1.2 && wrote("Hit, 32 km/h lost"));
        press('D'); runFor(0.3); assert(wrote("No mark after this")); press('A'); runFor(2); const double t = R.show.t(); SAY("back to %.1f\n", t); assert(t < 30 && t > 13.4); assert(w.seenJumps == 0); leave();
    }
    {   // cameras along the way: they come by themselves, also after going back, and in the next replay
        start(); toPlace(20); while (g_tvMode != 4) { press('C'); runFor(0.1); } press('K'); runFor(0.2); assert(R.cuts.size() == 1 && R.cuts[0].mode == 4);
        toPlace(26); for (int m : {5, int(wb::tv::kPhone), int(wb::tv::kPhoneIn), 0}) { press('C'); runFor(0.1); assert(g_tvMode == m); } press('C'); press('C'); runFor(0.2); assert(g_tvMode == 2); press('K'); runFor(0.2); assert(R.cuts.size() == 2);
        const double base = R.baseMode; toPlace(10); assert(g_tvMode == base); toPlace(21); assert(g_tvMode == 4); runFor(6.5); assert(g_tvMode == 2);
        press('X'); runFor(0.3); assert(R.cuts.size() == 1 && g_tvMode == 4); leave(); start(); toPlace(24); assert(g_tvMode == 4 && R.cuts.size() == 1); toPlace(5); press('X'); runFor(0.2); assert(R.cuts.size() == 1); leave();
    }
    {   // inside the car: the recording views, one after the other, and back outside; the wheel and hands of the drive
        for (size_t i = 0; i < R.tape.size(); ++i) { auto& x = const_cast<wb::replay::Sample&>(R.tape[i]); x.flags |= wb::replay::kRim; x.rim = float(300 * std::sin(x.t)); }      // driven with a wheel
        start(); toPlace(20); press('C'); runFor(1); const int outside = int(g_tvMode); assert(outside && w.scripted); int dark = 0; double off = 0; int looks = 0;
        const auto watch = [&](double s) { const double end = g_simT + s; loop([&] { dark += !w.scripted || !w.cams.count(w.onScreen); if (wb::probe::g_rimOn.load()) { ++looks; off = std::max(off, std::fabs(wb::probe::g_rimDeg.load() - double(rp::film().at(R.now.t).rim))); } return g_simT < end; }); };
        written.clear(); for (int i = 1; i <= wb::cam::kRecordCount + 1; ++i) { press('N'); watch(0.4); const int v = (i - 1) % wb::cam::kRecordCount + 1; assert(R.inside == v && g_tvMode == 0 && g_record.view == v && g_record.rendering && w.cams.size() == 1 && screen().hung && g_tv.cam < 0); }
        assert(wrote("Passenger seat") && wrote("Pedals")); SAY("inside: %d looks without a picture; the wheel set %d times, off by %.2f\n", dark, looks, off); assert(dark == 0 && looks > 50 && off < 0.01);
        press('K'); watch(0.3); assert(R.cuts.back().mode == wb::replay::kInside + 1 || R.cuts[size_t(R.cutOn)].mode == wb::replay::kInside + 1); const size_t cuts = R.cuts.size(); const double t = R.cuts[size_t(R.cutOn)].t;
        press('C'); watch(1); assert(!R.inside && g_tvMode == outside && g_tv.rendering && g_record.cam < 0 && dark == 0); runFor(0.3); assert(!wb::probe::g_rimOn.load());
        press('N'); watch(0.4); press('F'); watch(0.5); assert(R.freeOn && g_record.cam < 0 && w.scripted && dark == 0); press(VK_BACK); watch(0.5); assert(R.inside == 1 && g_record.rendering && dark == 0);
        press('S'); watch(1); const float rate = wb::probe::g_rimRate.load(); (void)rate; press('S'); press('S'); press(VK_SPACE); watch(0.6); assert(R.show.paused && wb::probe::g_rimRate.load() == 0); press(VK_SPACE); runFor(0.5);
        toPlace(t - 4); assert(!R.inside); runFor(6); assert(R.inside == 1); press('X'); runFor(0.3); assert(R.cuts.size() == cuts - 1);
        ++g_recordPresses; runFor(0.3); assert(R.inside && g_recordView == 0);
        // The passenger with a phone sees the same wheel; held upright the sides are black.
        while (g_tvMode != wb::tv::kPhoneIn) { press('C'); runFor(0.2); } runFor(1); assert(wb::probe::g_rimOn.load() && g_tv.rendering); iniWrite(L"Replay", L"PhoneUpright", L"1", iniFile().c_str()); runFor(1); assert(tvUpright()); iniWrite(L"Replay", L"PhoneUpright", L"0", iniFile().c_str());
        leave(); assert(!wb::probe::g_rimOn.load() && !R.inside && !replaylink::rim.load()); w.seenJumps = 0;
    }
    {   // the free camera: flown while it stands, and a place of your own kept from there on
        start(); toPlace(30); press(VK_RETURN); runFor(0.5); press('F'); runFor(0.3); assert(R.freeOn && w.scripted && screen().angled); const V from = screen().pos; const V car = w.car.pos;
        assert(length(from - car) < 61); const V ahead = R.free.ahead(); assert(length(wb::cam::unit(car + V{0, 0, 0.4} - from) - ahead) < 0.05);
        g_padReadAt.store(~0ull >> 1); const auto sticks = [](double lx, double ly, double rx, double ry) { uint64_t v = 0; for (double d : {ry, rx, ly, lx}) v = v << 16 | uint64_t(std::clamp(d * 32767.5 + 32767.5, 0.0, 65535.0)); g_padSticks.store(v); };
        sticks(0, -1, 0, 0); { const double end = g_simT + 1.5; loop([&] { g_padReadAt.store(GetTickCount64()); return g_simT < end; }); } sticks(0, 0, 0, 0); const V to = screen().pos; SAY("flown %.1f m\n", length(to - from)); assert(length(to - from) > 4 && wb::cam::dot(wb::cam::unit(to - from), ahead) > 0.98);
        { const double yaw = R.free.yaw; sticks(0, 0, 1, 0); const double end = g_simT + 0.3; loop([&] { g_padReadAt.store(GetTickCount64()); return g_simT < end; }); sticks(0, 0, 0, 0); assert(std::remainder(R.free.yaw - yaw, 6.2831853) < -0.1); }
        assert(w.car.frozen && length(w.car.pos - car) < 0.01); press(VK_LEFT); press('A'); runFor(0.3); assert(R.freeOn && R.show.paused);
        const double t = R.show.t(); const V eye = R.free.at; press('K'); runFor(0.3); assert(!R.freeOn && R.spotOn && R.cuts.size() == 2 && !screen().angled && length(screen().pos - eye) < 1e-3);
        press(VK_RETURN); runFor(3); assert(R.spotOn && length(screen().pos - eye) < 1e-3 && !R.show.paused); toPlace(t - 4); assert(!R.spotOn); runFor(5); assert(R.spotOn && length(screen().pos - eye) < 1e-3);
        press('C'); runFor(1); assert(!R.spotOn && w.scripted); press('F'); runFor(0.5); assert(R.freeOn); press(VK_BACK); runFor(0.5); assert(!R.freeOn && rp::active() && w.scripted); g_padReadAt.store(0); leave();
    }
    {   // the clip and its loop, kept for the next replay
        start(); toPlace(12); press('I'); runFor(0.1); toPlace(20); press('O'); runFor(0.2); const double a = R.show.from(), b = R.show.to(); SAY("clip %.1f to %.1f\n", a, b); assert(std::fabs(a - 13.5) < 1.6 && std::fabs(b - 21.5) < 1.6 && R.show.cut());
        press('L'); double least = 1e9, most = 0; int rounds = 0; double was = 0; { const double end = g_simT + 40; loop([&] { if (R.now.phase == Show::kRunning && R.now.dark < 0.9 && !R.show.runningIn()) { least = std::min(least, R.now.t); most = std::max(most, R.now.t); rounds += R.now.t < was - 3; was = R.now.t; } return g_simT < end; }); }
        SAY("%d rounds, %.2f to %.2f\n", rounds, least, most); assert(rounds >= 3 && least > a - 0.2 && most < b + 0.3 && w.seenJumps == 0 && !R.show.ended); press('L'); leave();
        assert(length(w.car.pos - home) < 0.3); start(); assert(R.show.cut() && std::fabs(R.show.from() - a) < 0.01 && std::fabs(R.show.to() - b) < 0.01);
    }
    std::string name; double long_ = 0; size_t cutsThen = 0; V firstAt;
    {   // save it, from the replay
        written.clear(); press('V'); runFor(0.5); assert(wrote("Replay saved") && g_savedNames.size() == 1); name = g_savedNames[0]; SAY("saved: %s\n", name.c_str()); long_ = R.show.to() - R.show.from(); cutsThen = R.cuts.size(); firstAt = R.tape.at(R.show.from()).pos; leave();
    }
    {   // another day: nothing on the tape, somewhere else
        unload(); rp::g_run = {}; g_savedNames.clear(); rp::listSaved(); assert(g_savedNames.size() == 1 && g_savedNames[0] == name);
        w.car.pos = {200, 150, replaycar::hills(200, 150) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; w.driver = nullptr; w.human = {}; runFor(2); const V here = w.car.pos;
        menu(kActReplayLoad); assert(rp::active() && R.file); assert(std::fabs(R.show.to() - R.show.from() - long_) < 0.01 && R.reel.cuts.size() == cutsThen);
        double worst = 0; { const double end = g_simT + 30; bool first = true; loop([&] { if (R.rolling && R.show.phase == Show::kRunning && !R.show.runningIn()) { if (std::exchange(first, false)) assert(length(R.was - firstAt) < 3); worst = std::max(worst, length(R.was - R.reel.tape.at(R.now.t).pos)); } return !R.show.ended && g_simT < end; }); }
        SAY("the saved one: off its line by %.3f m at most\n", worst); assert(R.show.ended && worst < 0.15); leave(); assert(length(w.car.pos - here) < 0.3);
        // A broken file, and one from another car.
        { std::fstream f(std::filesystem::path(rp::savedPath(name)), std::ios::in | std::ios::out | std::ios::binary); f.seekp(5000); f.put('?'); f.put('!'); } menu(kActReplayLoad); assert(!rp::active());
        menu(kActReplayDelete); assert(g_savedNames.size() == 1); menu(kActReplayDelete); assert(g_savedNames.empty()); menu(kActReplayLoad); menu(kActReplayDelete); assert(!rp::active());
    }
    {   // the last drive is in a file by itself, and the one before it; also when Wheel Bridge goes at once
        namespace as = rp::autosave; const auto there = [](const char* n) { return GetFileAttributesW(rp::savedPath(n).c_str()) != INVALID_FILE_ATTRIBUTES; };
        const auto settle = [] { rp::autosave::drain(); runFor(0.3); };
        option(L"Autosave", true);
        for (const std::string& n : g_savedNames) DeleteFileW(rp::savedPath(n).c_str());
        rp::g_run = {}; as::g_savedEnd = -1; as::g_savedDrive = 0; w.car.pos = {0, 0, replaycar::hills(0, 0) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver = {}; runFor(1);
        driveFor(45); settle(); assert(there(as::kLast) && g_savedNames.size() == 1 && g_savedNames[0] == as::kLast); wb::replay::Reel k; assert(rp::readReelFile(as::kLast, k)); SAY("saved by itself: %.0f s, %d parts\n", k.to - k.from, int(k.parts.size()));
        assert(k.to - k.from > 40 && k.model == g_myModel && k.parts.size() == g_myParts.size()); const double first = k.to - k.from; const FILETIME none{}; (void)none;
        runFor(20); settle(); wb::replay::Reel same; assert(rp::readReelFile(as::kLast, same) && std::fabs(same.to - same.from - first) < 2 && !there(as::kBefore));      // (standing: no new one)
        w.car.pos = {300, 200, replaycar::hills(300, 200) + 0.6}; w.car.vel = {}; runFor(1); driveFor(25); settle(); assert(there(as::kBefore) && there(as::kLast)); wb::replay::Reel a, b; assert(rp::readReelFile(as::kBefore, a) && rp::readReelFile(as::kLast, b));
        SAY("two: %.0f and %.0f s\n", a.to - a.from, b.to - b.from); assert(a.to - a.from > 40 && b.to - b.from < 34 && length(a.tape.at(a.to).pos - b.tape.at(b.to).pos) > 20);
        const size_t lines = g_savedNames.size(); assert(lines == 2); w.driver = [](double dt) { return g_driver.drive(w.car, dt); }; runFor(12); unload(); assert(rp::readReelFile(as::kLast, k) && k.to - k.from > b.to - b.from + 8);
        option(L"Autosave", false); DeleteFileW(rp::savedPath(as::kLast).c_str()); w.driver = nullptr; w.human = {}; runFor(3); w.car.vel = {}; driveFor(25); settle(); assert(!there(as::kLast)); option(L"Autosave", true); driveFor(20); settle(); assert(there(as::kLast));
    }
    {   // another car than the one of the drive: that one comes, as it was, and your own waits for you
        const uint64_t driven = g_myModel; const auto wasParts = g_myParts; wb::replay::Reel k; assert(rp::readReelFile(rp::autosave::kLast, k) && k.model == driven); rp::listSaved(rp::autosave::kLast);
        w.car.vel = w.car.w = {}; w.driver = nullptr; w.human = {}; runFor(2); const Entity myCar = kCar; g_myModel = 0x4242; g_myParts = {9009}; w.seats = 0; runFor(2); const V here = w.car.pos;
        option(L"Autosave", false); w.spawnTicks = 30; written.clear(); menu(kActReplayLoad); assert(rp::loan::on() && !rp::active() && kCar == myCar);
        { const double end = g_simT + 20; loop([&] { return !rp::active() && g_simT < end; }); } assert(rp::active() && !(kCar == myCar) && g_myModel == driven && g_myParts == wasParts && w.seats == 1);
        runFor(4); Other* mine = otherOf(myCar.a, myCar.b); assert(mine && !mine->visible && !mine->solid && mine->car.frozen && mine->model == 0x4242 && length(mine->car.pos - here) < 0.3 && w.carVisible);
        double worst = 0; int rolled = 0; { const double end = g_simT + 8; loop([&] { if (R.rolling && R.show.phase == Show::kRunning && !R.show.runningIn()) ++rolled, worst = std::max(worst, length(R.was - R.reel.tape.at(R.now.t).pos)); return g_simT < end; }); } SAY("in its own car: off its line by %.4f m, %d looks\n", worst, rolled); assert(worst < 0.3 && rolled > 100);
        press(VK_BACK); runFor(5); assert(!rp::active() && !rp::loan::on() && kCar == myCar && g_myModel == 0x4242 && w.carVisible && w.carSolid && !w.car.frozen && length(w.car.pos - here) < 0.4 && w.seats == 2 && ours() == 0 && w.cams.empty());
        // Unloaded in the middle: your own car at once. Driving off while it is made: nothing comes. A game that makes none: said so.
        menu(kActReplayLoad); { const double end = g_simT + 20; loop([&] { return !(rp::active() && R.rolling) && g_simT < end; }); } runFor(1); unload(); assert(kCar == myCar && w.carVisible && w.carSolid && ours() == 0 && !rp::active()); w.driver = [](double) -> replaycar::Input { return {0, 0, 1.0, false, false}; }; runFor(2);
        w.spawnTicks = 60; written.clear(); menu(kActReplayLoad); assert(rp::loan::on()); w.car.vel = replaycar::rotate(w.car.q, V{0, 9, 0}); runFor(0.5); assert(!rp::loan::on() && kCar == myCar); runFor(4); assert(ours() == 0); w.car.vel = {}; runFor(1); w.spawnTicks = 3;
        w.spawnFails = true; written.clear(); menu(kActReplayLoad); runFor(4); assert(!rp::loan::on() && !rp::active() && kCar == myCar && w.carVisible); w.spawnFails = false; rp::others::g_broken = false;
        g_myModel = driven; g_myParts = wasParts; runFor(2); option(L"Autosave", true);
    }
    {   // a race from its start: taken there, 3, 2, 1, go; standing, and at the ghost's speed
        using Race = wb::replay::GhostRace; using wb::battle::Stage; auto& G = rp::ghost::g; auto& B = rp::ghost::b;
        const auto ghost = [&]() -> Other* { for (auto& [id, o] : w.others) if (o.ours) return &o; return nullptr; };
        w.car.pos = {0, 0, replaycar::hills(0, 0) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver = {}; runFor(0.5); driveFor(45);
        // Standing.
        iniWrite(L"Replay", L"GhostStart", L"0", iniFile().c_str()); runFor(0.3); const V from = w.car.pos; w.seenJumps = 0; written.clear(); menu(kActGhostSet); assert(B.stage.on() && !rp::active());
        double black = 0, moved = 0; bool three = false, one = false, gone = false; { const double end = g_simT + 9; loop([&] { black = std::max(black, w.black); three = three || wrote("3"); one = one || wrote("1"); if (B.stage.phase == Stage::kCounting && B.now.dark < 0.9) { assert(w.car.frozen); moved = std::max(moved, length(w.car.pos - G.race.startAt())); assert(!ghost() || !ghost()->visible); } gone = G.race.state == Race::kRacing; return !gone && g_simT < end; }); }
        SAY("standing start: %.2f m off it while counting, %d cars; black %.2f, 3 %d, 1 %d, gone %d, frozen %d, %.0f m, %.2f m/s\n", moved, ours(), black, three, one, gone, w.car.frozen, length(from - w.car.pos), length(w.car.vel)); assert(black > 0.99 && three && one && gone && moved < 0.3 && !w.car.frozen && length(from - w.car.pos) > 10 && length(w.car.vel) < 1 && w.seenJumps == 0 && g_ghostOn);
        // You stay, it goes, and can be seen and told how far.
        w.driver = nullptr; w.human = {}; written.clear(); runFor(6); assert(ours() == 1 && ghost()->visible && length(ghost()->car.pos - w.car.pos) > 15 && wrote(" m")); assert(length(ghost()->car.pos - G.track.where(G.race.startT() + G.race.elapsed()).pos) < 2);
        // In its way: it is solid, pushes through, and stays on its line; not while you are inside it.
        menu(kActGhostAgain); { const double end = g_simT + 12; loop([&] { return G.race.state != Race::kRacing && g_simT < end; }); } runFor(0.1); bool solid = false, solidInside = false, through = false;
        { const double end = g_simT + 14; loop([&] { const double e = G.race.elapsed(), ahead = e < 5 ? e * 0.25 : 1.25 - (e - 5) * 0.25; const auto s = G.track.where(G.race.startT() + std::max(0.0, e + ahead)); w.car.pos = s.pos; w.car.vel = s.vel; w.car.q = s.q; if (Other* o = ghost(); o && e > 1) { const double d = length(o->car.pos - w.car.pos); solid = solid || o->solid; if (d < 1.5) { through = true; solidInside = solidInside || o->solid; } } return g_simT < end; }); }
        SAY("in its way: solid %d, inside %d\n", solid, solidInside); assert(solid && through && !solidInside); option(L"GhostContact", false); runFor(1); assert(!ghost() || !ghost()->solid); option(L"GhostContact", true);
        // Again, at its speed this time, from a start line further on.
        iniWrite(L"Replay", L"GhostStart", L"1", iniFile().c_str()); runFor(0.3); const auto mid = G.track.where(G.race.startT() + 12); w.car.pos = mid.pos; w.car.vel = {}; runFor(0.1); const double len = G.race.length(); menu(kActGhostBegin); assert(G.race.length() < len - 8); const auto fin = G.track.where(G.race.startT() + 14); w.car.pos = fin.pos; w.car.vel = {}; runFor(0.1); menu(kActGhostFinish); assert(std::fabs(G.race.length() - 14) < 1);
        w.car.pos = {500, -500, 1}; menu(kActGhostFinish); assert(std::fabs(G.race.length() - 14) < 1);      // nowhere near its road
        written.clear(); menu(kActGhostAgain); { const double end = g_simT + 9; loop([&] { return G.race.state != Race::kRacing && g_simT < end; }); } assert(wrote("You start at ")); const double v = length(G.track.where(G.race.startT()).vel); runFor(0.3); SAY("rolling start: %.1f m/s, the ghost's %.1f\n", length(w.car.vel), v); assert(v > 8 && length(w.car.vel) > v * 0.8);
        // Put along its line a little faster than it: you win, and it counts.
        const auto race = [&](double k) { const double end = g_simT + 30; const int all = B.yours + B.ghosts; loop([&] { if (G.race.state == Race::kRacing) { const auto s = G.track.where(G.race.startT() + G.race.elapsed() * k); w.car.pos = s.pos; w.car.vel = s.vel * k; w.car.q = s.q; } return B.yours + B.ghosts == all && g_simT < end; }); return B.yours + B.ghosts == all + 1; };
        option(L"GhostStays", true); runFor(0.1); written.clear(); assert(race(1.08) && B.yours == 1 && G.race.result < G.race.before); w.car.vel = {}; w.driver = nullptr; w.human = {}; written.clear(); runFor(1); assert(wrote("You 1 : 0 Ghost") && wrote("New best run"));
        option(L"GhostAgain", true); runFor(8); assert(B.stage.on() || G.race.state == Race::kRacing); { const double end = g_simT + 9; loop([&] { return G.race.state != Race::kRacing && g_simT < end; }); } assert(race(0.9) && B.ghosts == 1 && G.race.result > G.race.before); option(L"GhostAgain", false); option(L"GhostStays", false);
        // A replay, leaving the car or a reload in the middle of the countdown: the car is free again and nobody is left.
        for (const int how : {0, 1, 2}) {
            w.car.vel = {}; runFor(1); if (how == 2) menu(kActGhostSet); else menu(kActGhostAgain); assert(B.stage.on()); { const double end = g_simT + 9; loop([&] { return B.stage.phase != Stage::kCounting && g_simT < end; }); } runFor(0.5); assert(w.car.frozen);
            if (how == 0) { w.inCar = false; runFor(0.5); assert(!w.car.frozen && !B.stage.on() && ours() == 0); w.inCar = true; runFor(1); }
            else if (how == 1) { g_hudBlocked.store(true); runFor(0.2); g_hudBlocked.store(false); runFor(0.2); menu(kActGhostOff); runFor(0.3); assert(!w.car.frozen && ours() == 0 && !g_ghostOn); w.car.pos = {0, 0, replaycar::hills(0, 0) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver = {}; runFor(0.5); driveFor(40); }
            else { unload(); assert(!w.car.frozen && ours() == 0); }
        }
        menu(kActGhostOff); iniWrite(L"Replay", L"GhostStart", L"2", iniFile().c_str()); runFor(0.5); assert(w.black == 0); w.jumps = w.seenJumps = 0;
    }
    {   // the ghost: made from a clip, waits at its start, drives while you race it, and a faster run takes its place
        w.car.pos = {0, 0, replaycar::hills(0, 0) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver = {}; runFor(0.5); driveFor(70); const auto before = ours(); assert(before == 0);
        menu(kActGhostSet); assert(g_ghostOn && rp::ghost::g.race.state == wb::replay::GhostRace::kWaiting); const double t0 = rp::ghost::g.race.length(); SAY("ghost of %.1f s\n", t0);
        w.car.pos = {0, 0, replaycar::hills(0, 0) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver = {}; g_driver.top *= 1.12; runFor(3); assert(ours() == 1);      // it stands at its start
        const auto ghost = [&]() -> Other& { for (auto& [id, o] : w.others) if (o.ours) return o; assert(false); static Other none; return none; };
        assert(!ghost().solid && ghost().alpha < 200 && length(ghost().car.pos - rp::ghost::g.race.startAt()) < 0.5);
        written.clear(); driveFor(0.1); const double until = g_simT + 75; w.driver = [until](double dt) -> replaycar::Input { if (g_simT < until) return g_driver.drive(w.car, dt); return {0, 0, 0.7, false, false}; };
        double worst = 0; int seen = 0; bool finished = false, best = false, shown = false; const double end = g_simT + 85;
        loop([&] { using G = wb::replay::GhostRace; auto& g = rp::ghost::g; if (g.race.state == G::kRacing && ours() && ghost().car.pos.x != 0) { ++seen; const double t = g.race.startT() + g.race.elapsed(); worst = std::max(worst, length(ghost().car.pos - g.track.where(t).pos)); } finished = finished || g.resultAt > 0; best = best || wrote("New best run"); shown = shown || wrote("Ghost 1:"); written.clear(); return g_simT < end; });
        SAY("raced: ghost seen for %d ticks, off by %.2f m; %.2f s against %.2f s\n", seen, worst, rp::ghost::g.race.result, rp::ghost::g.race.before);
        assert(seen > 300 && worst < 3 && finished && rp::ghost::g.race.result < rp::ghost::g.race.before && best && shown);
        SAY("the new ghost: %.2f s\n", rp::ghost::g.race.length()); assert(std::fabs(rp::ghost::g.race.length() - rp::ghost::g.race.result) < 0.35);
        // Out of the way in a replay, and nothing of it left when it goes.
        start(); assert(ours() == 0); leave(); menu(kActGhostOff); runFor(0.5); assert(!g_ghostOn && ours() == 0);
        menu(kActGhostSet); runFor(1); unload(); assert(ours() == 0);
    }
    {   // the gallery: opened at speed, the game stands still behind it; watch, save and delete from it
        namespace G = rp::gallery;
        w.car.pos = {0, 0, replaycar::hills(0, 0) + 0.6}; w.car.vel = w.car.w = {}; w.car.q = {}; g_driver = {}; runFor(0.5); rp::g_run.tape.clear(); rp::g_run.earlier.clear();
        const auto leaveG = [] { press(VK_BACK); runFor(0.3); if (!R.show.leaving() && rp::active()) press(VK_BACK); runFor(5); assert(!rp::active() && g_galleryOpen); };
        const auto ask = [] { g_galleryAsked.store(true); runFor(0.4); };
        for (const auto& name : std::vector<std::string>(g_savedNames)) { DeleteFileW(rp::savedPath(name).c_str()); } rp::listSaved();
        w.driver = nullptr; w.human = {}; ask(); assert(g_galleryOpen && G::cards.empty() && wrote("No replays yet")); press(VK_BACK); runFor(0.3); assert(!g_galleryOpen && w.scale == 1 && !g_muteWanted);
        w.driver = [](double dt) { return g_driver.drive(w.car, dt); }; runFor(40); assert(length(w.car.vel) > 5);
        const double tapeEnd = R.tape.end(); written.clear(); ask(); assert(g_galleryOpen && w.scale == 0 && g_muteWanted && wrote("REPLAYS") && wrote("Last drive") && G::cards.size() == 1);
        const V at = w.car.pos; const V vel = w.car.vel; runFor(2); assert(length(w.car.pos - at) < 1 && std::fabs(R.tape.end() - tapeEnd) < 0.6);
        ask(); assert(!g_galleryOpen && w.scale == 1 && !g_muteWanted); runFor(0.2); assert(length(w.car.vel - vel) < 6 && R.tape.end() > tapeEnd && R.tape.start() < tapeEnd - 30);      // on it goes, and the tape with it
        ask(); press(VK_RIGHT); press(VK_DOWN); runFor(0.2); assert(G::where == G::kPane && G::act == 1); for (int i = 0; i < 4; ++i) press(VK_DOWN); press(VK_RETURN); runFor(0.5); assert(g_toast == "Replay saved" && g_savedNames.size() == 1 && G::cards.size() == 2 && g_galleryOpen && G::cards[0].name.empty());
        const std::string name = g_savedNames[0]; wb::replay::Facts f; std::string text; assert(rp::readWhole(rp::savedPart(name, L".wbcard"), 1 << 20, text) && wb::replay::readFacts(text, f) && f.way > 100 && f.length > 20);
        press(VK_BACK); press(VK_RIGHT); runFor(0.3); assert(G::where == G::kCards && G::sel == 1 && G::cards[1].asked && !G::cards[1].broken && std::fabs(G::cards[1].facts.way - f.way) < 1);
        // Watch the saved one; it comes back here by itself, with the car where it was.
        const V home = w.car.pos; press(VK_RETURN); press(VK_RETURN); runFor(6); assert(rp::active() && R.file && !g_galleryOpen && w.scale == 1 && !g_muteWanted); press(VK_BACK); runFor(5);
        assert(!rp::active() && g_galleryOpen && w.scale == 0 && G::sel == 1 && length(w.car.pos - home) < 0.3);
        // From within a replay the same buttons lead back too.
        press(VK_BACK); runFor(0.2); assert(G::where == G::kCards); press(VK_LEFT); press(VK_RETURN); press(VK_RETURN); runFor(5); assert(rp::active() && !R.file); g_galleryAsked.store(true); runFor(5); assert(!rp::active() && g_galleryOpen);
        // A favourite with a name, the filters, and they are kept.
        press(VK_BACK); press(VK_RIGHT); press('F'); runFor(0.3); assert(G::cards[1].facts.liked); G::setFilter(G::kLiked); runFor(0.2); assert(G::view.size() == 1 && G::chosen()->name == name);
        press(VK_RETURN); for (int i = 0; i < 6; ++i) press(VK_DOWN); press(VK_RETURN); runFor(0.2); assert(G::naming); press('A'); press('B'); press(VK_RETURN); runFor(0.2); assert(!G::naming && G::chosen()->facts.title.size() == 2);
        assert(rp::readWhole(rp::savedPart(name, L".wbcard"), 1 << 20, text) && wb::replay::readFacts(text, f) && f.liked && f.title == G::chosen()->facts.title);
        press(VK_BACK); press(VK_TAB); press(VK_TAB); press(VK_TAB); runFor(0.2); assert(G::filter == G::kAll && G::view.size() == 2);
        // The same buttons with the tools up at once; H hides everything; and the way back.
        G::choose(0); press('E'); runFor(5); assert(rp::active() && R.tools); press('H'); runFor(1); written.clear(); runFor(0.5); assert(R.hidden && !wrote("REPLAY") && !wrote("tools")); press(VK_UP); runFor(0.3); assert(!R.hidden); leaveG();
        // Two drives side by side: the saved one is part of the last one.
        press(VK_RETURN); for (int i = 0; i < 3; ++i) press(VK_DOWN); press(VK_RETURN); runFor(0.2); assert(G::where == G::kPick); press(VK_RETURN); runFor(0.2); assert(G::where == G::kPick); press(VK_RIGHT); press(VK_RETURN); runFor(0.3);
        SAY("compared: %.2f shared, %s\n", G::side.c.shared, G::side.c.first < 0 ? "alike" : G::side.c.why.c_str()); assert(G::where == G::kCompare && G::side.c.shared > 0.9 && G::side.c.first < 0); press(VK_RIGHT); press(VK_BACK); press(VK_BACK); press(VK_BACK); runFor(0.2); assert(G::where == G::kCards && g_galleryOpen);
        // A moment: only that part, this once, and the clip that was set isn't touched.
        G::choose(0); press(VK_RETURN); runFor(0.1); G::moments = {{wb::replay::Moment::kBest, 12, 14, 30, 20}}; G::momentsOf = "#0"; press(VK_DOWN); press(VK_DOWN); press(VK_RETURN); runFor(0.1); assert(G::where == G::kMoments); { const double in = R.partIn; press(VK_RETURN); runFor(5);
          assert(rp::active() && std::fabs(R.show.from() - 9) < 0.1 && std::fabs(R.show.to() - 16) < 0.1); leaveG(); assert(R.partIn == in && G::where == G::kMoments); press(VK_BACK); press(VK_BACK); }
        press(VK_RIGHT); press(VK_LEFT); press(VK_RETURN);
        // Deleting asks again, and only counts for the one that was asked about.
        press(VK_BACK); press(VK_RIGHT); press(VK_DELETE); runFor(0.2); assert(g_savedNames.size() == 1); press(VK_LEFT); press(VK_RIGHT); press(VK_DELETE); runFor(0.2); assert(g_savedNames.size() == 1); press(VK_DELETE); runFor(0.3);
        assert(g_savedNames.empty() && G::cards.size() == 1 && GetFileAttributesW(rp::savedPart(name, L".wbcard").c_str()) == INVALID_FILE_ATTRIBUTES);
        // The car is moved far away: the drive before that is kept, once, and can be watched, saved, and raced.
        press(VK_BACK); press(VK_BACK); runFor(0.5); assert(!g_galleryOpen); const size_t kept = R.earlier.size(); const double long_ = R.tape.part(180).length();
        w.car.pos = {300, 300, replaycar::hills(300, 300) + 0.6}; w.loadedAt = w.car.pos; w.lastPos = w.car.pos; w.car.vel = w.car.w = {}; runFor(0.2); w.car.pos = {300, 200, replaycar::hills(300, 200) + 0.6}; w.lastPos = w.car.pos; w.car.vel = {}; w.driver = nullptr; w.human = {}; runFor(1);
        assert(R.earlier.size() == kept + 1 && std::fabs(R.earlier[0].to - R.earlier[0].from - long_) < 0.1); ask(); assert(g_galleryOpen && G::cards.size() == R.earlier.size() && G::cards[0].earlier); press(VK_RETURN); for (int i = 0; i < 5; ++i) press(VK_DOWN); press(VK_RETURN); runFor(0.4); assert(g_savedNames.size() == 1);
        for (int i = 0; i < 5; ++i) press(VK_UP); press(VK_RETURN); runFor(6); assert(rp::active() && R.file && R.reel.id); leaveG(); press(VK_BACK); press(VK_BACK); runFor(0.3); ask();
        unload(); assert(!g_galleryOpen && w.scale == 1);
    }
    SAY("replay tools ok\n");
}
