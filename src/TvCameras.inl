// TV cameras (TvCameras.h) in the game. Script thread. A camera by the road or on
// the car is placed once and the game itself keeps it on the car, so the picture
// moves at the game's own frame rate, not at the script's. Only the zoom, and the
// drone (gliding between two cameras), are worked on while a shot runs. Looking
// for the next place is spread over ticks: three places at a time.
constexpr uint64_t kGroundZ = 0x9CE61954D5D63565ull;        // (point, z*, normal*) -> found
constexpr uint64_t kRayProbe = 0x5CE1AA79C886F927ull;       // (from, to, flags, ignored entity, options) -> handle
constexpr uint64_t kRayResult = 0xAEF704E212175383ull;      // (handle, hit*, end*, normal*, entity*, ?) -> 2 done
constexpr uint64_t kPointOnRoad = 0x03AC94F6EDA40B54ull;    // (point, entity)
constexpr uint64_t kShakeCam = 0x2FAF2B180658430Aull;       // SHAKE_CAM (cam, kind, strength): by the game, every picture
constexpr uint64_t kCamShakes = 0x28CDFEA6D114BFD4ull;      // IS_CAM_SHAKING (cam)
constexpr uint64_t kModelDimensions = 0x2FAB58182347222Aull; // (model, min*, max*)

struct TvCam {
    int cam = -1, spare = -1, mode = 0, presses = 0;
    bool rendering = false, pending = false, stopgap = false, close = false, rayTold = false, relative = false;
    Entity veh{};
    wb::tv::Body body;
    wb::tv::Order order;
    wb::tv::Shot shot;
    wb::tv::Zoom zoom;
    wb::tv::Drone drone;
    wb::tv::Kind want = wb::tv::kRoadside;
    int attempt = 0, side = 1, seen = -1, astray = 0, shots = 0;
    double lastT = 0, fovSet = 0;
    uint64_t rayAt = 0, glideAt = 0, checkAt = 0, since = 0;
    wb::cam::Vec offset;
    wb::tv::Hand hand;             // a phone in somebody's hands
    int look = 0, shaken = -1;     // the passenger's: what it points at; the game shakes it: -1 not known yet
    double lookFor = 0;
    uint64_t shookAt = 0;
    int still = 0;                 // a camera somebody else places (tvStill): which one
} g_tv;
double g_tvMode = 0;                     // the menu's number (not kept between games)
std::atomic<int> g_tvPresses{0};         // wheel thread: the "TV cameras" button

int tvWanted() {
    TvCam& c = g_tv;
    if (const int p = g_tvPresses.load(); p != c.presses) {
        c.presses = p;
        g_tvMode = (static_cast<int>(g_tvMode) + 1) % wb::tv::kModes;
        static char text[48];
        std::snprintf(text, sizeof(text), "TV cameras: %s", wb::tv::kModeNames[static_cast<int>(g_tvMode)]);
        toast(text);
    }
    return std::clamp(static_cast<int>(std::lround(g_tvMode)), 0, wb::tv::kModes - 1);
}
void tvDestroy(Natives& n, int& cam) {
    if (cam >= 0 && n.has(kDestroyCam)) n.run(kDestroyCam, {icell(cam), 0});
    cam = -1;
}
void tvHide(Natives& n) {
    TvCam& c = g_tv;
    if (c.rendering && n.has(kRenderScriptCams)) n.run(kRenderScriptCams, {0, 0, 0, 1, 0, 0});
    tvDestroy(n, c.cam); tvDestroy(n, c.spare);
    c.rendering = c.pending = false;
    c.still = 0;
    c.lastT = 0;
}
// 1 nothing between the two points (our car aside), 0 something, -1 the game can't say.
int tvClear(Natives& n, const wb::cam::Vec& from, const wb::cam::Vec& to, const Entity& veh) {
    if (!n.has(kRayProbe) || !n.has(kRayResult)) return -1;
    uint64_t a, b, x, y;
    vcells(from, a, b); vcells(to, x, y);
    uint64_t* r = n.run(kRayProbe, {a, b, x, y, icell(-1), veh.a, veh.b, 7});
    const uint32_t handle = r ? static_cast<uint32_t>(r[0]) : 0;
    if (!handle) return -1;
    // The game writes its answers 16 bytes at a time.
    alignas(16) uint64_t hit[2] = {}, entity[4] = {};
    alignas(16) float end[8] = {}, normal[8] = {};
    r = n.run(kRayResult, {handle, reinterpret_cast<uint64_t>(hit), reinterpret_cast<uint64_t>(end), reinterpret_cast<uint64_t>(normal), reinterpret_cast<uint64_t>(entity), 1});
    if (!r || static_cast<uint32_t>(r[0]) != 2) return -1;
    return static_cast<uint32_t>(hit[0]) ? 0 : 1;
}
bool tvGround(Natives& n, wb::cam::Vec at, double& z) {
    alignas(16) float ground[8] = {}, normal[8] = {};
    for (double up : {3.5, 12.0}) {                 // from low first: under a bridge or in a tunnel the road is what counts
        uint64_t a, b;
        vcells({at.x, at.y, at.z + up}, a, b);
        uint64_t* r = n.run(kGroundZ, {a, b, reinterpret_cast<uint64_t>(ground), reinterpret_cast<uint64_t>(normal)});
        if (r && (r[0] & 0xFF) && std::isfinite(ground[0])) { z = ground[0]; return true; }
    }
    return false;
}
void tvBody(Natives& n) {
    TvCam& c = g_tv;
    c.body = {};
    if (!g_carModel || !n.has(kModelDimensions)) return;
    alignas(16) float lo[8] = {}, hi[8] = {};
    n.run(kModelDimensions, {g_carModel, reinterpret_cast<uint64_t>(lo), reinterpret_cast<uint64_t>(hi)});
    const wb::tv::Body b{std::max(-lo[0], hi[0]), hi[1], lo[1], hi[2], lo[2]};
    if (b.ok()) c.body = b;
    log(fmt(L"TV cameras: this car is %.2f m to the side, %.2f / %.2f long, %.2f / %.2f high%ls.", c.body.side, c.body.front, c.body.rear, c.body.top, c.body.bottom,
            b.ok() ? L"" : L" (a usual car: the game gave no size)"));
}
// The drone's camera hangs on the car but keeps its place in the world's axes, so
// the car's bumps and roll don't shake it.
void tvHang(Natives& n, int cam, const Entity& veh, const wb::cam::Vec& pos, const wb::cam::Vec& offset) {
    uint64_t a, b;
    vcells(offset, a, b);
    if (g_tv.relative) {                            // this build turns it with the car after all: the same place in the car's own axes
        wb::cam::Vec l;
        vcells(pos + offset, a, b);
        if (!vecOf(n.run(kGetOffsetGivenWorld, {veh.a, veh.b, a, b}), l)) return;
        vcells(l, a, b);
    }
    n.run(kAttachCamToEntity, {icell(cam), veh.a, veh.b, a, b, g_tv.relative ? 1u : 0u});
}
int tvMake(Natives& n, const wb::cam::Vec& at, double fov) {
    static const uint32_t kScripted = joaat("DEFAULT_SCRIPTED_CAMERA");
    uint64_t a, b;
    vcells(at, a, b);
    uint64_t* r = n.run(kCreateCamWithParams, {kScripted, a, b, 0, 0, fcell(fov), 0, 2});
    int cam = r ? static_cast<int>(static_cast<int32_t>(r[0] & 0xFFFFFFFF)) : -1;
    if (cam >= 0 && n.has(kDoesCamExist)) { uint64_t* e = n.run(kDoesCamExist, {icell(cam)}); if (!e || !(e[0] & 0xFF)) cam = -1; }
    if (cam >= 0 && n.has(kSetCamMotionBlur)) n.run(kSetCamMotionBlur, {icell(cam), fcell(g_cfg.cam.motionBlur / 100.0)});
    return cam;
}
void tvAim(Natives& n, int cam, const Entity& veh, const wb::cam::Vec& local) {
    uint64_t a, b;
    vcells(local, a, b);
    n.run(kPointCamAtEntity, {icell(cam), veh.a, veh.b, a, b, 1});
}
// By hand. The shake itself is the game's own, which goes with every picture and not with the script.
void tvShake(Natives& n, int cam, double strength) {
    TvCam& c = g_tv;
    if (!n.has(kShakeCam)) { c.shaken = 0; return; }
    strength *= g_cfg.cam.phoneShake / 100.0;
    if (strength <= 0.01 || c.shaken == 0) return;
    static const uint32_t kHand = joaat("HAND_SHAKE");
    n.run(kShakeCam, {icell(cam), kHand, fcell(strength)});
    if (c.shaken < 0) c.shookAt = GetTickCount64();
}
void tvShakeCheck(Natives& n) {
    TvCam& c = g_tv;
    if (c.shaken >= 0 || !c.shookAt || GetTickCount64() - c.shookAt < 300 || !n.has(kCamShakes)) return;
    const uint64_t* r = n.run(kCamShakes, {icell(c.cam)});
    c.shaken = r && (r[0] & 0xFF) ? 1 : 0;
    log(c.shaken ? L"Phone camera: the game shakes it." : L"Phone camera: the game has no such shake; done here instead.");
}
wb::cam::Vec tvEyes() {
    const auto& k = g_cockpit;
    return k.learned ? k.learnedEye : k.headEyeSet ? k.headEye : k.eyeSet ? k.seatEye : wb::cam::Vec{-0.35, -0.15, 0.75};
}
bool tvUpright() { return g_cfg.replay.phoneUpright && replay::active(); }
double tvPhoneZoom(double away) { return wb::tv::zoomFor(away, g_cfg.cam.tvZoom) * (tvUpright() ? 1.5 : 1.0); }
double tvLookFov(const wb::tv::Look& l) { return tvUpright() ? std::min(78.0, l.fov * 1.3) : l.fov; }
void tvSeat(Natives& n, int cam, const Entity& veh, const wb::tv::Look& l) {
    uint64_t a, b;
    vcells(l.eye, a, b);
    n.run(kAttachCamToEntity, {icell(cam), veh.a, veh.b, a, b, 1});
    tvAim(n, cam, veh, l.target);
    n.run(kSetCamFov, {icell(cam), fcell(tvLookFov(l))});
    if (n.has(kSetCamNearClip)) n.run(kSetCamNearClip, {icell(cam), fcell(0.05)});
    tvShake(n, cam, 0.7);
}
double tvDroneFov() { return 56 - g_cfg.cam.tvZoom * 0.18; }

// The next shot, on the screen at once: a new camera takes over and the old one goes.
bool tvCut(Natives& n, const Entity& veh, const wb::tv::Car& car, wb::tv::Kind kind, const wb::cam::Vec& eye) {
    TvCam& c = g_tv;
    using namespace wb::tv;
    const Mount m = mount(c.mode == kWheels ? c.order.mounts % 2 * 2 : c.order.mounts, c.body);      // (the wheels: the front one, then the rear one)
    c.zoom = {};
    double fov = 45;
    wb::cam::Vec at = eye;
    const Look l = look(c.look, tvEyes());
    c.hand = {};
    if (kind == kHand) fov = c.hand.zoom(tvPhoneZoom(wb::cam::length(car.pos - eye)), 0);
    else if (kind == kSeat) { fov = tvLookFov(l); at = car.pos; c.lookFor = 0; }
    else if (standing(kind)) fov = c.zoom.step(zoomFor(wb::cam::length(car.pos - eye), g_cfg.cam.tvZoom), 0);
    else if (flying(kind)) { fov = tvDroneFov(); c.offset = eye - car.pos; }
    else { fov = m.fov; at = car.pos; ++c.order.mounts; }
    const int cam = tvMake(n, at, fov);
    if (cam < 0) return false;
    if (kind == kMount) {
        uint64_t a, b;
        vcells(m.eye, a, b);
        n.run(kAttachCamToEntity, {icell(cam), veh.a, veh.b, a, b, 1});
        tvAim(n, cam, veh, m.target);
    } else if (kind == kSeat) tvSeat(n, cam, veh, l);
    else {
        if (kind == kHand) tvShake(n, cam, 0.7 * std::clamp(fov / 45, 0.35, 1.0));
        if (flying(kind)) tvHang(n, cam, veh, car.pos, c.offset);
        tvAim(n, cam, veh, {0, 0, c.body.top * 0.35});
    }
    n.run(kSetCamFov, {icell(cam), fcell(fov)});
    if (n.has(kSetCamActive)) n.run(kSetCamActive, {icell(cam), 1});
    if (c.cam >= 0 && n.has(kSetCamActive)) n.run(kSetCamActive, {icell(c.cam), 0});
    tvDestroy(n, c.cam); tvDestroy(n, c.spare);
    c.cam = cam; c.fovSet = fov;
    if (!c.rendering) { n.run(kRenderScriptCams, {1, 0, 0, 1, 0, 0}); c.rendering = true; }
    c.shot.begin(kind, eye);
    c.pending = false; c.seen = -1; c.astray = 0;
    c.since = c.rayAt = c.glideAt = c.checkAt = GetTickCount64();
    if (++c.shots <= 40)
        log(fmt(L"TV cameras: shot %d, %hs%ls%hs, %.0f m from the car, field of view %.0f.", c.shots, kKindNames[kind], kind == kMount ? L": " : L"", kind == kMount ? m.name : "",
                kind == kMount ? wb::cam::length(m.eye) : kind == kSeat ? 0.0 : wb::cam::length(eye - car.pos), fov));
    return true;
}
void tvNext(int mode) { TvCam& c = g_tv; c.pending = true; c.stopgap = false; c.attempt = 0; c.want = c.order.next(mode); c.side = c.order.side; }

void tvTick(Natives& n, const Entity& veh, int mode, bool clear, const wb::cam::Vec& pos) {
    using namespace wb::tv;
    TvCam& c = g_tv;
    const uint64_t now = GetTickCount64();
    const double t = hudSeconds(), dt = std::clamp(c.lastT > 0 ? t - c.lastT : 0.02, 0.0, 0.2);
    const double pace = replay::pace(), world = dt * pace;      // a replay in slow motion: a shot is as long as the driving in it
    if (!clear) { if (c.cam >= 0 || c.rendering) tvHide(n); return; }
    c.lastT = t;
    if (c.still) { c.still = 0; tvNext(mode); }       // (that one stays until the next shot is there)
    if (!(veh == c.veh)) { tvHide(n); c.lastT = t; c.veh = veh; c.drone.reset(); tvBody(n); }
    Car car;
    car.pos = pos;
    if (!n.has(kGetEntitySpeedVector) || !vecOf(n.run(kGetEntitySpeedVector, {veh.a, veh.b, 0}), car.vel)) car.vel = {};
    if (const CamMotion& m = g_camMotion; m.at > 0 && t - m.at < 0.3) car.turn = m.yawLeft / 57.29578;
    if (car.speed() < 3) {
        uint64_t a, b;
        wb::cam::Vec w;
        vcells({0, 1, 0}, a, b);
        if (vecOf(n.run(kGetOffsetInWorld, {veh.a, veh.b, a, b}), w)) car.forward = w - pos;
    }
    if (replay::active()) { car.line = replay::line; car.vel = replay::speed(); }
    c.drone.step(car, world);
    const wb::cam::Vec roof = pos + wb::cam::Vec{0, 0, c.body.top + 0.35};
    if (mode != c.mode || (!c.rendering && !c.pending)) { c.mode = mode; tvNext(mode); }

    // The shot on the screen.
    if (c.rendering) {
        auto flag = [&](uint64_t id, int cam) { if (cam < 0) return false; uint64_t* r = n.run(id, {icell(cam)}); return r && (r[0] & 0xFF) != 0; };
        if (n.has(kIsCamRendering) && now - c.since > 1500 && !flag(kIsCamRendering, c.cam) && !flag(kIsCamRendering, c.spare)) {
            log(L"TV cameras: another camera took the screen (a cutscene?); off.");
            g_tvMode = 0;
            tvHide(n);
            return;
        }
        const Kind kind = c.shot.kind;
        const wb::cam::Vec eye = standing(kind) ? c.shot.eye : pos + c.offset;
        tvShakeCheck(n);
        if (kind == kMount || kind == kSeat) c.seen = 1;
        else if (now - c.rayAt >= 150) { c.rayAt = now; c.seen = tvClear(n, eye, roof, veh); }
        const double longest = c.stopgap ? std::min(4.0, double(g_cfg.cam.tvShot)) : double(g_cfg.cam.tvShot);
        const Shot::End end = c.shot.step(car, c.seen, world, longest);
        if (end && !c.pending && !g_menuOpen && kind != kSeat) {
            if (c.shots <= 40) log(fmt(L"TV cameras: next (%hs, after %.1f s).", kEndNames[end], c.shot.age));
            tvNext(mode);
        }
        if (kind == kSeat) {
            // To the next thing worth filming: the game turns the phone there, smoothly.
            const Look l = look(c.look, tvEyes());
            if ((c.lookFor += world) > l.seconds && !g_menuOpen && pace > 0) {
                ++c.look;
                const Look to = look(c.look, tvEyes());
                c.lookFor = 0;
                if (n.has(kSetCamActiveWithInterp)) {
                    if (c.spare < 0) c.spare = tvMake(n, pos, tvLookFov(to));
                    if (c.spare >= 0) {
                        tvSeat(n, c.spare, veh, to);
                        n.run(kSetCamActiveWithInterp, {icell(c.spare), icell(c.cam), 650, 1, 1});
                        std::swap(c.cam, c.spare);
                        c.fovSet = tvLookFov(to);
                    }
                } else tvCut(n, veh, car, kSeat, pos);
            }
        } else if (kind == kHand) {
            const double fov = c.hand.zoom(tvPhoneZoom(wb::cam::length(pos - c.shot.eye)), dt);
            if (std::fabs(fov - c.fovSet) > 0.02) { n.run(kSetCamFov, {icell(c.cam), fcell(fov)}); c.fovSet = fov; }
            const wb::cam::Vec off = c.hand.step(c.shot.eye, pos, dt, c.shaken == 0 ? 0.5 * g_cfg.cam.phoneShake / 100.0 : 0.0);
            wb::cam::Vec l;
            uint64_t a, b;
            vcells(pos + off, a, b);
            if (vecOf(n.run(kGetOffsetGivenWorld, {veh.a, veh.b, a, b}), l)) tvAim(n, c.cam, veh, l + wb::cam::Vec{0, 0, c.body.top * 0.35});
        } else if (standing(kind)) {
            const double fov = c.zoom.step(zoomFor(wb::cam::length(pos - c.shot.eye), g_cfg.cam.tvZoom), dt);
            if (std::fabs(fov - c.fovSet) > 0.02) { n.run(kSetCamFov, {icell(c.cam), fcell(fov)}); c.fovSet = fov; }
        } else if (flying(kind)) {
            // From where it is to where it will be when this glide ends.
            constexpr uint64_t kGlide = 120;
            if (n.has(kSetCamActiveWithInterp) && now + 8 >= c.glideAt && pace > 0.9) {      // (slowed down it keeps its place from the car: a glide would stutter)
                if (c.spare < 0) c.spare = tvMake(n, eye, tvDroneFov());
                if (c.spare >= 0) {
                    Drone then = c.drone;
                    then.step(car, kGlide / 1000.0);
                    c.offset = then.offset(kind, c.body, c.close, c.side);
                    tvHang(n, c.spare, veh, pos, c.offset);
                    tvAim(n, c.spare, veh, {0, 0, c.body.top * 0.35});
                    n.run(kSetCamFov, {icell(c.spare), fcell(tvDroneFov())});
                    n.run(kSetCamActiveWithInterp, {icell(c.spare), icell(c.cam), kGlide, 0, 0});
                    std::swap(c.cam, c.spare);
                    c.glideAt = now + kGlide;
                }
            }
            // Is it where it should be? (An offset the game turns with the car would be off to a side.)
            if (!c.relative && now - c.checkAt >= 400 && n.has(kGetFinalCamCoord)) {
                c.checkAt = now;
                wb::cam::Vec at;
                if (vecOf(n.run(kGetFinalCamCoord, {}), at)) {
                    const double off = wb::cam::length(at - (pos + c.offset));
                    c.astray = off > 3.5 + car.speed() * 0.12 ? c.astray + 1 : 0;
                    if (c.astray >= 2) { c.relative = true; c.glideAt = 0; log(fmt(L"TV cameras: the drone was %.1f m off its place; placed in the car's own axes from now on.", off)); }
                }
            }
        }
    }
    if (!c.pending) return;

    // The next one. The shot before it stays on until a place is found.
    if (c.want == kMount || c.want == kSeat) { if (!tvCut(n, veh, car, c.want, pos)) { g_tvMode = 0; tvHide(n); toast("TV cameras: the game gave no camera"); } return; }
    if (flying(c.want)) {
        for (bool near_ : {false, true}) {          // closer where the wide one has something in the way (a tunnel, trees)
            const wb::cam::Vec at = pos + c.drone.offset(c.want, c.body, near_, c.side);
            const int seen = tvClear(n, at, roof, veh);
            if (seen == 0 && !(near_ && mode == kDrone && c.want == kFollow)) continue;
            c.close = near_;
            if (tvCut(n, veh, car, c.want, at)) return;
        }
        if (mode == kDrone && c.want == kBeside) { c.want = kFollow; return; }
        c.want = kMount; c.stopgap = true;
        return;
    }
    if (!n.has(kGroundZ)) { c.want = kFollow; return; }
    for (int k = 0; k < 3 && c.attempt < kTries; ++k) {
        const Place p = place(car, c.want, c.attempt++, c.side);
        double z = 0;
        if (!tvGround(n, {p.at.x, p.at.y, p.aim.z}, z) || !groundOk(car, p, z)) continue;
        const wb::cam::Vec eye{p.at.x, p.at.y, standAt(p, z)};
        if (!p.roadOk && n.has(kPointOnRoad)) {
            uint64_t a, b;
            vcells({eye.x, eye.y, z}, a, b);
            uint64_t* r = n.run(kPointOnRoad, {a, b, 0, 0});
            if (r && (r[0] & 0xFF)) continue;
        }
        const int seen = tvClear(n, eye, roof, veh);
        if (seen < 0 && !c.rayTold) { c.rayTold = true; log(L"TV cameras: the game can't say what is in the way; placed without checking."); }
        if (seen == 0) continue;
        // And the doors where it goes by, not only the roof: a guard rail or a low wall would hide the car.
        if (!p.roadOk && tvClear(n, eye, p.aim + wb::cam::Vec{0, 0, 0.1}, veh) == 0) continue;
        tvCut(n, veh, car, c.want, eye);
        return;
    }
    if (c.attempt >= kTries) { c.want = kFollow; c.stopgap = true; }   // nowhere to stand: the drone, or the car itself
}

// A camera that stands where it is told: `id` names it (another number: a cut to a new one).
// angles: which way it looks (pitch, yaw; radians); without them it stays on the car.
constexpr uint64_t kPlaceCam = 0x611B6219061182BEull;       // SET_CAM_COORD (cam, point, 0)
bool tvStill(Natives& n, const Entity& veh, int id, const wb::cam::Vec& eye, double fov, const double* angles) {
    TvCam& c = g_tv;
    if (!(veh == c.veh)) { tvHide(n); c.veh = veh; c.drone.reset(); tvBody(n); }
    uint64_t a, b;
    if (c.still != id || c.cam < 0) {
        const int cam = tvMake(n, eye, fov);
        if (cam < 0) return false;
        if (!angles) tvAim(n, cam, veh, {0, 0, c.body.top * 0.35});
        if (n.has(kSetCamActive)) { n.run(kSetCamActive, {icell(cam), 1}); if (c.cam >= 0) n.run(kSetCamActive, {icell(c.cam), 0}); }
        tvDestroy(n, c.cam); tvDestroy(n, c.spare);
        c.cam = cam;
        if (!c.rendering) { n.run(kRenderScriptCams, {1, 0, 0, 1, 0, 0}); c.rendering = true; }
        c.still = id; c.pending = false; c.since = GetTickCount64();
        c.shot.begin(wb::tv::kRoadside, eye);
    }
    if (angles) {
        vcells(eye, a, b);
        if (n.has(kPlaceCam)) n.run(kPlaceCam, {icell(c.cam), a, b, 0});
        vcells({angles[0], 0, angles[1]}, a, b);
        if (n.has(kSetCamRotation)) n.run(kSetCamRotation, {icell(c.cam), a, b, 2, 1});
    }
    n.run(kSetCamFov, {icell(c.cam), fcell(fov)});
    c.fovSet = fov;
    return true;
}
