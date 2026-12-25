// The game's own first person, for our First person view. Its light is right at any
// speed: over a script's camera the game brightens the dark cabin more the faster
// the car goes (measured in recordings, 2026-12-26).
//
// How, from VODKA (GPL-3.0, NOTICE.md: crates/larp-hle/src/firstperson.rs, its F7):
// the game keeps a view mode, and its camera selector takes the first-person camera
// when that is 2. The places are for game build 1.0.2.1 and are only used when three
// other known places of that build hold what they should.
namespace gamefp {
constexpr uintptr_t kPosePass = 0x4DA5740, kViewState = 0x5073C20, kViewVtable = 0x65B7D70, kModeAt = 0x98;
constexpr uint32_t kFirstPerson = 2;
int g_state = 0;                 // 0 not looked, 1 usable, 2 not in this game
uintptr_t g_base = 0;
bool g_held = false, g_failed = false, g_seen = false;
uint32_t g_saved = 0;
uint64_t g_since = 0;
Entity g_for;

bool usable() {
    if (g_state) return g_state == 1;
    g_state = 2;
    auto gameFn = proc<void* (*)(const char*)>(GetModuleHandleW(L"ViceHook.dll"), "gameFn");
    void* const ref = gameFn ? gameFn("entity.ref") : nullptr;
    int count = 0;
    uint8_t* const body = ref ? wb::probe::findOnce(ref, kPosePattern, &count) : nullptr;
    if (!body || count != 1) { log(L"First person: the game's own camera can't be asked for here; Wheel Bridge's is used."); return false; }
    const uintptr_t base = reinterpret_cast<uintptr_t>(body - 19) - kPosePass;
    auto bytes = [&](uintptr_t at, std::initializer_list<uint8_t> want) {
        const auto* p = reinterpret_cast<const uint8_t*>(base + at);
        return wb::probe::readable(p, want.size()) && std::equal(want.begin(), want.end(), p);
    };
    const bool turn = bytes(0x8752D4, {0x0F, 0x87, 0x26, 0x03, 0, 0}) || bytes(0x8752D4, {0x90, 0x90, 0x90, 0x90, 0x90, 0x90});
    const bool sound = bytes(0x5267747, {0x0F, 0x84, 0xAE, 0x05, 0, 0}) || bytes(0x5267747, {0x0F, 0x84, 0x32, 0x05, 0, 0});
    const bool rain = bytes(0x3E8FC40, {0x56, 0x48, 0x83, 0xEC, 0x20}) || bytes(0x3E95141, {0x41, 0xB0, 0x01}) || bytes(0x3E95141, {0x41, 0x88, 0xD8});
    if (!turn || !sound || !rain || !wb::probe::readable(reinterpret_cast<const void*>(base + kViewState), 16) ||
        !wb::probe::readable(reinterpret_cast<const void*>(base + kViewVtable), 8)) {
        log(fmt(L"First person: this game build isn't the one known (%d %d %d); Wheel Bridge's camera is used.", int(turn), int(sound), int(rain)));
        return false;
    }
    g_base = base;
    g_state = 1;
    return true;
}
uint32_t* mode() {
    if (!usable()) return nullptr;
    const uintptr_t state = reinterpret_cast<uintptr_t (*)()>(g_base + kViewState)();
    uint64_t vt = 0; uint32_t now = 99;
    if (!state || !g_link.mem.get(state, &vt, 8) || vt != g_base + kViewVtable || !g_link.mem.get(state + kModeAt, &now, 4) || now > 8) return nullptr;
    return reinterpret_cast<uint32_t*>(state + kModeAt);
}
bool on() { return g_held && !g_failed; }
void release() {
    g_since = 0;
    if (!g_held) return;
    g_held = false;
    if (uint32_t* m = mode()) if (*m == kFirstPerson) *m = g_saved;
}
// Ask for it, each tick. False: not here, use our own camera. `waiting`: it can't be
// judged now (the phone, aiming, the eyes' place not known yet).
bool hold(const Entity& veh, bool seen, bool waiting) {
    if (!(veh == g_for)) { g_for = veh; g_failed = g_seen = false; g_since = 0; }
    if (g_failed) return false;
    uint32_t* const m = mode();
    if (!m) { if (g_held) { g_held = false; g_failed = true; } return false; }
    if (*m != kFirstPerson) {
        if (!g_held) { g_saved = *m; log(fmt(L"First person: the game's own camera (its view was %u).", *m)); }
        *m = kFirstPerson;
    } else if (!g_held) g_saved = 0;
    g_held = true;
    const uint64_t now = GetTickCount64();
    if (seen) g_seen = true;
    if (waiting || !g_since) g_since = now;
    if (!g_seen && now - g_since > 3000) {
        log(L"First person: the game didn't go to its own camera in this car; Wheel Bridge's is used.");
        release();
        g_failed = true;
        return false;
    }
    return true;
}
}  // namespace gamefp
