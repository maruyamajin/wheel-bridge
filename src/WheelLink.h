// Finding how the game links a car to its gearbox, from what the gearbox
// update's caller keeps in its own registers. Pure functions over a memory
// reader, so they can be tested anywhere (tests/test_link.cpp).
//
// Two things are learned (and saved) the first time you drive:
// - the car's own object: a register that points into the car's object, which
//   holds the pointer to the car's current gearbox (owner + off). When the
//   game gives the car a new gearbox, the same object points to the new one.
// - where the car's position is, from one of those registers (reg + a, or
//   one pointer away: [reg + a] + b). With it, a car is recognised at its
//   first gearbox update: the gearbox whose car stands where yours does.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace wb::link {

// Reads n bytes at addr; false if any of it is not readable.
struct Mem {
    bool (*read)(uint64_t addr, void* out, size_t n, void* ctx) = nullptr;
    void* ctx = nullptr;
    bool get(uint64_t addr, void* out, size_t n) const { return read && read(addr, out, n, ctx); }
};

// A user-space address an object could live at.
inline bool plausiblePtr(uint64_t v) { return v >= 0x10000 && v < 0x00007FFFFFFF0000ull && (v & 3) == 0; }

// Reads [from, to) relative to base page by page (4 KiB), skipping pages
// that cannot be read; calls f(offset, bytes, count) for each readable run.
template <class F>
void forEachRun(const Mem& m, uint64_t base, int from, int to, F&& f) {
    uint8_t buf[4096];
    for (int off = from; off < to;) {
        const uint64_t at = base + static_cast<int64_t>(off);
        const int pageLeft = static_cast<int>(4096 - (at & 4095));
        const int n = pageLeft < to - off ? pageLeft : to - off;
        if (m.get(at, buf, static_cast<size_t>(n))) f(off, buf, n);
        off += n;
    }
}

// Offsets from base, in [base - span, base + span), of 8-byte aligned
// addresses holding `value`.
inline void findQword(const Mem& m, uint64_t base, int span, uint64_t value, std::vector<int>& out) {
    const int from = -span - static_cast<int>(base & 7);  // aligned to 8 in absolute terms
    forEachRun(m, base, from, span, [&](int off, const uint8_t* p, int n) {
        for (int k = 0; k + 8 <= n; k += 8) {
            uint64_t v;
            std::memcpy(&v, p + k, 8);
            if (v == value) out.push_back(off + k);
        }
    });
}

// Offsets from base in [from, to), 4-byte aligned, where three floats are
// within tol of pos. Runs shorter than 12 bytes at a page end are joined.
inline void findPos(const Mem& m, uint64_t base, int from, int to, const float pos[3], float tol, std::vector<int>& out) {
    from -= static_cast<int>(base & 3);
    // Read 8 extra bytes so a triple starting near `to` is complete.
    std::vector<uint8_t> all(static_cast<size_t>(to - from + 8));
    std::vector<uint8_t> ok(all.size(), 0);
    forEachRun(m, base, from, to + 8, [&](int off, const uint8_t* p, int n) {
        std::memcpy(all.data() + (off - from), p, static_cast<size_t>(n));
        std::memset(ok.data() + (off - from), 1, static_cast<size_t>(n));
    });
    for (int k = 0; k + 12 <= static_cast<int>(all.size()) && from + k < to; k += 4) {
        if (!ok[k] || !ok[k + 11]) continue;
        float v[3];
        std::memcpy(v, all.data() + k, 12);
        if (std::fabs(v[0] - pos[0]) < tol && std::fabs(v[1] - pos[1]) < tol && std::fabs(v[2] - pos[2]) < tol)
            out.push_back(from + k);
    }
}

// Where the car's position is, from the caller's registers.
struct PosPath {
    int reg = -1;   // 0-7: rbx, rbp, rsi, rdi, r12-r15; -1 = not known
    int depth = 0;  // 0: reg + a; 1: [reg + a] + b
    int a = 0, b = 0;
    bool valid() const { return reg >= 0 && reg < 8 && (depth == 0 || depth == 1); }
    bool operator==(const PosPath& o) const { return reg == o.reg && depth == o.depth && a == o.a && b == o.b; }
};

// A position that could be in the game world (not garbage).
inline bool plausiblePos(const float p[3]) {
    for (int i = 0; i < 3; ++i) if (!std::isfinite(p[i])) return false;
    return std::fabs(p[0]) < 100000.0f && std::fabs(p[1]) < 100000.0f && p[2] > -2000.0f && p[2] < 10000.0f &&
           (std::fabs(p[0]) > 1e-3f || std::fabs(p[1]) > 1e-3f);
}

inline bool evalPath(const Mem& m, const uint64_t regs[8], const PosPath& p, float out[3]) {
    if (!p.valid()) return false;
    uint64_t at = regs[p.reg];
    if (!plausiblePtr(at)) return false;
    at += static_cast<int64_t>(p.a);
    if (p.depth == 1) {
        uint64_t q;
        if (!m.get(at, &q, 8) || !plausiblePtr(q)) return false;
        at = q + static_cast<int64_t>(p.b);
    }
    return m.get(at, out, 12) && plausiblePos(out);
}

inline float dist3(const float a[3], const float b[3]) {
    const float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

inline const wchar_t* regName(int reg) {
    static const wchar_t* const names[8] = {L"rbx", L"rbp", L"rsi", L"rdi", L"r12", L"r13", L"r14", L"r15"};
    return reg >= 0 && reg < 8 ? names[reg] : L"?";
}

// "+0x2A8", "-0x10".
inline std::wstring signedHex(int v) {
    static const wchar_t digits[] = L"0123456789ABCDEF";
    unsigned u = v < 0 ? 0u - static_cast<unsigned>(v) : static_cast<unsigned>(v);
    std::wstring h;
    do { h.insert(h.begin(), digits[u & 15]); u >>= 4; } while (u);
    return std::wstring(v < 0 ? L"-0x" : L"+0x") + h;
}

// "r14+0x2A8"
inline std::wstring regOff(int reg, int off) { return regName(reg) + signedHex(off); }

// Text form saved in the ini: "rbx+0x90" or "[rsi+0x10]+0x90".
inline std::wstring pathText(const PosPath& p) {
    if (!p.valid()) return L"";
    if (p.depth == 0) return regOff(p.reg, p.a);
    return L"[" + regOff(p.reg, p.a) + L"]" + signedHex(p.b);
}

// "+0x2A8" / "-0x10" at s[i...] (up to 7 hex digits); advances i.
inline bool parseSignedHex(const std::wstring& s, size_t& i, int& v) {
    if (i >= s.size() || (s[i] != L'+' && s[i] != L'-')) return false;
    const bool neg = s[i++] == L'-';
    if (s.compare(i, 2, L"0x") != 0 && s.compare(i, 2, L"0X") != 0) return false;
    i += 2;
    long x = 0;
    size_t digits = 0;
    for (; i < s.size() && digits < 7; ++i, ++digits) {
        const wchar_t c = s[i];
        int d;
        if (c >= L'0' && c <= L'9') d = c - L'0';
        else if (c >= L'a' && c <= L'f') d = c - L'a' + 10;
        else if (c >= L'A' && c <= L'F') d = c - L'A' + 10;
        else break;
        x = x * 16 + d;
    }
    if (!digits) return false;
    v = static_cast<int>(neg ? -x : x);
    return true;
}

// "r14+0x2A8" at s[i...]; advances i.
inline bool parseRegOff(const std::wstring& s, size_t& i, int& reg, int& off) {
    reg = -1;
    for (int r = 0; r < 8; ++r)
        if (s.compare(i, 3, regName(r)) == 0) { reg = r; i += 3; break; }
    return reg >= 0 && parseSignedHex(s, i, off);
}

inline bool parseOwner(const std::wstring& s, int& reg, int& off) {
    size_t i = 0;
    return parseRegOff(s, i, reg, off) && i == s.size();
}

inline bool parsePath(const std::wstring& s, PosPath& p) {
    PosPath r;
    size_t i = 0;
    if (!s.empty() && s[0] == L'[') {
        i = 1;
        if (!parseRegOff(s, i, r.reg, r.a) || i >= s.size() || s[i] != L']') return false;
        ++i;
        r.depth = 1;
        if (!parseSignedHex(s, i, r.b)) return false;
    } else if (!parseRegOff(s, i, r.reg, r.a)) {
        return false;
    }
    if (i != s.size() || !r.valid()) return false;
    p = r;
    return true;
}

}  // namespace wb::link
