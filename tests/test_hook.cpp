// Runs the entry thunk and after-stub from WheelHook.h on a stand-in function
// with the game function's prologue, on Linux x86-64 (ms_abi for Windows x64).
#include "WheelHook.h"
#include <sys/mman.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define MSABI __attribute__((ms_abi))
extern "C" char fake_update[], fake_update_end[];
extern "C" void call_known(void* fn, void* gb, uint64_t* after);
using namespace wb::hook;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static uint64_t g_stub = 0;
static thread_local uint64_t t_ret = 0;
static thread_local uint8_t* t_gb = nullptr;
static int g_before = 0, g_after = 0;
static bool g_reverse = false;
static float g_seenThrottle = 0, g_seenEngine = 0, g_seenTop = 0;
static uint64_t g_seenCallee[kCalleeCount] = {};

extern "C" MSABI void before(Regs* r) {
    ++g_before;
    uint8_t* gb = reinterpret_cast<uint8_t*>(r->rcx);
    g_seenThrottle = savedXmm(r, 1);
    g_seenTop = savedXmm(r, 3);
    std::memcpy(&g_seenEngine, stackArg(r, 4), 4);
    std::memcpy(g_seenCallee, calleeSaved(r), sizeof(g_seenCallee));
    if (g_reverse) setXmm(r, 1, -g_seenThrottle);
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

    // The caller's own registers: seen by the routine, and the function still
    // gets (and its caller keeps) them unchanged.
    const uint64_t known[kCalleeCount] = {0x1111111111111111ull, 0x2222222222222222ull, 0x3333333333333333ull,
                                          0x4444444444444444ull, 0x5555555555555555ull, 0x6666666666666666ull,
                                          0x7777777777777777ull, 0x0123456789ABCDEFull};
    uint64_t after[kCalleeCount] = {};
    call_known(fn, gb, after);
    for (int i = 0; i < kCalleeCount; ++i) {
        CHECK(g_seenCallee[i] == known[i]);
        CHECK(after[i] == known[i]);
    }
    CHECK(g_before == 5 && g_after == 5);
    std::memcpy(&fnThrottle, gb + 0x108, 4); std::memcpy(&fnTop, gb + 0x10c, 4); std::memcpy(&fnEngine, gb + 0x110, 4);
    CHECK(fnThrottle == 0.25f && fnTop == 628.3f && fnEngine == 400.0f);
    CHECK(g_seenThrottle == 0.25f && g_seenEngine == 400.0f);

    // The gas below zero for reverse: the function gets the changed value, the rest as it was.
    g_reverse = true;
    call_known(fn, gb, after);
    std::memcpy(&fnThrottle, gb + 0x108, 4); std::memcpy(&fnTop, gb + 0x10c, 4); std::memcpy(&fnEngine, gb + 0x110, 4);
    CHECK(fnThrottle == -0.25f && fnTop == 628.3f && fnEngine == 400.0f);
    for (int i = 0; i < kCalleeCount; ++i) CHECK(after[i] == known[i]);
    g_reverse = false;

    // Layout detection: this thunk, an older one (frame 0x88), something else.
    CHECK(thunkLayout(block + kBlockCodeOffset) == 2);
    std::vector<uint8_t> old(kThunkPushes, kThunkPushes + 12);
    old.insert(old.end(), {0x48, 0x81, 0xEC, 0x88, 0, 0, 0, 0xF3, 0x0F, 0x7F, 0x44, 0x24, 0x20});
    CHECK(thunkLayout(old.data()) == 1);
    old[15] = 0xC8;
    CHECK(thunkLayout(old.data()) == 0);       // frame 0xC8 without the register saves
    CHECK(thunkLayout(fn) == 0);

    if (failures == 0) std::puts("hook tests passed");
    return failures ? 1 : 0;
}
