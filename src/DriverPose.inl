// The driver's arms and legs in the cabin (DriverPose.h does the math). The
// animation's own local poses come from the pose hook (PoseProbe.h); where the
// limbs hang from comes from the game's bone positions. Everything is worked out
// in the driver's own frame, so the car's speed doesn't matter. A limb is only
// moved after our picture of it has matched the game's for a while.
namespace driverpose {
using namespace wb::driver;
enum { kArmL, kArmR, kLegL, kLegR, kLimbs };
const char* const kBones[kLimbs][4] = {   // what it hangs from, then its three bones
    {"SKEL_L_Clavicle", "SKEL_L_UpperArm", "SKEL_L_Forearm", "SKEL_L_Hand"}, {"SKEL_R_Clavicle", "SKEL_R_UpperArm", "SKEL_R_Forearm", "SKEL_R_Hand"},
    {"SKEL_Pelvis", "SKEL_L_Thigh", "SKEL_L_Calf", "SKEL_L_Foot"}, {"SKEL_Pelvis", "SKEL_R_Thigh", "SKEL_R_Calf", "SKEL_R_Foot"}};
const wchar_t* const kNames[kLimbs] = {L"left arm", L"right arm", L"left leg", L"right leg"};

// Fingers: the first three bones of each, index to little, left hand then right.
constexpr int kFingerAt = kLimbs * 3;
constexpr int fingerBone(int hand, int finger, int joint) { return kFingerAt + hand * 12 + finger * 3 + joint; }

struct State {
    Entity ped, veh;
    uint64_t since = 0, logAt = 0, gearAt = 0, last = 0;
    bool resolved = false, failed = false, fingers = false, placed = false;
    double w[kLimbs]{}, roll[kLimbs][2]{};
    bool frozen[kLimbs]{};               // the animation's pose, kept from the moment we took over
    Limb pose[kLimbs];
    Quat finger[2][4][3];
    V fingerNext[2][4][2];
    Shape shape[2];
    int place = 0;                       // samples of the car in the driver's frame
    V hub, right, fwd, up, stick;
    Rim rim;
    bool rimOk = false;
    double onStick = 0, seenRadius = 0, seenDepth = 0;
    int seenN = 0, gear = -99, stickArm = kArmR, lets = 0;
    Grip grip;
    Feet feet;
} s;
// Whether our picture of a limb matches the game's: judged once per character.
uint64_t g_model = 0;
int g_good[kLimbs]{}, g_tries[kLimbs]{};
double g_worst[kLimbs]{};
bool g_ok[kLimbs]{}, g_bad[kLimbs]{};

void off() { for (auto& x : wb::probe::g_limbOn) x.store(false); }
void forget() {
    off();
    wb::probe::g_limbLo.store(1); wb::probe::g_limbHi.store(0);
    for (auto& r : wb::probe::g_limbRec) r.store(0);
    s = State{};
}
V of(const wb::cam::Vec& a) { return {a.x, a.y, a.z}; }

bool inPed(Natives& n, const Entity& ped, const wb::cam::Vec& world, V& out) {
    uint64_t a, b; wb::cam::Vec l;
    vcells(world, a, b);
    if (!vecOf(n.run(kGetOffsetGivenWorld, {ped.a, ped.b, a, b}), l)) return false;
    out = of(l);
    return true;
}
bool bone(Natives& n, const Entity& ped, int tag, const wb::cam::Vec& at, V& out) {
    uint64_t a, b; wb::cam::Vec w;
    vcells(at, a, b);
    return vecOf(n.run(kGetPedBoneCoords, {ped.a, ped.b, static_cast<uint64_t>(tag), a, b}), w) && inPed(n, ped, w, out);
}
bool boneTurn(Natives& n, const Entity& ped, int tag, Quat& q) {
    V o, x, y, z;
    if (!bone(n, ped, tag, {0, 0, 0}, o) || !bone(n, ped, tag, {0.1, 0, 0}, x) || !bone(n, ped, tag, {0, 0.1, 0}, y) || !bone(n, ped, tag, {0, 0, 0.1}, z)) return false;
    x = x - o; y = y - o; z = z - o;
    if (std::fabs(len(x) - 0.1) > 0.01 || std::fabs(len(y) - 0.1) > 0.01 || std::fabs(len(z) - 0.1) > 0.01) return false;
    q = fromAxes(unit(x), unit(y), unit(z));
    return true;
}

bool skeleton(const Entity& ped, wb::probe::Parts& parts, uintptr_t& lo, uintptr_t& hi, int& bones) {
    auto gameFn = proc<void* (*)(const char*)>(GetModuleHandleW(L"ViceHook.dll"), "gameFn");
    auto* ref = gameFn ? static_cast<uint8_t*>(gameFn("entity.ref")) : nullptr;
    if (!ref || ref[5] != 0xE8) return false;
    using RefFn = void*(__fastcall*)(const Entity*);
    const void* ent = reinterpret_cast<RefFn>(ref + 10 + *reinterpret_cast<int32_t*>(ref + 6))(&ped);
    return wb::probe::recordRange(ent, lo, hi, bones, &parts);
}
uintptr_t boneRecord(Natives& n, const Entity& ped, const char* name, const wb::probe::Parts& parts, int bones) {
    const uint64_t* r = n.has(kGetPedBoneIndex) ? n.run(kGetPedBoneIndex, {ped.a, ped.b, static_cast<uint64_t>(boneTag(name))}) : nullptr;
    int i = r ? static_cast<int>(static_cast<int32_t>(r[0] & 0xFFFFFFFF)) : -1;
    if (i < 0 || i >= bones) return 0;
    for (int p = 0; p < parts.count; ++p) {
        if (i < static_cast<int>(parts.n[p])) return parts.at[p] + static_cast<uintptr_t>(i) * 0x50;
        i -= static_cast<int>(parts.n[p]);
    }
    return 0;
}

// The driver's own head, in first person: drawn at nothing, so no hair or face in
// the view. The game's own cameras show it again at once.
void headTick(Natives& n, const Entity& ped, bool driving) {
    static Entity forPed;
    static uint64_t tryAt = 0, report = 0;
    const uint64_t now = GetTickCount64();
    const bool want = driving && ped.valid() && g_cfg.cam.hideHead && !g_cfg.cam.hideDriver && (g_cockpit.rendering || g_record.cam >= 0);
    if (!want) { wb::probe::g_headHide.store(false); return; }
    if (!(forPed == ped) || !wb::probe::g_headRec.load()) {
        if (forPed == ped && now - tryAt < 5000) return;
        forPed = ped; tryAt = now;
        wb::probe::g_headRec.store(0);
        wb::probe::Parts parts;
        uintptr_t lo, hi; int bones = 0;
        const uintptr_t rec = cabinWheelHook() && skeleton(ped, parts, lo, hi, bones) ? boneRecord(n, ped, "SKEL_Head", parts, bones) : 0;
        if (!rec) { log(L"Hide the driver's head: the head wasn't found."); return; }
        wb::probe::g_headHidden.store(0);
        wb::probe::g_headRec.store(rec);
        report = now + 3000;
    }
    wb::probe::g_headHide.store(true);
    if (report && now > report) {
        report = 0;
        log(fmt(L"Hide the driver's head: hidden in %llu frames.", static_cast<unsigned long long>(wb::probe::g_headHidden.load())));
    }
}

bool resolve(Natives& n, const Entity& ped) {
    if (!n.has(kGetPedBoneIndex) || !n.has(kGetPedBoneCoords) || !n.has(kGetOffsetGivenWorld)) return false;
    wb::probe::Parts parts;
    uintptr_t lo, hi; int bones = 0;
    if (!skeleton(ped, parts, lo, hi, bones)) return false;
    for (int l = 0; l < kLimbs; ++l) for (int k = 0; k < 3; ++k) {
        const uintptr_t rec = boneRecord(n, ped, kBones[l][k + 1], parts, bones);
        if (!rec) log(fmt(L"Driver animation: this character has no bone %hs.", kBones[l][k + 1]));
        if (!rec) return false;
        wb::probe::g_limbSeen[l * 3 + k].store(0);
        wb::probe::g_limbRec[l * 3 + k].store(rec);
    }
    wb::probe::g_limbLo.store(lo); wb::probe::g_limbHi.store(hi);
    // The fingers: the hands need them for how they hold the wheel.
    static const char* const kWays[] = {"SKEL_%c_Finger%d%d", "SKEL_%c_Finger%d_%d", "SKEL_%c_Finger_%d%d", "SKEL_%c_Finger_%d_%d"};
    for (const char* way : kWays) {
        s.fingers = true;
        for (int h = 0; h < 2 && s.fingers; ++h) for (int f = 0; f < 4 && s.fingers; ++f) for (int j = 0; j < 3 && s.fingers; ++j) {
            char name[32];
            std::snprintf(name, sizeof(name), way, h ? 'R' : 'L', f + 1, j);
            const uintptr_t rec = boneRecord(n, ped, name, parts, bones);
            s.fingers = rec != 0;
            wb::probe::g_limbSeen[fingerBone(h, f, j)].store(0);
            wb::probe::g_limbRec[fingerBone(h, f, j)].store(rec);
        }
        if (s.fingers) break;
    }
    if (!s.fingers) {   // for the log: what is around the left hand, to find them by place
        constexpr uint64_t kBonePos = 0xCB97E35A7D305AF1ull;
        V hand; Quat q;
        std::wstring near1;
        if (n.has(kBonePos) && bone(n, ped, boneTag("SKEL_L_Hand"), {0, 0, 0}, hand) && boneTurn(n, ped, boneTag("SKEL_L_Hand"), q))
            for (int i = 0; i < bones && near1.size() < 1500; ++i) {
                wb::cam::Vec w; V p;
                if (!vecOf(n.run(kBonePos, {ped.a, ped.b, static_cast<uint64_t>(i)}), w) || !inPed(n, ped, w, p) || len(p - hand) > 0.22) continue;
                p = turn(wb::cabin::conj(q), p - hand) * 100;
                near1 += fmt(L" %d(%.1f %.1f %.1f)", i, p.x, p.y, p.z);
            }
        log(L"Driver animation: the finger bones have other names here: hands off. Bones by the left hand (cm):" + near1);
    }
    log(fmt(L"Driver animation: found the driver's arms, legs%ls (%d bones).", s.fingers ? L" and fingers" : L"", bones));
    return true;
}

// The limb as the animation has it now. False until the hook has seen its bones.
bool read(Natives& n, const Entity& ped, int l, Limb& out) {
    for (int k = 0; k < 3; ++k) {
        float v[7];
        if (!wb::probe::limbBase(l * 3 + k, v)) return false;
        out.q[k] = wb::cabin::normalized({v[0], v[1], v[2], v[3]});
        if (k == 1) out.lower = {v[4], v[5], v[6]};
        if (k == 2) out.end = {v[4], v[5], v[6]};
    }
    return len(out.lower) > 0.1 && len(out.lower) < 0.8 && len(out.end) > 0.1 && len(out.end) < 0.8 &&
           boneTurn(n, ped, boneTag(kBones[l][0]), out.parent) && bone(n, ped, boneTag(kBones[l][1]), {0, 0, 0}, out.root);
}

// Does it match what the game shows, untouched? In centimetres off, plus a tenth per degree.
double mismatch(Natives& n, const Entity& ped, int l, const Limb& limb) {
    const auto w = limb.world();
    V mid, tip; Quat hand;
    if (!bone(n, ped, boneTag(kBones[l][2]), {0, 0, 0}, mid) || !bone(n, ped, boneTag(kBones[l][3]), {0, 0, 0}, tip) || !boneTurn(n, ped, boneTag(kBones[l][3]), hand)) return 99;
    return std::max(len(w.mid - mid), len(w.tip - tip)) * 100 + degreesApart(w.r[2], hand) * 0.1;
}

// Where the car's wheel and stick are for the driver: taken standing still, once.
void place(Natives& n, const Entity& veh, const Entity& ped) {
    if (s.place >= 10 || std::fabs(g_speedMs.load()) > 0.5f || !wb::probe::g_wheelReady.load() || cabin_state::wheelBone < 0) return;
    constexpr uint64_t kBonePos = 0xCB97E35A7D305AF1ull;
    wb::cam::Vec w;
    V hub, p[4];
    if (!n.has(kBonePos) || !vecOf(n.run(kBonePos, {veh.a, veh.b, static_cast<uint64_t>(cabin_state::wheelBone)}), w) || !inPed(n, ped, w, hub)) return;
    auto carPoint = [&](const wb::cam::Vec& c, V& out) {
        uint64_t a, b; wb::cam::Vec world;
        vcells(c, a, b);
        return vecOf(n.run(kGetOffsetInWorld, {veh.a, veh.b, a, b}), world) && inPed(n, ped, world, out);
    };
    if (!carPoint({0, 0, 0}, p[0]) || !carPoint({1, 0, 0}, p[1]) || !carPoint({0, 1, 0}, p[2]) || !carPoint({0, 0, 1}, p[3])) return;
    V stick{};
    if (cabin_state::stickPlaced && !carPoint(cabin_state::stickAt, stick)) return;
    const double k = 1.0 / ++s.place;
    auto mix = [&](V& a, V b) { a = a + (b - a) * k; };
    mix(s.hub, hub); mix(s.right, p[1] - p[0]); mix(s.fwd, p[2] - p[0]); mix(s.up, p[3] - p[0]); mix(s.stick, stick);
    if (s.place < 10) return;
    const auto& l = wb::probe::g_wheelPose;
    const V a = turn(l.rest, {l.ax, l.ay, l.az});     // in the car's frame
    V axis = unit(s.right * a.x + s.fwd * a.y + s.up * a.z);
    const double facing = dot(axis, unit(s.fwd * -0.9 + s.up * 0.4));
    const V back = axis * (facing < 0 ? -1.0 : 1.0);
    s.rim = {s.hub, axis, back, rimUp(back, s.up), 0.18};
    s.rimOk = std::fabs(facing) > 0.75 && len(s.hub) < 1.6;
    log(fmt(L"Driver animation: the steering wheel is at %.2f %.2f %.2f from the driver, its column %.0f%% toward them%ls; gear stick %ls.",
            s.hub.x, s.hub.y, s.hub.z, std::fabs(facing) * 100, s.rimOk ? L"" : L" (doesn't look right: hands off)",
            cabin_state::stickPlaced ? L"found" : L"not found"));
}

// Keep the pose the animation has right now; from here the limb is ours.
bool freeze(int l, const Limb& now) {
    if (l <= kArmR) {
        if (!s.fingers) return false;
        for (int f = 0; f < 4; ++f) {
            float v[3][7];
            for (int j = 0; j < 3; ++j) if (!wb::probe::limbBase(fingerBone(l, f, j), v[j])) return false;
            for (int j = 0; j < 3; ++j) s.finger[l][f][j] = wb::cabin::normalized({v[j][0], v[j][1], v[j][2], v[j][3]});
            for (int j = 0; j < 2; ++j) s.fingerNext[l][f][j] = {v[j + 1][4], v[j + 1][5], v[j + 1][6]};
        }
        V first[4];
        for (int f = 0; f < 4; ++f) { float v[7]; wb::probe::limbBase(fingerBone(l, f, 0), v); first[f] = {v[4], v[5], v[6]}; }
        s.shape[l] = shapeOf(first[0], first[1], first[3], l == kArmL);
        if (!s.shape[l].ok()) { log(fmt(L"Driver animation: the %ls's hand doesn't look like one (%.3f m); hands off.", kNames[l], s.shape[l].size)); s.fingers = false; return false; }
    }
    s.pose[l] = now;
    s.frozen[l] = true;
    s.roll[l][0] = s.roll[l][1] = 0;
    return true;
}

void tick(Natives& n, const Entity& veh, const Entity& ped, bool driving) {
    const auto& c = g_cfg;
    const bool wanted = c.driverHands || c.driverStick || c.driverFeet;
    if (!wanted || !driving || !veh.valid() || !ped.valid()) { if (s.since) forget(); return; }
    const uint64_t now = GetTickCount64();
    if (!(ped == s.ped) || !(veh == s.veh)) { forget(); s.ped = ped; s.veh = veh; s.since = now; }
    if (s.failed || now - s.since < 1500) return;      // the getting-in animation first
    if (!s.resolved) {
        s.resolved = cabinWheelHook() && resolve(n, ped);
        s.failed = !s.resolved;
        if (s.failed) log(L"Driver animation: off for this character and car.");
        const uint64_t* r = n.has(kGetEntityModel) ? n.run(kGetEntityModel, {ped.a, ped.b}) : nullptr;
        const uint64_t model = r ? r[0] : 1;
        if (model != g_model) {
            g_model = model;
            for (int l = 0; l < kLimbs; ++l) { g_ok[l] = g_bad[l] = false; g_good[l] = g_tries[l] = 0; g_worst[l] = 0; }
        }
        return;
    }
    const double dt = std::clamp((now - s.last) / 1000.0, 0.0, 0.1);
    s.last = now;
    place(n, veh, ped);
    // First person only: outside, the game animates its driver.
    const bool here = (g_cockpit.rendering || g_record.cam >= 0) && !g_wheelPaused.load() && !g_hudBlocked.load() && !g_phoneUp.load() && g_wheelConnected.load();
    const double deg = wb::probe::g_wheelDeg.load();
    const bool arms = c.driverHands || c.driverStick;
    const bool use[kLimbs] = {arms && s.fingers, arms && s.fingers, c.driverFeet, c.driverFeet};
    bool have[kLimbs]{};
    Limb limb[kLimbs];
    for (int l = 0; l < kLimbs; ++l) {
        if (!use[l] || g_bad[l]) { s.w[l] = 0; s.frozen[l] = false; continue; }
        Limb live;
        if (!read(n, ped, l, live)) { s.w[l] = 0; continue; }
        if (!g_ok[l]) {
            const double e = mismatch(n, ped, l, live);
            g_worst[l] = std::max(g_worst[l] * 0.8, e);
            g_good[l] = e < 5.0 ? g_good[l] + 1 : 0;
            if (g_good[l] >= 6) { g_ok[l] = true; log(fmt(L"Driver animation: %ls ready (off by %.1f).", kNames[l], g_worst[l])); }
            else if (++g_tries[l] > 900) { g_bad[l] = true; log(fmt(L"Driver animation: %ls left alone: our picture of it doesn't match the game's (off by %.1f).", kNames[l], g_worst[l])); }
            if (!g_ok[l]) continue;
        }
        if (!s.frozen[l] || (!here && s.w[l] <= 0)) { if (!freeze(l, live)) continue; }
        limb[l] = s.pose[l];
        limb[l].parent = live.parent; limb[l].root = live.root;    // it still hangs from the body as it is now
        have[l] = true;
        // For the log: the size and depth of the rim, from the game's own hands on it.
        if (l <= kArmR && s.rimOk && s.seenN < 60) {
            const auto w = live.world();
            const V grip = w.tip + turn(w.r[2], s.shape[l].dir * (s.shape[l].size * 0.88) + s.shape[l].palm * 0.030) - s.rim.hub;
            const double depth = dot(grip, s.rim.back), round = len(grip - s.rim.back * depth);
            if (round > 0.12 && round < 0.24 && std::fabs(depth) < 0.08) {
                const double k = 1.0 / ++s.seenN;
                s.seenRadius += (round - s.seenRadius) * k; s.seenDepth += (depth - s.seenDepth) * k;
                if (s.seenN == 60) log(fmt(L"Driver animation: the game's own hands hold the wheel %.1f cm from its middle, %.1f cm toward the driver.", s.seenRadius * 100, s.seenDepth * 100));
            }
        }
    }
    Quat out[wb::probe::kLimbBones];
    bool on[wb::probe::kLimbBones]{};
    // Show q on bone k as far as `by` (0..1) from what the animation has now.
    auto show = [&](int k, const Quat& q, double by) {
        float v[7];
        if (!wb::probe::limbBase(k, v)) return;
        out[k] = by >= 0.999 ? q : blend(wb::cabin::normalized({v[0], v[1], v[2], v[3]}), q, by);
        on[k] = by > 0;
    };

    // The gear stick: from the clutch going down, or a gear change, to just after.
    int gear = g_heldGearNo.load();
    if (gear == -2) gear = g_gearShown.load();
    if (gear != s.gear) { if (s.gear != -99) s.gearAt = now; s.gear = gear; }
    const bool placed = s.place >= 10;
    const bool shifting = c.driverStick && cabin_state::stickPlaced && placed && g_manualActive.load() && here &&
                          (now - s.gearAt < 450 || g_clutchPct.load() > 50.0f);
    if (placed && have[kArmL] && have[kArmR])
        s.stickArm = std::fabs(dot(limb[kArmL].root - s.stick, s.right)) < std::fabs(dot(limb[kArmR].root - s.stick, s.right)) ? kArmL : kArmR;
    s.onStick = toward(s.onStick, shifting ? 1 : 0, dt / 0.16);

    const bool busy[2] = {s.stickArm == kArmL && s.onStick > 0, s.stickArm == kArmR && s.onStick > 0};
    const Hand::State was[2] = {s.grip.hand[0].state, s.grip.hand[1].state};
    if (here && s.rimOk) s.grip.step(deg, c.handLetGo, dt, busy); else s.grip.reset();
    s.rim.radius = c.rimSize / 100.0;
    s.rim.hub = s.hub + s.rim.back * (c.rimDepth / 100.0);
    const double ahead = std::clamp(s.grip.rate * dt * 0.7, -25.0, 25.0);     // the wheel turns on until this is seen
    for (int i = 0; i < 2; ++i) {
        s.lets += was[i] == Hand::kHold && s.grip.hand[i].state != Hand::kHold;
        const bool stickHand = s.stickArm == i && s.onStick > 0;
        s.w[i] = toward(s.w[i], here && have[i] && s.rimOk && (c.driverHands || stickHand) ? 1 : 0, dt / 0.25);
        if (!have[i] || !s.rimOk) s.w[i] = 0;
        if (s.w[i] <= 0) continue;
        const Hand& h = s.grip.hand[i];
        const V bend = unit(s.right * (i == kArmL ? -0.6 : 0.6) - s.fwd * 0.15 - s.up * 0.9);
        V at; Quat facing, q[3];
        holdRim(s.rim, s.shape[i], h.angle + (h.state == Hand::kHold ? ahead : 0), h.lift, at, facing);
        reach(limb[i], at, &facing, q, &bend, &s.roll[i][0]);
        double first = 62 - 42 * h.lift, second = 128 - 88 * h.lift;           // closed round the rim, open off it
        const double k = stickHand ? ease(s.onStick) : 0;
        if (k > 0) {
            const V tilt = s.fwd * (0.13 * std::sin(wb::probe::g_stickForward.load() * 0.01745)) + s.right * (0.13 * std::sin(wb::probe::g_stickRight.load() * 0.01745));
            Quat q2[3];
            holdKnob(s.shape[i], s.stick + s.up * 0.12 + tilt, s.fwd, s.right, s.up, at, facing);
            reach(limb[i], at, &facing, q2, &bend, &s.roll[i][1]);
            for (int j = 0; j < 3; ++j) q[j] = blend(q[j], q2[j], k);
            first += (38 - first) * k; second += (85 - second) * k;
        }
        const double by = ease(s.w[i]);
        for (int j = 0; j < 3; ++j) show(i * 3 + j, q[j], by);
        for (int f = 0; f < 4; ++f) {
            Quat a, b;
            curl(s.shape[i], s.finger[i][f][0], s.fingerNext[i][f][0], s.finger[i][f][1], s.fingerNext[i][f][1], first, second, a, b);
            show(fingerBone(i, f, 0), a, by); show(fingerBone(i, f, 1), b, by); show(fingerBone(i, f, 2), s.finger[i][f][2], by);
        }
    }
    // The feet.
    s.feet.step(here ? g_padThrottle.load() : 0, here ? g_padBrake.load() : 0, here ? g_clutchPct.load() / 100.0 : 0, dt);
    for (int l : {kLegL, kLegR}) {
        s.w[l] = toward(s.w[l], here && have[l] && placed ? 1 : 0, dt / 0.25);
        if (!have[l] || !placed) s.w[l] = 0;
        if (s.w[l] <= 0) continue;
        const Foot& f = l == kLegL ? s.feet.left : s.feet.right;
        const auto w = limb[l].world();
        const Quat facing = wb::cabin::mul(about(s.right, -f.pitch), w.r[2]);
        Quat q[3];
        reach(limb[l], w.tip + s.right * f.move.x + s.fwd * f.move.y + s.up * f.move.z, &facing, q);
        for (int j = 0; j < 3; ++j) show(l * 3 + j, q[j], ease(s.w[l]));
    }
    wb::probe::limbSet(out, on);
    if (now - s.logAt > 10000) {
        s.logAt = now;
        log(fmt(L"Driver animation: first person %d, wheel %.0f deg; hands %.0f / %.0f deg round, let go %d times; stick %.0f%%; pedals %.0f / %.0f / %.0f%%; ours: %.0f %.0f %.0f %.0f%%.",
                int(here), deg, s.grip.hand[0].angle, s.grip.hand[1].angle, s.lets, s.onStick * 100,
                double(g_padThrottle.load()) * 100, double(g_padBrake.load()) * 100, double(g_clutchPct.load()), s.w[0] * 100, s.w[1] * 100, s.w[2] * 100, s.w[3] * 100));
    }
}
}  // namespace driverpose
