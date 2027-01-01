#pragma once
// An engine's sound, made on the fly (no sound files) from the real one's revs, throttle and
// load. Every cylinder fires at its own moment of the two turns a cycle takes, into the pipe of
// its bank; the pipes echo, the intake breathes, and a lifted foot crackles. Heard over the
// game's own engine, which can't be turned down. Pure maths into a buffer (tests/test_engine_sound.cpp).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb::engine {
enum Kind { kAuto, kFour, kBoxer, kSix, kEight, kTen, kTwelve, kKinds };
inline const char* const kKindNames[kKinds] = {"By the car", "4 cylinders", "Boxer 4", "6 cylinders", "V8", "V10", "V12"};
struct Layout { int n; double strong[12]; int bank[12]; double pipe; };      // pipe: its echo, seconds
inline const Layout& layout(Kind k) {
    static const Layout all[kKinds] = {
        {},
        {4, {1, .96, 1, .97}, {0, 0, 0, 0}, 0.0036},
        {4, {1, .62, .95, .55}, {0, 1, 0, 1}, 0.0052},                               // pipes of unequal length: the beat
        {6, {1, .97, .98, 1, .96, .99}, {0, 1, 0, 1, 0, 1}, 0.0031},
        {8, {1, .9, .97, .8, 1, .85, .95, .82}, {0, 1, 0, 0, 1, 0, 1, 1}, 0.0047},     // crossplane: even in time, uneven in each pipe
        {10, {1, .98, 1, .97, .99, 1, .98, 1, .97, .99}, {0, 1, 0, 1, 0, 1, 0, 1, 0, 1}, 0.0022},
        {12, {1, .99, 1, .98, 1, .99, .98, 1, .99, 1, .98, 1}, {0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1}, 0.0024},
    };
    return all[k > kAuto && k < kKinds ? k : kSix];
}
// By the car's own numbers: how high it revs and how hard it pulls. The game doesn't say how
// many cylinders there are, so this is a choice, not a reading.
inline Kind choose(double redlineRpm, double torqueNm) {
    if (redlineRpm > 8300) return torqueNm > 330 ? kTen : kFour;
    if (torqueNm > 620 && redlineRpm > 7600) return kTwelve;
    if (torqueNm > 430) return kEight;
    return torqueNm > 270 ? kSix : kFour;
}

class Synth {
public:
    explicit Synth(double rate = 44100) : rate_(rate) {}
    // From now on. rpm; revs: 0..1 of the redline; throttle and load 0..1; inside: in the cabin.
    void set(Kind kind, double rpm, double revs, double throttle, double load, double volume, bool inside, double crackle) {
        kind_ = kind;
        rpmTo_ = std::clamp(rpm, 0.0, 20000.0); revsTo_ = std::clamp(revs, 0.0, 1.15);
        throttleTo_ = std::clamp(throttle, 0.0, 1.0); loadTo_ = std::clamp(load, 0.0, 1.2);
        volumeTo_ = rpmTo_ > 200 ? std::clamp(volume, 0.0, 1.0) : 0.0;
        insideTo_ = inside ? 1 : 0; crackle_ = std::clamp(crackle, 0.0, 1.0);
    }
    bool silent() const { return volume_ < 1e-4 && volumeTo_ <= 0; }
    // Adds to left and right samples, -1..1.
    void render(float* out, int n) {
        const Layout& l = layout(kind_);
        const double dt = 1.0 / rate_, kRev = glide(0.022), kPedal = glide(0.018), kVolume = glide(0.05), kAir = glide(0.12);
        for (int i = 0; i < n; ++i) {
            rpm_ += (rpmTo_ - rpm_) * kRev; revs_ += (revsTo_ - revs_) * kRev;
            throttle_ += (throttleTo_ - throttle_) * kPedal; load_ += (loadTo_ - load_) * kPedal;
            volume_ += (volumeTo_ - volume_) * kVolume; inside_ += (insideTo_ - inside_) * kAir;
            const double open = 0.18 + 0.82 * std::max(throttle_, 0.6 * load_);
            // The lifted foot: unburnt fuel goes off in the hot pipe, for a second and a half.
            if (throttle_ > 0.5 && revs_ > 0.35) hot_ = std::min(1.0, hot_ + dt / 0.5);
            else hot_ = std::max(0.0, hot_ - dt / (throttle_ < 0.15 ? 1.5 : 0.6));
            const double over = throttle_ < 0.15 && revs_ > 0.42 ? hot_ * std::clamp((revs_ - 0.42) / 0.25, 0.0, 1.0) * crackle_ : 0.0;

            phase_ += rpm_ / 120.0 * dt;
            if (phase_ >= 1) phase_ -= 1;
            double pipe[2] = {0, 0}, air = 0;
            for (int c = 0; c < l.n; ++c) {
                double x = phase_ - double(c) / l.n;
                if (x < 0) x += 1;
                if (x < was_[c]) {                                // this one fires now: no two bangs are the same
                    each_[c] = 1 + noise() * (0.05 + 0.10 * (1 - std::min(1.0, revs_ * 2)));
                    if (over > 0 && std::fabs(noise()) < 0.045 * over * 6.0 / l.n * 6) { pop_[l.bank[c]] = 0.5 + 0.7 * std::fabs(noise()); popAt_[l.bank[c]] = 0; }
                }
                was_[c] = x;
                const double deg = x * 720;
                if (deg > 300) continue;
                const double rise = deg < 22 ? 0.5 - 0.5 * std::cos(3.14159265358979 * deg / 22) : 1;
                const double p = rise * std::exp(-deg / 46) * l.strong[c] * each_[c];
                pipe[l.bank[c]] += p;
                air += p;
            }
            double side[2];
            const double white = noise();
            for (int b = 0; b < 2; ++b) {
                double s = pipe[b] * open * (1 + 0.20 * open * white);
                if (pop_[b] > 0) {
                    s += 1.9 * pop_[b] * over01(over) * std::exp(-popAt_[b] / 0.006) * (0.55 + 0.45 * noise());
                    if ((popAt_[b] += dt) > 0.05) pop_[b] = 0;
                }
                mean_[b] += (s - mean_[b]) * (kTwoPi * 22 * dt);      // no standing pressure
                s -= mean_[b];
                // The pipe: what reaches its open end comes back turned over and duller.
                const double e1 = back(b, l.pipe * (b ? 1.13 : 1)), e2 = back(b, l.pipe * 2.37);
                dull_[b] += (-0.46 * e1 + 0.20 * e2 - dull_[b]) * 0.45;
                const double in = s + dull_[b];
                line_[b][at_] = static_cast<float>(in);
                // Brighter the further the throttle is open and the higher it revs.
                const double cut = std::min(0.45 * rate_, 420 + 3900 * open * (0.35 + 0.65 * revs_) + 1500 * revs_ * revs_);
                const double k = 1 - std::exp(-kTwoPi * cut * dt);
                low_[b][0] += (in - low_[b][0]) * k; low_[b][1] += (low_[b][0] - low_[b][1]) * k;
                const double hard = 1.1 + 1.7 * open;
                side[b] = std::tanh(low_[b][1] * hard) / std::sqrt(hard);
            }
            at_ = (at_ + 1) % kLine;
            airMean_ += (air - airMean_) * (kTwoPi * 30 * dt);
            const double breath = band(white * 0.55 * std::max(0.0, air) + 0.35 * (air - airMean_), 260 + 620 * revs_, 1.1) * throttle_ * (0.25 + 0.75 * revs_);
            const double level = volume_ * (0.34 + 0.66 * open) * (0.55 + 0.45 * std::min(1.0, revs_));
            double lr[2] = {side[0] * 0.66 + side[1] * 0.34 + 0.55 * breath, side[1] * 0.66 + side[0] * 0.34 + 0.55 * breath};
            for (int b = 0; b < 2; ++b) {
                // In the cabin: the walls keep the top end out, and the floor hums.
                const double k = 1 - std::exp(-kTwoPi * 1150 * dt), kh = 1 - std::exp(-kTwoPi * 170 * dt);
                cabin_[b] += (lr[b] - cabin_[b]) * k; hum_[b] += (lr[b] - hum_[b]) * kh;
                const double in = cabin_[b] * 0.85 + 0.9 * hum_[b] + lr[b] * 0.14;
                const double s = (lr[b] + (in - lr[b]) * inside_) * level * 0.9;
                out[2 * i + b] += static_cast<float>(s / std::sqrt(1 + s * s));
            }
        }
    }
private:
    static constexpr double kTwoPi = 6.283185307179586;
    static constexpr int kLine = 2048;
    static double over01(double v) { return v > 0 ? 0.6 + 0.4 * v : 0.6; }
    double glide(double seconds) const { return 1 - std::exp(-1 / (rate_ * seconds)); }
    double noise() { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return seed_ / 2147483648.0 - 1.0; }
    double back(int b, double seconds) const {
        const double d = std::min(seconds * rate_, kLine - 3.0), f = d - std::floor(d);
        const int i = (at_ - int(d) + 2 * kLine) % kLine, j = (i - 1 + kLine) % kLine;
        return line_[b][i] * (1 - f) + line_[b][j] * f;
    }
    double band(double in, double hz, double q) {
        const double g = std::tan(3.141592653589793 * hz / rate_), k = 1 / q;
        const double v1 = (s1_ + g * (in - s2_)) / (1 + g * (g + k)), v2 = s2_ + g * v1;
        s1_ = 2 * v1 - s1_; s2_ = 2 * v2 - s2_;
        return k * v1;
    }
    double rate_;
    Kind kind_ = kSix;
    double rpmTo_ = 0, revsTo_ = 0, throttleTo_ = 0, loadTo_ = 0, volumeTo_ = 0, insideTo_ = 0, crackle_ = 0.5;
    double rpm_ = 800, revs_ = 0, throttle_ = 0, load_ = 0, volume_ = 0, inside_ = 0, hot_ = 0, phase_ = 0;
    double was_[12] = {}, each_[12] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    double pop_[2] = {}, popAt_[2] = {}, mean_[2] = {}, dull_[2] = {}, low_[2][2] = {}, cabin_[2] = {}, hum_[2] = {};
    double airMean_ = 0, s1_ = 0, s2_ = 0;
    float line_[2][kLine] = {};
    int at_ = 0;
    uint32_t seed_ = 0x1B56C4E9;
};
}  // namespace wb::engine
