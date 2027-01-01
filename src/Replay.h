#pragma once

// Replay: the last minutes of your drive are kept as you go, and the same car
// can drive them again on the real road, to be watched from the TV cameras
// (menu: Replay). Here: the tape, what to ask of the car at each moment, the
// game's clock and the order of things on the screen. The game's side is in
// Replay.inl. World axes: x east, y north, z up; metres, seconds, radians.
// Pure (tests/test_replay.cpp).

#include "CabinWheel.h"
#include "Camera.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <vector>

namespace wb::replay {
using cabin::Quat;
using cam::Vec;

// ---------------------------------------------------------------------------
// Directions. A quaternion turns the car's own axes (x right, y forward, z up)
// into the world's.
inline Quat fromBasis(const cam::Basis& b) {
    const double m00 = b.r.x, m10 = b.r.y, m20 = b.r.z, m01 = b.f.x, m11 = b.f.y, m21 = b.f.z, m02 = b.u.x, m12 = b.u.y, m22 = b.u.z;
    Quat q;
    if (const double tr = m00 + m11 + m22; tr > 0) {
        const double s = std::sqrt(tr + 1) * 2;
        q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, s / 4};
    } else if (m00 > m11 && m00 > m22) {
        const double s = std::sqrt(1 + m00 - m11 - m22) * 2;
        q = {s / 4, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s};
    } else if (m11 > m22) {
        const double s = std::sqrt(1 + m11 - m00 - m22) * 2;
        q = {(m01 + m10) / s, s / 4, (m12 + m21) / s, (m02 - m20) / s};
    } else {
        const double s = std::sqrt(1 + m22 - m00 - m11) * 2;
        q = {(m02 + m20) / s, (m12 + m21) / s, s / 4, (m10 - m01) / s};
    }
    return cabin::normalized(q);
}
inline Vec rotate(const Quat& q, const Vec& v) {
    const Vec u{q.x, q.y, q.z};
    const Vec t = cam::cross(u, v) * 2.0;
    return v + t * q.w + cam::cross(u, t);
}
// The turn from one direction to another: its axis in the world times its angle.
inline Vec turnBetween(const Quat& from, const Quat& to) {
    Quat d = cabin::mul(to, cabin::conj(from));
    if (d.w < 0) d = {-d.x, -d.y, -d.z, -d.w};
    const double s = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    const double k = s < 1e-9 ? 2.0 : 2 * std::atan2(s, d.w) / s;
    return {d.x * k, d.y * k, d.z * k};
}
inline Quat turned(const Quat& q, const Vec& by) {           // `by` as turnBetween gives it
    const double a = cam::length(by);
    if (a < 1e-12) return q;
    const double s = std::sin(a / 2) / a;
    return cabin::normalized(cabin::mul(Quat{by.x * s, by.y * s, by.z * s, std::cos(a / 2)}, q));
}
inline Vec limited(const Vec& v, double most) {
    const double l = cam::length(v);
    return l > most ? v * (most / l) : v;
}

// ---------------------------------------------------------------------------
// One moment of the drive.
enum Flag : uint8_t {
    kHand = 1,        // the handbrake
    kHorn = 2,        // the horn, or nitro where there is some
    kBackwards = 4,   // the gas drives it backwards
    kFree = 8,        // no drive to the wheels: clutch in, or neutral
    kAir = 16,
    kRim = 32,        // the driver's own wheel is known
    kTuned = 64,      // the car had a setup of its own (Car setup), not its stock one
};
struct Sample {
    double t = 0;
    Vec pos, vel;
    Quat q;
    float euler[3] = {};                               // the game's own three numbers for the direction, handed back as they came
    float steer = 0, gas = 0, brake = 0;               // as the car took them: -1 left..1 right, 0..1
    float revs = 0, rim = 0;                           // rad/s; the driver's wheel, degrees
    float nitro = -1, spin = 0;                        // nitro left, 0..1 (-1 not known); how much faster than the road the driven wheels turn, m/s
    int8_t gear = -1;                                  // 0 reverse, 1.. forward, -1 neutral or not known
    uint8_t flags = 0;
    bool is(Flag f) const { return (flags & f) != 0; }
};
struct State : Sample { Vec turn; };                   // turn: rad/s about the world's axes

// The game's timer counts whole milliseconds, and at speed one is centimetres of
// road. The way the car went, at the speed it had, says it finer; it is never
// taken further from the timer than the timer can be off.
class FineTime {
public:
    double slack = 0.0012;
    void set(double t) { raw_ = fine_ = t; }
    // raw: seconds by the timer. way: metres the car went meanwhile, v0 and v1 its speed before and after.
    double step(double raw, double way, const Vec& v0, const Vec& v1) {
        raw_ += raw;
        const double v = cam::length(v0 + v1) / 2;
        fine_ += v > 4 && cam::length(v1 - v0) < 1.5 + 0.05 * v ? way / v : raw;
        fine_ = std::clamp(fine_, raw_ - slack, raw_ + slack);
        return fine_;
    }
    double fine() const { return fine_; }
private:
    double raw_ = 0, fine_ = 0;
};

class Tape {
public:
    double keep = 620;                                 // seconds
    std::deque<Sample> lost;                           // kNew: the drive that ended there, for whoever wants it
    double gapS = 0, gapM = 0;                         // and how long and how far the leap was
    enum Join { kFirst, kNext, kStitched, kNew };      // kNew: the car was moved, so the old drive is gone

    // One more moment. Its `t` is the game's clock (slack: how far that can be
    // off, seconds); the tape's own time has no gaps.
    Join add(Sample s, double slack = 0.0012) {
        Join how = kFirst;
        const double clock = s.t;
        if (!s_.empty()) {
            const Sample& l = s_.back();
            const double dt = clock - clock_, off = cam::length(s.pos - l.pos);
            if (!cut_ && dt < kLeast) return kNext;    // too soon after the last one
            const double speed = std::max(cam::length(l.vel), cam::length(s.vel));
            // Parked, for longer than at a red light: time that isn't kept, or the drive
            // before it would be gone after a few minutes in a menu.
            const bool same = off < 0.05 && speed < 0.08 && cam::length(turnBetween(l.q, s.q)) < 0.01;
            if (!same) stood_ = -1;
            else if (stood_ < 0) stood_ = l.t;
            else if (l.t - stood_ > kStands) { clock_ = clock; parked_ = true; cut_ = false; return kNext; }
            const bool stood = parked_;
            if (parked_) { parked_ = false; cut_ = true; }                   // off again: what was around then has moved on
            if (!cut_ && dt < 1.0 && off < 2.5 + speed * dt * 1.7) {
                how = kNext;
                time_.slack = slack;
                s.t = std::max(l.t + 0.002, time_.step(dt, off, l.vel, s.vel));
            } else if (dt > 0 && dt < 3 && speed > 1 && !same && !stood && cam::length(s.pos - l.pos - (l.vel + s.vel) * (dt / 2)) < 2.5 + 0.12 * speed * dt && cam::length(turnBetween(l.q, s.q)) < 1.6) {
                how = kNext;                           // a long tick, or the pause menu at speed: its own speed says it drove there
                time_.set(s.t = l.t + dt);
            } else if (off < 1.5 && cam::length(turnBetween(l.q, s.q)) < 0.35) {
                how = kStitched;                       // back in the car where it stood: the drive goes on
                time_.set(s.t = l.t + 1.0 / 30);
            } else {
                gapS = dt; gapM = off;
                lost.swap(s_);
                s_.clear();
                how = kNew;
            }
        }
        if (s_.empty()) { time_.set(s.t = 0); stood_ = -1; parked_ = false; }
        clock_ = clock;
        cut_ = false;
        s_.push_back(s);
        // How far back it goes counts from where it last drove, not from standing about since.
        if (s_.size() == 1 || cam::length(s.vel) > 0.7) moved_ = s.t;
        while (s_.size() > 2 && (moved_ - s_[1].t > keep || s.t - s_[1].t > keep + 600)) s_.pop_front();
        return how;
    }
    void interrupt() { cut_ = true; }                  // nobody drives, or a replay runs
    void clear() { s_.clear(); cut_ = false; }
    std::deque<Sample> take() { std::deque<Sample> all; all.swap(s_); clear(); return all; }
    template <class All> void fill(const All& all) { clear(); s_.assign(all.begin(), all.end()); keep = 1e9; cut_ = true; }      // from a file

    bool empty() const { return s_.size() < 2; }
    size_t size() const { return s_.size(); }
    double start() const { return s_.empty() ? 0 : s_.front().t; }
    double end() const { return s_.empty() ? 0 : s_.back().t; }
    const Sample& operator[](size_t i) const { return s_[i]; }

    // The last sample at or before `t`.
    size_t before(double t) const {
        const auto it = std::upper_bound(s_.begin(), s_.end(), t, [](double a, const Sample& b) { return a < b.t; });
        return it == s_.begin() ? 0 : static_cast<size_t>(it - s_.begin()) - 1;
    }
    // The drive at `t`, between the samples (its ends hold).
    State at(double t) const {
        State o;
        if (s_.empty()) return o;
        t = std::clamp(t, start(), end());
        const size_t i = std::min(before(t), s_.size() - (s_.size() > 1 ? 2 : 1));
        const Sample& a = s_[i];
        const Sample& b = s_[std::min(i + 1, s_.size() - 1)];
        const double dt = b.t - a.t, k = dt > 1e-9 ? std::clamp((t - a.t) / dt, 0.0, 1.0) : 0;
        static_cast<Sample&>(o) = k < 0.5 ? a : b;     // what can't be between: the nearer one
        o.t = t;
        o.vel = a.vel + (b.vel - a.vel) * k;
        o.pos = a.pos + (b.pos - a.pos) * k;
        if (dt > 1e-9) {
            // Along its speed at both ends, where that agrees with the way it went (not through a hit).
            const Vec way = (b.pos - a.pos) * (1 / dt);
            if (cam::length((a.vel + b.vel) * 0.5 - way) < 0.6 + 0.03 * cam::length(way)) {
                const double k2 = k * k, k3 = k2 * k;
                o.pos = a.pos * (2 * k3 - 3 * k2 + 1) + a.vel * ((k3 - 2 * k2 + k) * dt) + b.pos * (3 * k2 - 2 * k3) + b.vel * ((k3 - k2) * dt);
            }
            o.q = turned(a.q, turnBetween(a.q, b.q) * k);
            // How fast it turns: from one middle between two samples to the next.
            const Vec here = rate(i);
            o.turn = k < 0.5 ? mid(i == 0 ? here : rate(i - 1), here, 0.5 + k) : mid(here, i + 2 < s_.size() ? rate(i + 1) : here, k - 0.5);
        }
        const float f = static_cast<float>(k);
        o.steer = a.steer + (b.steer - a.steer) * f;
        o.gas = a.gas + (b.gas - a.gas) * f;
        o.brake = a.brake + (b.brake - a.brake) * f;
        o.revs = a.revs + (b.revs - a.revs) * f;
        o.rim = a.rim + (b.rim - a.rim) * f;
        o.spin = a.spin + (b.spin - a.spin) * f;
        return o;
    }

    // The part to show: the last `seconds`, without standing about at either end.
    struct Part { double from = 0, to = 0; bool ok = false; double length() const { return to - from; } };
    Part part(double seconds) const {
        Part p;
        if (empty()) return p;
        size_t last = s_.size() - 1;
        while (last > 0 && speed(last) < 0.7) --last;
        p.to = std::min(end(), s_[last].t + 1.5);
        p.from = std::max(start(), p.to - seconds);
        size_t first = before(p.from);
        while (first < last && speed(first) < 0.7) ++first;
        if (first >= last) return p;                   // it stood all the time
        p.from = std::max(p.from, s_[first].t - 1.0);
        p.to = std::min(p.to, s_[last].t + 1.5);
        double way = 0;
        for (size_t i = first; i < last && way < 12; ++i) way += cam::length(s_[i + 1].pos - s_[i].pos);
        p.ok = p.length() >= 3 && way >= 12;
        return p;
    }

private:
    static constexpr double kLeast = 0.012;            // at most about 80 a second
    static constexpr double kStands = 20;              // s of standing that are kept
    double stood_ = -1;                                // since when it stands (the tape's time)
    bool parked_ = false;
    double moved_ = 0;
    double speed(size_t i) const { return cam::length(s_[i].vel); }
    Vec rate(size_t i) const {                         // between sample i and the next
        if (i + 1 >= s_.size()) return {};
        const double dt = s_[i + 1].t - s_[i].t;
        return dt > 1e-9 ? turnBetween(s_[i].q, s_[i + 1].q) * (1 / dt) : Vec{};
    }
    static Vec mid(const Vec& a, const Vec& b, double k) { return a + (b - a) * k; }
    std::deque<Sample> s_;
    FineTime time_;
    double clock_ = 0;
    bool cut_ = false;
};

// The time of day and the weather, about once a second of the drive.
struct Sky {
    double t = 0;                                      // on the tape
    int h = -1, m = 0, s = 0;
    uint32_t weather = 0;                              // the one it is coming from
    uint32_t next = 0;                                 // the one it is turning into (0: not known, an older file)
    float mix = 0;                                     // how far it has got, 0..1
    float rain = -1;                                   // the game's rain level, -1 not read
    uint32_t most() const { return next && mix >= 0.5f ? next : weather; }      // what it mostly looks like
    bool ok() const { return h >= 0 && h < 24; }
    int seconds() const { return h * 3600 + m * 60 + s; }
};
inline int apart(int a, int b) {                       // seconds between two times of day, the short way round
    const int d = ((a - b) % 86400 + 86400) % 86400;
    return std::min(d, 86400 - d);
}
class Skies {
public:
    void add(const Sky& s) { if (s.ok() && (all_.empty() || s.t - all_.back().t >= 1)) all_.push_back(s); }
    void trim(double from) { while (all_.size() > 1 && all_[1].t <= from) all_.pop_front(); }
    void clear() { all_.clear(); }
    size_t size() const { return all_.size(); }
    Sky at(double t) const {
        Sky last;
        for (const Sky& s : all_) {
            if (s.t > t && last.ok()) {                // between two looks: bit by bit
                const double k = s.t - last.t > 0.01 && s.t - last.t < 5 ? std::clamp((t - last.t) / (s.t - last.t), 0.0, 1.0) : 0;
                if (s.weather == last.weather && s.next == last.next) last.mix += static_cast<float>((s.mix - last.mix) * k);
                if (s.rain >= 0 && last.rain >= 0) last.rain += static_cast<float>((s.rain - last.rain) * k);
                break;
            }
            last = s;
        }
        return last;
    }
private:
    std::deque<Sky> all_;
};

// The shape the car is in, along the drive: records of it that the game keeps, one from the
// start and one after every hit.
struct Shape {
    double t = 0;                                      // from then on
    uint32_t record = 0;
    double health = 0;                                 // the car's health with it
};
// Which one it has at `t` (before the first one: that one). -1: there is none.
inline int shapeAt(const std::deque<Shape>& all, double t) {
    int at = all.empty() ? -1 : 0;
    for (size_t i = 1; i < all.size() && all[i].t <= t; ++i) at = static_cast<int>(i);
    return at;
}
// The car's health, looked at several times a second. A hit takes some of it, often in a
// few steps: there is a new shape to keep when it has come to rest.
class Hits {
public:
    double since = 0;                                  // when the last one began
    bool step(double t, double health) {
        if (!known_) { known_ = true; health_ = health; last_ = t; return false; }
        if (std::fabs(health - health_) > 0.5) {
            if (!moving_) { moving_ = true; since = (last_ + t) / 2; }
            health_ = health; calm_ = t;
        }
        last_ = t;
        if (!moving_ || (t - calm_ < 0.35 && t - since < 2)) return false;
        moving_ = false;
        return true;
    }
    bool moving() const { return moving_; }
    double health() const { return health_; }
    void rest() { moving_ = false; }
private:
    bool known_ = false, moving_ = false;
    double health_ = 0, last_ = 0, calm_ = 0;
};

// ---------------------------------------------------------------------------
// The game's clock, in seconds: its own millisecond timer, which the car's
// physics go by (it stands in the pause menu and slows down in slow motion).
// Where that can't be read or makes no sense, the real clock.
class GameTime {
public:
    // read: the timer was read. real: a real clock, seconds. rate: the speed the game was asked to run at.
    double step(bool read, uint32_t ms, double real, double rate = 1) {
        const double r = started_ ? std::clamp(real - real_, 0.0, 10.0) : 0;
        const int32_t d = started_ && had_ ? static_cast<int32_t>(ms - ms_) : -1;
        const bool sane = read && had_ && d >= 0 && d < 5000;
        if (started_ && r < 0.5 && rate > 0.95) {       // (longer: the pause menu, a hitch)
            sumReal_ += r;
            if (sane) sumGame_ += d / 1000.0;
            if (sumReal_ > 1.5) {
                const double k = sumGame_ / sumReal_;
                good_ = k > 0.5 && k < 1.6;
                known = true;
                sumReal_ = sumGame_ = 0;
            }
        }
        started_ = true; had_ = read; ms_ = ms; real_ = real;
        last = sane && good_ ? d / 1000.0 : std::min(r, 0.2) * std::max(rate, 0.0);
        now += last;
        return last;
    }
    bool good() const { return good_; }
    double now = 0, last = 0;
    bool known = false;                                // it was compared with the real clock

private:
    bool started_ = false, had_ = false, good_ = true;
    uint32_t ms_ = 0;
    double real_ = 0, sumReal_ = 0, sumGame_ = 0;
};

// ---------------------------------------------------------------------------
// Keeping the car on its line. It drives with the inputs of the drive, so its
// own physics do most of it; every tick its speed and its turning are set to
// what they were, with a little on top to close what is missing. Only when it is
// well off is it put back.
struct Pose { Vec pos; Quat q; };
struct Push {
    bool put = false;          // put it there instead
    bool rest = false;         // stands where it should: leave it to the game
    Vec vel, turn;             // m/s and rad/s, about the world's axes
};
class Follower {
public:
    double pullS = 0.15, turnS = 0.12;                 // how fast an error is closed, seconds
    double off = 0, offTurn = 0;                       // the errors now: metres, radians
    double worst = 0, worstTurn = 0;
    int puts = 0;

    void reset() { stuck_ = 0; }
    void clearNotes() { worst = worstTurn = sum_ = sumTurn_ = 0; n_ = puts = 0; }
    double mean() const { return n_ ? std::sqrt(sum_ / n_) : 0; }
    double meanTurn() const { return n_ ? std::sqrt(sumTurn_ / n_) : 0; }
    int ticks() const { return n_; }

    // want: the drive now. dt: game seconds a tick takes.
    Push step(const State& want, const Pose& now, double dt) {
        Push p;
        dt = std::clamp(dt, 0.001, 0.25);
        const Vec e = want.pos - now.pos, r = turnBetween(now.q, want.q);
        off = cam::length(e); offTurn = cam::length(r);
        const double speed = cam::length(want.vel);
        sum_ += off * off; sumTurn_ += offTurn * offTurn; ++n_;
        worst = std::max(worst, off); worstTurn = std::max(worstTurn, offTurn);
        // Held back by something for most of a second counts as well off too.
        stuck_ = off > 0.7 + 0.02 * speed ? stuck_ + dt : 0;
        if (off > 2.5 + 0.07 * speed || offTurn > 0.7 || stuck_ > 0.7) {
            p.put = true;
            p.vel = want.vel; p.turn = want.turn;
            stuck_ = 0; ++puts;
            return p;
        }
        if (speed < 0.05 && off < 0.03 && offTurn < 0.01 && cam::length(want.turn) < 0.02) { p.rest = true; return p; }
        p.vel = want.vel + limited(e * std::min(1 / pullS, 0.6 / dt), 3 + 0.2 * speed);
        p.turn = want.turn + limited(r * std::min(1 / turnS, 0.6 / dt), 2.5);
        return p;
    }

private:
    double stuck_ = 0, sum_ = 0, sumTurn_ = 0;
    int n_ = 0;
};

// ---------------------------------------------------------------------------
// How the game takes a turning speed: about the world's axes, about the car's
// own, or not at all. Found out once, on a black screen: the car is lifted a
// little, given a turn about the world's x axis, and looked at a tick later.
enum class TurnAxes { kUnknown, kWorld, kCar, kNone };
constexpr const char* kTurnAxesNames[] = {"not known", "works, about the world's axes", "works, about the car's own axes", "no effect"};
class TurnTest {
public:
    static constexpr double kRate = 1.2;               // rad/s
    static Vec ask() { return {kRate, 0, 0}; }
    // Far enough from north for the two answers to differ? (Else the car is faced elsewhere for it.)
    static bool facing(const Quat& q) {
        const Vec r = rotate(q, {1, 0, 0});
        return std::hypot(r.x, r.y) > 0.5 && r.x / std::hypot(r.x, r.y) < 0.75;
    }
    void see(const Quat& before, const Quat& after, double dt) {
        if (!(dt > 0.004)) return;
        const Vec got = turnBetween(before, after) * (1 / dt), own = rotate(before, ask());
        world_ += cam::length(got - ask()); car_ += cam::length(got - own); none_ += cam::length(got);
        ++n_;
    }
    int seen() const { return n_; }
    TurnAxes answer() const {
        if (!n_) return TurnAxes::kUnknown;
        const double w = world_ / n_ / kRate, c = car_ / n_ / kRate, got = none_ / n_ / kRate;
        if (got < 0.3) return TurnAxes::kNone;
        if (std::min(w, c) > 0.6) return TurnAxes::kNone;     // it does something else
        return w <= c ? TurnAxes::kWorld : TurnAxes::kCar;
    }
private:
    double world_ = 0, car_ = 0, none_ = 0;
    int n_ = 0;
};

// ---------------------------------------------------------------------------
// The order of things. Black; the car is put a little before the wanted moment
// and held until the road is there; it runs that little in the black, so its
// wheels are up to speed; light. At the end black once more, and the car back
// where it stood. The game's side does what `Now` says.
constexpr double kSpeeds[] = {1.0, 0.5, 0.25, 2.0};
constexpr int kSpeedCount = 4;
class Show {
public:
    enum Phase { kOff, kClosing, kPlacing, kRunning, kReturning };
    struct Now {
        Phase phase = kOff;
        bool put = false;              // this tick: put the car at `t`, or home when returning
        bool hold = false;             // and keep it there
        bool restore = false;          // this tick: it is home, everything back as it was
        bool cut = false;              // this tick: the picture starts anew
        double t = 0;                  // the tape's time
        double rate = 1;               // how fast the game runs
        double dark = 0;               // 0..1
    };
    static constexpr double kFade = 0.2, kRunIn = 0.5, kHoldLeast = 0.35, kHoldFar = 1.0, kHoldMost = 20;

    Phase phase = kOff;
    bool paused = false, ended = false;
    bool longWay = false;                  // the last put was a long way: the road needs a moment
    bool late = false;                 // and never came
    int speed = 0;                     // of kSpeeds
    bool loop = false;                 // at the end: again from the start

    // tapeStart: the first moment there is; from .. to: what is shown.
    void begin(double tapeStart, double from, double to) {
        *this = {};
        first_ = tapeStart; from_ = all_from_ = from; to_ = all_to_ = to; cue_ = t_ = from;
        phase = kClosing;
    }
    double t() const { return t_; }
    double cue() const { return cue_; }        // the moment last asked for
    double from() const { return from_; }
    double to() const { return to_; }
    double allFrom() const { return all_from_; }                       // everything there is; from() and to(): the part that is shown
    double allTo() const { return all_to_; }
    bool cut() const { return from_ > all_from_ + 0.01 || to_ < all_to_ - 0.01; }
    // Only this part from now on, a second at least.
    void part(double from, double to) {
        from_ = std::clamp(from, all_from_, std::max(all_from_, all_to_ - 1));
        to_ = std::clamp(to, from_ + 1, std::max(from_ + 1, all_to_));
        if (phase == kOff || leave_) return;
        const double now = phase == kRunning && !runIn_ ? t_ : cue_;
        if (now < from_ - 0.05 || now > to_ + 0.05) seekTo(from_);
    }
    bool on() const { return phase != kOff; }
    bool leaving() const { return leave_; }
    bool runningIn() const { return phase == kRunning && runIn_; }

    void pause() {
        if (leave_ || phase == kOff) return;
        if (ended) { paused = false; seekTo(from_); return; }     // again from the start
        paused = !paused;
    }
    void nextSpeed(int by) { speed = ((speed + by) % kSpeedCount + kSpeedCount) % kSpeedCount; }
    void seek(double by) {
        if (leave_ || phase == kOff) return;
        seekTo((phase == kRunning && !runIn_ ? t_ : cue_) + by);
    }
    void leave() {
        if (leave_ || phase == kOff) return;
        leave_ = true;
        if (phase == kPlacing) black_ = true;
        phase = kClosing;
    }

    // real: seconds since the last tick. game: the same by the game's clock. ready: the road is there.
    Now step(double real, double game, bool ready) {
        Now n;
        real = std::clamp(real, 0.0, 0.25);
        if (went_ && !black_) t_ = std::min(t_ + game, phase == kClosing ? all_to_ : to_);      // it drove since then, whatever was pressed meanwhile
        switch (phase) {
            case kOff: dark_ = std::max(0.0, dark_ - real / kFade); break;
            case kClosing:
                if (black_) {                          // it has been on the screen, black
                    black_ = false;
                    held_ = 0;
                    phase = leave_ ? kReturning : kPlacing;
                    if (!leave_) t_ = std::max(first_, cue_ - kRunIn);
                    n.put = n.hold = true;
                    break;
                }
                dark_ = std::min(1.0, dark_ + real / kFade);
                black_ = dark_ >= 1;
                break;
            case kPlacing:
            case kReturning:
                n.hold = true;
                held_ += real;
                if (held_ < (longWay ? kHoldFar : kHoldLeast) || (!ready && held_ < kHoldMost)) break;
                late = !ready;
                n.hold = false;
                if (phase == kReturning) { phase = kOff; leave_ = started_ = false; n.restore = true; break; }
                phase = kRunning;
                started_ = runIn_ = true;
                ended = false;
                n.cut = true;
                break;
            case kRunning:
                if (runIn_ && t_ >= cue_) runIn_ = false;
                if (!runIn_) dark_ = std::max(0.0, dark_ - real / kFade);
                if (t_ >= to_ && !ended) { if (loop && !paused && !runIn_) seekTo(from_); else ended = true; }
                break;
        }
        const bool drives = (phase == kRunning || (phase == kClosing && started_)) && (runningIn() || (!paused && !ended));
        n.rate = phase == kRunning || (phase == kClosing && started_) ? (runningIn() ? 1 : drives ? kSpeeds[speed] : 0) : 1;
        went_ = drives;
        n.phase = phase;
        n.t = t_;
        n.dark = dark_;
        return n;
    }

private:
    void seekTo(double t) {
        cue_ = std::clamp(t, from_, std::max(from_, to_ - 0.5));
        ended = false;
        if (phase == kPlacing) black_ = true;          // black already
        phase = kClosing;
    }
    double first_ = 0, all_from_ = 0, all_to_ = 0, from_ = 0, to_ = 0, t_ = 0, cue_ = 0, dark_ = 0, held_ = 0;
    bool leave_ = false, black_ = false, started_ = false, runIn_ = false, went_ = false;
};

// What something costs, milliseconds a time.
// How evenly the pictures came: every tick's length, and what the worst of them were.
class Frames {
public:
    void add(double s) { if (s > 0 && s_.size() < 60000) s_.push_back(static_cast<float>(s * 1000)); }
    void clear() { s_.clear(); }
    int count() const { return static_cast<int>(s_.size()); }
    double at(double share) const {                    // ms; 0.5: the middle one, 1: the longest
        if (s_.empty()) return 0;
        std::vector<float> v = s_;
        const size_t k = std::min(v.size() - 1, static_cast<size_t>(share * (v.size() - 1) + 0.5));
        std::nth_element(v.begin(), v.begin() + static_cast<long>(k), v.end());
        return v[k];
    }
private:
    std::vector<float> s_;
};
// How far something was from what it should have been: on average, at worst, and when.
struct Error {
    double sum = 0, most = 0, when = 0;
    int n = 0;
    void add(double off, double t) { off = std::fabs(off); sum += off; ++n; if (off > most) { most = off; when = t; } }
    double mean() const { return n ? sum / n : 0; }
};
struct Cost {
    double sum = 0, most = 0;
    int n = 0;
    void add(double ms) { sum += ms; most = std::max(most, ms); ++n; }
    double mean() const { return n ? sum / n : 0; }
};

inline void clockText(double s, char* out, size_t n) {
    const int k = static_cast<int>(std::max(0.0, s) + 1e-6);
    std::snprintf(out, n, "%d:%02d", k / 60, k % 60);
}
}  // namespace wb::replay
