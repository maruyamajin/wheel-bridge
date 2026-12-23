#pragma once

// Turbo sounds, made on the fly (no sound files): a spool whistle whose pitch
// and loudness follow the game's boost and engine speed, and the blow-off when
// you lift on boost. Pure maths into a buffer (tests/test_turbo_sound.cpp).

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb {

// Finds the moment the boost is let go: the throttle shut and the boost falling
// from a pressure worth hearing. The rev limiter shuts the throttle too, but the
// boost stays, so it doesn't count.
class BlowOff {
public:
    // Seconds since the last reading, throttle 0..1, boost -1..1. Returns 0, or how strong (0..1).
    double step(double dt, double throttle, double boost) {
        wait_ = std::max(0.0, wait_ - dt);
        peak_ = std::max(boost, peak_ - 1.5 * dt);      // the pressure of the last moment
        if (boost > 0.9 * peak_) armed_ = armed_ || boost > 0.4;
        if (!armed_ || throttle > 0.4 || wait_ > 0 || peak_ - boost < 0.3) return 0.0;
        const double strong = std::clamp(peak_, 0.0, 1.0);
        armed_ = false; wait_ = 1.0; peak_ = boost;
        return strong;
    }
private:
    double peak_ = -1, wait_ = 0;
    bool armed_ = false;
};

// The boost to sound like. At the rev limit the game shuts its throttle and
// lets the boost go although your foot is still down, so the whistle faded away
// in every drift held there. While the pedal is down at the limit in one gear,
// the pressure stays; a gear change or a lifted foot lets it go as before.
class HeldBoost {
public:
    // Seconds since the last reading, your pedal 0..1, the engine's own
    // throttle, its boost -1..1, revs 0..1 of the redline, the gear.
    double step(double dt, double pedal, double throttle, double boost, double revs, int gear) {
        top_ = revs > 0.95 ? 0.0 : std::min(10.0, top_ + dt);
        const bool same = gear == gear_ && gear != -1;
        gear_ = gear;
        let_ = false;
        if (pedal > 0.5 && same && top_ < 0.6 && revs > 0.8) {
            const double most = -1.0 + 2.0 * std::clamp((pedal - 0.3) / 0.6, 0.0, 1.0);   // a half lifted foot: less
            held_ = std::min(std::max(held_, boost), std::max(most, boost));
            holding_ = held_ > boost + 0.01 || throttle < pedal - 0.3;
            return held_;
        }
        let_ = holding_ && !(throttle > 0.4 && pedal > 0.5 && same);   // for the blow-off: the pressure goes now
        holding_ = false;
        held_ = boost;
        return boost;
    }
    bool letGo() const { return let_; }
private:
    double top_ = 10, held_ = -1;
    int gear_ = -1;
    bool holding_ = false, let_ = false;
};

class TurboSynth {
public:
    explicit TurboSynth(double rate = 44100) : rate_(rate) {}
    // What to sound like from now on: boost -1..1, engine speed 0..1 of the redline, volume 0..1.
    void set(double boost, double revs, double volume) {
        boostTo_ = std::clamp(boost, -1.0, 1.0);
        revsTo_ = std::clamp(revs, 0.0, 1.1);
        volumeTo_ = std::clamp(volume, 0.0, 1.0);
    }
    void blowOff(double strong) { blow_ = std::clamp(strong, 0.0, 1.0); blowAt_ = 0; }
    bool silent() const { return volume_ < 1e-4 || (level_ < 1e-4 && blow_ < 1e-3); }

    // Mono samples, -1..1.
    void render(float* out, int n) {
        const double dt = 1.0 / rate_, slow = 1 - std::exp(-dt / 0.06), quick = 1 - std::exp(-dt / 0.02);
        for (int i = 0; i < n; ++i) {
            // Everything glides: the game's readings come a few dozen times a second.
            boost_ += (boostTo_ - boost_) * slow;
            revs_ += (revsTo_ - revs_) * slow;
            volume_ += (volumeTo_ - volume_) * quick;
            const double push = std::clamp((boost_ + 0.15) / 1.15, 0.0, 1.0);
            const double want = push * push * (0.35 + 0.65 * revs_);
            level_ += (want - level_) * slow;
            // The shaft: up with the boost, and with the engine behind it.
            const double hz = 1700 + 2500 * push + 1000 * revs_;
            phase_ += hz * dt; phase_ -= std::floor(phase_);
            phase2_ += hz * 1.007 * dt; phase2_ -= std::floor(phase2_);
            const double white = noise();
            const double hiss = band(white, hz * 0.8, 1.2, a1_, a2_);
            double s = level_ * (0.10 * std::sin(kTwoPi * phase_) + 0.05 * std::sin(kTwoPi * phase2_) + 0.22 * hiss);
            if (blow_ > 1e-3) {
                // A sharp rush of air that sinks and flutters out.
                const double t = blowAt_;
                blowAt_ += dt;
                const double env = std::min(1.0, t / 0.008) * std::exp(-t / 0.13) * (0.8 + 0.2 * std::cos(kTwoPi * 24 * t));
                s += 1.1 * blow_ * env * band(white, 900 + 2600 * std::exp(-t / 0.10), 1.6, b1_, b2_);
                if (t > 0.9) blow_ = 0;
            }
            s *= volume_;
            out[i] = static_cast<float>(s / std::sqrt(1.0 + s * s));     // never past full scale
        }
    }
private:
    static constexpr double kTwoPi = 6.283185307179586;
    double noise() { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return seed_ / 2147483648.0 - 1.0; }
    // State-variable band-pass, steady at any of the pitches used here.
    double band(double in, double hz, double q, double& s1, double& s2) const {
        const double g = std::tan(3.141592653589793 * std::min(hz, 0.4 * rate_) / rate_), k = 1 / q;
        const double v1 = (s1 + g * (in - s2)) / (1 + g * (g + k)), v2 = s2 + g * v1;
        s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
        return k * v1;
    }
    double rate_;
    double boostTo_ = -1, revsTo_ = 0, volumeTo_ = 0;
    double boost_ = -1, revs_ = 0, volume_ = 0, level_ = 0, phase_ = 0, phase2_ = 0.3;
    double blow_ = 0, blowAt_ = 0, a1_ = 0, a2_ = 0, b1_ = 0, b2_ = 0;
    uint32_t seed_ = 0x2545F491;
};

}  // namespace wb
