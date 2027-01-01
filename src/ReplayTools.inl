// What the keys and the row of tools do in a replay, and its own cameras. Part of Replay.inl.
enum Tool { kToolPrev, kToolPlay, kToolNext, kToolSlow, kToolCamera, kToolInside, kToolKeep, kToolGlide, kToolDrop, kToolFree, kToolIn, kToolOut, kToolLoop, kToolGhost, kToolSave, kToolHide, kToolLeave, kTools };
struct ToolInfo { const char* icon; const char* name; char key; bool gap; };
constexpr ToolInfo kTool[kTools] = {
    {"prev", "Mark before", 'A', false}, {"pause", "Pause / play", ' ', false}, {"next", "Next mark", 'D', false}, {"slow", "Speed: 1/2, 1/4, 2x", 'S', false},
    {"camera", "Next camera", 'C', true}, {"inside", "Next view inside the car", 'N', false}, {"keep", "Use this camera from here on", 'K', false}, {"glide", "Glide to this camera, or cut", 'M', false}, {"drop", "Take that camera out", 'X', false}, {"free", "Free camera", 'F', false},
    {"in", "Clip starts here", 'I', true}, {"out", "Clip ends here", 'O', false}, {"loop", "Play it in a loop", 'L', false},
    {"ghost", "Race this as a ghost", 'G', true}, {"save", "Save this replay", 'V', false}, {"hide", "Hide everything for filming", 'H', false}, {"leave", "Leave the replay", 'B', false}};
std::string g_note;
double g_noteAt = -100;
void note(const std::string& s) { g_note = s; g_noteAt = hudSeconds(); }
double shownT() { const Show& s = g_run.show; return s.phase == Show::kPlacing || s.runningIn() || s.phase == Show::kClosing ? s.cue() : s.t(); }

void toMode(int mode) {
    Run& r = g_run;
    const int view = mode - wb::replay::kInside;
    r.inside = view >= 1 && view <= wb::cam::kRecordCount ? view : 0;
    if (r.inside) r.insideWas = r.inside;
    g_tvMode = r.inside ? 0 : std::clamp(mode, 0, wb::tv::kModes - 1);
    if (!r.inside) r.outsideWas = static_cast<int>(g_tvMode);
    r.spotOn = false;
}
// Inside the car: the one looked at last, then the next ones.
void nextInside() {
    Run& r = g_run;
    if (!r.show.on()) return;
    r.keyAt = GetTickCount64();
    const bool own = r.freeOn || r.spotOn;
    r.freeOn = false;
    toMode(wb::replay::kInside + (r.inside ? (own ? r.inside : r.inside % wb::cam::kRecordCount + 1) : r.insideWas ? r.insideWas : 1));
    if (r.cutOn < 0) r.baseMode = modeNow();
}
void useCut(int at) {
    Run& r = g_run;
    r.cutOn = at;
    if (at < 0) { toMode(static_cast<int>(std::lround(r.baseMode))); return; }
    const auto& c = cuts()[static_cast<size_t>(at)];
    if (c.mode >= wb::replay::kSpot) { r.spot = c; r.spotOn = true; ++r.stills; } else toMode(c.mode);
}
// Every tick: the camera that was set for this moment.
void cameras(Natives& n) {
    Run& r = g_run;
    (void)n;
    if (const int p = g_tvPresses.load(); p != r.pressesSeen) {              // the button for the next camera (tvWanted changes the mode)
        r.pressesSeen = p;
        r.spotOn = r.freeOn = false; r.inside = 0;
        if (r.cutOn < 0) r.baseMode = (static_cast<int>(g_tvMode) + 1) % wb::tv::kModes;
    }
    if (const int at = wb::replay::cutAt(cuts(), shownT() + 0.02); at != r.cutOn) useCut(at);
}
wb::replay::FreeInput freeInput(Natives& n) {
    wb::replay::FreeInput in;
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid == GetCurrentProcessId()) {
        auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) ? 1.0 : 0.0; };
        in.right = down('D') - down('A'); in.ahead = down('W') - down('S'); in.up = down('E') - down('Q');
        in.turn = down(VK_RIGHT) - down(VK_LEFT); in.tilt = down(VK_UP) - down(VK_DOWN); in.zoom = down('Z') - down('X');
        in.fast = down(VK_SHIFT) > 0;
    }
    if (ageMs(GetTickCount64(), g_padReadAt.load()) < 300) {
        const uint64_t v = g_padSticks.load();
        auto stick = [&](int i) { const double x = (static_cast<double>((v >> (16 * i)) & 0xFFFF) - 32767.5) / 32767.5, a = std::fabs(x); return a < 0.14 ? 0.0 : std::copysign((a - 0.14) / 0.86, x); };
        in.right += stick(0); in.ahead -= stick(1); in.turn += stick(2); in.tilt -= stick(3);
        in.up += double(g_padR2.load()) - double(g_padL2.load());
    } else {                                           // the mouse, or another controller
        static const uint32_t lr = joaat("INPUT_LOOK_LR"), ud = joaat("INPUT_LOOK_UD");
        in.turn += number(n, kControlNow, {0, lr}, 0); in.tilt -= number(n, kControlNow, {0, ud}, 0);
    }
    for (double* v : {&in.right, &in.ahead, &in.up, &in.turn, &in.tilt, &in.zoom}) *v = std::clamp(*v, -1.0, 1.0);
    return in;
}
// Called where the cameras are worked on (cockpitTick). True: one of these is on the screen.
bool view(Natives& n, const Entity& veh) {
    Run& r = g_run;
    if (!r.show.on() || !r.taken || !(r.freeOn || r.spotOn)) return false;
    float at_[3];
    if (moving()) { if (g_tv.cam >= 0 || g_tv.rendering) tvHide(n); return true; }
    if (!r.freeOn) {
        if (r.cutOn < 0 || static_cast<size_t>(r.cutOn) >= cuts().size()) return tvStill(n, veh, 1000 + r.stills, r.spot.eye, r.spot.fov, nullptr);
        const wb::replay::Cut c = wb::replay::placeAt(cuts(), r.cutOn, r.now.t);
        const bool glides = static_cast<size_t>(r.cutOn) + 1 < cuts().size() && cuts()[static_cast<size_t>(r.cutOn) + 1].mode == wb::replay::kGlide;
        if (!glides && cuts()[static_cast<size_t>(r.cutOn)].mode != wb::replay::kGlide) return tvStill(n, veh, 1000 + r.stills, c.eye, c.fov, nullptr);
        // On its way: it looks at the car itself, as a camera that is moved every tick would shake if the game aimed it.
        if (!n.coords(veh, at_)) return false;
        const Vec d = Vec{at_[0], at_[1], at_[2] + 0.4} - c.eye;
        const double angles[2] = {std::atan2(d.z, std::hypot(d.x, d.y)), std::atan2(-d.x, d.y)};
        return tvStill(n, veh, 2, c.eye, c.fov, angles);
    }
    float p[3];
    if (!n.coords(veh, p)) return false;
    const double t = hudSeconds();
    r.free.step(freeInput(n), r.freeAt > 0 ? t - r.freeAt : 0, {p[0], p[1], p[2]});
    r.freeAt = t;
    const double angles[2] = {r.free.pitch, r.free.yaw};
    if (tvStill(n, veh, 1, r.free.at, r.free.fov, angles)) return true;
    r.freeOn = false;
    note("The game gave no camera");
    return false;
}
void setFree(Natives& n, bool on) {
    Run& r = g_run;
    r.freeOn = on;
    r.keyAt = GetTickCount64();
    if (!on) return;
    r.tools = false;
    const State s = film().at(shownT());
    Vec eye;                                           // from where the picture is taken now, if that is near
    if (!n.has(kGetFinalCamCoord) || !vecOf(n.run(kGetFinalCamCoord, {}), eye) || wb::cam::length(eye - s.pos) > 60 || wb::cam::length(eye - s.pos) < 1.5)
        eye = s.pos + wb::replay::rotate(s.q, {2.5, -6, 0}) + Vec{0, 0, 1.6};
    r.free.look(eye, s.pos + Vec{0, 0, 0.4}, g_tv.rendering && g_tv.fovSet > 5 ? g_tv.fovSet : 45);
    r.freeAt = 0;
}

void act(Natives& n, int tool) {
    Run& r = g_run;
    Show& s = r.show;
    const double t = shownT();
    if (s.leaving()) return;
    switch (tool) {
        case kToolPrev: case kToolNext: {
            const int k = wb::replay::nextMark(r.marks, t, tool == kToolNext ? 1 : -1);
            const double to = k < 0 ? 0 : r.marks[static_cast<size_t>(k)].t - wb::replay::kMarkLead;
            if (k < 0 || to > s.to() || r.marks[static_cast<size_t>(k)].to < s.from()) { note(tool == kToolNext ? "No mark after this" : "No mark before this"); break; }
            const auto& m = r.marks[static_cast<size_t>(k)];
            char b[48];
            if (m.kind == wb::replay::Mark::kHit) std::snprintf(b, sizeof b, "Hit, %.0f km/h lost", m.size * 3.6);
            else if (m.kind == wb::replay::Mark::kDrift) std::snprintf(b, sizeof b, "Drift, %.0f degrees", m.size);
            else std::snprintf(b, sizeof b, "Jump, %.1f s", m.size);
            note(b);
            s.seek(to - t);
            break;
        }
        case kToolPlay: s.pause(); break;
        case kToolSlow:
            s.nextSpeed(1);
            if (s.speed) note(s.speed == 3 ? "Twice as fast, without sound" : "Slow motion, without sound");
            r.fastReal = r.fastGame = 0;
            break;
        case kToolCamera: {
            const bool own = r.freeOn || r.spotOn;
            r.freeOn = false;
            toMode(own ? modeNow() : r.inside ? r.outsideWas : (static_cast<int>(g_tvMode) + 1) % wb::tv::kModes);
            if (r.cutOn < 0) r.baseMode = modeNow();
            break;
        }
        case kToolInside: nextInside(); break;
        case kToolKeep: {
            wb::replay::Cut c;
            c.t = t;
            if (r.freeOn) { c.mode = wb::replay::kSpot; c.eye = r.free.at; c.fov = r.free.fov; }
            else if (r.spotOn) { c = r.spot; c.t = t; }
            else c.mode = modeNow();
            if (!wb::replay::setCut(cuts(), c)) { note("That is as many as there can be"); break; }
            r.freeOn = false;
            useCut(wb::replay::cutAt(cuts(), t + 0.02));
            note("This camera from here on");
            break;
        }
        case kToolGlide: {                             // between two places of your own: smoothly, or at once
            const int at = wb::replay::cutAt(cuts(), t + 0.02);
            if (at < 1 || cuts()[static_cast<size_t>(at)].mode < wb::replay::kSpot || cuts()[static_cast<size_t>(at) - 1].mode < wb::replay::kSpot) { note("Needs two free cameras, one after the other"); break; }
            auto& c = cuts()[static_cast<size_t>(at)];
            c.mode = c.mode == wb::replay::kGlide ? wb::replay::kSpot : wb::replay::kGlide;
            note(c.mode == wb::replay::kGlide ? "The camera glides to this place" : "The camera cuts to this place");
            break;
        }
        case kToolHide: r.hidden = true; r.tools = false; break;
        case kToolDrop: {
            const int at = wb::replay::cutAt(cuts(), t + 0.02);
            if (at < 0) { note("No camera was set here"); break; }
            cuts().erase(cuts().begin() + at);
            useCut(wb::replay::cutAt(cuts(), t + 0.02));
            note("Taken out");
            break;
        }
        case kToolFree: setFree(n, !r.freeOn); break;
        case kToolIn:
            if (s.from() > s.allFrom() + 0.01 && std::fabs(t - s.from()) < 0.3) { s.part(s.allFrom(), s.to()); note("From the start again"); }
            else { s.part(t, s.to()); note("The clip starts here"); }
            break;
        case kToolOut:
            if (s.to() < s.allTo() - 0.01 && std::fabs(t - s.to()) < 0.3) { s.part(s.from(), s.allTo()); s.ended = false; note("To the end again"); }
            else if (t < s.from() + 1) note("A clip is a second at least");
            else { s.part(s.from(), t); note("The clip ends here"); }
            break;
        case kToolLoop:
            s.loop = !s.loop;
            note(s.loop ? "Loop on" : "Loop off");
            if (s.loop && s.ended) s.pause();
            break;
        case kToolGhost:
            if (!ghost::set(n, film(), s.from(), s.to(), others::modelOf(n, r.car), ghost::partsOf(r.car))) { note("Too short for a ghost"); break; }
            ghost::challenge();
            if (ghost::mine()) note("It is your ghost now: cross its start to race");
            else { note("Race it!"); r.fromGallery = false; s.leave(); }
            break;
        case kToolSave: note(saveReel(n, r.car)); break;
        case kToolLeave: s.leave(); break;
        default: break;
    }
}
void press(Natives& n, DWORD k) {
    Run& r = g_run;
    const bool pad = (k & kFromPad) != 0;
    k &= 0xFFFF;
    r.keyAt = GetTickCount64();
    if (k == 'H') { r.hidden = !r.hidden; r.tools = false; return; }
    if (r.freeOn) {                                    // most keys fly it
        if (k == VK_BACK || k == VK_ESCAPE || k == 'F') { setFree(n, false); return; }
        if (k == 'K' || (pad && k == VK_RETURN)) { act(n, kToolKeep); return; }
        if (k == VK_SPACE || k == VK_RETURN) { act(n, kToolPlay); return; }
        if (k == 'V') { act(n, kToolSave); return; }
        if (pad && (k == VK_UP || k == VK_DOWN)) r.free.fov = std::clamp(r.free.fov * (k == VK_UP ? 0.85 : 1 / 0.85), 8.0, 90.0);
        return;
    }
    if (r.hidden && (k == VK_UP || k == VK_DOWN)) { r.hidden = false; return; }      // everything back first
    if (k == VK_UP || k == VK_DOWN) { r.tools = !r.tools; return; }
    if (r.tools) {
        if (k == VK_LEFT || k == VK_RIGHT) { r.tool = (r.tool + (k == VK_RIGHT ? 1 : kTools - 1)) % kTools; return; }
        if (k == VK_RETURN) { act(n, r.tool); return; }
        if (k == VK_BACK || k == VK_ESCAPE) { r.tools = false; return; }
    }
    if (k >= 'A' && k <= 'Z') { for (int i = 0; i < kTools; ++i) if (kTool[i].key == static_cast<char>(k) && i != kToolLeave) act(n, i); return; }
    pressPlain(k);
}

// What the menu asked for.
void wanted(Natives& n, int what, const Entity& veh, const Entity& ped, bool driving, float speed) {
    Run& r = g_run;
    const bool on = r.show.on();
    switch (what) {
        case kActReplay: if (!on) begin(n, veh, ped, driving, speed, false); break;
        case kActReplayLoad:
            if (on) { toast("Replay: end this one first"); break; }
            if (const int id = std::exchange(r.pickEarlier, 0)) {
                const auto i = std::find_if(r.earlier.begin(), r.earlier.end(), [&](const auto& k) { return k.id == id; });
                if (i == r.earlier.end()) break;
                r.reel = *i;
                r.reelName.clear();
                begin(n, veh, ped, driving, speed, true);
                break;
            }
            if (g_savedNames.empty()) { toast("No replay is saved yet"); break; }
            if (!loadReel(picked())) { toast("That replay can't be read"); break; }
            begin(n, veh, ped, driving, speed, true);
            break;
        case kActReplaySave:
            if (const int id = std::exchange(r.pickEarlier, 0)) {
                for (const auto& k : r.earlier) if (k.id == id) { toast(writeReelFile(k, savedDir() + fmt(L"~early-%d.png", id))); break; }
                break;
            }
            toast(driving ? saveReel(n, veh) : "Get in the car you drove"); break;
        case kActReplayDelete: {
            const std::string name = picked();
            if (name.empty()) break;
            const uint64_t now = GetTickCount64();
            if (now - g_savedAsked >= 5000) { g_savedAsked = now; break; }
            g_savedAsked = 0;
            if (const bool gone = DeleteFileW(savedPath(name).c_str()) != FALSE; true) {
                if (gone) for (const wchar_t* end : {L".wbcard", L".png"}) DeleteFileW(savedPart(name, end).c_str());
                toast(gone ? "Replay deleted" : "Could not delete it");
            }
            listSaved();
            break;
        }
        case kActGhostSet: {
            const auto part = r.tape.part(g_cfg.replay.minutes * 60);
            const bool chosen = r.partOut > r.partIn && r.partIn >= r.tape.start();
            if (on) { act(n, kToolGhost); break; }
            if (!(driving && veh == r.car && part.ok && ghost::set(n, r.tape, chosen ? r.partIn : part.from, chosen ? r.partOut : part.to, others::modelOf(n, veh), ghost::partsOf(veh)))) { toast("Ghost: drive a little longer first"); break; }
            ghost::challenge();
            if (ghost::mine()) toast("Ghost ready: go back and cross its start");
            break;
        }
        case kActGhostLoad: {
            wb::replay::Reel k;
            if (on || !driving) { toast("Ghost: get in the car first"); break; }
            if (const int id = std::exchange(r.pickEarlier, 0)) { for (const auto& e : r.earlier) if (e.id == id) k = e; }
            else if (!readReelFile(picked(), k)) { toast("That replay can't be read"); break; }
            if (others::modelOf(n, veh) != k.model) { toast("Ghost: sit in the same kind of car first"); break; }
            if (!ghost::set(n, k.tape, k.in, k.out, k.model, ghost::partsOf(veh))) { toast("Too short for a ghost"); break; }
            ghost::challenge();
            if (ghost::mine()) toast("Ghost ready: drive to its start and cross it");
            break;
        }
        case kActReplayPage: openMenuPage("Replay"); break;
        case kActGhostAgain:
            if (!g_ghostOn.load()) toast("There is no ghost. Choose a drive to race first");
            else if (on || !driving) toast("Ghost: get in the car first");
            else if (others::modelOf(n, veh) != ghost::g.model) toast("Ghost: sit in the same kind of car first");
            else ghost::again();
            break;
        case kActGhostBegin: case kActGhostFinish: case kActGhostWhole: {
            if (!g_ghostOn.load()) { toast("There is no ghost. Choose a drive to race first"); break; }
            if (what == kActGhostWhole) { ghost::g.race = ghost::g.whole; toast("Ghost: the whole drive again"); break; }
            float p[3];
            if (on || !driving || !n.coords(veh, p)) { toast("Ghost: get in the car first"); break; }
            const bool finish = what == kActGhostFinish;
            if (!ghost::g.race.gate({p[0], p[1], p[2]}, finish)) { toast("Too far from the ghost's road, or too short a race"); break; }
            toast(finish ? "The finish line is here now" : "The start line is here now");
            break;
        }
        case kActGhostOff: if (g_ghostOn.load()) { ghost::off(n); toast("The ghost is gone"); } break;
        default: break;
    }
}
