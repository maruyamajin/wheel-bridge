#pragma once

// Reads small PNG pictures (the letters of a font) into memory, so a whole font
// becomes one picture. 8 bits per channel, not interlaced: anything else is
// left to ViceHook. Pure logic, tested on any platform.

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace wb {
namespace png {

struct Image { int w = 0, h = 0; std::vector<uint32_t> bgra; };       // 0xAARRGGBB, colour times alpha

namespace detail {
struct Bits {
    const uint8_t* p; size_t n; size_t at = 0; uint32_t hold = 0; int have = 0; bool bad = false;
    unsigned get(int c) {
        while (have < c) { if (at >= n) { bad = true; return 0; } hold |= uint32_t(p[at++]) << have; have += 8; }
        const unsigned v = hold & ((1u << c) - 1); hold >>= c; have -= c; return v;
    }
};
struct Huff {
    uint16_t count[16]{}, sym[320]{};
    bool build(const uint8_t* len, int n) {
        std::memset(count, 0, sizeof(count));
        for (int i = 0; i < n; ++i) ++count[len[i]];
        count[0] = 0; int left = 1; uint16_t off[16]{};
        for (int i = 1; i < 16; ++i) { left = left * 2 - count[i]; if (left < 0) return false; }
        for (int i = 1; i < 15; ++i) off[i + 1] = uint16_t(off[i] + count[i]);
        for (int i = 0; i < n; ++i) if (len[i]) sym[off[len[i]]++] = uint16_t(i);
        return true;
    }
    int read(Bits& b) const {
        int code = 0, first = 0, index = 0;
        for (int i = 1; i < 16; ++i) {
            code |= int(b.get(1)); if (b.bad) return -1;
            if (code - count[i] < first) return sym[index + code - first];
            index += count[i]; first = (first + count[i]) << 1; code <<= 1;
        }
        return -1;
    }
};
}  // namespace detail

inline bool inflate(const uint8_t* p, size_t n, std::vector<uint8_t>& out, size_t want) {
    using namespace detail;
    static const uint16_t lb[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258}, le[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static const uint16_t db[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577}, de[] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    Bits b{p, n}; out.clear(); out.reserve(want);
    for (bool last = false; !last;) {
        last = b.get(1); const unsigned kind = b.get(2);
        if (b.bad || kind == 3) return false;
        if (kind == 0) {
            b.hold = 0; b.have = 0;
            if (b.at + 4 > n) return false;
            const size_t len = p[b.at] | (p[b.at + 1] << 8); b.at += 4;
            if (b.at + len > n || out.size() + len > want) return false;
            out.insert(out.end(), p + b.at, p + b.at + len); b.at += len; continue;
        }
        uint8_t len[320]{}; int nl = 288, nd = 30; Huff L, D;
        if (kind == 1) { int i = 0; for (; i < 144; ++i) len[i] = 8; for (; i < 256; ++i) len[i] = 9; for (; i < 280; ++i) len[i] = 7; for (; i < 288; ++i) len[i] = 8; for (int k = 0; k < 30; ++k) len[288 + k] = 5; }
        else {
            nl = int(b.get(5)) + 257; nd = int(b.get(5)) + 1; const int nc = int(b.get(4)) + 4;
            if (nl > 286 || nd > 30) return false;
            static const uint8_t order[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
            uint8_t cl[19]{}; for (int i = 0; i < nc; ++i) cl[order[i]] = uint8_t(b.get(3));
            Huff C; if (!C.build(cl, 19)) return false;
            for (int i = 0; i < nl + nd;) {
                const int s = C.read(b); if (s < 0) return false;
                if (s < 16) { len[i++] = uint8_t(s); continue; }
                if (s == 16 && i == 0) return false;
                const uint8_t v = s == 16 ? len[i - 1] : 0; int r = s == 16 ? 3 + int(b.get(2)) : s == 17 ? 3 + int(b.get(3)) : 11 + int(b.get(7));
                if (i + r > nl + nd) return false;
                while (r--) len[i++] = v;
            }
        }
        if (!L.build(len, nl) || !D.build(len + nl, nd)) return false;
        for (;;) {
            const int s = L.read(b); if (s < 0) return false;
            if (s == 256) break;
            if (s < 256) { if (out.size() >= want) return false; out.push_back(uint8_t(s)); continue; }
            if (s > 285) return false;
            const size_t l = lb[s - 257] + b.get(le[s - 257]); const int d = D.read(b); if (d < 0 || d > 29) return false;
            const size_t back = db[d] + b.get(de[d]); if (b.bad || back > out.size() || out.size() + l > want) return false;
            for (size_t i = 0; i < l; ++i) out.push_back(out[out.size() - back]);
        }
    }
    return out.size() == want;
}

inline bool decode(const std::vector<uint8_t>& f, Image& im) {
    auto u32 = [&](size_t a) { return uint32_t(f[a]) << 24 | uint32_t(f[a + 1]) << 16 | uint32_t(f[a + 2]) << 8 | f[a + 3]; };
    static const uint8_t magic[] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    if (f.size() < 45 || std::memcmp(f.data(), magic, 8) != 0) return false;
    int type = -1; std::vector<uint8_t> z, pal, trans;
    for (size_t at = 8; at + 12 <= f.size();) {
        const size_t n = u32(at); if (n > f.size() - at - 12) return false;
        const uint8_t* d = f.data() + at + 8; const std::string t(f.begin() + long(at) + 4, f.begin() + long(at) + 8);
        if (t == "IHDR") {
            if (n != 13) return false;
            im.w = int(u32(at + 8)); im.h = int(u32(at + 12)); type = d[9];
            if (im.w < 1 || im.h < 1 || im.w > 4096 || im.h > 4096 || d[8] != 8 || d[12] != 0) return false;
        } else if (t == "PLTE") pal.assign(d, d + n);
        else if (t == "tRNS") trans.assign(d, d + n);
        else if (t == "IDAT") z.insert(z.end(), d, d + n);
        else if (t == "IEND") break;
        at += n + 12;
    }
    const int ch = type == 0 || type == 3 ? 1 : type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 0;
    if (!ch || z.size() < 7) return false;
    const size_t row = size_t(im.w) * ch; std::vector<uint8_t> raw;
    if (!inflate(z.data() + 2, z.size() - 2, raw, (row + 1) * im.h)) return false;
    std::vector<uint8_t> prev(row), cur(row); im.bgra.assign(size_t(im.w) * im.h, 0);
    for (int y = 0; y < im.h; ++y) {
        const uint8_t* s = raw.data() + (row + 1) * y; const int filter = *s++;
        if (filter > 4) return false;
        for (size_t i = 0; i < row; ++i) {
            const int a = i >= size_t(ch) ? cur[i - ch] : 0, b = prev[i], c = i >= size_t(ch) ? prev[i - ch] : 0;
            const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
            const int add = filter == 1 ? a : filter == 2 ? b : filter == 3 ? (a + b) / 2 : filter == 4 ? (pa <= pb && pa <= pc ? a : pb <= pc ? b : c) : 0;
            cur[i] = uint8_t(s[i] + add);
        }
        for (int x = 0; x < im.w; ++x) {
            const uint8_t* q = cur.data() + size_t(x) * ch; unsigned r, g, b, a = 255;
            if (type == 3) { if (size_t(q[0]) * 3 + 2 >= pal.size()) return false; r = pal[q[0] * 3]; g = pal[q[0] * 3 + 1]; b = pal[q[0] * 3 + 2]; if (q[0] < trans.size()) a = trans[q[0]]; }
            else if (ch < 3) { r = g = b = q[0]; if (ch == 2) a = q[1]; }
            else { r = q[0]; g = q[1]; b = q[2]; if (ch == 4) a = q[3]; }
            auto m = [a](unsigned v) { return (v * a + 127) / 255; };
            im.bgra[size_t(y) * im.w + x] = a << 24 | m(r) << 16 | m(g) << 8 | m(b);
        }
        prev.swap(cur);
    }
    return true;
}

// Pictures packed into one, in rows, two empty pixels between them.
struct Sheet {
    struct Place { int x = 0, y = 0, w = 0, h = 0; };
    int w = 0, h = 0; std::vector<uint32_t> bgra; std::vector<Place> at;
    bool pack(const std::vector<Image>& in, int width = 1024, int tallest = 4096) {
        int x = 2, y = 2, line = 0; at.clear();
        for (const Image& i : in) {
            if (i.w + 4 > width) return false;
            if (x + i.w + 2 > width) { x = 2; y += line + 2; line = 0; }
            at.push_back({x, y, i.w, i.h}); x += i.w + 2; line = i.h > line ? i.h : line;
        }
        w = width; h = y + line + 2; if (h > tallest) return false;
        bgra.assign(size_t(w) * h, 0);
        for (size_t k = 0; k < in.size(); ++k) for (int r = 0; r < in[k].h; ++r)
            std::memcpy(&bgra[size_t(at[k].y + r) * w + at[k].x], &in[k].bgra[size_t(r) * in[k].w], size_t(in[k].w) * 4);
        return true;
    }
};

}  // namespace png
}  // namespace wb
