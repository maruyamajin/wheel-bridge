// Road feel: the vertical sampler (RoadFeel.h) with the project's bumpJolt.
// Codex's reproduction (one-frame vertical pulses at 60 phases) run against
// the production sampler, plus duplicate physics frames, irregular frame
// times, slow changes, gaps and lost readings.
#include "RoadFeel.h"
#include "WheelMapping.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>

using wb::road::VerticalSampler;

// Drives the sampler like the script: frames at `renderHz`, the physics
// updating vz at `physicsHz`, a one-physics-frame pulse of `pulse` m/s.
// Returns true if a bump (> 0.12) is requested.
// seen: a frame landed inside the pulse (else nothing could catch it).
static bool runPulse(double renderHz, double physicsHz, int phase, double pulse, double jitter = 0.0, unsigned seed = 1,
                     bool* seen = nullptr) {
    VerticalSampler v;
    std::srand(seed);
    bool hit = false;
    if (seen) *seen = false;
    double t = 1.0;
    for (int i = 0; i < 400; ++i) {
        t += 1.0 / renderHz * (1.0 + jitter * ((std::rand() % 2001) / 1000.0 - 1.0));
        const int physFrame = static_cast<int>((t - 1.0) * physicsHz + 1e-6);   // (no float rounding down)
        const float vz = physFrame == phase + 30 ? static_cast<float>(pulse) : 0.0f;
        if (seen && vz != 0.0f) *seen = true;
        const auto o = v.step(t, vz, true);
        if (o.sample && wb::bumpJolt(o.accel) > 0.12) hit = true;
    }
    return hit;
}

int main() {
    // Codex's case: 60 Hz, a one-frame 1.2 m/s pulse at 60 phases: all caught
    // (the old heading gate caught 0 of 60 at a fixed heading).
    int hits = 0;
    for (int phase = 0; phase < 60; ++phase) hits += runPulse(60, 60, phase, 1.2);
    assert(hits == 60);
    // Rendering faster than physics (duplicate frames): still all caught, and
    // the duplicates never shorten dt into a false spike.
    hits = 0;
    for (int phase = 0; phase < 60; ++phase) hits += runPulse(144, 60, phase, 1.2);
    assert(hits == 60);
    // Rendering slower (30 FPS, physics 60): a one-physics-frame pulse falls
    // between two renders half the time (nothing can see those); every one a
    // frame does see is caught.
    hits = 0;
    for (int phase = 0; phase < 60; ++phase) hits += runPulse(30, 60, phase, 1.2);
    assert(hits >= 28 && hits <= 32);
    // A two-physics-frame hit (a real kerb lasts longer) is caught at 30 FPS too.
    {
        int caught = 0;
        for (int phase = 0; phase < 60; ++phase) {
            VerticalSampler v;
            bool hit = false;
            for (int i = 0; i < 400; ++i) {
                const double t = 1.0 + i / 30.0;
                const int f = static_cast<int>((t - 1.0) * 60.0 + 1e-6);
                const float vz = (f == phase + 30 || f == phase + 31) ? 1.2f : 0.0f;
                const auto o = v.step(t, vz, true);
                if (o.sample && wb::bumpJolt(o.accel) > 0.12) hit = true;
            }
            caught += hit;
        }
        assert(caught == 60);
    }
    // Irregular frame times (+-30%): every pulse a frame saw is caught (a long
    // frame can step over a one-frame pulse entirely; nothing sees those).
    {
        int seenCount = 0, caught = 0;
        for (int phase = 0; phase < 60; ++phase) {
            bool seen = false;
            const bool hit = runPulse(60, 60, phase, 1.2, 0.3, 7 + phase, &seen);
            seenCount += seen;
            caught += seen && hit;
            assert(!hit || seen);
        }
        assert(caught == seenCount && seenCount >= 40);
    }
    // A small pulse (road texture, not a bump): never a bump.
    hits = 0;
    for (int phase = 0; phase < 60; ++phase) hits += runPulse(60, 60, phase, 0.5);
    assert(hits == 0);

    // Slow change (weight transfer, a crest): no bump.
    {
        VerticalSampler v;
        bool hit = false;
        for (int i = 0; i < 600; ++i) {
            const double t = 1.0 + i / 60.0;
            const auto o = v.step(t, static_cast<float>(0.01 * i), true);
            if (o.sample && wb::bumpJolt(o.accel) > 0.12) hit = true;
        }
        assert(!hit);
    }
    // A long gap (pause) then a different vz: no spike, starts over.
    {
        VerticalSampler v;
        v.step(1.0, 0.0f, true);
        v.step(1.016, 0.0f, true);
        const auto o = v.step(3.0, 3.0f, true);
        assert(!o.sample);
        const auto n = v.step(3.016, 3.0f, true);
        assert(!n.sample);   // same value, under 50 ms: waits
    }
    // A lost reading: starts over, no spike on the next good one.
    {
        VerticalSampler v;
        v.step(1.0, 0.0f, true);
        v.step(1.016, 0.0f, false);
        const auto o = v.step(1.032, 2.0f, true);
        assert(!o.sample);
        const auto nan = v.step(1.048, NAN, true);
        assert(!nan.sample && !v.have);
    }
    // Held still: a sample every 50 ms (so the bounce settles), not every frame.
    {
        VerticalSampler v;
        int samples = 0;
        for (int i = 0; i < 61; ++i) samples += v.step(1.0 + i / 60.0, 0.0f, true).sample;
        assert(samples >= 15 && samples <= 21);
        assert(v.bounce == 0.0);
    }
    // Bounce: rough ground raises it, smooth ground lets it fall back.
    {
        VerticalSampler v;
        for (int i = 0; i < 120; ++i) v.step(1.0 + i / 60.0, (i % 2) ? 0.3f : -0.3f, true);
        const double rough = v.bounce;
        assert(rough > 0.4);
        for (int i = 120; i < 240; ++i) v.step(1.0 + i / 60.0, 0.0f, true);
        assert(v.bounce < rough * 0.2);
    }
    std::puts("Road feel tests passed.");
    return 0;
}
