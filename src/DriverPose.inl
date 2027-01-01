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

// Fingers: up to four bones of each, index to little, left hand then right.
constexpr int kFingerAt = kLimbs * 3;
// The upper body: held still while the hands are ours, so nothing leans or fidgets.
const char* const kBody[] = {"SKEL_Pelvis", "SKEL_Spine_Root", "SKEL_Spine0", "SKEL_Spine1", "SKEL_Spine2", "SKEL_Spine3", "SKEL_Spine4", "SKEL_Spine5", "SKEL_Spine6",
                             "SKEL_Neck_1", "SKEL_Neck_2", "SKEL_Neck0", "SKEL_L_Clavicle", "SKEL_R_Clavicle"};
constexpr int kBodyAt = kFingerAt + 32, kBodyCount = static_cast<int>(std::size(kBody));
constexpr int kThumbAt = kBodyAt + kBodyCount, kHelperAt = kThumbAt + 8, kHelpers = 64;
static_assert(kHelperAt + 2 * kHelpers <= wb::probe::kLimbBones);
constexpr int fingerBone(int hand, int finger, int joint) { return kFingerAt + hand * 16 + finger * 4 + joint; }

struct State {
    Entity ped, veh;
    uint64_t since = 0, logAt = 0, gearAt = 0, last = 0;
    bool resolved = false, failed = false, fingers = false, placed = false, looked = false, haveStick = false;
    double w[kLimbs]{}, roll[kLimbs][2]{};
    bool frozen[kLimbs]{};               // the animation's pose, kept from the moment we took over
    Limb pose[kLimbs];
    Quat body[kBodyCount];
    int bodyN[kBodyCount]{};
    double bodyW = 0;
    Finger finger[2][4], thumb[2];
    // The small bones of each arm, parents first: the arm bone they are under (0
    // upper arm, 1 forearm), how far along it, their pose there in the skeleton's own
    // pose, and what they hang from (-1 the arm bone, else an earlier small bone).
    struct Helper { int of = 0, parent = -1; double t = 0; Quat rest; };
    Helper helper[2][kHelpers];
    int helpers[2]{};
    bool thumbs = false, natural[2]{};
    Quat plain[2][3];                    // the arm in the skeleton's own pose: nothing twisted
    int fingerBones = 4;
    Shape shape[2];
    int place = 0;                       // samples of the car in the driver's frame
    V hub, right, fwd, up, stick, axis, nudged;
    Paddles paddles;
    bool needStill = false;              // couldn't be measured on the move
    Rim rim;
    bool rimOk = false;
    double onStick = 0, handRadius[2]{}, handDepth[2]{}, rimCm = 18.5, depthCm = 1.0;
    int seenN = 0, handN[2]{}, gear = -99, stickArm = kArmR, lets = 0;
    Grip grip;
    Feet feet;
    // What is around the left forearm before our pose, to see what doesn't follow it.
    struct Near { int bone; V fore, hand; };
    std::vector<Near> around;
    wb::probe::Parts parts;
    int bones = 0;
    struct Thing { int bone = -1, arm = 0; Worn worn; bool checked = false, good = false, rooted = false; int asked = 0; };
    Thing thing[wb::probe::kWorn];
    int things = 0, rootTag = 0;
    double ownFor = 0;
    bool compared = false;
} s;
// Whether our picture of a limb matches the game's: judged once per character.
uint64_t g_model = 0;
int g_good[kLimbs]{}, g_tries[kLimbs]{};
double g_worst[kLimbs]{};
bool g_ok[kLimbs]{}, g_bad[kLimbs]{};

void off() { for (auto& x : wb::probe::g_wornOn) x.store(false); wb::probe::g_wheelNudge.store(0); for (auto& x : wb::probe::g_limbOn) x.store(false); }
void forget() {
    off();
    wb::probe::g_limbLo.store(1); wb::probe::g_limbHi.store(0);
    wb::probe::g_twins.store(0); wb::probe::g_worns.store(0);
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

// First person by someone else's camera (the game's own, Kerosene's): the picture is
// taken from the driver's eyes and ours isn't on. Looked at ten times a second;
// half a second to believe it, a quarter to give it up.
bool g_othersFp = false;
bool firstPerson() { return g_cockpit.rendering || g_record.cam >= 0 || g_othersFp || (g_tv.rendering && g_tv.shot.kind == wb::tv::kSeat && !g_tv.still); }
void othersTick(Natives& n, const Entity& veh, bool driving) {
    static uint64_t next = 0, since = 0, gone = 0;
    const uint64_t now = GetTickCount64();
    const auto& c = g_cockpit;
    if (!driving || padDrivesLong() || !veh.valid() || c.rendering || g_record.cam >= 0 || g_phoneUp.load() || !(c.veh == veh) || (!c.learned && !c.headEyeSet)) {
        g_othersFp = false; since = 0; return;
    }
    if (now < next) return;
    next = now + 100;
    wb::cam::Vec w, l;
    uint64_t a, b;
    bool at = false;
    if (n.has(kGetFinalCamCoord) && vecOf(n.run(kGetFinalCamCoord, {}), w)) {
        vcells(w, a, b);
        // At speed their camera's place is a moment old (0.4 m behind at 60 km/h,
        // 2026-12-26): along the car more is allowed, never sideways or up.
        if (vecOf(n.run(kGetOffsetGivenWorld, {veh.a, veh.b, a, b}), l)) {
            const wb::cam::Vec d = l - (c.learned ? c.learnedEye : c.headEye);
            at = std::fabs(d.x) < 0.28 && std::fabs(d.z) < 0.30 && std::fabs(d.y) < 0.40 + std::min(6.0, std::fabs(static_cast<double>(g_speedMs.load())) * 0.10);
        }
    }
    if (at) { gone = now; if (!since) since = now; } else if (now - gone > 250) since = 0;
    const bool is = since && now - since >= 500;
    if (is != g_othersFp) {
        g_othersFp = is;
        static int said = 0;
        auto yes = [&](uint64_t id) { const uint64_t* r = n.has(id) ? n.run(id, {}) : nullptr; return r && (r[0] & 0xFF) != 0 ? 1 : 0; };
        if (said++ < 20) log(is ? fmt(L"Driver animation: another first person is on (camera at %.2f %.2f %.2f in the car; the game's play camera %d, its cinema camera %d, its cabin camera %d): our hands there too.",
                                      l.x, l.y, l.z, yes(kIsGameplayCamRendering), yes(kIsCinematicCamRendering), yes(kIsFirstPersonVehicleCam))
                                : std::wstring(L"Driver animation: the other first person is off."));
    }
}

// The driver's own head, in first person: drawn at nothing, so no hair or face in
// the view. The game's own cameras show it again at once.
void headTick(Natives& n, const Entity& ped, bool driving) {
    static Entity forPed;
    static uint64_t tryAt = 0, report = 0;
    const uint64_t now = GetTickCount64();
    if (wb::probe::g_passOn.load()) wb::probe::g_pedSkeleton.store(driving ? skeletonFor(ped) : nullptr);
    // (once the eyes' place has been taken from the head, just after getting in)
    const bool want = driving && ped.valid() && g_cfg.cam.hideHead && !g_cfg.cam.hideDriver && firstPerson() &&
                      (g_cockpit.headLogged || now - g_cockpit.seatSince > 8000);
    if (!want) { wb::probe::g_headHide.store(false); return; }
    if (!(forPed == ped) || !wb::probe::g_headRec.load()) {
        if (forPed == ped && now - tryAt < 5000) return;
        forPed = ped; tryAt = now;
        wb::probe::g_headRec.store(0);
        wb::probe::Parts parts;
        uintptr_t lo, hi; int bones = 0;
        const uintptr_t rec = cabinWheelHook() && skeleton(ped, parts, lo, hi, bones) ? boneRecord(n, ped, "SKEL_Head", parts, bones) : 0;
        if (!rec) { log(L"Hide the driver's head: the head wasn't found."); return; }
        wb::probe::g_headHidden.store(0); wb::probe::g_passes.store(0); wb::probe::g_pedPasses.store(0);
        wb::probe::g_headRec.store(rec);
        report = now + 3000;
    }
    wb::probe::g_headHide.store(true);
    if (report && now > report) {
        report = 0;
        log(fmt(L"Hide the driver's head: hidden %llu times in 3 s; the game posed %llu bodies, %llu times ours.", static_cast<unsigned long long>(wb::probe::g_headHidden.load()),
                static_cast<unsigned long long>(wb::probe::g_passes.load()), static_cast<unsigned long long>(wb::probe::g_pedPasses.load())));
    }
}

// A bone's record as numbers, for the log.
std::wstring recordTail(uintptr_t rec) {
    uint16_t v[16]{};
    std::wstring t;
    if (g_link.mem.get(rec + 0x30, v, sizeof(v))) for (uint16_t x : v) t += fmt(L" %04X", x);
    return t;
}
uintptr_t recordOf(int i) {
    for (int p = 0; p < s.parts.count; ++p) { if (i < static_cast<int>(s.parts.n[p])) return s.parts.at[p] + static_cast<uintptr_t>(i) * 0x50; i -= static_cast<int>(s.parts.n[p]); }
    return 0;
}
// Every bone within 14 cm of the left wrist or forearm, seen from both.
std::vector<State::Near> nearLeft(Natives& n, const Entity& ped, bool all) {
    constexpr uint64_t kBonePos = 0xCB97E35A7D305AF1ull;
    std::vector<State::Near> out;
    V elbow, wrist; Quat fore, hand;
    if (!n.has(kBonePos) || !bone(n, ped, boneTag("SKEL_L_Forearm"), {0, 0, 0}, elbow) || !bone(n, ped, boneTag("SKEL_L_Hand"), {0, 0, 0}, wrist) ||
        !boneTurn(n, ped, boneTag("SKEL_L_Forearm"), fore) || !boneTurn(n, ped, boneTag("SKEL_L_Hand"), hand)) return out;
    for (int i = 0; i < s.bones; ++i) {
        wb::cam::Vec w; V p;
        if (!vecOf(n.run(kBonePos, {ped.a, ped.b, static_cast<uint64_t>(i)}), w) || !inPed(n, ped, w, p)) continue;
        if (!all && len(p - wrist) > 0.14 && len(p - (elbow + wrist) * 0.5) > 0.14) continue;
        out.push_back({i, turn(wb::cabin::conj(fore), p - elbow), turn(wb::cabin::conj(hand), p - wrist)});
    }
    return out;
}
// Once our hands have been on for a while: what stayed behind? For the log.
void compareLeft(Natives& n, const Entity& ped) {
    s.compared = true;
    const auto now = nearLeft(n, ped, true);
    std::wstring list;
    int behind = 0;
    for (const auto& b : s.around) for (const auto& x : now) if (x.bone == b.bone) {
        if (len(x.fore - b.fore) < 0.02 || len(x.hand - b.hand) < 0.02) break;
        if (++behind <= 12) list += fmt(L" %d (%.0f cm off;%ls)", b.bone, std::min(len(x.fore - b.fore), len(x.hand - b.hand)) * 100, recordTail(recordOf(b.bone)).c_str());
        break;
    }
    log(fmt(L"Driver animation: of %d bones round the left forearm %d don't follow it (%d parts of %d read, %d copies, posed %llu times).", static_cast<int>(s.around.size()), behind,
            s.parts.count, s.parts.said, wb::probe::g_twins.load(), static_cast<unsigned long long>(wb::probe::g_twinSet.load())) + list +
        fmt(L"; worn things put on our arm %llu times.", static_cast<unsigned long long>(wb::probe::g_wornSet.load())));
}
// The bones we pose, wherever else in the skeleton they are.
void findTwins(const wb::probe::Parts& parts) {
    wb::probe::g_twins.store(0); wb::probe::g_twinSet.store(0);
    uint32_t tagAt = 0;
    for (uint32_t off = 0x30; off < 0x50 && !tagAt; off += 2) {
        bool all = true;
        for (int l = 0; l < kLimbs && all; ++l) for (int k = 0; k < 3 && all; ++k) {
            uint16_t v = 0;
            all = g_link.mem.get(wb::probe::g_limbRec[l * 3 + k].load() + off, &v, 2) && v == static_cast<uint16_t>(boneTag(kBones[l][k + 1]));
        }
        if (all) tagAt = off;
    }
    std::wstring list;
    int n = 0;
    if (tagAt) for (int k = 0; k < wb::probe::kLimbBones; ++k) {
        const uintptr_t own = wb::probe::g_limbRec[k].load();
        uint16_t tag = 0;
        if (!own || !g_link.mem.get(own + tagAt, &tag, 2) || !tag) continue;
        for (int p = 0; p < parts.count; ++p) {
            if (own >= parts.at[p] && own < parts.at[p] + static_cast<uintptr_t>(parts.n[p]) * 0x50) continue;
            for (uint32_t i = 0; i < parts.n[p] && n < wb::probe::kTwins; ++i) {
                uint16_t v = 0;
                const uintptr_t rec = parts.at[p] + static_cast<uintptr_t>(i) * 0x50;
                if (!g_link.mem.get(rec + tagAt, &v, 2) || v != tag) continue;
                wb::probe::g_twinRec[n].store(rec); wb::probe::g_twinOf[n].store(k); ++n;
                if (list.size() < 500) list += fmt(L" %d in part %d", k, p);
            }
        }
    }
    wb::probe::g_twins.store(n, std::memory_order_release);
    log(fmt(L"Driver animation: %d parts of %d; bone tags at %X; %d of our bones are there again:", parts.count, parts.said, tagAt, n) + list +
        L"; left forearm" + recordTail(wb::probe::g_limbRec[1].load()) + L"; left hand" + recordTail(wb::probe::g_limbRec[2].load()));
}

// What hangs on the body's root close round a forearm or hand (the game carries it
// along with its own arm; a watch, 2026-12-26).
void findWorn(Natives& n, const Entity& ped) {
    constexpr uint64_t kBonePos = 0xCB97E35A7D305AF1ull;
    s.things = 0; wb::probe::g_worns.store(0); wb::probe::g_wornSet.store(0);
    V elbow[2], wrist[2];
    if (!n.has(kBonePos)) return;
    for (int h = 0; h < 2; ++h) if (!bone(n, ped, boneTag(kBones[h][2]), {0, 0, 0}, elbow[h]) || !bone(n, ped, boneTag(kBones[h][3]), {0, 0, 0}, wrist[h])) return;
    std::wstring list;
    int first = 0;
    for (int p = 0; p < s.parts.count; first += static_cast<int>(s.parts.n[p]), ++p)
        for (uint32_t i = p ? 0 : 1; i < s.parts.n[p] && s.things < wb::probe::kWorn; ++i) {
            const uintptr_t rec = s.parts.at[p] + static_cast<uintptr_t>(i) * 0x50;
            uint16_t up = 1;
            if (p || !g_link.mem.get(rec + 0x46, &up, 2) || up != 0) continue;    // in the body itself, on its root (clothes have parts of their own)
            wb::cam::Vec w; V at;
            const int all = first + static_cast<int>(i);
            if (!vecOf(n.run(kBonePos, {ped.a, ped.b, static_cast<uint64_t>(all)}), w) || !inPed(n, ped, w, at)) continue;
            int arm = -1; double best = 0.05;
            for (int h = 0; h < 2; ++h) {
                const V fore = wrist[h] - elbow[h];
                const double t = std::clamp(dot(at - elbow[h], fore) / dot(fore, fore), 0.4, 1.15), d = len(at - elbow[h] - fore * t);
                if (d < best) { best = d; arm = h; }
            }
            if (arm < 0) continue;
            auto& x = s.thing[s.things];
            x = {}; x.bone = all; x.arm = arm;
            wb::probe::g_wornSeen[s.things].store(0); wb::probe::g_wornOn[s.things].store(false);
            wb::probe::g_wornRec[s.things].store(rec);
            ++s.things;
            list += fmt(L" %d (%ls, %.0f cm)", all, arm ? L"right" : L"left", best * 100);
        }
    wb::probe::g_worns.store(s.things, std::memory_order_release);
    log(fmt(L"Driver animation: %d things worn on the arms (tag 0 is the root: %d):", s.things, int(boneRecord(n, ped, "SKEL_ROOT", s.parts, s.bones) != 0)) + list);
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
        for (int h = 0; h < 2 && s.fingers; ++h) for (int f = 0; f < 4 && s.fingers; ++f) for (int j = 0; j < 4 && s.fingers; ++j) {
            char name[32];
            std::snprintf(name, sizeof(name), way, h ? 'R' : 'L', f + 1, j);
            const uintptr_t rec = boneRecord(n, ped, name, parts, bones);
            if (!rec && j == 3) s.fingerBones = 3; else s.fingers = rec != 0;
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
    // The thumbs.
    s.thumbs = true;
    for (int h = 0; h < 2; ++h) for (int j = 0; j < 4; ++j) {
        char name[32];
        std::snprintf(name, sizeof(name), "SKEL_%c_Finger0%d", h ? 'R' : 'L', j);
        const uintptr_t rec = boneRecord(n, ped, name, parts, bones);
        if (!rec && j < 3) s.thumbs = false;
        wb::probe::g_limbSeen[kThumbAt + h * 4 + j].store(0);
        wb::probe::g_limbRec[kThumbAt + h * 4 + j].store(rec);
    }
    // Each bone's record starts with its pose in the skeleton itself (turn, place, size).
    for (int h = 0; h < 2; ++h) {
        s.natural[h] = true;
        for (int j = 0; j < 3; ++j) {
            float v[12];
            const auto rec = wb::probe::g_limbRec[h * 3 + j].load();
            s.natural[h] = s.natural[h] && g_link.mem.get(rec, v, sizeof(v)) && std::fabs(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3] - 1) < 0.01 &&
                           std::fabs(std::sqrt(v[4] * v[4] + v[5] * v[5] + v[6] * v[6]) - 0.27) < (j ? 0.12 : 0.3) && std::fabs(v[8] - 1) < 0.2;
            if (s.natural[h]) s.plain[h][j] = wb::cabin::normalized({v[0], v[1], v[2], v[3]});
        }
    }
    // The small bones along each arm: they carry its twist, its muscles and what is
    // worn on it. All that hangs, however far down, from the upper arm or the forearm
    // and isn't the hand's.
    for (int h = 0; h < 2; ++h) {
        s.helpers[h] = 0;
        for (int k = 0; k < kHelpers; ++k) { wb::probe::g_limbSeen[kHelperAt + h * kHelpers + k].store(0); wb::probe::g_limbRec[kHelperAt + h * kHelpers + k].store(0); }
    }
    std::wstring shape;
    for (int p = 0; p < parts.count; ++p) shape += fmt(L" %u", parts.n[p]);
    for (int p = 0; p < parts.count; ++p) {
        auto local = [&](int slot) {                               // a bone we know, its number in this part
            const uintptr_t rec = wb::probe::g_limbRec[slot].load();
            return rec >= parts.at[p] && rec < parts.at[p] + static_cast<uintptr_t>(parts.n[p]) * 0x50 ? static_cast<int>((rec - parts.at[p]) / 0x50) : -1;
        };
        std::vector<std::pair<int, int>> pairs;
        auto pair = [&](int child, int parent) { const int a = local(child), b = local(parent); if (a >= 0 && b >= 0) pairs.push_back({a, b}); };
        for (int l = 0; l < kLimbs; ++l) { pair(l * 3 + 1, l * 3); pair(l * 3 + 2, l * 3 + 1); }
        for (int h = 0; s.fingers && h < 2; ++h) for (int f = 0; f < 4; ++f) for (int j = 1; j < s.fingerBones; ++j) pair(fingerBone(h, f, j), fingerBone(h, f, j - 1));
        if (local(0) < 0 || local(3) < 0) continue;
        const wb::tree::Part part{parts.object[p], parts.at[p], parts.n[p]};
        const auto where = wb::tree::find(g_link.mem, part, pairs);
        if (!where) { log(fmt(L"Driver animation: who hangs from whom wasn't found (%d pairs; parts%ls): what is worn on the arms may sit wrong.", static_cast<int>(pairs.size()), shape.c_str())); break; }
        const auto parent = wb::tree::parents(g_link.mem, part, where);
        for (int h = 0; h < 2; ++h) {
            if (!s.natural[h]) continue;
            const std::vector<int> arm = {local(h * 3), local(h * 3 + 1), local(h * 3 + 2)};
            struct Own { Quat q; V at; bool ok = false; };
            auto own = [&](int i) {                               // a bone's own pose in the skeleton
                float v[8]; Own o;
                o.ok = g_link.mem.get(parts.at[p] + static_cast<uintptr_t>(i) * 0x50, v, sizeof(v)) && std::fabs(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3] - 1) < 0.01;
                if (o.ok) { o.q = wb::cabin::normalized({v[0], v[1], v[2], v[3]}); o.at = {v[4], v[5], v[6]}; }
                return o;
            };
            const V bone[2] = {own(arm[1]).at, own(arm[2]).at};     // along the upper arm, along the forearm
            std::vector<int> slot(parent.size(), -1);
            std::vector<V> at(parent.size());
            int dropped = 0;
            std::wstring list;
            for (int i = 0; i < static_cast<int>(parent.size()); ++i) {
                if (i == arm[1] || i == arm[2]) continue;
                const int under = wb::tree::upTo(parent, i, arm);
                if (under != 0 && under != 1) continue;            // the hand's own go with it by themselves
                const int up = parent[static_cast<size_t>(i)];
                const bool first = up == arm[static_cast<size_t>(under)];
                if (!first && slot[static_cast<size_t>(up)] < 0) { ++dropped; continue; }        // (parents come first in this game's lists)
                const Own o = own(i);
                if (!o.ok || s.helpers[h] >= kHelpers) { ++dropped; continue; }
                auto& x = s.helper[h][s.helpers[h]];
                x.of = under;
                x.parent = first ? -1 : slot[static_cast<size_t>(up)];
                const Quat base = first ? Quat{} : s.helper[h][x.parent].rest;
                x.rest = wb::cabin::normalized(wb::cabin::mul(base, o.q));
                at[static_cast<size_t>(i)] = (first ? V{} : at[static_cast<size_t>(up)]) + turn(base, o.at);
                x.t = dot(at[static_cast<size_t>(i)], unit(bone[under])) / std::max(0.05, len(bone[under]));
                slot[static_cast<size_t>(i)] = s.helpers[h];
                wb::probe::g_limbRec[kHelperAt + h * kHelpers + s.helpers[h]].store(parts.at[p] + static_cast<uintptr_t>(i) * 0x50);
                ++s.helpers[h];
                if (list.size() < 700) list += fmt(L" %d<%d:%c%.0f%%", i, up, L"uf"[under], x.t * 100);
            }
            log(fmt(L"Driver animation: %ls: %d small bones follow it (%d left out; parts%ls; found at stride %u):", kNames[h], s.helpers[h], dropped, shape.c_str(), where.stride) + list);
        }
        break;
    }
    {   // For the log, once: helper bones along the right forearm (they carry its twist).
        static bool said = false;
        constexpr uint64_t kBonePos = 0xCB97E35A7D305AF1ull;
        V elbow, wrist; Quat q;
        if (!said && n.has(kBonePos) && bone(n, ped, boneTag("SKEL_R_Forearm"), {0, 0, 0}, elbow) && bone(n, ped, boneTag("SKEL_R_Hand"), {0, 0, 0}, wrist) &&
            boneTurn(n, ped, boneTag("SKEL_R_Forearm"), q)) {
            said = true;
            std::wstring list;
            for (int i = 0; i < bones && list.size() < 1200; ++i) {
                wb::cam::Vec w; V p;
                if (!vecOf(n.run(kBonePos, {ped.a, ped.b, static_cast<uint64_t>(i)}), w) || !inPed(n, ped, w, p)) continue;
                const V along = wrist - elbow;
                const double t = dot(p - elbow, along) / dot(along, along);
                if (t < -0.15 || t > 1.05 || len(p - elbow - along * t) > 0.05) continue;
                p = turn(wb::cabin::conj(q), p - elbow) * 100;
                list += fmt(L" %d(%.1f %.1f %.1f)", i, p.x, p.y, p.z);
            }
            std::wstring named;
            for (const char* name : {"RB_R_ForeArmRoll", "RB_R_ForeArmRoll_1", "RB_R_ArmRoll", "RB_R_ArmRoll_1", "SKEL_R_ForearmRoll", "SKEL_R_ForearmTwist", "SKEL_R_Forearm_Twist", "MH_R_Elbow", "SKEL_R_UpperArmRoll", "MH_R_Wrist"}) {
                const uint64_t* r = n.run(kGetPedBoneIndex, {ped.a, ped.b, static_cast<uint64_t>(boneTag(name))});
                const int i = r ? static_cast<int>(static_cast<int32_t>(r[0] & 0xFFFFFFFF)) : -1;
                if (i >= 0) named += fmt(L" %hs=%d", name, i);
            }
            log(L"Driver animation: bones along the right forearm (cm from the elbow):" + list + L"; by name:" + (named.empty() ? L" none" : named) +
                fmt(L"; the skeleton's own arm pose %ls.", s.natural[0] && s.natural[1] ? L"read" : L"not read"));
        }
    }
    int body = 0;
    for (int i = 0; i < kBodyCount; ++i) {
        const uintptr_t rec = boneRecord(n, ped, kBody[i], parts, bones);
        wb::probe::g_limbSeen[kBodyAt + i].store(0);
        wb::probe::g_limbRec[kBodyAt + i].store(rec);
        body += rec != 0;
    }
    findTwins(parts);
    s.parts = parts; s.bones = bones; findWorn(n, ped); s.around = nearLeft(n, ped, false);
    log(fmt(L"Driver animation: found the driver's arms, legs%ls and %d bones of the upper body (%d bones in all).", s.fingers ? L", fingers" : L"", body, bones));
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

// Where the car's wheel and stick are for the driver, measured once standing still
// and kept per car and character. Which way the column points: the cabin wheel is
// moved 3 cm along it for a moment, and we see which way that was.
constexpr int kStill = 10, kSettle = 4, kNudged = 10;
constexpr double kNudge = 0.03;
std::wstring placeKey() { return fmt(L"DriverSeat.%016llX.%08X", static_cast<unsigned long long>(g_carModel), static_cast<unsigned>(g_model ^ (g_model >> 32))); }
void rimFrom(const wchar_t* how) {
    const double facing = dot(s.axis, unit(s.fwd * -0.9 + s.up * 0.4));
    const V back = s.axis * (facing < 0 ? -1.0 : 1.0);
    s.rim = {s.hub, s.axis, back, rimUp(back, s.up), 0.18};
    s.rimOk = std::fabs(facing) > 0.75 && len(s.hub) < 1.6;
    s.haveStick = cabin_state::stickBone >= 0 && len(s.stick) > 0.05;
    log(fmt(L"Driver animation: the steering wheel is at %.2f %.2f %.2f from the driver (%ls), tilted %.0f deg%ls; gear stick %ls.",
            s.hub.x, s.hub.y, s.hub.z, how, std::asin(std::clamp(dot(back, s.up), -1.0, 1.0)) * 57.29578, s.rimOk ? L"" : L" (doesn't look right: hands off)",
            s.haveStick ? L"found" : L"not found"));
}
bool placeKnown() {
    double v[15];
    const std::wstring t = g_carModel ? iniString(L"Learned", placeKey().c_str(), L"") : std::wstring();
    if (swscanf(t.c_str(), L"%lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8],
                &v[9], &v[10], &v[11], &v[12], &v[13], &v[14]) != 15) return false;
    s.hub = {v[0], v[1], v[2]}; s.right = {v[3], v[4], v[5]}; s.fwd = {v[6], v[7], v[8]}; s.stick = {v[9], v[10], v[11]}; s.axis = {v[12], v[13], v[14]};
    s.up = cross(s.right, s.fwd);
    // The stick from where it is now: one saved earlier may have been another bone (the car's root in the Futo).
    if (const auto& k = cabin_state::stickFromWheel; cabin_state::stickFromWheelOk) s.stick = s.hub + s.right * k.x + s.fwd * k.y + s.up * k.z;
    auto isUnit = [](V a) { return std::fabs(len(a) - 1) < 0.05; };
    return isUnit(s.right) && isUnit(s.fwd) && isUnit(s.axis) && std::fabs(dot(s.right, s.fwd)) < 0.05 && columnStraight(s.axis, s.right) && (cabin_state::stickBone < 0 || len(s.stick) > 0.05);
}
void place(Natives& n, const Entity& veh, const Entity& ped) {
    if (s.placed || !wb::probe::g_wheelReady.load() || cabin_state::wheelBone < 0) return;
    // On the move too, as long as what is read holds together (within 6 mm).
    const bool moving = std::fabs(g_speedMs.load()) > 0.5f;
    auto again = [&] { wb::probe::g_wheelNudge.store(0); s.place = 0; };
    if (moving && s.needStill) return again();
    constexpr uint64_t kBonePos = 0xCB97E35A7D305AF1ull;
    auto carBone = [&](int i, V& out) {
        wb::cam::Vec w;
        return n.has(kBonePos) && vecOf(n.run(kBonePos, {veh.a, veh.b, static_cast<uint64_t>(i)}), w) && inPed(n, ped, w, out);
    };
    auto carPoint = [&](const wb::cam::Vec& c, V& out) {
        uint64_t a, b; wb::cam::Vec world;
        vcells(c, a, b);
        return vecOf(n.run(kGetOffsetInWorld, {veh.a, veh.b, a, b}), world) && inPed(n, ped, world, out);
    };
    V hub, stick{}, p[4];
    if (!carBone(cabin_state::wheelBone, hub)) return;
    if (!s.looked) {
        s.looked = true;
        // Saved from before, as long as the wheel is still there (standing: on the move it reads late).
        const bool known = placeKnown();
        if (known && (moving || len(hub - s.hub) < 0.02)) { s.placed = true; rimFrom(L"known from before"); return; }
        if (known || len(s.hub) > 0.01)
            log(fmt(L"Driver animation: the place saved for this car's steering wheel is off (%.1f cm; column %.1f deg sideways); measuring it again.",
                    len(hub - s.hub) * 100, std::asin(std::clamp(dot(s.axis, s.right), -1.0, 1.0)) * 57.29578));
        s.hub = s.right = s.fwd = s.up = s.stick = s.axis = {};
    }
    ++s.place;
    if (s.place <= kStill) {
        if (!carPoint({0, 0, 0}, p[0]) || !carPoint({1, 0, 0}, p[1]) || !carPoint({0, 1, 0}, p[2]) || !carPoint({0, 0, 1}, p[3]) ||
            (cabin_state::stickBone >= 0 && !carBone(cabin_state::stickBone, stick))) { --s.place; return; }
        if (s.place > 1 && len(hub - s.hub) > 0.006) return again();
        const double k = 1.0 / s.place;
        auto mix = [&](V& a, V b) { a = a + (b - a) * k; };
        mix(s.hub, hub); mix(s.right, p[1] - p[0]); mix(s.fwd, p[2] - p[0]); mix(s.up, p[3] - p[0]); mix(s.stick, stick);
        if (s.place == kStill) { wb::probe::g_wheelNudge.store(static_cast<float>(kNudge)); s.nudged = {}; }
        return;
    }
    if (s.place <= kStill + kSettle) return;
    if (moving && std::fabs(len(hub - s.hub) - kNudge) > 0.008) { s.needStill = true; return again(); }
    s.nudged = s.nudged + hub * (1.0 / kNudged);
    if (s.place < kStill + kSettle + kNudged) return;
    wb::probe::g_wheelNudge.store(0);
    s.placed = true;
    s.right = unit(s.right); s.fwd = unit(s.fwd - s.right * dot(s.fwd, s.right)); s.up = cross(s.right, s.fwd);
    const V moved = s.nudged - s.hub;
    const bool seen = std::fabs(len(moved) - kNudge) < 0.008;
    if (seen) {
        s.axis = unit(moved);
        // Turning right is clockwise for the driver: about a line pointing away from them.
        if (dot(s.axis, s.fwd) < 0) {
            auto& l = wb::probe::g_wheelPose;
            s.axis = s.axis * -1.0;
            wb::probe::g_wheelReady.store(false, std::memory_order_release);
            l.ax = -l.ax; l.ay = -l.ay; l.az = -l.az;
            wb::probe::g_wheelReady.store(true, std::memory_order_release);
            cabin_state::wheelSaved = false;
            log(L"Cabin wheel: it was learned turning the wrong way; put right.");
        }
        wb::probe::g_wheelGuessed.store(false);                    // seen for ourselves now
    }
    else {   // not shown in the bone's position: an ordinary column, 22 degrees up
        s.axis = unit(s.fwd * 0.927 - s.up * 0.375);
        log(fmt(L"Driver animation: the column's tilt couldn't be measured (moved %.1f cm of 3); 22 degrees taken.", len(moved) * 100));
    }
    rimFrom(seen ? L"measured" : L"measured, tilt guessed");
    if (s.rimOk && seen && g_carModel && columnStraight(s.axis, s.right))
        iniWrite(L"Learned", placeKey().c_str(), fmt(L"%.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f", s.hub.x, s.hub.y, s.hub.z, s.right.x, s.right.y, s.right.z,
                 s.fwd.x, s.fwd.y, s.fwd.z, s.stick.x, s.stick.y, s.stick.z, s.axis.x, s.axis.y, s.axis.z).c_str(), iniFile().c_str());
}

// How big this car's rim is, from the game's own hands on it: kept per car.
std::wstring rimKey() { return fmt(L"DriverRim2.%016llX", static_cast<unsigned long long>(g_carModel)); }
void rimMeasured() {
    // Both hands must agree: one resting somewhere else says nothing about the rim.
    const bool same = std::fabs(s.handRadius[0] - s.handRadius[1]) < 0.025 && std::fabs(s.handDepth[0] - s.handDepth[1]) < 0.025;
    log(fmt(L"Driver animation: the game's own hands are %.1f / %.1f cm from the wheel's middle, %.1f / %.1f cm toward the driver.",
            s.handRadius[0] * 100, s.handRadius[1] * 100, s.handDepth[0] * 100, s.handDepth[1] * 100));
    // A hand resting in the spokes reads small and behind the wheel (16.4 cm and -3.9
    // in a car once: ours then sat inside the rim). Rims are 34 to 41 cm across.
    const double r = (s.handRadius[0] + s.handRadius[1]) * 50, d = (s.handDepth[0] + s.handDepth[1]) * 50;
    if (!same || r < 17 || r > 20.5 || d < -1.5 || d > 4) { log(L"Driver animation: that isn't a rim: an ordinary one taken (18.5 cm). Hands: rim size and toward you move them."); return; }
    s.rimCm = r; s.depthCm = d;
    if (g_carModel) iniWrite(L"Learned", rimKey().c_str(), fmt(L"%.1f %.1f", s.rimCm, s.depthCm).c_str(), iniFile().c_str());
}
void rimKnown() {
    double r = 0, d = 0;
    const std::wstring t = g_carModel ? iniString(L"Learned", rimKey().c_str(), L"") : std::wstring();
    if (swscanf(t.c_str(), L"%lf %lf", &r, &d) == 2 && r > 13 && r < 24 && std::fabs(d) < 8) { s.rimCm = r; s.depthCm = d; s.seenN = 60; }
}

// A bone's turn in the skeleton's own pose (an open, relaxed hand), if it reads.
void ownPose(int k, Quat& q) {
    float v[4];
    const auto rec = wb::probe::g_limbRec[k].load();
    if (rec && g_link.mem.get(rec, v, sizeof(v)) && std::fabs(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3] - 1) < 0.01) q = wb::cabin::normalized({v[0], v[1], v[2], v[3]});
}

// Keep the pose the animation has right now; from here the limb is ours.
bool freeze(int l, const Limb& now) {
    if (l <= kArmR) {
        if (!s.fingers) return false;
        for (int f = 0; f < 4; ++f) {
            Finger& g = s.finger[l][f];
            g.bones = s.fingerBones;
            for (int j = 0; j < g.bones; ++j) {
                float v[7];
                if (!wb::probe::limbBase(fingerBone(l, f, j), v)) return false;
                g.q[j] = wb::cabin::normalized({v[0], v[1], v[2], v[3]});
                g.at[j] = {v[4], v[5], v[6]};
                ownPose(fingerBone(l, f, j), g.q[j]);
            }
            g.find();
        }
        auto knuckle = [&](int f) { return s.finger[l][f].place(s.finger[l][f].knuckle); };
        s.shape[l] = shapeOf(knuckle(0), knuckle(1), knuckle(3), l == kArmL);
        static bool said[2] = {};
        if (!said[l]) { said[l] = true; log(fmt(L"Driver animation: %ls: knuckles %.1f cm from the wrist, fingers of %d bones, first %d in the palm.", l ? L"right hand" : L"left hand", s.shape[l].size * 100, s.fingerBones, s.finger[l][1].knuckle)); }
        if (!s.shape[l].ok()) { log(fmt(L"Driver animation: the %ls's hand doesn't look like one (%.3f m); hands off.", kNames[l], s.shape[l].size)); s.fingers = false; return false; }
    }
    s.pose[l] = now;
    if (l <= kArmR) {
        if (s.natural[l]) for (int j = 0; j < 3; ++j) s.pose[l].q[j] = s.plain[l][j];
        int along = 0;
        for (int k = 0; k < s.helpers[l]; ++k) along += s.helper[l][k].of == 1 && s.helper[l][k].t > 0.2 && s.helper[l][k].t < 0.95;
        s.pose[l].foreRoll = along >= 2 ? 0.0 : 0.65;               // the forearm's own twist bones spread it
        Finger& t = s.thumb[l];
        t.bones = wb::probe::g_limbRec[kThumbAt + l * 4 + 3].load() ? 4 : 3;
        for (int j = 0; s.thumbs && j < t.bones; ++j) {
            float v[7];
            if (!wb::probe::limbBase(kThumbAt + l * 4 + j, v)) { s.thumbs = false; break; }
            t.q[j] = wb::cabin::normalized({v[0], v[1], v[2], v[3]});
            t.at[j] = {v[4], v[5], v[6]};
            ownPose(kThumbAt + l * 4 + j, t.q[j]);
        }
    }
    s.frozen[l] = true;
    s.roll[l][0] = s.roll[l][1] = 0;
    return true;
}

// Driver sits still: once both hands are on the wheel, the whole body keeps that
// pose, in every view, through crashes too. The game's own again while the phone is
// out, while aiming, and once the driver leaves the seat. The hands and feet of ours
// (tick) go on top of it.
bool g_stillWaits = false;               // no pose yet: ours wait, so the game's own hands are judged
void stillTick(Natives& n, const Entity& veh, const Entity& ped, bool driving) {
    static Entity forPed, forVeh;
    static uint64_t since = 0, partsAt = 0, clearAt = 0;
    static bool failed = false;
    static wb::cam::Vec seat;
    static uint64_t keptModel = 0; static bool seatKnown = false, wasHeld = false;
    auto& body = wb::probe::g_still;
    const uint64_t now = GetTickCount64();
    if (!g_cfg.driverStill || !driving || !veh.valid() || !ped.valid()) { g_stillWaits = false; if (since) { body.clear(); since = 0; forPed = {}; } return; }
    if (!(ped == forPed) || !(veh == forVeh) || !since) { body.clear(); forPed = ped; forVeh = veh; since = now; failed = false; partsAt = 0; seatKnown = wasHeld = false; }
    g_stillWaits = !failed && !body.have();
    // Sitting down first, and the eyes' place is taken from the moving head.
    const bool knownCar = keptModel && keptModel == g_carModel;
    if (failed || now - since < (knownCar ? 700u : 1500u) || (!knownCar && !g_cockpit.headLogged && now - since < 7000)) return;
    if (!partsAt || now - partsAt > 2000) {               // other clothes: other bone lists
        partsAt = now;
        wb::probe::Parts parts; uintptr_t lo, hi; int bones = 0;
        if (!n.has(kGetPedBoneCoords) || !n.has(kGetOffsetGivenWorld) || !cabinWheelHook() || !wb::probe::g_passOn.load() || !skeleton(ped, parts, lo, hi, bones)) {
            failed = true; g_stillWaits = false; body.clear(); log(L"Driver sits still: not possible for this character or game build."); return;
        }
        if (!body.on() || !body.same(parts.at, parts.n, parts.count)) body.begin(parts.at, parts.n, parts.count);
        if (!body.have() && knownCar && body.resume()) log(L"Driver sits still: the pose from before in this kind of car.");
    }
    auto seatNow = [&](wb::cam::Vec& out) {
        uint64_t a, b; wb::cam::Vec w;
        vcells({0, 0, 0}, a, b);
        if (!vecOf(n.run(kGetOffsetInWorld, {ped.a, ped.b, a, b}), w)) return false;
        vcells(w, a, b);
        return vecOf(n.run(kGetOffsetGivenWorld, {veh.a, veh.b, a, b}), out);
    };
    const uint64_t* aim = n.has(kIsAimCamActive) ? n.run(kIsAimCamActive, {}) : nullptr;
    if (g_phoneUp.load() || padDrives() || (aim && (aim[0] & 0xFF))) clearAt = now;
    const bool busy = clearAt && now - clearAt < 700;
    if (!body.have()) {
        if (busy) { body.again(); return; }
        constexpr uint64_t kBonePos = 0xCB97E35A7D305AF1ull;
        V l, r, hub; wb::cam::Vec w;
        const bool hands = bone(n, ped, boneTag("SKEL_L_Hand"), {0, 0, 0}, l) && bone(n, ped, boneTag("SKEL_R_Hand"), {0, 0, 0}, r);
        const bool wheel = hands && cabin_state::wheelBone >= 0 && cabin_state::veh == veh && n.has(kBonePos) &&
                           vecOf(n.run(kBonePos, {veh.a, veh.b, static_cast<uint64_t>(cabin_state::wheelBone)}), w) && inPed(n, ped, w, hub);
        const bool good = wheel && wb::still::handsOnWheel({hub.x, hub.y, hub.z}, {l.x, l.y, l.z}, {r.x, r.y, r.z});
        // A car where they never both hold it (or its wheel isn't known): after 20 s, any quiet moment.
        if (!good && now - since < 20000) { body.again(); return; }
        if (!body.take()) return;
        keptModel = g_carModel;
        log(fmt(L"Driver sits still: held from now on (%ls; hands %.0f and %.0f cm from the wheel's middle).", good ? L"hands on the wheel" : L"the hands were never both on the wheel",
                wheel ? len(l - hub) * 100 : -1.0, wheel ? len(r - hub) * 100 : -1.0));
    }
    // Thrown about in the seat by a crash is still sitting; half a metre away isn't.
    if (!seatKnown) seatKnown = seatNow(seat);
    wb::cam::Vec here;
    const bool seated = !seatKnown || !seatNow(here) || wb::cam::length(here - seat) < 0.50;
    const bool hold = !busy && seated;
    body.hold(hold);
    g_stillWaits = false;
    if (wasHeld && !hold) log(busy ? L"Driver sits still: let go (phone, aiming or a controller)." : fmt(L"Driver sits still: let go, %.0f cm from the seat.", wb::cam::length(here - seat) * 100).c_str());
    wasHeld = hold;
}

void tick(Natives& n, const Entity& veh, const Entity& ped, bool driving) {
    const auto& c = g_cfg;
    driving = driving && !padDrivesLong();         // a controller: the game's own driver
    stillTick(n, veh, ped, driving);
    const bool wanted = !g_stillWaits && (c.driverHands || c.driverStick || c.driverFeet);
    if (!wanted || !driving || !veh.valid() || !ped.valid()) { if (s.since) forget(); return; }
    const uint64_t now = GetTickCount64();
    if (!(ped == s.ped) || !(veh == s.veh)) { forget(); s.ped = ped; s.veh = veh; s.since = now; }
    // Sitting down first: the pose to keep is the settled one.
    if (s.failed || now - s.since < 800 || (!g_cockpit.headLogged && now - s.since < 7000)) return;
    if (!s.resolved) {
        rimKnown();
        s.resolved = cabinWheelHook() && wb::probe::g_passOn.load() && resolve(n, ped);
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
    const bool film = replaylink::rim.load();          // a replay: the wheel, pedals and gears of the drive
    const bool here = (firstPerson() || c.driverStill) && (film || (!g_wheelPaused.load() && g_wheelConnected.load() && !replaylink::on.load())) && !g_hudBlocked.load() && !g_phoneUp.load();
    const bool manual = film ? replaylink::byHand.load() : g_manualActive.load();
    const float gasIn = film ? replaylink::gas.load() : g_padThrottle.load(), brakeIn = film ? replaylink::brake.load() : g_padBrake.load(), clutchIn = film ? 0.0f : g_clutchPct.load();
    const bool race = c.raceHands;                     // both hands always on it, and paddles only
    const double deg = wb::probe::shownDeg();
    const bool arms = c.driverHands || c.driverStick;
    const bool use[kLimbs] = {arms && s.fingers, arms && s.fingers, c.driverFeet, c.driverFeet};
    bool have[kLimbs]{};
    Limb limb[kLimbs], theirs[2];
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
        if (l <= kArmR) theirs[l] = live;
        limb[l] = s.pose[l];
        limb[l].parent = live.parent; limb[l].root = live.root;    // it still hangs from the body as it is now
        have[l] = true;
        // For the log: the size and depth of the rim, from the game's own hands on it.
        if (l <= kArmR && s.rimOk && s.seenN < 60 && s.handN[l] < 40) {
            const auto w = live.world();
            const V grip = w.tip + turn(w.r[2], rimGrip(s.shape[l])) - s.hub;
            const double depth = dot(grip, s.rim.back), round = len(grip - s.rim.back * depth);
            if (round > 0.12 && round < 0.24 && std::fabs(depth) < 0.08) {
                const double k = 1.0 / ++s.handN[l];
                s.handRadius[l] += (round - s.handRadius[l]) * k; s.handDepth[l] += (depth - s.handDepth[l]) * k;
                if (s.handN[0] >= 40 && s.handN[1] >= 40) { s.seenN = 60; rimMeasured(); }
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

    // The body: the middle of how the animation holds it, from the moments before
    // it is ours (a lean or a look about barely counts), then kept there.
    s.bodyW = toward(s.bodyW, here && c.driverHands && (have[kArmL] || have[kArmR]) ? 1 : 0, dt / 0.35);
    for (int i = 0; i < kBodyCount; ++i) {
        float v[7];
        if (!wb::probe::g_limbRec[kBodyAt + i].load() || !wb::probe::limbBase(kBodyAt + i, v)) continue;
        const Quat now1 = wb::cabin::normalized({v[0], v[1], v[2], v[3]});
        if (s.bodyW <= 0 || s.bodyN[i] < 20) { s.bodyN[i] = std::min(s.bodyN[i] + 1, 300); s.body[i] = s.bodyN[i] == 1 ? now1 : blend(s.body[i], now1, 1.0 / s.bodyN[i]); }
        if (s.bodyW > 0) show(kBodyAt + i, s.body[i], ease(s.bodyW));
    }

    // The gear stick: from the clutch going down, or a gear change, to just after.
    int gear = g_heldGearNo.load();
    if (gear == -2) gear = g_gearShown.load();
    if (film && replaylink::gear.load() >= 0) gear = replaylink::gear.load();
    if (gear != s.gear) { if (s.gear != -99) s.gearAt = now; s.gear = gear; }
    const bool placed = s.placed;
    const bool shifting = c.driverStick && s.haveStick && placed && manual && here && !race &&
                          (now - s.gearAt < 450 || clutchIn > 50.0f);
    if (placed && have[kArmL] && have[kArmR])
        s.stickArm = std::fabs(dot(limb[kArmL].root - s.stick, s.right)) < std::fabs(dot(limb[kArmR].root - s.stick, s.right)) ? kArmL : kArmR;
    s.onStick = toward(s.onStick, shifting ? 1 : 0, dt / 0.16);
    s.paddles.step(gear, c.driverStick && placed && (race || !s.haveStick) && manual && here, dt);

    const bool busy[2] = {s.stickArm == kArmL && s.onStick > 0, s.stickArm == kArmR && s.onStick > 0};
    const Hand::State was[2] = {s.grip.hand[0].state, s.grip.hand[1].state};
    if (here && s.rimOk && race) s.grip.fixed(deg, dt);
    else if (here && s.rimOk) s.grip.step(deg, c.handLetGo, dt, busy); else s.grip.reset();
    s.rim.radius = (s.rimCm + c.rimSize) / 100.0;
    s.rim.hub = s.hub + s.rim.back * ((s.depthCm + c.rimDepth) / 100.0);
    const double ahead = std::clamp(s.grip.rate * dt * 0.7, -25.0, 25.0);     // the wheel turns on until this is seen
    for (int i = 0; i < 2; ++i) {
        s.lets += was[i] == Hand::kHold && s.grip.hand[i].state != Hand::kHold;
        const bool stickHand = s.stickArm == i && s.onStick > 0;
        s.w[i] = toward(s.w[i], here && have[i] && s.rimOk && (c.driverHands || stickHand) ? 1 : 0, dt / 0.25);
        if (!have[i] || !s.rimOk) s.w[i] = 0;
        if (s.w[i] <= 0) continue;
        const Hand& h = s.grip.hand[i];
        const V hang = s.right * (i == kArmL ? -0.45 : 0.45) - s.fwd * 0.05 - s.up * 0.55;
        V at, touch; Quat facing, q[3];
        holdRim(s.rim, s.shape[i], race ? std::clamp(h.angle + ahead, -140.0, 140.0) : h.angle + (h.state == Hand::kHold ? ahead : 0), h.lift, at, facing, &touch);
        const V tube = cross(s.rim.axis, touch - s.rim.hub);
        armTo(limb[i], s.shape[i], touch, rimGrip(s.shape[i]), facing, hang, q, &s.roll[i][0], &tube);
        const double k = stickHand ? ease(s.onStick) : 0;
        if (k > 0) {
            const V tilt = s.fwd * (0.13 * std::sin(wb::probe::g_stickForward.load() * 0.01745)) + s.right * (0.13 * std::sin(wb::probe::g_stickRight.load() * 0.01745));
            Quat q2[3];
            const V knob = s.stick + s.up * 0.12 + tilt;
            holdKnob(s.shape[i], knob, s.fwd, s.right, s.up, at, facing);
            armTo(limb[i], s.shape[i], knob, s.shape[i].dir * (s.shape[i].size * 0.80) + s.shape[i].palm * 0.035, facing, hang, q2, &s.roll[i][1]);
            for (int j = 0; j < 3; ++j) q[j] = blend(q[j], q2[j], k);
        }
        const double by = ease(s.w[i]);
        Quat turned[4];
        if (s.thumbs) {
            s.thumb[i].over(s.shape[i], std::max(h.open, 0.6 * k), turned);
            for (int j = 0; j < s.thumb[i].bones; ++j) show(kThumbAt + i * 4 + j, turned[j], by);
        }
        for (int j = 0; j < 3; ++j) show(i * 3 + j, q[j], by);
        for (int f = 0; f < 4; ++f) {
            const Finger& g = s.finger[i][f];
            double bend[3];
            fingerBends(f, std::max(h.open, s.paddles.out(i, f)), k, bend);
            g.curl(s.shape[i], bend, turned);
            for (int j = 0; j < g.bones; ++j) show(fingerBone(i, f, j), turned[j], by);
        }
        // The small bones go with the arm as it is now: each one's turn against the arm
        // bone, then against what it hangs from.
        const Limb& arm = limb[i];
        Quat full[kHelpers];
        for (int j = 0; j < s.helpers[i]; ++j) {
            const auto& x = s.helper[i][j];
            full[j] = x.of == 0 ? upperHelper(x.rest, x.t, q[0], arm.q[0], arm.lower) : foreHelper(x.rest, x.t, q[2], arm.q[2], arm.end);
            show(kHelperAt + i * kHelpers + j, x.parent < 0 ? full[j] : wb::cabin::normalized(wb::cabin::mul(wb::cabin::conj(full[x.parent]), full[j])), by);
        }
    }
    // What is worn: on the bone of ours it is worn on (the last small bone before the
    // wrist, or the forearm itself), as it sits on the game's own arm.
    // The root as the game names it: whichever fits is kept.
    static const int kRoots[4] = {0, boneTag("SKEL_ROOT"), boneTag("SKEL_Pelvis"), boneTag("SKEL_PelvisRoot")};
    Spot root;
    bool haveRoot = s.things > 0 && bone(n, ped, kRoots[s.rootTag], {0, 0, 0}, root.at) && boneTurn(n, ped, kRoots[s.rootTag], root.q);
    for (int j = 0; j < s.things; ++j) {
        auto& x = s.thing[j];
        const int i = x.arm;
        bool shown = false;
        if (have[i] && wb::probe::g_wornSeen[j].load(std::memory_order_acquire)) {
            float v[7], b[7];
            for (int k = 0; k < 7; ++k) v[k] = wb::probe::g_wornBase[j][k].load(std::memory_order_relaxed);
            const Spot now1{wb::cabin::normalized({v[0], v[1], v[2], v[3]}), {v[4], v[5], v[6]}};
            if (!x.checked) {          // which frame is its place told in? Checked against the game's answer
                wb::cam::Vec w; V at;
                if (!wb::probe::g_wornOn[j].load() && vecOf(n.run(0xCB97E35A7D305AF1ull, {ped.a, ped.b, static_cast<uint64_t>(x.bone)}), w) && inPed(n, ped, w, at)) {
                    // Told from the body itself, or from its root bone, which can be turned.
                    for (int k = 0; k < 4 && len(at - now1.at) > 0.04; ++k) {
                        Spot other;
                        if (bone(n, ped, kRoots[k], {0, 0, 0}, other.at) && boneTurn(n, ped, kRoots[k], other.q) &&
                            (!haveRoot || len(at - wb::driver::on(other, now1).at) < len(at - wb::driver::on(root, now1).at))) { root = other; haveRoot = true; s.rootTag = k; }
                    }
                    const V byRoot = wb::driver::on(root, now1).at;
                    const double plain = len(at - now1.at), turned = haveRoot ? len(at - byRoot) : 9;
                    x.good = std::min(plain, turned) < 0.04; x.rooted = turned < plain;
                    x.checked = x.good || ++x.asked > 60;
                    if (x.checked) log(fmt(L"Driver animation: worn thing %d: the pose says %.2f %.2f %.2f (from root %d, at %.2f %.2f %.2f, turned %.2f %.2f %.2f %.2f: %.2f %.2f %.2f), the game %.2f %.2f %.2f%ls.", x.bone, now1.at.x, now1.at.y, now1.at.z,
                            s.rootTag, root.at.x, root.at.y, root.at.z, root.q.x, root.q.y, root.q.z, root.q.w, byRoot.x, byRoot.y, byRoot.z, at.x, at.y, at.z, x.good ? L": on our wrist from now on" : L": another frame, left alone"));
                }
            }
            int on1 = -1; double far1 = 0.5;
            for (int k = 0; k < s.helpers[i]; ++k) {
                const auto& y = s.helper[i][k];
                if (y.of == 1 && y.parent < 0 && y.t > far1 && y.t < 0.95) { far1 = y.t; on1 = k; }
            }
            const int slot = on1 < 0 ? -1 : kHelperAt + i * kHelpers + on1;
            const bool helped = slot >= 0 && wb::probe::limbBase(slot, b);
            const Spot small = helped ? Spot{wb::cabin::normalized({b[0], b[1], b[2], b[3]}), {b[4], b[5], b[6]}} : Spot{};
            if (x.good && (!x.rooted || haveRoot)) {
                const auto g = theirs[i].world();
                x.worn.see(wb::driver::on({g.r[1], g.mid}, small), x.rooted ? wb::driver::on(root, now1) : now1);
                if (x.worn.ok() && s.w[i] > 0) {
                    Limb mine = limb[i];
                    for (int k = 0; k < 3; ++k) if (on[i * 3 + k]) mine.q[k] = out[i * 3 + k];
                    const auto m = mine.world();
                    const Spot here1 = wb::driver::on({m.r[1], m.mid}, {helped && on[slot] ? out[slot] : small.q, small.at});
                    Spot to = wb::driver::on(here1, x.worn.local);
                    if (x.rooted) to = wb::driver::off(root, to);
                    const float p[7] = {float(to.q.x), float(to.q.y), float(to.q.z), float(to.q.w), float(to.at.x), float(to.at.y), float(to.at.z)};
                    for (int k = 0; k < 7; ++k) wb::probe::g_wornPose[j][k].store(p[k], std::memory_order_relaxed);
                    shown = true;
                }
            }
        }
        wb::probe::g_wornOn[j].store(shown, std::memory_order_release);
    }

    // The feet.
    s.feet.step(here ? gasIn : 0, here ? brakeIn : 0, here ? clutchIn / 100.0 : 0, dt);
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
    s.ownFor = s.w[kArmL] >= 1 && s.grip.hand[0].state == Hand::kHold ? s.ownFor + dt : 0;
    if (!s.compared && s.ownFor > 1.5) compareLeft(n, ped);
    if (now - s.logAt > 10000) {
        s.logAt = now;
        log(fmt(L"Driver animation: first person %d, wheel %.0f deg; hands %.0f / %.0f deg round, let go %d times; stick %.0f%%; pedals %.0f / %.0f / %.0f%%; ours: %.0f %.0f %.0f %.0f%%.",
                int(here), deg, s.grip.hand[0].angle, s.grip.hand[1].angle, s.lets, s.onStick * 100,
                double(gasIn) * 100, double(brakeIn) * 100, double(clutchIn), s.w[0] * 100, s.w[1] * 100, s.w[2] * 100, s.w[3] * 100));
    }
}
}  // namespace driverpose
