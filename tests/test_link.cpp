// Tests for src/WheelLink.h on a fake address space with holes.
#include "WheelLink.h"
#include <cstdio>
#include <map>

using namespace wb::link;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

// Pages of 4 KiB at fixed addresses; anything else is unreadable.
struct FakeMem {
    std::map<uint64_t, std::vector<uint8_t>> pages;
    void map(uint64_t at, size_t n) {
        for (uint64_t p = at & ~4095ull; p < at + n; p += 4096) pages.emplace(p, std::vector<uint8_t>(4096, 0));
    }
    uint8_t* at(uint64_t a) {
        auto it = pages.find(a & ~4095ull);
        return it == pages.end() ? nullptr : it->second.data() + (a & 4095);
    }
    template <class T> void put(uint64_t a, const T& v) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
        for (size_t i = 0; i < sizeof(T); ++i)
            if (uint8_t* d = at(a + i)) *d = p[i];      // bytes in a hole are lost
    }
    static bool read(uint64_t a, void* out, size_t n, void* ctx) {
        auto* m = static_cast<FakeMem*>(ctx);
        for (size_t i = 0; i < n; ++i) {
            uint8_t* b = m->at(a + i);
            if (!b) return false;
            static_cast<uint8_t*>(out)[i] = *b;
        }
        return true;
    }
    Mem mem() { Mem m; m.read = &FakeMem::read; m.ctx = this; return m; }
};

static bool has(const std::vector<int>& v, int x) {
    for (int y : v) if (y == x) return true;
    return false;
}

int main() {
    FakeMem fm;
    const uint64_t owner = 0x7FF6'1234'0E30ull;  // not page aligned, 16-aligned
    const uint64_t gearbox = 0x2A4B'0000'1F40ull;
    fm.map(owner - 0x3000, 0x6000);             // owner -0x3000 .. +0x3000 readable
    // A hole: the page containing owner-0x2000 is unreadable.
    fm.pages.erase((owner - 0x2000) & ~4095ull);
    fm.put(owner + 0x2A8, gearbox);
    fm.put(owner - 0x1E8, gearbox);
    fm.put(owner - 0x2008, gearbox);            // in the hole: not found
    fm.put(owner + 0x2B4, gearbox);             // not 8-aligned: not found
    Mem m = fm.mem();

    std::vector<int> hits;
    findQword(m, owner, 0x4000, gearbox, hits);
    CHECK(hits.size() == 2);
    CHECK(has(hits, 0x2A8) && has(hits, -0x1E8));

    // A register value that is not 8-aligned still finds the aligned slots.
    hits.clear();
    findQword(m, owner + 4, 0x4000, gearbox, hits);
    CHECK(hits.size() == 2 && has(hits, 0x2A4) && has(hits, -0x1EC));

    // Position: one triple across a page boundary, one exact, one too far off.
    const float pos[3] = {-812.25f, 1534.5f, 18.75f};
    const uint64_t pageEnd = ((owner + 0x2000) & ~4095ull);
    const uint64_t across = pageEnd - 4;        // x on one page, y and z on the next
    fm.put(across, pos);
    const float near[3] = {pos[0] + 0.01f, pos[1] - 0.01f, pos[2]};
    fm.put(owner + 0x90, near);
    const float off[3] = {pos[0] + 0.5f, pos[1], pos[2]};
    fm.put(owner + 0xC0, off);
    hits.clear();
    findPos(m, owner, -0x3000, 0x3000, pos, 0.02f, hits);
    CHECK(has(hits, 0x90));
    CHECK(has(hits, static_cast<int>(across - owner)));
    CHECK(!has(hits, 0xC0));
    CHECK(hits.size() == 2);

    // From a base that is not 4-aligned: same absolute places.
    hits.clear();
    findPos(m, owner + 2, -0x3000, 0x3000, pos, 0.02f, hits);
    CHECK(hits.size() == 2 && has(hits, 0x90 - 2));

    // Paths: depth 0 and depth 1 (a pointer in the owner to an object holding the position).
    const uint64_t entity = 0x1D00'0000'0000ull;
    fm.map(entity, 0x1000);
    const float epos[3] = {100.0f, -2000.0f, 31.5f};
    fm.put(entity + 0x90, epos);
    fm.put(owner + 0x10, entity);
    uint64_t regs[8] = {0, 0, owner, 0, 0, 0, 0x42, 0};
    float got[3];
    PosPath p0{2, 0, 0x90, 0};
    CHECK(evalPath(m, regs, p0, got) && dist3(got, near) < 1e-6f);
    PosPath p1{2, 1, 0x10, 0x90};
    CHECK(evalPath(m, regs, p1, got) && dist3(got, epos) < 1e-6f);
    PosPath bad{6, 0, 0, 0};                    // register holds no pointer
    CHECK(!evalPath(m, regs, bad, got));
    PosPath hole{2, 0, -0x2008, 0};             // unreadable
    CHECK(!evalPath(m, regs, hole, got));
    PosPath zero{2, 0, 0x400, 0};               // zeros: not a position
    CHECK(!evalPath(m, regs, zero, got));

    // Text forms.
    CHECK(pathText(p0) == L"rsi+0x90");
    CHECK(pathText(p1) == L"[rsi+0x10]+0x90");
    PosPath neg{6, 1, -0x10, 0x2A8};
    CHECK(pathText(neg) == L"[r14-0x10]+0x2A8");
    PosPath back;
    CHECK(parsePath(pathText(p0), back) && back == p0);
    CHECK(parsePath(pathText(p1), back) && back == p1);
    CHECK(parsePath(pathText(neg), back) && back == neg);
    CHECK(parsePath(L"r15+0x2a8", back) && back.reg == 7 && back.a == 0x2A8 && back.depth == 0);
    CHECK(!parsePath(L"", back));
    CHECK(!parsePath(L"rax+0x10", back));
    CHECK(!parsePath(L"rbx+10", back));
    CHECK(!parsePath(L"[rbx+0x10]", back));
    CHECK(!parsePath(L"rbx+0x10 ", back));
    int reg = -1, offv = 0;
    CHECK(parseOwner(regOff(6, 0x2A8), reg, offv) && reg == 6 && offv == 0x2A8);
    CHECK(parseOwner(L"rbx-0x1E8", reg, offv) && reg == 0 && offv == -0x1E8);
    CHECK(!parseOwner(L"[rbx+0x8]+0x0", reg, offv));
    CHECK(plausiblePtr(owner) && !plausiblePtr(0x42) && !plausiblePtr(0xFFFF'8000'0000'0000ull));

    if (failures == 0) std::puts("link tests passed");
    return failures ? 1 : 0;
}
