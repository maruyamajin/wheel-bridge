#pragma once

// The moments worth watching again, found in a recorded drive (Replay.h), and two drives
// along the same road laid side by side. It only reads what was recorded: nothing here
// touches the driving, the drift meter or its records. What can't be told from the
// recording is left out (near misses: only the cars' middles are known).
// Pure (tests/test_moments.cpp). Metres, seconds; angles in degrees.

#include "ReplayEdit.h"

namespace wb::replay {

struct Moment {
    enum Kind { kBest, kLongest, kSave, kReverse, kSwitch, kLaunch, kKick, kKinds };
    Kind kind = kBest;
    double t = 0, to = 0;                              // from when to when it happened
    double value = 0;                                  // what counts for its kind: degrees, seconds, percent of the speed kept
    double speed = 0;                                  // m/s
    double from() const { return t - 3; }              // the clip around it
    double until() const { return to + 2; }
};
constexpr const char* kMomentNames[Moment::kKinds] = {"Best drift", "Longest drift", "Biggest save", "Reverse entry", "Cleanest switch", "Fastest launch", "Clutch kick"};

// The drive, twenty times a second: how the car stands to the way it goes.
struct Look {
    double t = 0, v = 0, ahead = 0, slip = 0;          // m/s; + forwards; degrees, -180..180, + when it slides to its right
    double yaw = 0;                                    // degrees since the start, without jumps
    bool ok = true;                                    // on the ground, no hit about, no hole in the recording
};
constexpr double kLookStep = 0.05;
inline std::vector<Look> looks(const Tape& tape, double from, double to) {
    std::vector<Look> all;
    if (tape.empty() || to - from < 1) return all;
    std::vector<double> bad;
    for (const Mark& m : findMarks(tape, from, to)) if (m.kind == Mark::kHit) bad.push_back(m.t);
    std::vector<std::pair<double, double>> holes;
    for (size_t i = std::max<size_t>(1, tape.before(from)); i < tape.size() && tape[i].t < to + 0.5; ++i) if (tape[i].t - tape[i - 1].t > 0.4) holes.push_back({tape[i - 1].t, tape[i].t});
    cabin::Quat was = tape.at(from).q;
    double yaw = 0;
    for (double t = from; t <= to; t += kLookStep) {
        const State s = tape.at(t);
        const Vec own = rotate(cabin::conj(s.q), s.vel);
        Look k;
        k.t = t; k.v = std::hypot(own.x, own.y); k.ahead = own.y;
        k.slip = k.v > 2 ? std::atan2(own.x, own.y) * 57.29578 : 0;
        yaw += turnBetween(was, s.q).z * 57.29578; was = s.q;
        k.yaw = yaw;
        k.ok = !s.is(kAir);
        for (double b : bad) k.ok = k.ok && !(t > b - 0.3 && t < b + 1.0);
        for (const auto& h : holes) k.ok = k.ok && !(t > h.first - 0.05 && t < h.second + 0.05);
        all.push_back(k);
    }
    return all;
}
inline double unwrap(double a, double near_) { while (a - near_ > 180) a -= 360; while (a - near_ < -180) a += 360; return a; }

inline std::vector<Moment> findMoments(const Tape& tape, double from, double to) {
    std::vector<Moment> out;
    const std::vector<Look> l = looks(tape, from, to);
    const int n = static_cast<int>(l.size());
    if (n < 40) return out;
    auto clean = [&](int a, int b) { for (int i = std::max(0, a); i <= std::min(n - 1, b); ++i) if (!l[size_t(i)].ok) return false; return true; };
    auto L = [&](int i) -> const Look& { return l[static_cast<size_t>(std::clamp(i, 0, n - 1))]; };
    auto steps = [](double s) { return static_cast<int>(std::lround(s / kLookStep)); };

    // The slides: past 10 degrees, small gaps closed (from one side to the other it goes through none).
    struct Slide { int a, b; };
    std::vector<Slide> slides;
    for (int i = 0; i < n; ++i) {
        const double s = std::fabs(L(i).slip);
        if (!(L(i).v > 6 && s > 10)) continue;
        if (!slides.empty() && i - slides.back().b <= steps(0.5)) slides.back().b = i; else slides.push_back({i, i});
    }
    Moment best, longest, save, turn;
    double bestScore = 0, turnLoss = 1e9;
    std::vector<Moment> reverse;
    for (const Slide& s : slides) {
        const double secs = (s.b - s.a) * kLookStep;
        double most = 0, sum = 0, sq = 0, v = 0;
        for (int i = s.a; i <= s.b; ++i) { const double x = std::fabs(L(i).slip); most = std::max(most, x); sum += x; sq += x * x; v += L(i).v; }
        const int count = s.b - s.a + 1;
        const double mean = sum / count, spread = std::sqrt(std::max(0.0, sq / count - mean * mean));
        v /= count;
        const int after = s.b + steps(1.0);
        const bool exits = after < n && std::fabs(L(after).slip) < 10 && L(after).ahead > 5;      // it drove on, forwards
        const bool whole = clean(s.a, after);

        if (whole && exits && most < 90 && secs >= 1.5) {
            const double score = secs * v * mean / (1 + spread / 12);
            if (score > bestScore) { bestScore = score; best = {Moment::kBest, L(s.a).t, L(s.b).t, most, v}; }
            if (secs > longest.value) longest = {Moment::kLongest, L(s.a).t, L(s.b).t, secs, v};
        }
        // A save: the angle ran away, quickly and far, and came back with the speed kept.
        if (most < 110) for (int i = s.a + steps(0.3); i <= s.b; ++i) {
            const double x = std::fabs(L(i).slip);
            if (x < 40 || x < std::fabs(L(i - 1).slip) || x < std::fabs(L(i + 1).slip)) continue;                       // (a top)
            const double grew = x - std::fabs(L(i - steps(0.4)).slip);
            if (grew < 14) continue;
            int back = i;
            while (back < n && back - i <= steps(3) && !(std::fabs(L(back).slip) < 15 && L(back).ahead > 5)) ++back;
            if (back >= n || back - i > steps(3) || back - i < steps(0.15)) continue;
            const double kept = L(back).v / std::max(1.0, L(i).v);
            const bool swapped = L(back + steps(0.6)).slip * L(i).slip < 0 && std::fabs(L(back + steps(0.6)).slip) > 35;      // (thrown to the other side: not caught)
            if (kept < 0.6 || swapped || !clean(i - steps(1), back + steps(0.5))) continue;
            if (x > save.value) save = {Moment::kSave, L(i - steps(0.4)).t, L(back).t, x, L(i).v};
        }
        // Backwards in: it came forwards, slid past 90 degrees for a while, and then came back
        // to a slide forwards on the same side. Going round is a spin, however wide.
        if (most > 90) {
            int over = s.a;
            while (over <= s.b && std::fabs(L(over).slip) <= 90) ++over;
            int start = over;
            while (start > 0 && over - start < steps(2.5) && std::fabs(L(start).slip) > 30) --start;
            const double side = L(over).slip > 0 ? 1 : -1;
            if (std::fabs(L(start).slip) <= 30 && L(start).ahead > 10 && over - start >= 2) {
                double angle = L(over).slip, wide = 0;
                int i = over, beyond = 0;
                bool ok = true;
                for (; i < n && i - over < steps(6); ++i) {        // until it is well forwards again
                    angle = unwrap(L(i).slip, angle);
                    wide = std::max(wide, side * angle);
                    beyond += side * angle > 90;
                    if (side * angle > 165 || L(i).v < 5) { ok = false; break; }
                    if (side * angle < 60) break;
                }
                const int end = i;
                ok = ok && end < n && end - over < steps(6) && side * angle < 60 && side * angle > -10 && beyond >= steps(0.3);
                // And it stays caught for a second, still going.
                double far_ = 0;
                for (int k = end; ok && k <= end + steps(1.2); ++k) { if (k >= n) { ok = false; break; } far_ = std::max(far_, std::fabs(L(k).slip)); if (L(k).ahead < 4) ok = false; }
                // The car itself came back too: it didn't go on round.
                const double went = std::fabs(L(end).yaw - L(start).yaw);
                if (ok && far_ < 80 && went < 200 && clean(start, end + steps(1.2))) reverse.push_back({Moment::kReverse, L(start).t, L(end).t, wide, L(start).v});
            }
        }
        // From one side to the other.
        for (int i = s.a; i <= s.b; ++i) {
            if (L(i).slip * L(i + 1).slip > 0 || std::fabs(L(i).slip) > 60) continue;
            int a = i, b = i + 1;
            while (a > s.a && std::fabs(L(a).slip) < 18 && i - a < steps(0.9)) --a;
            while (b < s.b && std::fabs(L(b).slip) < 18 && b - i < steps(0.9)) ++b;
            const double sa = L(a).slip, sb = L(b).slip;
            if (std::fabs(sa) < 18 || std::fabs(sb) < 18 || sa * sb > 0) continue;
            bool held = true;
            for (int k = 0; k < steps(0.4); ++k) held = held && L(a - k).slip * sa > 0 && std::fabs(L(a - k).slip) > 10 && L(b + k).slip * sb > 0 && std::fabs(L(b + k).slip) > 10 && std::fabs(L(b + k).slip) < 75;
            const double loss = 100 * (1 - L(b).v / std::max(1.0, L(a).v));
            if (!held || !clean(a - steps(0.4), b + steps(0.4)) || loss > 25) continue;
            if (loss < turnLoss) { turnLoss = loss; turn = {Moment::kSwitch, L(a).t, L(b).t, std::max(0.0, loss), L(a).v}; }
        }
    }
    if (bestScore > 0) out.push_back(best);
    if (longest.value > 2 && std::fabs(longest.t - best.t) > 0.5) out.push_back(longest);
    if (save.value > 0) out.push_back(save);
    for (const Moment& m : reverse) out.push_back(m);
    if (turnLoss < 1e9) out.push_back(turn);

    // From standing to 100 km/h, without lifting off for long, a hit, a jump or a hole.
    Moment launch;
    constexpr double kTop = 100 / 3.6;
    for (int i = 0, still = -1; i < n; ++i) {
        if (L(i).v < 0.8) { still = i; continue; }
        if (still < 0) continue;
        if (!L(i).ok || L(i).ahead < -1 || (std::fabs(L(i).slip) > 25 && L(i).v > 6) || L(i).v < L(i - steps(0.5)).v - 1.5) { still = -1; continue; }
        if (L(i).v >= kTop) { const double secs = (i - still) * kLookStep; if (launch.value <= 0 || secs < launch.value) launch = {Moment::kLaunch, L(still).t, L(i).t, secs, kTop}; still = -1; }
    }
    if (launch.value > 0 && launch.value < 25) out.push_back(launch);

    // A clutch kick: the engine set free for a moment with the gas held, in the same gear before
    // and after, and the driven wheels spin up as it comes back. Only a wheel with a clutch tells.
    Moment kick;
    for (size_t i = std::max<size_t>(1, tape.before(from)); i + 1 < tape.size() && tape[i].t < to; ++i) {
        if (!tape[i].is(kRim) || !tape[i].is(kFree) || tape[i - 1].is(kFree)) continue;
        size_t k = i;
        while (k + 1 < tape.size() && tape[k].is(kFree) && tape[k].t - tape[i].t < 0.7) ++k;
        const double secs = tape[k].t - tape[i].t;
        if (tape[k].is(kFree) || secs < 0.04 || secs > 0.6 || tape[i - 1].gear < 1 || tape[k].gear != tape[i - 1].gear || cam::length(tape[i].vel) < 5) continue;
        bool gas = true;
        for (size_t j = i; j <= k; ++j) gas = gas && tape[j].gas > 0.3f;
        double spun = 0;
        for (size_t j = k; j < tape.size() && tape[j].t < tape[k].t + 0.6; ++j) spun = std::max(spun, double(tape[j].spin) - tape[i - 1].spin);
        if (gas && spun > 2 && spun > kick.value) kick = {Moment::kKick, tape[i].t, tape[k].t + 0.6, spun, cam::length(tape[i].vel)};
    }
    if (kick.value > 0) out.push_back(kick);
    std::stable_sort(out.begin(), out.end(), [](const Moment& a, const Moment& b) { return a.t < b.t; });
    return out;
}
inline std::string momentText(const Moment& m, bool mph) {
    char b[80];
    const double v = m.speed * (mph ? 2.236936 : 3.6);
    const char* u = mph ? "mph" : "km/h";
    switch (m.kind) {
        case Moment::kBest: std::snprintf(b, sizeof b, "%.0f degrees, %.1f s, %.0f %s", m.value, m.to - m.t, v, u); break;
        case Moment::kLongest: std::snprintf(b, sizeof b, "%.1f s, %.0f %s", m.value, v, u); break;
        case Moment::kSave: case Moment::kReverse: std::snprintf(b, sizeof b, "%.0f degrees at %.0f %s", m.value, v, u); break;
        case Moment::kSwitch: std::snprintf(b, sizeof b, "%.0f%% of the speed lost, %.0f %s", m.value, v, u); break;
        case Moment::kLaunch: std::snprintf(b, sizeof b, "0 to %.0f %s in %.2f s", v, u, m.value); break;
        default: std::snprintf(b, sizeof b, "at %.0f %s", v, u); break;
    }
    return b;
}

// ---------------------------------------------------------------------------
// Two drives along the same road, metre by metre of the first one.
struct Pair {
    double way = 0, ta = 0, tb = 0;                    // how far along the first; the time in each
    double delta = 0;                                  // + the second one is behind, seconds since they started side by side
    bool ok = false;                                   // the second one came by here
};
struct Compared {
    std::vector<Pair> at;
    double shared = 0;                                 // 0..1: how much of the first one's way they share
    double first = -1;                                 // where they first differ for real: the first one's time, -1 nowhere
    std::string why;                                   // and in what
    bool ok() const { return shared > 0.3 && at.size() > 10; }
};
inline Compared compare(const Tape& a, double a0, double a1, const Tape& b, double b0, double b1) {
    Compared c;
    if (a.empty() || b.empty()) return c;
    struct Spot { double t; Vec pos, dir; double v; };
    auto lay = [](const Tape& tape, double from, double to, double each) {          // a spot every so many metres
        std::vector<Spot> all;
        for (double t = from; t <= to; t += 0.02) {
            const State s = tape.at(t);
            const double v = std::hypot(s.vel.x, s.vel.y);
            if (!all.empty() && cam::length(s.pos - all.back().pos) < each) continue;
            all.push_back({t, s.pos, v > 1 ? Vec{s.vel.x / v, s.vel.y / v, 0} : all.empty() ? Vec{} : all.back().dir, v});
        }
        return all;
    };
    const auto A = lay(a, a0, a1, 4), B = lay(b, b0, b1, 1);
    if (A.size() < 10 || B.size() < 40) return c;
    auto fits = [](const Spot& x, const Spot& y) { return cam::length(x.pos - y.pos) < 14 && std::fabs(x.pos.z - y.pos.z) < 4 && x.dir.x * y.dir.x + x.dir.y * y.dir.y > 0.4; };      // (not the other lane of a hairpin, nor the bridge above)
    size_t near_ = 0;
    bool on = false;
    double way = 0, ta0 = 0, tb0 = 0;
    int good = 0, lost = 0;
    for (size_t i = 0; i < A.size(); ++i) {
        if (i) way += cam::length(A[i].pos - A[i - 1].pos);
        size_t best = B.size();
        double least = 1e18;
        const size_t lo = on ? near_ : 0, hi = on ? std::min(B.size(), near_ + 60 + static_cast<size_t>(std::min(lost, 100)) * 6) : B.size();       // on from where it was: a road that crosses itself stays in order
        for (size_t k = lo; k < hi; ++k) if (fits(A[i], B[k])) { const double d = cam::length(A[i].pos - B[k].pos); if (d < least) { least = d; best = k; } else if (!on && least < 6 && d > least + 20) break; }
        Pair p;
        p.way = way; p.ta = A[i].t;
        if (best < B.size()) {
            const Vec off = A[i].pos - B[best].pos;
            p.tb = B[best].t + std::clamp((off.x * B[best].dir.x + off.y * B[best].dir.y) / std::max(2.0, B[best].v), -0.3, 0.3);
            if (!on) { on = true; ta0 = p.ta; tb0 = p.tb; }
            near_ = best; lost = 0;
            p.ok = true;
            p.delta = (p.tb - tb0) - (p.ta - ta0);
            ++good;
        } else ++lost;
        c.at.push_back(p);
    }
    c.shared = double(good) / A.size();
    // The first place where it is more than a wobble: for 15 m on end, by a good deal.
    for (size_t i = 0; i + 4 < c.at.size() && c.first < 0; ++i) {
        int v = 0, brake = 0, gas = 0, steer = 0, angle = 0;
        bool all = true;
        for (size_t k = i; k < i + 4; ++k) {
            if (!c.at[k].ok) { all = false; break; }
            const State x = a.at(c.at[k].ta), y = b.at(c.at[k].tb);
            const double vx = std::hypot(x.vel.x, x.vel.y), vy = std::hypot(y.vel.x, y.vel.y);
            v += std::fabs(vx - vy) > 2.5 + 0.08 * vx; brake += std::fabs(x.brake - y.brake) > 0.35; gas += std::fabs(x.gas - y.gas) > 0.45;
            steer += std::fabs(x.steer - y.steer) > 0.35; angle += std::fabs(slideOf(x) - slideOf(y)) > 12;
        }
        if (!all || c.at[i].way < 8) continue;
        const char* why = brake == 4 ? "the brake" : gas == 4 ? "the gas" : steer == 4 ? "the steering" : angle == 4 ? "the angle" : v == 4 ? "the speed" : nullptr;
        if (why) { c.first = c.at[i].ta; c.why = why; }
    }
    return c;
}
}  // namespace wb::replay
