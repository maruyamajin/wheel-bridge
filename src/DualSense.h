#pragma once

// What Wheel Bridge does with a DualSense while it drives: the triggers push
// back and shake with the car, the light bar and the five small lights are a
// shift light. Pure logic: what to show, and the controller's output report.
//
// The report's fields each have a "this one is meant" flag, so the game's own
// rumble, which the runtime sends, is never touched. Report layout and trigger
// effects as in the Linux kernel's hid-playstation and VODKA (GPL-3, ps5_trigger.rs).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace wb {
namespace dualsense {

constexpr uint16_t kVid = 0x054C, kPid = 0x0CE6, kPidEdge = 0x0DF2;
using Effect = std::array<uint8_t, 11>;          // one trigger

inline Effect off() { Effect e{}; e[0] = 0x05; return e; }
// Zones 0..9 along the pull, each 0 (nothing) to 8.
inline Effect zones(uint8_t mode, const int (&s)[10]) {
    uint32_t active = 0, force = 0;
    for (int i = 0; i < 10; ++i) if (s[i] > 0) { active |= 1u << i; force |= static_cast<uint32_t>((std::min(s[i], 8) - 1) & 7) << (3 * i); }
    if (!active) return off();
    Effect e{};
    e[0] = mode; e[1] = static_cast<uint8_t>(active); e[2] = static_cast<uint8_t>(active >> 8);
    for (int i = 0; i < 4; ++i) e[3 + i] = static_cast<uint8_t>(force >> (8 * i));
    return e;
}
// Pushes back from `from` (0..9) on, growing from `a` to `b`.
inline Effect push(int from, double a, double b) {
    int s[10]{};
    for (int i = std::clamp(from, 0, 9); i < 10; ++i) s[i] = std::clamp(static_cast<int>(std::lround(a + (b - a) * i / 9.0)), 0, 8);
    return zones(0x21, s);
}
inline Effect shake(int strength, int hz) {
    int s[10]; for (int& x : s) x = std::clamp(strength, 0, 8);
    Effect e = zones(0x26, s);
    if (e[0] == 0x26) e[9] = static_cast<uint8_t>(std::clamp(hz, 1, 255));
    return e;
}

struct Look {                                    // what the controller should have now
    Effect left = off(), right = off();
    uint8_t r = 0, g = 0, b = 64;                // light bar
    uint8_t leds = 0x04;                         // the five small lights
    bool operator==(const Look& o) const { return left == o.left && right == o.right && r == o.r && g == o.g && b == o.b && leds == o.leds; }
    bool operator!=(const Look& o) const { return !(*this == o); }
};

struct Car {
    double revs = 0;             // of the redline, 0..1; 0 not known
    double shiftAt = 0.94;       // where to shift, of the redline
    double lock = 0, spin = 0;   // 0..1: the tyres locking or spinning
    bool abs = false;            // ABS is cutting the brake
    int gear = 0;
};
struct Settings { double triggers = 60; bool lights = true; };   // % strength; the shift light

class Feel {
public:
    Look step(const Car& c, const Settings& s, uint64_t now) {
        Look out;
        const double k = std::clamp(s.triggers, 0.0, 100.0) / 100.0;
        auto part = [&](double v) { return k > 0 && v > 0 ? std::max(1, static_cast<int>(std::lround(v * k))) : 0; };
        if (c.gear != gear_) { if (gear_ > 0 && c.gear > 0) kickAt_ = now; gear_ = c.gear; }
        lock_ = held(lock_, c.lock, 0.30, 0.15); spin_ = held(spin_, c.spin, 0.25, 0.12);
        if (k > 0) {
            // Brake: heavier the further it goes, and it shakes as the tyres lock.
            out.left = c.abs || lock_ ? shake(part(c.abs ? 6 : 3 + 4 * std::min(1.0, c.lock)), c.abs ? 25 : 40) : push(0, part(1.5), part(8));
            // Gas: light. It kicks on a gear change, buzzes on the limiter and shakes while the tyres spin.
            if (kickAt_ && now - kickAt_ < 90) out.right = shake(part(8), 12);
            else if (c.revs >= 0.985) out.right = shake(part(4), 18);
            else if (spin_) out.right = shake(part(2 + 4 * std::min(1.0, c.spin)), 35);
            else out.right = push(0, part(1), part(3));
        }
        if (s.lights && c.revs > 0) {
            const double from = c.shiftAt - 0.25, at = (c.revs - from) / std::max(0.05, c.shiftAt - from);   // 0..1 up to the shift
            const int lit = at <= 0 ? 0 : std::clamp(static_cast<int>(std::ceil(at * 5)), 1, 5);
            static const uint8_t kBar[6][3] = {{0, 0, 40}, {0, 90, 0}, {40, 110, 0}, {130, 110, 0}, {200, 50, 0}, {255, 0, 0}};
            out.r = kBar[lit][0]; out.g = kBar[lit][1]; out.b = kBar[lit][2];
            out.leds = static_cast<uint8_t>((1u << lit) - 1u);
            if (c.revs >= c.shiftAt && (now / 90) % 2) { out.r = out.g = out.b = 0; out.leds = 0; }        // flashes: shift now
        }
        return out;
    }
private:
    static bool held(bool on, double v, double up, double down) { return on ? v > down : v > up; }
    int gear_ = 0; uint64_t kickAt_ = 0; bool lock_ = false, spin_ = false;
};

inline uint32_t crc32(const uint8_t* p, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    for (size_t i = 0; i < n; ++i) { crc ^= p[i]; for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u))); }
    return crc;
}
// The output report, as long as the controller's longest one (Windows asks for
// that). first: the first one after opening it also ends the light bar's own
// start-up colour.
inline std::vector<uint8_t> report(const Look& l, bool bluetooth, size_t length, bool triggers, bool lights, bool first) {
    std::vector<uint8_t> r(std::max<size_t>(length, bluetooth ? 78 : 48), 0);
    const size_t at = bluetooth ? 3 : 1;
    r[0] = bluetooth ? 0x31 : 0x02;
    if (bluetooth) r[2] = 0x10;
    if (triggers) {
        r[at] = 0x04 | 0x08;                     // the two triggers; no motor flags: the game's rumble stays
        std::copy(l.right.begin(), l.right.end(), r.begin() + static_cast<std::ptrdiff_t>(at + 10));
        std::copy(l.left.begin(), l.left.end(), r.begin() + static_cast<std::ptrdiff_t>(at + 21));
    }
    if (lights) {
        r[at + 1] = 0x04 | 0x10;                 // light bar, small lights
        if (first) { r[at + 38] = 0x02; r[at + 41] = 0x02; }
        r[at + 43] = static_cast<uint8_t>(l.leds | 0x20);   // at once, no fade
        r[at + 44] = l.r; r[at + 45] = l.g; r[at + 46] = l.b;
    }
    if (bluetooth) {
        const uint8_t seed = 0xA2;
        const uint32_t crc = ~crc32(r.data(), 74, crc32(&seed, 1));
        for (int i = 0; i < 4; ++i) r[74 + static_cast<size_t>(i)] = static_cast<uint8_t>(crc >> (8 * i));
    }
    return r;
}

}  // namespace dualsense
}  // namespace wb
