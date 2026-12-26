// DualSense.h: the output report and what the triggers and lights do.
#undef NDEBUG
#include "DualSense.h"
#include <cassert>
#include <cstdio>
using namespace wb::dualsense;
int main() {
    { const uint8_t t[] = "123456789"; assert(static_cast<uint32_t>(~crc32(t, 9)) == 0xCBF43926u); }
    // Effects, against the bytes VODKA's own encoder gives for the same ones.
    { int s[10]; for (int& x : s) x = 8; const Effect e = zones(0x21, s); assert(e[0] == 0x21 && e[1] == 0xFF && e[2] == 0x03 && e[3] == 0xFF && e[6] == 0x3F); }
    { int none[10]{}; assert(zones(0x21, none) == off() && off()[0] == 0x05); }
    { const Effect e = shake(3, 40); assert(e[0] == 0x26 && e[9] == 40 && (e[3] & 7) == 2 && e[2] == 3); }
    { const Effect e = push(5, 0, 8); assert((e[1] | e[2] << 8) == 0x3E0); }

    Look l; l.r = 1; l.g = 2; l.b = 3; l.leds = 0x07; l.right = shake(8, 12);
    {   // USB
        const auto r = report(l, false, 48, true, true, true);
        assert(r.size() == 48 && r[0] == 0x02 && r[1] == 0x0C && r[2] == 0x14);        // never the motor flags (1, 2)
        assert(r[3] == 0 && r[4] == 0 && r[11] == 0x26 && r[22] == 0x05);              // right at +10, left at +21
        assert(r[39] == 2 && r[42] == 2 && r[44] == (0x07 | 0x20) && r[45] == 1 && r[46] == 2 && r[47] == 3);
        const auto again = report(l, false, 64, false, true, false);
        assert(again.size() == 64 && again[1] == 0 && again[11] == 0 && again[39] == 0 && again[42] == 0 && again[45] == 1);
        assert(report(l, false, 48, true, false, true)[2] == 0);
    }
    {   // Bluetooth: two bytes further in, a checksum at 74, padded to what Windows asks for
        const auto r = report(l, true, 547, true, true, true);
        assert(r.size() == 547 && r[0] == 0x31 && r[2] == 0x10 && r[3] == 0x0C && r[4] == 0x14 && r[13] == 0x26 && r[24] == 0x05 && r[47] == 1);
        const uint8_t seed = 0xA2; const uint32_t c = ~crc32(r.data(), 74, crc32(&seed, 1));
        assert(r[74] == (c & 255) && r[77] == (c >> 24) && r[78] == 0);
    }
    {   // Driving
        Feel f; Settings s; Car c; c.gear = 2; c.revs = 0.4; uint64_t t = 90 * 1000;
        Look a = f.step(c, s, t); assert(a.left[0] == 0x21 && a.right[0] == 0x21 && a.leds == 0 && a.b > 0);
        c.lock = 0.6; a = f.step(c, s, t += 40); assert(a.left[0] == 0x26 && a.right[0] == 0x21);
        c.lock = 0.2; assert(f.step(c, s, t += 40).left[0] == 0x26); c.lock = 0.1; assert(f.step(c, s, t += 40).left[0] == 0x21);   // no chatter at the edge
        c.abs = true; assert(f.step(c, s, t += 40).left[9] == 25); c.abs = false;
        c.spin = 0.8; assert(f.step(c, s, t += 40).right[9] == 35); c.spin = 0;
        c.gear = 3; assert(f.step(c, s, t += 40).right[9] == 12); assert(f.step(c, s, t += 100).right[0] == 0x21);
        c.gear = -1; f.step(c, s, t += 40); c.gear = 3; assert(f.step(c, s, t += 40).right[0] == 0x21);        // out of neutral: no kick
        c.revs = 0.99; assert(f.step(c, s, t += 40).right[9] == 18);
        c.revs = 0.80; a = f.step(c, s, t); assert(a.leds == 0x07 && a.g > 0);
        c.revs = 0.95; bool on = false, dark = false; for (int i = 0; i < 10; ++i) { a = f.step(c, s, t += 45); (a.r ? on : dark) = true; } assert(on && dark);
        s.triggers = 0; a = f.step(c, s, t); assert(a.left == off() && a.right == off());
        s.triggers = 10; c.revs = 0.3; a = f.step(c, s, t); assert(a.left[0] == 0x21);
        s.lights = false; c.revs = 0.95; assert(f.step(c, s, t).b == Look{}.b);
    }
    // Every trigger strength stays in its three bits, at any setting.
    for (int k = 0; k <= 100; k += 5) { Feel f; Car c; c.lock = c.spin = 1; c.revs = 0.5; f.step(c, {double(k), true}, 1); }
    std::puts("dualsense ok");
}
