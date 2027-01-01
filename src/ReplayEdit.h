#pragma once
#include <cstdio>

// What can be done with a replay (Replay.h) besides watching it: its marks (hits, drifts,
// jumps), cameras set along the way, a free camera, a file to keep it in, and the ghost
// of a drive to race against. Pure (tests/test_replay_edit.cpp). Metres, seconds, radians.

#include "Replay.h"
#include "Traffic.h"
#include <cstring>
#include <list>
#include <string>
#include <vector>

namespace wb::replay {

// ---------------------------------------------------------------------------
// Marks: the moments worth finding again.
struct Mark {
    enum Kind : uint8_t { kHit, kDrift, kJump };
    Kind kind = kHit;
    double t = 0, to = 0;
    double size = 0;                                   // the speed lost at once (m/s), the widest angle (degrees), the seconds in the air
};
inline double slideOf(const Sample& s) {               // degrees; 0 when slow or backwards
    const Vec own = rotate(cabin::conj(s.q), s.vel);
    const double flat = std::hypot(own.x, own.y);
    return flat < 6 || own.y < 0 ? 0 : std::fabs(std::atan2(own.x, own.y)) * 57.29578;
}
inline std::vector<Mark> findMarks(const Tape& tape, double from, double to) {
    std::vector<Mark> out;
    Mark drift, air;
    double driftSeen = -1e9, airSeen = -1e9, hitAt = -1e9;
    bool drifting = false, flying = false;
    size_t back = 0;
    auto endDrift = [&] { if (drifting && driftSeen - drift.t >= 0.9 && drift.size >= 18) { drift.to = driftSeen; out.push_back(drift); } drifting = false; };
    auto endAir = [&] { if (flying && airSeen - air.t >= 0.55) { air.to = airSeen; air.size = airSeen - air.t; out.push_back(air); } flying = false; };
    for (size_t i = 0; i < tape.size(); ++i) {
        const Sample& s = tape[i];
        if (s.t < from) continue;
        if (s.t > to) break;
        const double angle = s.is(kAir) ? 0 : slideOf(s);
        if (angle > 12) {
            if (drifting && s.t - driftSeen > 0.6) endDrift();
            if (!drifting) { drifting = true; drift = {Mark::kDrift, s.t, s.t, 0}; }
            driftSeen = s.t;
            drift.size = std::max(drift.size, angle);
        }
        if (s.is(kAir)) {
            if (flying && s.t - airSeen > 0.15) endAir();
            if (!flying) { flying = true; air = {Mark::kJump, s.t, s.t, 0}; }
            airSeen = s.t;
        }
        // A hit: more speed gone in a tenth of a second than brakes and tyres can take.
        while (back < i && tape[back].t < std::max(from, s.t - 0.13)) ++back;
        const Vec d = s.vel - tape[back].vel;
        const double lost = std::hypot(d.x, d.y), dt = s.t - tape[back].t;
        if (back < i && dt < 0.4 && lost > 2.2 + 16 * dt) {
            if (s.t - hitAt > 1.0) out.push_back({Mark::kHit, tape[back].t, s.t, lost});
            else for (auto it = out.rbegin(); it != out.rend(); ++it) if (it->kind == Mark::kHit) { it->size = std::max(it->size, lost); it->to = s.t; break; }
            hitAt = s.t;
        }
    }
    endDrift(); endAir();
    std::sort(out.begin(), out.end(), [](const Mark& a, const Mark& b) { return a.t < b.t; });
    return out;
}
constexpr double kMarkLead = 1.5;                      // a jump to a mark lands that long before it
// The next one after `t` (dir 1) or the one before (-1); -1: there is none.
inline int nextMark(const std::vector<Mark>& all, double t, int dir) {
    if (dir > 0) { for (size_t i = 0; i < all.size(); ++i) if (all[i].t - kMarkLead > t + 0.3) return static_cast<int>(i); return -1; }
    for (size_t i = all.size(); i-- > 0;) if (all[i].t - kMarkLead < t - 1.2) return static_cast<int>(i);
    return -1;
}

// ---------------------------------------------------------------------------
// Cameras set along the way: from `t` on this one, until the next.
struct Cut {
    double t = 0;
    int mode = 0;                                      // a TV camera mode (0: your own view); kSpot: a place of your own
    Vec eye;                                           // that place (kSpot and kGlide)
    double fov = 45;
};
constexpr int kInside = 20;                            // 21..: a recording view in the car
constexpr int kSpot = 100;
constexpr int kGlide = 101;                            // the same, and the camera glides there from the place before
constexpr size_t kCutsMost = 64;
// A place that is reached smoothly from the place before it (kGlide): where the camera is at t.
inline Cut placeAt(const std::vector<Cut>& all, int at, double t) {
    const size_t i = static_cast<size_t>(at);
    Cut c = all[i];
    if (c.mode < kSpot || i + 1 >= all.size() || all[i + 1].mode != kGlide) return c;
    const Cut& next = all[i + 1];
    const double k = std::clamp((t - c.t) / std::max(0.1, next.t - c.t), 0.0, 1.0), e = k * k * (3 - 2 * k);
    // Through the places before and after as well, so it doesn't stop at each of them.
    const Vec p0 = i > 0 && c.mode == kGlide && all[i - 1].mode >= kSpot ? all[i - 1].eye : c.eye, p3 = i + 2 < all.size() && all[i + 2].mode == kGlide ? all[i + 2].eye : next.eye;
    const bool passes = !(p0.x == c.eye.x && p0.y == c.eye.y && p0.z == c.eye.z), goes = !(p3.x == next.eye.x && p3.y == next.eye.y && p3.z == next.eye.z);
    if (!passes && !goes) c.eye = c.eye + (next.eye - c.eye) * e;
    else {
        const Vec m0 = passes ? (next.eye - p0) * 0.5 : Vec{}, m1 = goes ? (p3 - c.eye) * 0.5 : Vec{};
        const double k2 = k * k, k3 = k2 * k;
        c.eye = c.eye * (2 * k3 - 3 * k2 + 1) + m0 * (k3 - 2 * k2 + k) + next.eye * (3 * k2 - 2 * k3) + m1 * (k3 - k2);
    }
    c.fov += (next.fov - c.fov) * e;
    return c;
}
inline int cutAt(const std::vector<Cut>& all, double t) {
    int at = -1;
    for (size_t i = 0; i < all.size() && all[i].t <= t + 1e-6; ++i) at = static_cast<int>(i);
    return at;
}
inline bool setCut(std::vector<Cut>& all, const Cut& c) {
    for (Cut& o : all) if (std::fabs(o.t - c.t) < 0.4) { const double t = o.t; o = c; o.t = t; return true; }
    if (all.size() >= kCutsMost) return false;
    all.insert(std::upper_bound(all.begin(), all.end(), c.t, [](double t, const Cut& o) { return t < o.t; }), c);
    return true;
}

// ---------------------------------------------------------------------------
// The free camera. Yaw to the left, pitch up; the angles go to the game as (pitch, 0, yaw).
struct FreeInput { double right = 0, ahead = 0, up = 0, turn = 0, tilt = 0, zoom = 0; bool fast = false; };      // -1..1 each
struct FreeCam {
    Vec at, speed;
    double yaw = 0, pitch = 0, fov = 50;
    static constexpr double kReach = 90;               // m from the car: the world is only there around it
    void look(const Vec& eye, const Vec& target, double f) {
        at = eye; speed = {}; fov = std::clamp(f, 8.0, 90.0);
        const Vec d = target - eye;
        yaw = std::atan2(-d.x, d.y);
        pitch = std::clamp(std::atan2(d.z, std::max(0.01, std::hypot(d.x, d.y))), -1.5, 1.5);
    }
    Vec ahead() const { return {-std::sin(yaw) * std::cos(pitch), std::cos(yaw) * std::cos(pitch), std::sin(pitch)}; }
    void step(const FreeInput& in, double dt, const Vec& car) {
        dt = std::clamp(dt, 0.0, 0.1);
        const double slow = std::clamp(fov / 50, 0.2, 1.3);        // zoomed in, everything moves finer
        yaw = std::remainder(yaw - in.turn * 1.7 * slow * dt, 6.283185307179586);
        pitch = std::clamp(pitch + in.tilt * 1.3 * slow * dt, -1.5, 1.5);
        fov = std::clamp(fov * std::exp(-in.zoom * 0.9 * dt), 8.0, 90.0);
        const Vec right{std::cos(yaw), std::sin(yaw), 0};
        const Vec want = limited(right * in.right + ahead() * in.ahead + Vec{0, 0, in.up}, 1) * (in.fast ? 22.0 : 6.0);
        speed = speed + (want - speed) * (1 - std::exp(-dt / 0.09));
        at = car + limited(at + speed * dt - car, kReach);
    }
};

// ---------------------------------------------------------------------------
// The ghost: a drive to race against. It starts when you cross its line.
class GhostRace {
public:
    enum State { kOff, kWaiting, kRacing };
    enum Event { kNothing, kStarted, kFinished, kGone };
    struct Gate { Vec at, ahead; double t = 0; };
    double result = 0, before = 0;                     // the time just driven, and the ghost's

    // a, b: where the race begins and ends, seconds on the tape, when that is known (b 0: not).
    bool set(const Tape& tape, double from, double to, double a0 = 0, double b0 = 0) {
        *this = {};
        double way = 0;
        Vec last;
        for (double t = from; t <= to + 1e-9; t += 0.1) {
            const replay::State s = tape.at(t);
            if (!line_.empty()) way += cam::length(s.pos - last);
            last = s.pos;
            line_.push_back({t, s.pos, s.vel, way});
        }
        if (line_.size() < 50 || way < 60) { line_.clear(); return false; }
        // The gates: a few metres after it moved off, and before it came to a stop.
        size_t a = 0, b = line_.size() - 1;
        while (a < b && (line_[a].way < 4 || flat(line_[a].vel) < 1.5)) ++a;
        while (b > a && (way - line_[b].way < 4 || flat(line_[b].vel) < 1.5)) --b;
        if (b0 > a0) {
            auto at = [&](double t) { const auto i = static_cast<size_t>(std::clamp(std::lround((t - from) / 0.1), 0L, static_cast<long>(line_.size()) - 1)); const replay::State s = tape.at(t); line_[i].t = t; line_[i].pos = s.pos; line_[i].vel = s.vel; return i; };
            a = at(a0); b = at(b0);
        }
        if (b <= a || line_[b].t - line_[a].t < 4) { line_.clear(); return false; }
        first_ = a; last_ = b;
        state = kWaiting;
        return true;
    }
    State state = kOff;
    double length() const { return line_.empty() ? 0 : line_[last_].t - line_[first_].t; }
    double startT() const { return line_.empty() ? 0 : line_[first_].t; }
    double endT() const { return line_.empty() ? 0 : line_[last_].t; }
    Vec startAt() const { return line_.empty() ? Vec{} : line_[first_].pos; }
    Vec endAt() const { return line_.empty() ? Vec{} : line_[last_].pos; }
    // Your car is at the start already: off you go.
    void go(double clock) {
        if (state == kOff) return;
        state = kRacing; began_ = clock; time_ = 0; near_ = first_; delta_ = 0; lost_ = 0; seen_ = false; sector = 0;
    }
    void halt() { if (state == kRacing) state = kWaiting; }
    // The start or the finish somewhere else: at its line's nearest point to `at`. False: too far from it, or too little left.
    bool gate(const Vec& at, bool finish) {
        if (line_.empty()) return false;
        size_t best = 0;
        double least = 1e18;
        for (size_t i = 0; i < line_.size(); ++i) if (const double d = cam::length(line_[i].pos - at); d < least && (finish ? line_[i].t - line_[first_].t >= 4 : line_[last_].t - line_[i].t >= 4)) { least = d; best = i; }
        if (least > 25) return false;
        (finish ? last_ : first_) = best;
        state = kWaiting; sector = 0;
        return true;
    }
    static constexpr int kSectors = 3;
    int sector = 0;                                    // how many of them are behind you
    double sectorDelta = 0;                            // as you were at the end of the last one
    double elapsed() const { return time_; }
    double delta() const { return delta_; }            // + behind it, seconds
    double startedAt() const { return began_; }        // your clock at its start line

    // clock: seconds of the game's time. Once a tick, with your car.
    Event step(double clock, const Vec& pos, const Vec& vel) {
        const double dt = clock - clock_;
        const Vec was = pos_;
        const bool on = seen_ && dt > 0 && dt < 0.5 && cam::length(pos - was) < 3 + cam::length(vel) * dt * 2;
        const bool first = !seen_;
        clock_ = clock; pos_ = pos; seen_ = true;
        if (state == kOff) return kNothing;
        if (!on) { if (state == kRacing && dt != 0 && !first) { state = kWaiting; return kGone; } return kNothing; }
        double k = 0;
        // Over the start again: from the start, unless the drive itself comes by here (more laps than one).
        if (crossed(first_, was, pos, vel, k) && (state == kWaiting || (time_ > 3 && (near_ < first_ + 40 || length_(near_, pos) > 25)))) {
            state = kRacing; began_ = clock - dt * (1 - k); time_ = clock - began_; near_ = first_; delta_ = 0; lost_ = 0; sector = 0;
            return kStarted;
        }
        if (state != kRacing) return kNothing;
        time_ = clock - began_;
        // Where on its line you are: ahead of where you were, never far back.
        size_t best = near_;
        double least = 1e18;
        for (size_t i = near_ > first_ + 10 ? near_ - 10 : first_; i <= std::min(last_, near_ + 60); ++i) {
            const double d = cam::length(line_[i].pos - pos);
            if (d < least) { least = d; best = i; }
        }
        near_ = best;
        lost_ = least > 40 ? lost_ + dt : 0;
        if (lost_ > 5) { state = kWaiting; return kGone; }
        double at = line_[best].t;
        const double v2 = line_[best].vel.x * line_[best].vel.x + line_[best].vel.y * line_[best].vel.y;
        if (v2 > 1) at += std::clamp(((pos.x - line_[best].pos.x) * line_[best].vel.x + (pos.y - line_[best].pos.y) * line_[best].vel.y) / v2, -0.1, 0.1);
        delta_ = time_ - (at - line_[first_].t);
        if (sector < kSectors - 1 && line_[near_].way >= line_[first_].way + (line_[last_].way - line_[first_].way) * (sector + 1) / kSectors) { ++sector; sectorDelta = delta_; }
        if (near_ + 40 >= last_ && crossed(last_, was, pos, vel, k)) {
            result = clock - dt * (1 - k) - began_; before = length();
            delta_ = result - before;
            state = kWaiting;
            return kFinished;
        }
        return kNothing;
    }

private:
    struct Point { double t; Vec pos, vel; double way; };
    double length_(size_t i, const Vec& p) const {      // how far `p` is from its line about there
        double least = 1e18;
        for (size_t k = i > first_ + 10 ? i - 10 : first_; k <= std::min(last_, i + 60); ++k) least = std::min(least, cam::length(line_[k].pos - p));
        return least;
    }
    static double flat(const Vec& v) { return std::hypot(v.x, v.y); }
    bool crossed(size_t i, const Vec& a, const Vec& b, const Vec& vel, double& k) const {
        const Point& g = line_[i];
        const Vec f = along(i);
        const double d0 = (a.x - g.pos.x) * f.x + (a.y - g.pos.y) * f.y, d1 = (b.x - g.pos.x) * f.x + (b.y - g.pos.y) * f.y;
        if (!(d0 < 0 && d1 >= 0)) return false;
        k = d0 / (d0 - d1);
        const Vec at = a + (b - a) * k;
        const double side = std::fabs((at.x - g.pos.x) * f.y - (at.y - g.pos.y) * f.x), v = flat(vel);
        return side < 9 && std::fabs(at.z - g.pos.z) < 4 && v > 0.8 && (vel.x * f.x + vel.y * f.y) / v > 0.5;
    }
    // Which way it goes there, also where it stood.
    Vec along(size_t i) const {
        Vec d = line_[i].vel;
        if (flat(d) < 1) for (size_t k = i + 1; k < line_.size(); ++k) if (d = line_[k].pos - line_[i].pos; flat(d) > 2) break;
        if (flat(d) < 1) for (size_t k = i; k-- > 0;) if (d = line_[i].pos - line_[k].pos; flat(d) > 2) break;
        const double l = std::max(0.01, flat(d));
        return {d.x / l, d.y / l, 0};
    }
    std::vector<Point> line_;
    size_t first_ = 0, last_ = 0, near_ = 0;
    double clock_ = 0, began_ = 0, time_ = 0, delta_ = 0, lost_ = 0;
    Vec pos_;
    bool seen_ = false;
};

// ---------------------------------------------------------------------------
// A drive to keep: everything a replay needs, and its file.
struct Reel {
    Tape tape;
    Skies skies;
    std::list<traffic::Track> cars;
    std::vector<Cut> cuts;
    double from = 0, to = 0, in = 0, out = 0;          // what there is, and the part that is chosen
    uint64_t model = 0;
    std::vector<uint32_t> parts;                       // what the car was made of: paint, wheels, tuning (ViceHook's numbers)
    int id = 0;                                        // of an earlier drive that isn't in a file (0: it is)
    std::string car;                                   // its name
};

class Writer {
public:
    std::string out;
    template <class T> void put(T v) { static_assert(std::is_arithmetic_v<T>); char b[sizeof(T)]; std::memcpy(b, &v, sizeof b); out.append(b, sizeof b); }
    void vec(const Vec& v) { put(v.x); put(v.y); put(v.z); }
    void vecf(const Vec& v) { put(float(v.x)); put(float(v.y)); put(float(v.z)); }
    void text(const std::string& s) { const auto n = static_cast<uint16_t>(std::min<size_t>(s.size(), 200)); put(n); out.append(s, 0, n); }
};
class Reader {
public:
    explicit Reader(const std::string& s, size_t at = 0) : s_(s), at_(at) {}
    template <class T> T get() {
        T v{};
        if (s_.size() - at_ < sizeof(T)) { ok = false; at_ = s_.size(); return v; }
        std::memcpy(&v, s_.data() + at_, sizeof v); at_ += sizeof v;
        if constexpr (std::is_floating_point_v<T>) if (!std::isfinite(v)) { ok = false; v = 0; }
        return v;
    }
    Vec vec() { const double x = get<double>(), y = get<double>(), z = get<double>(); return {x, y, z}; }
    Vec vecf() { const float x = get<float>(), y = get<float>(), z = get<float>(); return {x, y, z}; }
    std::string text() { const size_t n = get<uint16_t>(); if (n > 200 || s_.size() - at_ < n) { ok = false; return {}; } std::string t = s_.substr(at_, n); at_ += n; return t; }
    // So many things of at least `each` bytes: can that be?
    size_t count(size_t most, size_t each) { const size_t n = get<uint32_t>(); if (n > most || n * each > s_.size() - at_) { ok = false; return 0; } return n; }
    bool done() const { return ok && at_ == s_.size(); }
    bool ok = true;
private:
    const std::string& s_;
    size_t at_;
};
inline uint32_t checkOf(const char* p, size_t n) {     // CRC-32
    uint32_t c = ~0u;
    for (size_t i = 0; i < n; ++i) { c ^= static_cast<uint8_t>(p[i]); for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1))); }
    return ~c;
}
constexpr char kFileMark[8] = {'W', 'B', 'R', 'E', 'P', 'L', 'A', 'Y'};
constexpr uint32_t kFileVersion = 3;                    // 3: the car's parts; 2: the weather in between two kinds, and the rain
constexpr size_t kFileMost = 96u << 20;

inline std::string writeReel(const Reel& r) {
    Writer w;
    w.put(r.model); w.text(r.car);
    w.put(static_cast<uint32_t>(std::min<size_t>(r.parts.size(), 1024)));
    for (size_t i = 0; i < r.parts.size() && i < 1024; ++i) w.put(r.parts[i]);
    w.put(r.from); w.put(r.to); w.put(r.in); w.put(r.out);
    size_t a = r.tape.before(r.from - 2), b = r.tape.before(r.to + 2);      // a little more at both ends
    if (!r.tape.size()) a = 1, b = 0;
    w.put(static_cast<uint32_t>(a <= b ? b - a + 1 : 0));
    for (size_t i = a; i <= b && i < r.tape.size(); ++i) {
        const Sample& s = r.tape[i];
        w.put(s.t); w.vec(s.pos); w.vecf(s.vel);
        w.put(float(s.q.x)); w.put(float(s.q.y)); w.put(float(s.q.z)); w.put(float(s.q.w));
        for (float e : s.euler) w.put(e);
        for (float v : {s.steer, s.gas, s.brake, s.revs, s.rim, s.nitro, s.spin}) w.put(v);
        w.put(s.gear); w.put(s.flags);
    }
    std::vector<Sky> skies;
    for (double t = r.from; t <= r.to; t += 1) { const Sky k = r.skies.at(t); if (k.ok() && (skies.empty() || k.t > skies.back().t)) skies.push_back(k); }
    w.put(static_cast<uint32_t>(skies.size()));
    for (const Sky& k : skies) { w.put(k.t); w.put(static_cast<int32_t>(k.seconds())); w.put(k.weather); w.put(k.next); w.put(k.mix); w.put(k.rain); }
    w.put(static_cast<uint32_t>(std::min(r.cuts.size(), kCutsMost)));
    for (size_t i = 0; i < r.cuts.size() && i < kCutsMost; ++i) { const Cut& c = r.cuts[i]; w.put(c.t); w.put(static_cast<int32_t>(c.mode)); w.vec(c.eye); w.put(c.fov); }
    std::vector<const traffic::Track*> cars;
    for (const auto& t : r.cars) if (t.model && !t.at.empty() && t.end() > r.from && t.start() < r.to) cars.push_back(&t);
    std::stable_sort(cars.begin(), cars.end(), [](auto* x, auto* y) { return x->nearest < y->nearest; });
    if (cars.size() > 150) cars.resize(150);
    w.put(static_cast<uint32_t>(cars.size()));
    for (const auto* t : cars) {
        w.put(t->model); w.put(t->driver); w.put(static_cast<uint8_t>(t->siren)); w.put(t->last); w.put(t->nearest);
        w.put(static_cast<uint32_t>(std::min<size_t>(t->parts.size(), 1024)));
        for (size_t i = 0; i < t->parts.size() && i < 1024; ++i) w.put(t->parts[i]);
        w.put(static_cast<uint32_t>(t->at.size()));
        for (const auto& m : t->at) { w.put(m.t); for (float v : m.pos) w.put(v); for (float v : m.vel) w.put(v); for (float v : m.q) w.put(v); for (float v : m.euler) w.put(v); }
    }
    Writer f;
    f.out.assign(kFileMark, sizeof kFileMark);
    f.put(kFileVersion); f.put(static_cast<uint32_t>(w.out.size())); f.put(checkOf(w.out.data(), w.out.size()));
    return f.out + w.out;
}
inline bool readReel(const std::string& file, Reel& r) {
    r = {};
    constexpr size_t kHead = sizeof kFileMark + 12;
    if (file.size() < kHead || file.size() > kFileMost || std::memcmp(file.data(), kFileMark, sizeof kFileMark) != 0) return false;
    Reader g(file, sizeof kFileMark);
    const uint32_t version = g.get<uint32_t>();
    if (version < 1 || version > kFileVersion || g.get<uint32_t>() != file.size() - kHead) return false;
    if (g.get<uint32_t>() != checkOf(file.data() + kHead, file.size() - kHead)) return false;
    r.model = g.get<uint64_t>(); r.car = g.text();
    if (version >= 3) { r.parts.resize(g.count(1024, 4)); for (uint32_t& p : r.parts) p = g.get<uint32_t>(); }
    r.from = g.get<double>(); r.to = g.get<double>(); r.in = g.get<double>(); r.out = g.get<double>();
    std::vector<Sample> all(g.count(200000, 80));
    double was = -1e18;
    for (Sample& s : all) {
        s.t = g.get<double>(); s.pos = g.vec(); s.vel = g.vecf();
        const float x = g.get<float>(), y = g.get<float>(), z = g.get<float>(), q = g.get<float>();
        s.q = cabin::normalized({x, y, z, q});
        for (float& e : s.euler) e = g.get<float>();
        for (float* v : {&s.steer, &s.gas, &s.brake, &s.revs, &s.rim, &s.nitro, &s.spin}) *v = g.get<float>();
        s.gear = g.get<int8_t>(); s.flags = g.get<uint8_t>();
        if (!(s.t > was) || cam::length(s.pos) > 1e5 || cam::length(s.vel) > 1000) return false;
        was = s.t;
    }
    if (!g.ok || all.size() < 2) return false;
    r.tape.fill(all);
    for (size_t n = g.count(20000, 16); n-- > 0 && g.ok;) {
        Sky k; k.t = g.get<double>(); const int s = g.get<int32_t>(); k.weather = g.get<uint32_t>();
        if (version >= 2) { k.next = g.get<uint32_t>(); k.mix = std::clamp(g.get<float>(), 0.0f, 1.0f); k.rain = g.get<float>(); }
        if (s < 0 || s >= 86400) return false;
        k.h = s / 3600; k.m = s / 60 % 60; k.s = s % 60;
        r.skies.add(k);
    }
    for (size_t n = g.count(kCutsMost, 40); n-- > 0 && g.ok;) {
        Cut c; c.t = g.get<double>(); c.mode = g.get<int32_t>(); c.eye = g.vec(); c.fov = std::clamp(g.get<double>(), 8.0, 90.0);
        if (c.mode < 0 || (c.mode > 40 && c.mode != kSpot && c.mode != kGlide)) return false;
        setCut(r.cuts, c);
    }
    int ids = 0;
    for (size_t n = g.count(400, 30); n-- > 0 && g.ok;) {
        r.cars.emplace_back();
        traffic::Track& t = r.cars.back();
        t.id = ++ids; t.open = false; t.looked = true;
        t.model = g.get<uint64_t>(); t.driver = g.get<uint64_t>(); t.siren = g.get<uint8_t>() != 0; t.last = g.get<double>(); t.nearest = g.get<double>();
        t.parts.resize(g.count(1024, 4)); for (uint32_t& p : t.parts) p = g.get<uint32_t>();
        const size_t looks = g.count(100000, 56);
        float last = -1e30f;
        for (size_t i = 0; i < looks; ++i) {
            traffic::Moment m; m.t = g.get<float>();
            for (float& v : m.pos) v = g.get<float>();
            for (float& v : m.vel) v = g.get<float>();
            for (float& v : m.q) v = g.get<float>();
            for (float& v : m.euler) v = g.get<float>();
            if (m.t < last) return false;
            last = m.t;
            t.at.push_back(m);
        }
    }
    if (!g.done() || !(r.to - r.from >= 1) || r.from < r.tape.start() - 1 || r.to > r.tape.end() + 1) return false;
    if (!(r.in >= r.from - 1e-6 && r.out <= r.to + 1e-6 && r.out - r.in >= 0.9)) { r.in = r.from; r.out = r.to; }
    return true;
}
// ---------------------------------------------------------------------------
// What the gallery says and shows about a drive. It is kept beside the replay's file
// (.wbcard), so the list doesn't have to read all of them.
struct Facts {
    double length = 0, way = 0, top = 0, widest = 0;   // s, m, m/s, degrees
    int drifts = 0, hits = 0, jumps = 0, cars = 0;
    uint64_t model = 0;
    bool liked = false;                                // a favourite
    bool tuned = false;                                // driven with a car setup, if only for a part
    std::string title;                                 // the name it was given
    struct Dot { float x = 0, y = 0; int kind = 0; };  // the way it went, seen from above; kind: 0 driven, 1 drifting, 2 a hit
    std::vector<Dot> line;
};
constexpr int kDots = 160;
constexpr size_t kTitleMost = 32;
inline bool tunedIn(const Tape& tape, double from, double to) {
    if (tape.empty()) return false;
    for (size_t i = tape.before(from), b = tape.before(to); i <= b && i < tape.size(); ++i) if (tape[i].flags & kTuned) return true;
    return false;
}
inline Facts factsOf(const Tape& tape, double from, double to) {
    Facts f;
    if (tape.empty() || !(to > from)) return f;
    f.length = to - from;
    const size_t a = tape.before(from), b = tape.before(to);
    f.tuned = tunedIn(tape, from, to);
    for (size_t i = a + 1; i <= b; ++i) { f.way += cam::length(tape[i].pos - tape[i - 1].pos); f.top = std::max(f.top, std::hypot(tape[i].vel.x, tape[i].vel.y)); }
    const auto marks = findMarks(tape, from, to);
    for (const Mark& m : marks) {
        if (m.kind == Mark::kDrift) { ++f.drifts; f.widest = std::max(f.widest, m.size); }
        else ++(m.kind == Mark::kHit ? f.hits : f.jumps);
    }
    for (int i = 0; i < kDots; ++i) {
        const double t = from + (to - from) * i / (kDots - 1), half = (to - from) / (kDots - 1) / 2;
        const State s = tape.at(t);
        Facts::Dot d{static_cast<float>(s.pos.x), static_cast<float>(s.pos.y), 0};
        for (const Mark& m : marks) if (m.kind == Mark::kDrift && t >= m.t && t <= m.to) d.kind = std::max(d.kind, 1); else if (m.kind == Mark::kHit && std::fabs(m.t - t) <= half) d.kind = 2;
        f.line.push_back(d);
    }
    return f;
}
inline std::string writeFacts(const Facts& f) {
    char b[200];
    std::snprintf(b, sizeof b, "wbcard 1 %.2f %.1f %.2f %.1f %d %d %d %d %llu %d\n", f.length, f.way, f.top, f.widest, f.drifts, f.hits, f.jumps, f.cars, static_cast<unsigned long long>(f.model), static_cast<int>(f.line.size()));
    std::string out = b;
    for (const auto& d : f.line) { std::snprintf(b, sizeof b, "%.1f %.1f %d\n", d.x, d.y, d.kind); out += b; }
    if (f.liked) out += "liked\n";
    if (f.tuned) out += "setup\n";
    if (!f.title.empty()) out += "title " + f.title.substr(0, kTitleMost) + "\n";
    return out;
}
inline bool readFacts(const std::string& text, Facts& f) {
    f = {};
    unsigned long long model = 0;
    int dots = 0, used = 0;
    if (std::sscanf(text.c_str(), "wbcard 1 %lf %lf %lf %lf %d %d %d %d %llu %d%n", &f.length, &f.way, &f.top, &f.widest, &f.drifts, &f.hits, &f.jumps, &f.cars, &model, &dots, &used) != 10) return false;
    for (double v : {f.length, f.way, f.top, f.widest}) if (!std::isfinite(v) || v < 0 || v > 1e7) return false;
    for (int v : {f.drifts, f.hits, f.jumps, f.cars}) if (v < 0 || v > 100000) return false;
    if (dots < 0 || dots > 1000) return false;
    f.model = model;
    const char* p = text.c_str() + used;
    for (int i = 0; i < dots; ++i) {
        Facts::Dot d;
        if (std::sscanf(p, "%f %f %d%n", &d.x, &d.y, &d.kind, &used) != 3 || !std::isfinite(d.x) || !std::isfinite(d.y)) return false;
        p += used;
        f.line.push_back(d);
    }
    f.liked = std::strstr(p, "\nliked\n") != nullptr;
    f.tuned = std::strstr(p, "\nsetup\n") != nullptr;
    if (const char* q = std::strstr(p, "\ntitle ")) {
        for (q += 7; *q && *q != '\n' && *q != '\r' && f.title.size() < kTitleMost; ++q) if (*q >= 32 && *q < 127) f.title += *q;
    }
    return true;
}
// A picture to draw lines on: a dark ground with a faint grid.
class Canvas {
public:
    const int w, h;
    Canvas(int wide, int high) : w(wide), h(high), r_(static_cast<size_t>(wide) * high), g_(r_), b_(r_) {
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const float k = 1 - 0.45f * y / h, grid = x % 40 == 20 || y % 40 == 20 ? 7.0f : 0.0f;
            r_[i] = 22 * k + grid; g_[i] = 27 * k + grid; b_[i] = 36 * k + grid;
        }
    }
    // Half as wide as `wide` to either side, round at its ends. c: 0xRRGGBB, strong: 0..1.
    void stroke(double ax, double ay, double bx, double by, double wide, uint32_t c, double strong) {
        const int x0 = std::max(0, static_cast<int>(std::min(ax, bx) - wide - 1)), x1 = std::min(w - 1, static_cast<int>(std::max(ax, bx) + wide + 2));
        const int y0 = std::max(0, static_cast<int>(std::min(ay, by) - wide - 1)), y1 = std::min(h - 1, static_cast<int>(std::max(ay, by) + wide + 2));
        const double dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy;
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const double t = l > 0 ? std::clamp(((x - ax) * dx + (y - ay) * dy) / l, 0.0, 1.0) : 0;
            const float k = static_cast<float>(strong * std::clamp(wide - std::hypot(x - ax - dx * t, y - ay - dy * t) + 0.5, 0.0, 1.0));
            if (k <= 0) continue;
            const size_t i = static_cast<size_t>(y) * w + x;
            r_[i] += (((c >> 16) & 255) - r_[i]) * k; g_[i] += (((c >> 8) & 255) - g_[i]) * k; b_[i] += ((c & 255) - b_[i]) * k;
        }
    }
    std::vector<uint32_t> pixels() const {
        std::vector<uint32_t> out(r_.size());
        auto byte = [](float v) { return static_cast<uint32_t>(std::lround(std::clamp(v, 0.0f, 255.0f))); };
        for (size_t i = 0; i < out.size(); ++i) out[i] = 0xFF000000u | byte(r_[i]) << 16 | byte(g_[i]) << 8 | byte(b_[i]);
        return out;
    }
private:
    std::vector<float> r_, g_, b_;
};
// The way as a picture, north up: premultiplied 0xAARRGGBB, row after row. rgb: the line's colour.
inline std::vector<uint32_t> mapPicture(const Facts& f, int w, int h, uint32_t rgb) {
    Canvas c(w, h);
    auto stroke = [&](double ax, double ay, double bx, double by, double wide, uint32_t rgb_, double strong) { c.stroke(ax, ay, bx, by, wide, rgb_, strong); };
    if (f.line.size() > 1) {
        float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f;
        for (const auto& d : f.line) { lx = std::min(lx, d.x); hx = std::max(hx, d.x); ly = std::min(ly, d.y); hy = std::max(hy, d.y); }
        const double size = std::min((w - 0.2 * w) / std::max(20.0f, hx - lx), (h - 0.28 * h) / std::max(20.0f, hy - ly));
        auto px = [&](const Facts::Dot& d) { return w / 2.0 + (d.x - (lx + hx) / 2) * size; };
        auto py = [&](const Facts::Dot& d) { return h * 0.46 - (d.y - (ly + hy) / 2) * size; };
        for (int pass = 0; pass < 2; ++pass) for (size_t i = 1; i < f.line.size(); ++i) {
            const auto &a = f.line[i - 1], &z = f.line[i];
            stroke(px(a), py(a), px(z), py(z), pass ? 1.6 : 4.0, pass ? (a.kind == 1 && z.kind >= 1 ? 0xFFC23A : rgb) : 0x05070A, pass ? 1 : 0.6);
        }
        for (const auto& d : f.line) if (d.kind == 2) stroke(px(d), py(d), px(d), py(d), 3.4, 0xFF4B3E, 1);
        const auto &a = f.line.front(), &z = f.line.back();
        stroke(px(a), py(a), px(a), py(a), 4.2, 0xFFFFFF, 1); stroke(px(a), py(a), px(a), py(a), 2.2, 0x14181F, 1);
        stroke(px(z), py(z), px(z), py(z), 3.6, 0xFFFFFF, 1);
    }
    return c.pixels();
}
}  // namespace wb::replay
