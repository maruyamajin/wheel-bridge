#ifdef NDEBUG
#undef NDEBUG
#endif
// The vehicle part tables and the recorder on a made-up memory.
#include "VehicleParts.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
using namespace wb;
using namespace wb::parts;

// A memory of pages: reads fail across anything not there.
static std::map<uint64_t, std::vector<uint8_t>> pages;
static void write(uint64_t at, const void* p, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        auto& page = pages[(at + i) & ~4095ull];
        if (page.empty()) page.resize(4096);
        page[(at + i) & 4095] = static_cast<const uint8_t*>(p)[i];
    }
}
template <class T> static void put(uint64_t at, T v) { write(at, &v, sizeof v); }
static bool readMem(uint64_t at, void* out, size_t n, void*) {
    for (size_t i = 0; i < n; ++i) {
        const auto it = pages.find((at + i) & ~4095ull);
        if (it == pages.end()) return false;
        static_cast<uint8_t*>(out)[i] = it->second[(at + i) & 4095];
    }
    return true;
}
static const link::Mem mem{&readMem, nullptr};

int main() {
    // The getter's code as in the game, its three globals near it.
    const uint64_t code = 0x140001000ull, gKinds = 0x140009000ull, gIndex = 0x140009100ull, gPools = 0x140009200ull;
    const uint64_t index = 0x200000000ull, pools = 0x210000000ull;
    constexpr uint32_t kKinds = 0x40;
    uint8_t c[71] = {0x89,0xC8,0x25,0,0,0x3E,0,0x3D,0,0,4,0,0x75,0x3A,0x81,0xE1,0xFF,0xFF,1,0,0x0F,0xAF,0x0D,0,0,0,0,0x48,0x8B,5,0,0,0,0,
                     0x83,0xC1,0x10,0x0F,0xB7,4,0x48,0x48,0x3D,0xFF,0xFF,0,0,0x74,0x17,0x48,0x8B,0x0D,0,0,0,0,0x48,0x0F,0xAF,0x81,8,1,0,0,0x48,3,0x81,0,1,0,0};
    auto disp = [&](int at, int next, uint64_t target) { const int32_t d = static_cast<int32_t>(target - (code + next)); std::memcpy(c + at, &d, 4); };
    disp(23, 27, gKinds); disp(30, 34, gIndex); disp(52, 56, gPools);
    write(code, c, sizeof c);
    put<uint32_t>(gKinds, kKinds); put<uint64_t>(gIndex, index); put<uint64_t>(gPools, pools);
    Tables t;
    assert(readTables(mem, code, t) && t.kinds == kKinds && t.index == index && t.pools == pools);
    // The pattern is the code it reads.
    {
        size_t n = 0; const char* p = kGetterPattern;
        while (*p) { if (*p == ' ') { ++p; continue; } if (*p == '?') { ++n; ++p; continue; }
            unsigned b; assert(std::sscanf(p, "%2x", &b) == 1); if (n < sizeof c) assert(b == c[n]); ++n; p += 2; }
        assert(n == 75);
    }
    // Three vehicles; kind 0x10 slots 5, 7, 9; the middle one has the lot but kind 3.
    for (uint32_t k = 0; k < kKinds; ++k) { put<uint64_t>(pools + 16 * k, 0x300000000ull + 0x1000000ull * k); put<uint64_t>(pools + 16 * k + 8, 0x100 + 0x10 * k); }
    for (int r = 0; r < 600; ++r) for (uint32_t k = 0; k < kKinds; ++k) put<uint16_t>(index + 2 * (kKinds * r + k), 0xFFFF);
    auto slot = [&](int row, int kind, uint16_t s) { put<uint16_t>(index + 2ull * (kKinds * row + kind), s); };
    slot(1, kTransmission, 5); slot(300, kTransmission, 7); slot(41, kTransmission, 9);
    for (uint32_t k = 0; k < kKinds; ++k) if (k != 3 && k != kTransmission) slot(300, static_cast<int>(k), static_cast<uint16_t>(20 + k));
    const uint64_t trans = 0x310000000ull + 7 * 0x200;
    assert(rowOf(mem, t, kTransmission, trans) == 300);
    assert(rowOf(mem, t, kTransmission, trans + 8) == -1);                        // not the start of one
    assert(rowOf(mem, t, kTransmission, 0x310000000ull + 11 * 0x200) == -1);      // nobody's
    assert(rowOf(mem, t, kTransmission, 0x100000000ull) == -1 && rowOf(mem, t, 0x99, trans) == -1);
    slot(2, kTransmission, 7); assert(rowOf(mem, t, kTransmission, trans) == -2); // two claim it: not trusted
    assert((rowsOf(mem, t, kTransmission, trans) == std::vector<int>{2, 300}));
    slot(2, kTransmission, 0xFFFF);
    const auto v = all(mem, t, 300);
    assert(v.size() == kKinds && !v[3].ok() && v[kTransmission].at == trans && v[kTransmission].size == 0x200);
    assert(v[kDrive].at == 0x312000000ull + (20 + kDrive) * (0x100 + 0x10 * kDrive) && v[kDrive].size == 0x100 + 0x10 * kDrive);
    for (const Part& p : all(mem, t, -1)) assert(!p.ok());
    // Another build's code, or globals that are not tables: refused.
    Tables u; put<uint32_t>(gKinds, 3); assert(!readTables(mem, code, u)); put<uint32_t>(gKinds, kKinds);
    put<uint64_t>(gPools, 12); assert(!readTables(mem, code, u)); put<uint64_t>(gPools, pools);
    assert(!readTables(mem, 0x999000, u) && !readTables(mem, 0, u) && u.kinds == 0);

    // joaat: the two driver inputs ViceHook names.
    assert(joaat("throttle") == 0xEA0151DCu && joaat("Brake") == 0x0E83633Cu);

    // The recorder: only what changed, and it reads back exactly.
    const uint64_t a = 0x500000FF0ull, b = 0x600000000ull;                         // a crosses a page
    for (int i = 0; i < 16; ++i) put<uint32_t>(a + 4 * i, 100 + i);
    for (int i = 0; i < 8; ++i) put<uint32_t>(b + 4 * i, i == 3 ? 7 : 0);
    Recorder r; r.start(); r.setBlocks({{1, 5, a, 64}, {2, -1, b, 32}, {3, 0, 0x700000000ull, 16}});   // the last can't be read
    r.note(5, "begin");
    r.sample(mem, 10, {1.5f, -2.0f});
    const size_t first = r.out.size();
    r.sample(mem, 20, {1.5f, -2.0f});
    assert(r.out.size() - first == 4 + 4 + 4 + 8 + 4);                              // nothing changed: no words
    put<uint32_t>(a + 60, 999); put<uint32_t>(b, 1);
    r.sample(mem, 30, {});
    // Read back.
    size_t at = 0; auto u32 = [&] { uint32_t x; std::memcpy(&x, &r.out[at], 4); at += 4; return x; };
    assert(!std::memcmp(&r.out[0], "WBPR", 4)); at = 4; assert(u32() == 1);
    assert(!std::memcmp(&r.out[at], "BLKS", 4)); at += 4; assert(u32() == 3);
    size_t words = 0;
    for (int i = 0; i < 3; ++i) { const uint32_t what = u32(), id = u32(); at += 8; words += u32() / 4; assert(what == uint32_t(i + 1)); if (i == 1) assert(int32_t(id) == -1); }
    assert(words == 28);
    assert(!std::memcmp(&r.out[at], "NOTE", 4)); at += 4; assert(u32() == 5 && u32() == 5); at += 5;
    std::vector<uint32_t> now(words, 0);
    int counts[3]; const uint32_t times[3] = {10, 20, 30}, signals[3] = {2, 2, 0};
    for (int s = 0; s < 3; ++s) {
        assert(!std::memcmp(&r.out[at], "SMPL", 4)); at += 4; assert(u32() == times[s]); const uint32_t n = u32(); assert(n == signals[s]); at += 4 * n;
        counts[s] = static_cast<int>(u32());
        for (int k = 0; k < counts[s]; ++k) { const uint32_t w = u32(), v32 = u32(); assert(w < words); now[w] = v32; }
    }
    assert(at == r.out.size() && counts[0] == 17 && counts[1] == 0 && counts[2] == 2);
    for (int i = 0; i < 15; ++i) assert(now[i] == uint32_t(100 + i));
    assert(now[15] == 999 && now[16] == 1 && now[19] == 7 && now[24] == 0);
    {   // The input test's verdicts, with the three it got wrong on 23 December: only the steering moved.
        using P = Input;
        assert(inputFor("INPUT_VEH_HANDBRAKE") == P::Handbrake && inputFor("hand_brake") == P::Handbrake && inputFor("INPUT_VEH_BRAKE") == P::Brake &&
               inputFor("brake") == P::Brake && inputFor("INPUT_VEH_MOVE_LR") == P::Steer && inputFor("steering") == P::Steer && inputFor("horn") == P::None);
        for (double st : {0.09, -0.23, 0.24}) assert(judgeInput(P::Handbrake, {st, 0, 0, 0, -0.01}, {0, 0, 0, 0, 0}) == -1);
        assert(judgeInput(P::Handbrake, {0.21, 0, 1, 0, 0}, {0, 0, 0, 0, 0}) == 1);          // pulled while the driver steers
        assert(judgeInput(P::Handbrake, {0, 0, 1, 0, 0}, {0, 0, 1, 0, 0}) == -1);            // and never let go: not ours
        assert(judgeInput(P::Steer, {0.54, 0, 0, 0, 0}, {0, 0, 0, 0, 0}) == 1 && judgeInput(P::Steer, {-0.5, 0, 0, 0, 0}, {0, 0, 0, 0, 0}) == 0);
        assert(judgeInput(P::Steer, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}) == 0 && judgeInput(P::None, {0.3, 0, 0, 0, 0}, {0, 0, 0, 0, 0}) == -1);
    }
    std::puts("vehicle_parts ok");
}
