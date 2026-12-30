// Machine code for hooking a function entry and its return, x86-64, Windows
// x64 calling convention. Pure byte generation: no OS calls, so it can be
// tested anywhere x86-64 runs (tests/test_hook.cpp).
//
// Entry thunk: saves the volatile registers, flags and xmm0-5, and copies the
// caller's own (non-volatile) registers, calls the routine whose address sits
// in the hook block (so a reloaded plugin copy can swap it), restores
// everything, runs the relocated prologue bytes and jumps back into the
// function after them. The routine gets a pointer to the saved registers
// (Regs) and may replace Regs::ret, the function's return address, with an
// after-stub.
//
// Frame below Regs (from the routine's pointer r): xmm0-5 at r-0x68 (as in
// every version), the caller's rbx, rbp, rsi, rdi, r12-r15 at r-0xA8 (only
// in thunks that save them: see thunkLayout).
//
// After-stub: reached by the function's `ret`; keeps rax and xmm0 (its return
// values), calls a routine that returns the real return address, and returns
// there.
#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

namespace wb::hook {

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

// Changes it for the function: the entry thunk puts these back before going on.
inline void setXmm(Regs* r, int n, float f) {
    std::memcpy(reinterpret_cast<uint8_t*>(r) - 0x68 + 0x10 * n, &f, sizeof(f));
}

// The caller's own registers at the function's entry: rbx, rbp, rsi, rdi,
// r12, r13, r14, r15 (index 0-7). Only valid with a thunk of layout 2.
constexpr int kCalleeCount = 8;
inline const uint64_t* calleeSaved(const Regs* r) {
    return reinterpret_cast<const uint64_t*>(reinterpret_cast<const uint8_t*>(r) - 0xA8);
}
inline const wchar_t* calleeName(int i) {
    static const wchar_t* const names[kCalleeCount] = {L"rbx", L"rbp", L"rsi", L"rdi", L"r12", L"r13", L"r14", L"r15"};
    return i >= 0 && i < kCalleeCount ? names[i] : L"?";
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
constexpr uint8_t kThunkPushes[12] = {0x9C, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53};

inline std::vector<uint8_t> entryThunk(uint64_t block, const uint8_t* prologue, size_t prologueSize, uint64_t resume) {
    std::vector<uint8_t> c;
    const uint64_t codeAt = block + kBlockCodeOffset;
    c.insert(c.end(), kThunkPushes, kThunkPushes + 12);                                     // pushfq; push rax..r11
    // Frame: 0x20 shadow, 0x40 the caller's registers, 0x60 xmm0-5, 8 pad;
    // Regs right above it. 16-byte aligned at the call (entry rsp = 8 mod 16).
    c.insert(c.end(), {0x48, 0x81, 0xEC, 0xC8, 0, 0, 0});                                      // sub rsp, 0xC8
    // mov [rsp+0x20..0x58], rbx, rbp, rsi, rdi, r12, r13, r14, r15
    const uint8_t rex[8] = {0x48, 0x48, 0x48, 0x48, 0x4C, 0x4C, 0x4C, 0x4C};
    const uint8_t reg[8] = {3, 5, 6, 7, 4, 5, 6, 7};
    for (int i = 0; i < 8; ++i)
        c.insert(c.end(), {rex[i], 0x89, static_cast<uint8_t>(0x44 | reg[i] << 3), 0x24, static_cast<uint8_t>(0x20 + 8 * i)});
    for (uint8_t x = 0; x < 6; ++x) {                                                       // movdqu [rsp+0x60+16x], xmm_x
        c.insert(c.end(), {0xF3, 0x0F, 0x7F, static_cast<uint8_t>(0x84 | x << 3), 0x24});
        put32(c, 0x60 + 0x10 * x);
    }
    c.insert(c.end(), {0x48, 0x8D, 0x8C, 0x24, 0xC8, 0, 0, 0});  // lea rcx, [rsp+0xC8]: the saved registers
    // mov rax, [rip+disp32] -> block + kBlockRoutineOffset
    c.insert(c.end(), {0x48, 0x8B, 0x05});
    const uint64_t next = codeAt + c.size() + 4;
    put32(c, static_cast<int32_t>(static_cast<int64_t>(block + kBlockRoutineOffset) - static_cast<int64_t>(next)));
    c.insert(c.end(), {0xFF, 0xD0});  // call rax
    for (uint8_t x = 0; x < 6; ++x) {                                                       // movdqu xmm_x, [rsp+0x60+16x]
        c.insert(c.end(), {0xF3, 0x0F, 0x6F, static_cast<uint8_t>(0x84 | x << 3), 0x24});
        put32(c, 0x60 + 0x10 * x);
    }
    c.insert(c.end(), {0x48, 0x81, 0xC4, 0xC8, 0, 0, 0});                                      // add rsp, 0xC8
    c.insert(c.end(), {0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58, 0x9D});  // pop r11..rax; popfq
    c.insert(c.end(), prologue, prologue + prologueSize);
    c.insert(c.end(), {0xFF, 0x25, 0, 0, 0, 0});  // jmp [rip+0]
    put64(c, resume);
    return c;
}

// Which entry thunk a hook block's code is: 2 = this version (saves the
// caller's registers), 1 = an older one without them (frame 0x88), 0 = not
// one of ours. Both keep Regs, xmm0-5 and the stack arguments at the same
// places, so any plugin copy's routine works with either; only the caller's
// registers need layout 2.
inline int thunkLayout(const uint8_t* code) {
    if (std::memcmp(code, kThunkPushes, 12) != 0 || code[12] != 0x48 || code[13] != 0x81 || code[14] != 0xEC) return 0;
    uint32_t frame;
    std::memcpy(&frame, code + 15, 4);
    if (frame == 0x88) return 1;
    static const uint8_t firstSave[5] = {0x48, 0x89, 0x5C, 0x24, 0x20};  // mov [rsp+0x20], rbx
    if (frame == 0xC8 && std::memcmp(code + 19, firstSave, 5) == 0) return 2;
    return 0;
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

}  // namespace wb::hook
