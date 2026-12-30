#pragma once

// TV cameras: the car filmed from outside, cut like a race broadcast. Cameras by
// the road, a drone and mounts on the car, on their own or mixed by a director.
// Here: where a camera could stand, how far it zooms, when the shot is over and
// what comes next. The game says what is ground and what is in the way
// (TvCameras.inl). World axes: x east, y north, z up, metres. Pure
// (tests/test_tv_cameras.cpp).

#include "Camera.h"
#include <cstdint>

namespace wb::tv {
using cam::Vec;

enum Mode { kOff, kDirector, kTrackside, kDrone, kOnCar, kWheels, kModes };
constexpr const char* kModeNames[kModes] = {"Off", "Director", "Trackside", "Drone", "On the car", "Wheels"};

enum Kind { kRoadside, kLow, kCrane, kFollow, kBeside, kMount };
constexpr const char* kKindNames[] = {"roadside", "low", "crane", "drone behind", "drone beside", "on the car"};
inline bool standing(Kind k) { return k <= kCrane; }
inline bool flying(Kind k) { return k == kFollow || k == kBeside; }

// The car now: turn = heading change, rad/s, positive to the left.
struct Car {
    Vec pos, vel, forward{0, 1, 0};
    double turn = 0;
    Vec (*line)(double t, Vec* heading) = nullptr;     // a replay knows where it goes: the place `t` seconds from now
    double speed() const { return std::hypot(vel.x, vel.y); }
};
// The car's body around its own origin; for one the game doesn't describe, a usual car.
struct Body {
    double side = 0.95, front = 2.2, rear = -2.2, top = 0.85, bottom = -0.5;
    bool ok() const {
        return side > 0.3 && side < 3 && front > 0.6 && front < 12 && rear < -0.6 && rear > -12 && top > 0.2 && top < 6 && bottom > -3 && bottom < 0.5;
    }
};

inline Vec flatForward(const Car& c) {
    const double v = c.speed();
    Vec d = v > 1.5 ? Vec{c.vel.x / v, c.vel.y / v, 0} : Vec{c.forward.x, c.forward.y, 0};
    const double l = cam::length(d);
    return l > 1e-6 ? d * (1.0 / l) : Vec{0, 1, 0};
}
inline Vec rightOf(const Vec& f) { return {f.y, -f.x, 0}; }

// Where the car is `t` seconds from now, and which way it goes then: the turn it
// is in, which fades (nobody holds a corner for ever).
inline Vec ahead(const Car& c, double t, Vec* heading = nullptr) {
    if (c.line) return c.line(t, heading);
    Vec p = c.pos, d = flatForward(c);
    const double v = c.speed(), turn = std::clamp(c.turn, -1.0, 1.0), climb = std::clamp(c.vel.z, -4.0, 4.0);
    const double step = 0.1;
    for (double at = 0; at < t - 1e-9; at += step) {
        const double h = std::min(step, t - at);
        d = cam::rotZ(d, turn * std::exp(-at / 1.3) * h);
        p = p + d * (v * h);
        p.z += climb * std::exp(-at / 1.0) * h;
    }
    if (heading) *heading = d;
    return p;
}

// Place number `i` to try for a standing camera; z still has to be put on the ground.
constexpr int kTries = 24;
struct Place { Vec at, aim; double height = 1.7; bool roadOk = false; };   // aim: the car as it passes
inline Place place(const Car& c, Kind kind, int i, int side) {
    static const double leads[] = {1.0, 0.75, 1.25, 0.5};
    static const double wides[] = {7.0, 5.0, 10.0};
    const double lead = leads[i / 2 % 4], wide = wides[i / 8 % 3] + (kind == kCrane ? 3.0 : kind == kLow ? -1.0 : 0.0);
    const double s = (i % 2 ? -1 : 1) * (side < 0 ? -1.0 : 1.0);
    Place p;
    const double v = c.speed();
    if (v < 3) {                     // standing about: around the car, at a walk's distance
        const double a = (35 + 50 * (i / 2 % 4)) * cam::kDeg, r = 6.0 + 1.5 * (i / 8 % 3);
        const Vec f = flatForward(c), x = rightOf(f);
        p.at = c.pos + f * (std::cos(a) * r) + x * (s * std::sin(a) * r);
        p.aim = c.pos;
    } else {
        const double t = std::clamp(1.9, 16.0 / v, 80.0 / v) * lead;
        Vec d;
        p.aim = ahead(c, t, &d);
        p.at = p.aim + rightOf(d) * (s * wide);
    }
    p.height = kind == kLow ? 0.45 : kind == kCrane ? 7.0 : 1.7;
    p.roadOk = i >= kTries / 2;      // the first half only beside the road
    return p;
}
// Ground at `z` under a place: is it one to stand on?
inline bool groundOk(const Car& c, const Place& p, double z) {
    const double off = std::hypot(p.at.x - c.pos.x, p.at.y - c.pos.y);
    return std::isfinite(z) && std::fabs(z - c.pos.z) < 3.0 + 0.15 * off;
}

// How high it stands on ground at `z`: where the ground drops away beside the road, as
// high over the road as elsewhere, or a guard rail would hide the car.
inline double standAt(const Place& p, double z) { return std::max(z, p.aim.z - 0.5) + p.height; }

// The drone's place from the car, in world axes. `heading`: a direction that lags the car's.
struct Drone {
    Vec heading{};
    double t = 0;
    void reset() { heading = {}; t = 0; }
    void step(const Car& c, double dt) {
        const Vec f = flatForward(c);
        if (cam::length(heading) < 0.5) heading = f;
        t += dt;
        const double a = std::atan2(heading.x * f.y - heading.y * f.x, cam::dot(heading, f));
        heading = cam::unit(cam::rotZ(heading, a * (1 - std::exp(-dt / 0.9))));
        heading.z = 0;
    }
    Vec offset(Kind k, const Body& b, bool close, int side) const {
        const double s = side < 0 ? -1 : 1, sway = std::sin(t * 0.55) * 0.8;
        const Vec f = heading, r = rightOf(f);
        const double back = -b.rear;
        if (k == kBeside) return r * (s * (b.side + (close ? 2.6 : 6.0))) + f * (1.5 + sway) + Vec{0, 0, close ? 0.8 : 1.6};
        return f * -(back + (close ? 3.2 : 7.5)) + r * (sway * (close ? 0.4 : 1.0)) + Vec{0, 0, b.top + (close ? 0.7 : 3.4)};
    }
};

// Cameras screwed to the car: in its own axes (x right, y forward, z up).
struct Mount { const char* name; Vec eye, target; double fov; };
constexpr int kMounts = 5;
inline Mount mount(int i, const Body& b) {
    const double w = b.side, low = b.bottom + 0.50;
    switch (((i % kMounts) + kMounts) % kMounts) {
        case 0: return {"front wheel", {-(w + 0.50), b.front * 0.05, low + 0.10}, {-(w - 0.05), b.front * 0.95, low - 0.15}, 55};
        case 1: return {"nose", {w * 0.9, b.front + 2.0, low + 0.10}, {0, 0, low + 0.35}, 50};
        case 2: return {"rear wheel", {w + 0.50, b.rear * 0.05, low + 0.05}, {w - 0.05, b.rear * 0.95, low - 0.15}, 55};
        case 3: return {"roof", {0, b.rear * 0.25, b.top + 0.40}, {0, b.front + 5.0, b.bottom + 0.5}, 60};
        default: return {"tail", {-w * 0.8, b.rear - 2.3, low + 0.15}, {0, 0, low + 0.45}, 50};
    }
}

// Zoom (vertical field of view, degrees) that keeps the car about as large in the
// picture. amount 0..100: wide .. close.
inline double zoomFor(double distance, double amount) {
    const double tall = 14.0 * std::pow(4.0 / 14.0, std::clamp(amount, 0.0, 100.0) / 100.0);
    return std::clamp(2 * std::atan(tall / 2 / std::max(distance, 1.0)) / cam::kDeg, 7.0, 58.0);
}
struct Zoom {
    double fov = 0;
    double step(double want, double dt) {
        if (fov <= 0) fov = want;
        else fov += (want - fov) * (1 - std::exp(-std::max(dt, 0.0) / 0.35));
        return fov;
    }
};

// When a shot is over. `longest`: seconds, the setting.
struct Shot {
    Kind kind = kRoadside;
    Vec eye;                         // standing cameras
    double age = 0, blocked = 0;
    void begin(Kind k, const Vec& e) { *this = {}; kind = k; eye = e; }
    // seen: 1 the car is in sight, 0 something is in the way, -1 not known.
    enum End { kGoes, kTooLong, kPast, kLost, kFar };
    End step(const Car& c, int seen, double dt, double longest) {
        age += dt;
        blocked = seen == 0 ? blocked + dt : seen == 1 ? 0 : blocked;
        const double wait = std::clamp(longest, 3.0, 60.0);
        if (blocked > (age < 1.0 ? 0.35 : 0.8)) return kLost;
        if (standing(kind)) {
            const Vec d = c.pos - eye;
            const double far_ = cam::length(d);
            if (far_ > 160) return kFar;                        // a teleport, or placed wrong
            const bool leaving = cam::dot(d, c.vel) > 0 && c.speed() > 3;
            if (age > 2.2 && leaving && far_ > std::max(28.0, c.speed() * 1.3)) return kPast;
            // Coming closer: it waits for the car to go by, up to half as long again.
            if (age > wait && (leaving || c.speed() < 3 || age > wait * 1.5)) return kTooLong;
            return kGoes;
        }
        return age > wait ? kTooLong : kGoes;
    }
};
constexpr const char* kEndNames[] = {"", "time", "the car went by", "out of sight", "too far"};

// What the next shot is.
struct Order {
    int n = 0, mounts = 0, side = 1;
    Kind next(int mode) {
        static const Kind director[] = {kRoadside, kLow, kMount, kCrane, kFollow, kRoadside, kMount, kLow, kBeside, kCrane};
        static const Kind track[] = {kRoadside, kLow, kRoadside, kCrane};
        static const Kind drone[] = {kFollow, kBeside};
        const int i = n++;
        if (i % 3 == 2) side = -side;
        switch (mode) {
            case kTrackside: return track[i % 4];
            case kDrone: return drone[i % 2];
            case kOnCar: case kWheels: return kMount;
            default: return director[i % 10];
        }
    }
};
}  // namespace wb::tv
