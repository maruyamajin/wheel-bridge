// Machine code for hooking a function entry and its return, x86-64, Windows
// x64 calling convention. Pure byte generation: no OS calls, so it can be
// tested anywhere x86-64 runs (tests/test_hook.cpp).
//
// Entry thunk: saves the volatile registers, flags and xmm0-5, calls the
// routine whose address sits in the hook block (so a reloaded plugin copy can
// swap it), restores everything, runs the relocated prologue bytes and jumps
// back into the function after them. The routine gets a pointer to the saved
// registers (Regs) and may replace Regs::ret, the function's return address,
// with an after-stub.
//
// After-stub: reached by the function's `ret`; keeps rax and xmm0 (its return
// values), calls a routine that returns the real return address, and returns
// there.
#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

namespace moza::hook {

constexpr uint64_t kBlockMagic = 0x5241454741'5A4F4Dull;  // "MOZAGEAR" little-endian-ish tag

// The registers as the entry thunk saved them, lowest address first. `ret`
// is the function's return address on the stack (writable).
struct Regs {
    uint64_t r11, r10, r9, r8, rdx, rcx, rax, flags, ret;
};
static_assert(sizeof(Regs) == 72, "Regs layout");

// Low float of xmm0..5 as saved by the entry thunk.
inline float savedXmm(const Regs* r, int n) {
    float f;
    std::memcpy(&f, reinterpret_cast<const uint8_t*>(r) - 0x68 + 0x10 * n, sizeof(f));
    return f;
}

// The function's stack argument `index` (5th argument = index 4) at entry.
inline const uint8_t* stackArg(const Regs* r, int index) {
    return reinterpret_cast<const uint8_t*>(&r->ret) + 8 * (index + 1);
}

// Hook block layout: [magic u64][routine u64][entry thunk code...].
constexpr size_t kBlockRoutineOffset = 8;
constexpr size_t kBlockCodeOffset = 16;

inline void put32(std::vector<uint8_t>& c, int32_t v) {
    for (int i = 0; i < 4; ++i) c.push_back(static_cast<uint8_t>(v >> (8 * i)));
}
inline void put64(std::vector<uint8_t>& c, uint64_t v) {
    for (int i = 0; i < 8; ++i) c.push_back(static_cast<uint8_t>(v >> (8 * i)));
}

// Entry thunk code, to be placed at `block + kBlockCodeOffset`. `prologue`
// are the function's first bytes (whole, position-independent
// instructions), `resume` = entry + prologue size.
inline std::vector<uint8_t> entryThunk(uint64_t block, const uint8_t* prologue, size_t prologueSize, uint64_t resume) {
    std::vector<uint8_t> c;
    const uint64_t codeAt = block + kBlockCodeOffset;
    c.insert(c.end(), {0x9C, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53});  // pushfq; push rax..r11
    c.insert(c.end(), {0x48, 0x81, 0xEC, 0x88, 0, 0, 0});                                      // sub rsp, 0x88
    for (uint8_t x = 0; x < 6; ++x)
        c.insert(c.end(), {0xF3, 0x0F, 0x7F, static_cast<uint8_t>(0x44 | x << 3), 0x24, static_cast<uint8_t>(0x20 + 0x10 * x)});
    c.insert(c.end(), {0x48, 0x8D, 0x8C, 0x24, 0x88, 0, 0, 0});  // lea rcx, [rsp+0x88]: the saved registers
    // mov rax, [rip+disp32] -> block + kBlockRoutineOffset
    c.insert(c.end(), {0x48, 0x8B, 0x05});
    const uint64_t next = codeAt + c.size() + 4;
    put32(c, static_cast<int32_t>(static_cast<int64_t>(block + kBlockRoutineOffset) - static_cast<int64_t>(next)));
    c.insert(c.end(), {0xFF, 0xD0});  // call rax
    for (uint8_t x = 0; x < 6; ++x)
        c.insert(c.end(), {0xF3, 0x0F, 0x6F, static_cast<uint8_t>(0x44 | x << 3), 0x24, static_cast<uint8_t>(0x20 + 0x10 * x)});
    c.insert(c.end(), {0x48, 0x81, 0xC4, 0x88, 0, 0, 0});                                      // add rsp, 0x88
    c.insert(c.end(), {0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58, 0x9D});  // pop r11..rax; popfq
    c.insert(c.end(), prologue, prologue + prologueSize);
    c.insert(c.end(), {0xFF, 0x25, 0, 0, 0, 0});  // jmp [rip+0]
    put64(c, resume);
    return c;
}

// After-stub: calls `routine` (returns the real return address) and returns
// there with rax and xmm0 as the function left them.
inline std::vector<uint8_t> afterStub(uint64_t routine) {
    std::vector<uint8_t> c;
    c.insert(c.end(), {0x50});                               // push rax
    c.insert(c.end(), {0x48, 0x83, 0xEC, 0x38});             // sub rsp, 0x38 (16-byte aligned for the call)
    c.insert(c.end(), {0xF3, 0x0F, 0x7F, 0x44, 0x24, 0x20}); // movdqu [rsp+0x20], xmm0
    c.insert(c.end(), {0x48, 0xB8});                         // mov rax, imm64
    put64(c, routine);
    c.insert(c.end(), {0xFF, 0xD0});                         // call rax -> real return address
    c.insert(c.end(), {0x48, 0x8B, 0x4C, 0x24, 0x38});       // mov rcx, [rsp+0x38] (saved rax)
    c.insert(c.end(), {0x48, 0x89, 0x44, 0x24, 0x38});       // mov [rsp+0x38], rax (real return address)
    c.insert(c.end(), {0x48, 0x89, 0xC8});                   // mov rax, rcx
    c.insert(c.end(), {0xF3, 0x0F, 0x6F, 0x44, 0x24, 0x20}); // movdqu xmm0, [rsp+0x20]
    c.insert(c.end(), {0x48, 0x83, 0xC4, 0x38});             // add rsp, 0x38
    c.insert(c.end(), {0xC3});                               // ret
    return c;
}

// The 8 bytes written over the function entry: jmp rel32 to the thunk, NOPs.
// False when the thunk is out of rel32 reach.
inline bool entryJump(uint64_t entry, uint64_t thunk, uint8_t out[8]) {
    const int64_t rel = static_cast<int64_t>(thunk) - static_cast<int64_t>(entry + 5);
    if (rel < INT32_MIN || rel > INT32_MAX) return false;
    out[0] = 0xE9;
    const int32_t r32 = static_cast<int32_t>(rel);
    std::memcpy(out + 1, &r32, 4);
    out[5] = out[6] = out[7] = 0x90;
    return true;
}

// Where an existing entry jump leads (0 if the bytes are not one of ours).
inline uint64_t jumpTarget(uint64_t entry, const uint8_t bytes[8]) {
    if (bytes[0] != 0xE9 || bytes[5] != 0x90 || bytes[6] != 0x90 || bytes[7] != 0x90) return 0;
    int32_t r32;
    std::memcpy(&r32, bytes + 1, 4);
    return entry + 5 + static_cast<int64_t>(r32);
}

}  // namespace moza::hook
