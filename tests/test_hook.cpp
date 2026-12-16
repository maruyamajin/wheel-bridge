// Runs the entry thunk and after-stub from WheelHook.h on a stand-in function
// with the game function's prologue, on Linux x86-64 (ms_abi for Windows x64).
#include "WheelHook.h"
#include <sys/mman.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define MSABI __attribute__((ms_abi))
extern "C" char fake_update[], fake_update_end[];
using namespace wb::hook;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static uint64_t g_stub = 0;
static thread_local uint64_t t_ret = 0;
static thread_local uint8_t* t_gb = nullptr;
static int g_before = 0, g_after = 0;
static float g_seenThrottle = 0, g_seenEngine = 0, g_seenTop = 0;

extern "C" MSABI void before(Regs* r) {
    ++g_before;
    uint8_t* gb = reinterpret_cast<uint8_t*>(r->rcx);
    g_seenThrottle = savedXmm(r, 1);
    g_seenTop = savedXmm(r, 3);
    std::memcpy(&g_seenEngine, stackArg(r, 4), 4);
    int32_t three = 3;
    std::memcpy(gb + 0xd8, &three, 4);
    std::memcpy(gb + 0xdc, &three, 4);
    t_gb = gb;
    t_ret = r->ret;
    r->ret = g_stub;
}

extern "C" MSABI uint64_t after() {
    ++g_after;
    int32_t hi = 6, lo = 0;
    std::memcpy(t_gb + 0xd8, &hi, 4);
    std::memcpy(t_gb + 0xdc, &lo, 4);
    return t_ret;
}

using FnF = MSABI float (*)(void*, float, float, float, float);
using FnU = MSABI uint64_t (*)(void*, float, float, float, float);

int main() {
    const size_t size = fake_update_end - fake_update;
    auto* mem = static_cast<uint8_t*>(mmap(nullptr, 4 * 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                                           MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
    CHECK(mem != MAP_FAILED);
    uint8_t* fn = mem;                       // the function
    uint8_t* block = mem + 4096;             // hook block
    uint8_t* stub = mem + 2 * 4096;          // after-stub
    std::memcpy(fn, fake_update, size);
    const uint8_t prologue[8] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54};
    CHECK(std::memcmp(fn, prologue, 8) == 0);

    uint8_t gb[0x200] = {};
    int32_t hi = 6, lo = 0;
    std::memcpy(gb + 0xd8, &hi, 4);
    std::memcpy(gb + 0xdc, &lo, 4);

    // Unhooked call for reference.
    float r0 = reinterpret_cast<FnF>(fn)(gb, 0.25f, 78.5f, 628.3f, 400.0f);
    CHECK(r0 == 0.5f);

    // Build and install.
    const uint64_t magic = kBlockMagic, routine = reinterpret_cast<uint64_t>(&before);
    std::memcpy(block, &magic, 8);
    std::memcpy(block + kBlockRoutineOffset, &routine, 8);
    auto thunk = entryThunk(reinterpret_cast<uint64_t>(block), prologue, 8, reinterpret_cast<uint64_t>(fn) + 8);
    std::memcpy(block + kBlockCodeOffset, thunk.data(), thunk.size());
    auto st = afterStub(reinterpret_cast<uint64_t>(&after));
    std::memcpy(stub, st.data(), st.size());
    g_stub = reinterpret_cast<uint64_t>(stub);
    uint8_t jump[8];
    CHECK(entryJump(reinterpret_cast<uint64_t>(fn), reinterpret_cast<uint64_t>(block + kBlockCodeOffset), jump));
    std::memcpy(fn, jump, 8);
    CHECK(jumpTarget(reinterpret_cast<uint64_t>(fn), fn) == reinterpret_cast<uint64_t>(block + kBlockCodeOffset));

    // Hooked calls: float return (xmm0) and integer return (rax).
    for (int i = 0; i < 3; ++i) {
        float r1 = reinterpret_cast<FnF>(fn)(gb, 0.25f, 78.5f, 628.3f, 400.0f);
        CHECK(r1 == 0.5f);
    }
    uint64_t r2 = reinterpret_cast<FnU>(fn)(gb, 0.75f, 78.5f, 628.3f, 512.0f);
    CHECK(r2 == 0x123456789ABCDEF0ull);

    int32_t sawHi, sawLo, nowHi, nowLo;
    std::memcpy(&sawHi, gb + 0x100, 4); std::memcpy(&sawLo, gb + 0x104, 4);
    std::memcpy(&nowHi, gb + 0xd8, 4); std::memcpy(&nowLo, gb + 0xdc, 4);
    float fnThrottle, fnTop, fnEngine;
    std::memcpy(&fnThrottle, gb + 0x108, 4); std::memcpy(&fnTop, gb + 0x10c, 4); std::memcpy(&fnEngine, gb + 0x110, 4);
    CHECK(g_before == 4 && g_after == 4);
    CHECK(sawHi == 3 && sawLo == 3);           // the function ran with our limits
    CHECK(nowHi == 6 && nowLo == 0);           // and they were put back after it returned
    CHECK(g_seenThrottle == 0.75f && fnThrottle == 0.75f);
    CHECK(g_seenTop == 628.3f && fnTop == 628.3f);
    CHECK(g_seenEngine == 512.0f && fnEngine == 512.0f);

    if (failures == 0) std::puts("hook tests passed");
    return failures ? 1 : 0;
}
