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

struct State {
    Entity ped, veh;
    uint64_t since = 0, logAt = 0, gearAt = 0, last = 0;
    bool resolved = false, failed = false;
    int good[kLimbs]{}, tries[kLimbs]{};
    double worst[kLimbs]{}, w[kLimbs]{};
    bool ok[kLimbs]{}, said[kLimbs]{};
    int place = 0;                       // samples of the car in the driver's frame
    V hub, right, fwd, up, stick;
    Rim rim;
    bool rimOk = false, rimSaid = false;
    int restN[2]{};
    V rest[2];
    Quat restQ[2];
    double onStick = 0;
    int gear = -99, stickArm = kArmR, lets = 0;
    Grip grip;
    Feet feet;
} s;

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

bool resolve(Natives& n, const Entity& ped) {
    auto gameFn = proc<void* (*)(const char*)>(GetModuleHandleW(L"ViceHook.dll"), "gameFn");
    auto* ref = gameFn ? static_cast<uint8_t*>(gameFn("entity.ref")) : nullptr;
    if (!ref || ref[5] != 0xE8 || !n.has(kGetPedBoneIndex) || !n.has(kGetPedBoneCoords) || !n.has(kGetOffsetGivenWorld)) return false;
    using RefFn = void*(__fastcall*)(const Entity*);
    const void* ent = reinterpret_cast<RefFn>(ref + 10 + *reinterpret_cast<int32_t*>(ref + 6))(&ped);
    wb::probe::Parts parts;
    uintptr_t lo, hi; int bones = 0;
    if (!wb::probe::recordRange(ent, lo, hi, bones, &parts)) return false;
    for (int l = 0; l < kLimbs; ++l) for (int k = 0; k < 3; ++k) {
        uint64_t* r = n.run(kGetPedBoneIndex, {ped.a, ped.b, static_cast<uint64_t>(boneTag(kBones[l][k + 1]))});
        int i = r ? static_cast<int>(static_cast<int32_t>(r[0] & 0xFFFFFFFF)) : -1;
        uintptr_t rec = 0;
        if (i < 0 || i >= bones) { log(fmt(L"Driver animation: this character has no bone %hs.", kBones[l][k + 1])); return false; }
        for (int p = 0; p < parts.count && !rec; ++p) {
            if (i < static_cast<int>(parts.n[p])) rec = parts.at[p] + static_cast<uintptr_t>(i) * 0x50;
            else i -= static_cast<int>(parts.n[p]);
        }
        if (!rec) return false;
        wb::probe::g_limbSeen[l * 3 + k].store(0);
        wb::probe::g_limbRec[l * 3 + k].store(rec);
    }
    wb::probe::g_limbLo.store(lo); wb::probe::g_limbHi.store(hi);
    log(fmt(L"Driver animation: found the driver's arms and legs (%d bones).", bones));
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
    s.rim = {s.hub, axis, axis * (facing < 0 ? -1.0 : 1.0)};
    s.rimOk = std::fabs(facing) > 0.75 && len(s.hub) < 1.6;
    log(fmt(L"Driver animation: the steering wheel is at %.2f %.2f %.2f from the driver, its column %.0f%% toward them%ls; gear stick %ls.",
            s.hub.x, s.hub.y, s.hub.z, std::fabs(facing) * 100, s.rimOk ? L"" : L" (doesn't look right: hands off)",
            cabin_state::stickPlaced ? L"found" : L"not found"));
}

void tick(Natives& n, const Entity& veh, const Entity& ped, bool driving) {
    const auto& c = g_cfg;
    const bool wanted = c.driverHands || c.driverStick || c.driverFeet;
    if (!wanted || !driving || !veh.valid() || !ped.valid()) { if (s.since) forget(); return; }
    const uint64_t now = GetTickCount64();
    if (!(ped == s.ped) || !(veh == s.veh)) { forget(); s.ped = ped; s.veh = veh; s.since = now; }
    if (s.failed || now - s.since < 2000) return;      // the getting-in animation first
    if (!s.resolved) {
        s.resolved = cabinWheelHook() && resolve(n, ped);
        s.failed = !s.resolved;
        if (s.failed) log(L"Driver animation: off for this character and car.");
        return;
    }
    const double dt = std::clamp((now - s.last) / 1000.0, 0.0, 0.1);
    s.last = now;
    place(n, veh, ped);
    const bool here = !g_wheelPaused.load() && !g_hudBlocked.load() && !g_phoneUp.load() && g_wheelConnected.load();
    const double deg = wb::probe::g_wheelDeg.load();
    Limb limb[kLimbs];
    bool got[kLimbs]{};
    const bool use[kLimbs] = {c.driverHands || c.driverStick, c.driverHands || c.driverStick, c.driverFeet, c.driverFeet};
    for (int l = 0; l < kLimbs; ++l) {
        if (!use[l] || !read(n, ped, l, limb[l])) continue;
        got[l] = true;
        if (s.ok[l] || s.said[l]) continue;
        const double e = mismatch(n, ped, l, limb[l]);
        s.worst[l] = std::max(s.worst[l] * 0.9, e);
        s.good[l] = e < 3.0 ? s.good[l] + 1 : 0;
        if (s.good[l] >= 12) { s.ok[l] = true; log(fmt(L"Driver animation: %ls ready (off by %.1f).", kNames[l], s.worst[l])); }
        else if (++s.tries[l] > 600) { s.said[l] = true; log(fmt(L"Driver animation: %ls left alone: our picture of it doesn't match the game's (off by %.1f).", kNames[l], s.worst[l])); }
    }
    Quat out[kLimbs * 3];
    for (int l = 0; l < kLimbs; ++l) for (int k = 0; k < 3; ++k) out[l * 3 + k] = limb[l].q[k];
    auto mixIn = [&](int l, const Quat (&q)[3], double k) { for (int i = 0; i < 3; ++i) out[l * 3 + i] = blend(out[l * 3 + i], q[i], k); };

    // The gear stick: from the clutch going down, or a gear change, to just after.
    int gear = g_heldGearNo.load();
    if (gear == -2) gear = g_gearShown.load();
    if (gear != s.gear) { if (s.gear != -99) s.gearAt = now; s.gear = gear; }
    const bool shifting = c.driverStick && cabin_state::stickPlaced && s.place >= 10 && g_manualActive.load() && here &&
                          (now - s.gearAt < 450 || g_clutchPct.load() > 50.0f);
    if (s.place >= 10) s.stickArm = std::fabs(limb[kArmL].root.x - s.stick.x) < std::fabs(limb[kArmR].root.x - s.stick.x) ? kArmL : kArmR;
    s.onStick = toward(s.onStick, shifting ? 1 : 0, dt / 0.16);

    // The hands on the rim.
    bool onWheel[2]{};
    for (int i = 0; i < 2; ++i) {
        if (!got[i] || !s.ok[i] || !s.rimOk) continue;
        const auto w = limb[i].world();
        onWheel[i] = nearRim(s.rim, w.tip);
        if (onWheel[i] && s.restN[i] < 10 && wb::probe::g_wheelCentred.load() && std::fabs(deg) < 8) {
            const double k = 1.0 / ++s.restN[i];
            s.rest[i] = s.rest[i] + (w.tip - s.rest[i]) * k;
            s.restQ[i] = s.restN[i] == 1 ? w.r[2] : blend(s.restQ[i], w.r[2], k);
            if (s.restN[i] == 10) log(fmt(L"Driver animation: the %ls holds the wheel.", i ? L"right hand" : L"left hand"));
        }
        onWheel[i] = onWheel[i] && s.restN[i] >= 10;
    }
    const bool busy[2] = {!onWheel[0] || (s.stickArm == kArmL && s.onStick > 0), !onWheel[1] || (s.stickArm == kArmR && s.onStick > 0)};
    const Hand::State was[2] = {s.grip.hand[0].state, s.grip.hand[1].state};
    s.grip.step(deg, c.handLetGo, dt, busy);
    for (int i = 0; i < 2; ++i) {
        s.lets += was[i] == Hand::kHold && s.grip.hand[i].state != Hand::kHold;
        s.w[i] = toward(s.w[i], c.driverHands && here && onWheel[i] ? 1 : 0, dt / 0.25);
        if (!got[i] || !s.ok[i]) { s.w[i] = 0; continue; }
        if (s.w[i] > 0 && s.restN[i] >= 10) {
            V at; Quat facing, q[3];
            onRim(s.rim, s.rest[i], s.restQ[i], s.grip.hand[i].angle, s.grip.hand[i].lift, at, facing);
            reach(limb[i], at, &facing, q);
            mixIn(i, q, ease(s.w[i]));
        }
        if (s.stickArm == i && s.onStick > 0) {
            // The knob: above the stick's foot, moved with its tilt, the palm on top.
            const V tilt = s.fwd * (0.13 * std::sin(wb::probe::g_stickForward.load() * 0.01745)) + s.right * (0.13 * std::sin(wb::probe::g_stickRight.load() * 0.01745));
            const V knob = s.stick + s.up * 0.12 + tilt;
            Quat q[3];
            reach(limb[i], knob + s.up * 0.045 - s.fwd * 0.07, nullptr, q);
            mixIn(i, q, ease(s.onStick));
        }
    }
    // The feet.
    s.feet.step(here ? g_padThrottle.load() : 0, here ? g_padBrake.load() : 0, here ? g_clutchPct.load() / 100.0 : 0, dt);
    for (int l : {kLegL, kLegR}) {
        s.w[l] = toward(s.w[l], here && s.ok[l] && got[l] && s.place >= 10 ? 1 : 0, dt / 0.25);
        if (!got[l] || !s.ok[l] || s.place < 10) { s.w[l] = 0; continue; }
        const Foot& f = l == kLegL ? s.feet.left : s.feet.right;
        const auto w = limb[l].world();
        const Quat facing = wb::cabin::mul(about(s.right, -f.pitch), w.r[2]);
        Quat q[3];
        reach(limb[l], w.tip + s.right * f.move.x + s.fwd * f.move.y + s.up * f.move.z, &facing, q);
        mixIn(l, q, ease(s.w[l]));
    }
    bool on[kLimbs];
    for (int l = 0; l < kLimbs; ++l) on[l] = got[l] && s.ok[l] && (s.w[l] > 0 || (l == s.stickArm && s.onStick > 0));
    wb::probe::limbSet(out, on);
    if (now - s.logAt > 10000) {
        s.logAt = now;
        log(fmt(L"Driver animation: wheel %.0f deg; hands %.0f / %.0f deg round, on the wheel %d %d, let go %d times; stick %.0f%%; pedals %.0f / %.0f / %.0f%%; limbs moved %d %d %d %d.",
                deg, s.grip.hand[0].angle, s.grip.hand[1].angle, int(onWheel[0]), int(onWheel[1]), s.lets, s.onStick * 100,
                double(g_padThrottle.load()) * 100, double(g_padBrake.load()) * 100, double(g_clutchPct.load()), int(on[0]), int(on[1]), int(on[2]), int(on[3])));
    }
}
}  // namespace driverpose
