#pragma once

// The other cars of a replay (Replay.h). While you drive, every car near you with
// somebody at the wheel is watched: where it goes, and once how it looks. In a replay
// the ones that came nearest get a stand-in, which goes the same way at the same time.
// The game's side is in ReplayCars.inl. World axes, metres, seconds, radians.
// Pure (tests/test_traffic.cpp).

#include "Replay.h"
#include <list>
#include <vector>

namespace wb::traffic {
using cabin::Quat;
using cam::Vec;
using replay::State;

// One look at a car.
struct Moment {
    float t = 0;                                       // the tape's time
    float pos[3] = {}, vel[3] = {}, q[4] = {0, 0, 0, 1};
    float euler[3] = {};                               // the game's own three numbers for the direction, handed back as they came
};
inline Moment look(double t, const Vec& pos, const Vec& vel, const Quat& q) {
    Moment m;
    m.t = static_cast<float>(t);
    const double p[3] = {pos.x, pos.y, pos.z}, v[3] = {vel.x, vel.y, vel.z}, k[4] = {q.x, q.y, q.z, q.w};
    for (int i = 0; i < 3; ++i) { m.pos[i] = static_cast<float>(p[i]); m.vel[i] = static_cast<float>(v[i]); }
    for (int i = 0; i < 4; ++i) m.q[i] = static_cast<float>(k[i]);
    return m;
}

// How often a car is looked at, seconds: near ones often, a standing one seldom.
inline double every(double distance, double speed) {
    if (speed < 0.2) return 0.5;
    return distance < 35 ? 0.1 : distance < 80 ? 0.2 : 0.35;
}

// Between the game's own three numbers, the short way round each.
inline float turnedBetween(float a, float b, double k) {
    return static_cast<float>(a + std::remainder(static_cast<double>(b) - a, 6.283185307179586) * k);
}

// One car, from when it was first seen until it was gone.
struct Track {
    int id = 0;
    uint64_t a = 0, b = 0;                             // the game's name for it then
    uint64_t model = 0, driver = 0;                    // models; 0 not known
    std::vector<uint32_t> parts;                       // its look
    bool siren = false;                                // it was on at some time
    std::deque<Moment> at;
    double last = 0;                                   // it was there until then
    double nearest = 1e9;                              // how near it came to your car, m
    double due = 0;                                    // when to look again (the game's clock)
    bool open = true;                                  // still watched
    bool looked = false;                               // its look was asked for

    static constexpr double kStill = 0.12;             // m/s
    double start() const { return at.empty() ? 0 : at.front().t; }
    double end() const { return std::max(last, at.empty() ? 0.0 : static_cast<double>(at.back().t)); }
    static Vec vec(const float (&v)[3]) { return {v[0], v[1], v[2]}; }
    static Quat quat(const Moment& m) { return cabin::normalized({m.q[0], m.q[1], m.q[2], m.q[3]}); }

    void see(const Moment& m, double distance) {
        // It stood until just now: its way begins here, not when it stopped.
        if (!at.empty() && last > at.back().t + 0.3) {
            Moment stood = at.back();
            stood.t = static_cast<float>(std::min(last, m.t - 0.01));
            for (float& v : stood.vel) v = 0;
            if (stood.t > at.back().t) at.push_back(stood);
        }
        if (at.empty() || m.t > at.back().t) at.push_back(m);
        last = std::max(last, static_cast<double>(m.t));
        nearest = std::min(nearest, distance);
    }
    // Nothing new: it stood at the last look, and still does.
    bool rests(const Vec& pos, double speed) const {
        return speed < kStill && !at.empty() && cam::length(vec(at.back().vel)) < kStill && cam::length(pos - vec(at.back().pos)) < 0.05;
    }
    void stands(double t, double distance) { last = std::max(last, t); nearest = std::min(nearest, distance); }

    // The last look at or before `t`.
    size_t before(double t) const {
        const auto it = std::upper_bound(at.begin(), at.end(), t, [](double v, const Moment& m) { return v < m.t; });
        return it == at.begin() ? 0 : static_cast<size_t>(it - at.begin()) - 1;
    }
    // Where it was at `t`, and how it moved.
    State where(double t) const {
        State o;
        o.t = t;
        if (at.empty()) return o;
        const size_t i = before(t);
        const Moment& a = at[i];
        const Moment& b = at[std::min(i + 1, at.size() - 1)];
        const double dt = b.t - a.t, k = dt > 1e-6 ? std::clamp((t - a.t) / dt, 0.0, 1.0) : 0;
        for (int n = 0; n < 3; ++n) o.euler[n] = turnedBetween(a.euler[n], b.euler[n], k);
        o.pos = vec(a.pos); o.q = quat(a);
        if (!(dt > 1e-6) || t < a.t) return o;         // it stands there, before and after
        const Vec p0 = vec(a.pos), p1 = vec(b.pos), v0 = vec(a.vel), v1 = vec(b.vel), way = (p1 - p0) * (1 / dt);
        if (cam::length((v0 + v1) * 0.5 - way) < 0.8 + 0.06 * cam::length(way)) {      // along its speed at both ends
            const double k2 = k * k, k3 = k2 * k;
            o.pos = p0 * (2 * k3 - 3 * k2 + 1) + v0 * ((k3 - 2 * k2 + k) * dt) + p1 * (3 * k2 - 2 * k3) + v1 * ((k3 - k2) * dt);
            o.vel = (p0 - p1) * ((6 * k2 - 6 * k) / dt) + v0 * (3 * k2 - 4 * k + 1) + v1 * (3 * k2 - 2 * k);
        } else {                                       // through a hit: straight across
            o.pos = p0 + (p1 - p0) * k;
            o.vel = way;
        }
        const Vec turn = replay::turnBetween(quat(a), quat(b));
        o.q = replay::turned(quat(a), turn * k);
        o.turn = turn * (1 / dt);
        return o;
    }
};

// Everybody who was around.
class Watch {
public:
    Track& open(uint64_t a, uint64_t b, uint64_t model) {
        all_.emplace_back();
        Track& t = all_.back();
        t.id = ++ids_; t.a = a; t.b = b; t.model = model;
        return t;
    }
    Track* find(uint64_t a, uint64_t b) {
        for (auto it = all_.rbegin(); it != all_.rend(); ++it) if (it->open && it->a == a && it->b == b) return &*it;
        return nullptr;
    }
    void cut() { for (Track& t : all_) t.open = false; }       // the drive was interrupted: whoever comes next is somebody new
    void trim(double from) {                                   // what the tape no longer holds
        all_.remove_if([&](const Track& t) { return !t.open && (t.at.empty() || t.end() < from); });
        for (Track& t : all_) while (t.at.size() > 2 && t.at[1].t < from) t.at.pop_front();
    }
    void clear() { all_.clear(); }
    std::list<Track>& all() { return all_; }
    const std::list<Track>& all() const { return all_; }
    size_t watched() const { size_t n = 0; for (const Track& t : all_) n += t.open; return n; }
private:
    std::list<Track> all_;
    int ids_ = 0;
};

// Who gets a stand-in, and from when to when: the ones that came nearest first, never
// more than `most` to be seen at a time. Each is made `lead` seconds before it is seen.
struct Role {
    const Track* track = nullptr;
    double from = 0, to = 0;                           // it exists then
    double seen = 0;                                   // and is seen from here on
};
inline std::vector<Role> cast(const std::list<Track>& all, double from, double to, int most, double lead) {
    std::vector<const Track*> order;
    for (const Track& t : all)
        if (!t.at.empty() && t.model && std::min(t.end(), to) - std::max(t.start(), from) > 0.7) order.push_back(&t);
    std::stable_sort(order.begin(), order.end(), [](const Track* a, const Track* b) { return a->nearest < b->nearest; });
    std::vector<Role> chosen;
    for (const Track* t : order) {
        const Role r{t, t->start() - lead, t->end(), t->start()};
        // How many of those chosen are seen at once, at most, while this one is: that is so when one of them comes.
        auto at = [&](double when) { int n = 0; for (const Role& o : chosen) n += o.seen <= when && when < o.to; return n; };
        int busiest = at(r.seen);
        for (const Role& o : chosen) if (o.seen > r.seen && o.seen < r.to) busiest = std::max(busiest, at(o.seen));
        if (busiest < most) chosen.push_back(r);
    }
    return chosen;
}

// Does a car with nobody in it roll on when it is pushed, or does it brake by itself?
// Seen from one push to the next look.
class RollTest {
public:
    void see(const Vec& pushed, const Vec& now, double dt) {
        const double v = std::hypot(pushed.x, pushed.y);
        if (!(dt > 0.004 && dt < 0.2) || v < 5) return;
        if (now.z - pushed.z < -6 * dt) return;        // it falls: there is no road under it
        lost_ += v - (now.x * pushed.x + now.y * pushed.y) / v;
        time_ += dt;
    }
    bool known() const { return time_ >= 0.4; }
    bool rolls() const { return lost_ < 3.5 * time_; }         // m/s a second; the engine and the air take one or two
    double loss() const { return time_ > 0 ? lost_ / time_ : 0; }
    double seconds() const { return time_; }
private:
    double lost_ = 0, time_ = 0;
};

// The front wheels of a car that turns by `yaw` (left +) at `speed`: -1..1 of their lock.
inline double steerFor(double yaw, double speed) {
    if (std::fabs(speed) < 1.5) return 0;
    return std::clamp(std::atan2(2.7 * yaw, std::fabs(speed)) / 0.6, -1.0, 1.0) * (speed < 0 ? -1 : 1);
}
// In somebody's way: how far a point is from the line, or 1e9 where it is above or below.
inline double offLine(const Vec& p, const std::vector<Vec>& line) {
    double least = 1e9;
    for (size_t i = 0; i + 1 < line.size(); ++i) {
        const Vec a = line[i], d = line[i + 1] - a;
        const double l2 = d.x * d.x + d.y * d.y;
        const double k = l2 > 1e-9 ? std::clamp(((p.x - a.x) * d.x + (p.y - a.y) * d.y) / l2, 0.0, 1.0) : 0;
        if (std::fabs(a.z + d.z * k - p.z) > 2.5) continue;
        least = std::min(least, std::hypot(a.x + d.x * k - p.x, a.y + d.y * k - p.y));
    }
    if (line.size() == 1 && std::fabs(line[0].z - p.z) <= 2.5) least = std::hypot(line[0].x - p.x, line[0].y - p.y);
    return least;
}
}  // namespace wb::traffic
