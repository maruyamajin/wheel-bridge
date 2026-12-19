// Replays a wheel research recording (WheelBridge\research\wheels-*.bin)
// through the tyre force feedback model and prints what the wheel would feel.
// Build: g++ -std=c++17 -O2 -Isrc tools/tyre_replay.cpp -o tyre_replay
// Run:   ./tyre_replay wheels-20261220-042346.bin [every_ms]
#include "TyreFeel.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace wb::tyre;

static bool readAll(const char* path, std::vector<unsigned char>& b) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    unsigned char buf[1 << 16];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) b.insert(b.end(), buf, buf + n);
    std::fclose(f);
    return true;
}

template <class T> static T at(const std::vector<unsigned char>& b, size_t o) {
    T v{};
    std::memcpy(&v, b.data() + o, sizeof(T));
    return v;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: tyre_replay file.bin [every_ms]\n"); return 2; }
    const int every = argc > 2 ? std::atoi(argv[2]) : 500;
    std::vector<unsigned char> b;
    if (!readAll(argv[1], b) || b.size() < 20 || std::memcmp(b.data(), "WBWR", 4) != 0) { std::fprintf(stderr, "not a recording\n"); return 1; }
    const int from = at<int32_t>(b, 8);
    const uint32_t blen = at<uint32_t>(b, 12), plen = at<uint32_t>(b, 16);
    size_t o = 20;
    Model model;
    uint64_t firstObj = 0;
    uint32_t lastT = 0, printedT = 0;
    bool first = true;
    int used = 0, implausible = 0;
    std::printf("   t   km/h steer  thr  brk | load  grip  lock  spin  front-use  FL   FR   RL   RR   mu\n");
    while (o + 8 <= b.size()) {
        if (std::memcmp(b.data() + o, "SMPL", 4) != 0) { std::fprintf(stderr, "bad sample at %zu\n", o); return 1; }
        const uint32_t t = at<uint32_t>(b, o + 4);
        const float speed = at<float>(b, o + 8), steer = at<float>(b, o + 12), thr = at<float>(b, o + 16), brk = at<float>(b, o + 20);
        const uint64_t obj = at<uint64_t>(b, o + 36);
        const size_t block = o + 4 + 4 + 20 + 4 + 16 + 12;
        size_t next = block + blen;
        const uint32_t n = at<uint32_t>(b, next);
        next += 4 + static_cast<size_t>(n) * (12 + plen);
        if (first) firstObj = obj;
        if (obj == firstObj) {
            auto f32 = [&](int off) { return static_cast<double>(at<float>(b, block + static_cast<size_t>(off - from))); };
            Sample s;
            for (int w = 0; w < 4; ++w) {
                s.lat[w] = f32(kForceOff + kForceStride * w);
                s.lon[w] = f32(kForceOff + kForceStride * w + 4);
                s.load[w] = f32(kLoadOff + kLoadStride * w);
                s.road[w] = f32(kRoadOff + kWheelStride * w);
                s.spin[w] = f32(kRoadOff + kWheelStride * w + 4);
            }
            if (!plausible(s)) {
                ++implausible;
            } else {
                const double dt = first ? 0.0 : (t - lastT) / 1000.0;
                const Feel f = model.step(s, dt, speed, 0.5);
                ++used;
                if (first || t - printedT >= static_cast<uint32_t>(every)) {
                    printedT = t;
                    std::printf("%5.1f %6.1f %+5.2f %4.2f %4.2f | %4.2f  %4.2f  %4.2f  %4.2f  %5.2f     %4.2f %4.2f %4.2f %4.2f %4.2f\n",
                                t / 1000.0, speed * 3.6, steer, thr, brk, f.load, f.grip, f.lock, f.spin, f.frontUse,
                                f.use[0], f.use[1], f.use[2], f.use[3], f.mu);
                }
            }
            lastT = t;
            first = false;
        }
        o = next;
    }
    std::printf("samples used %d, implausible %d; grip learned %.2f / %.2f / %.2f (below 60 / to 110 / above 110 km/h)\n",
                used, implausible, model.muAt(0), model.muAt(1), model.muAt(2));
    return 0;
}
