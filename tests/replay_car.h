#pragma once

// A small car on hilly ground, for the replay's tests: a rigid body on four
// springs with tyres that let go, driven by steering, gas, brake and handbrake.
// Not the game's car: only the same kind of thing, so that pushing it about can
// be judged (tests/test_replay.cpp, tests/test_replay_game.cpp).

#include "../src/Replay.h"
#include <functional>

namespace replaycar {
using wb::cam::Vec;
using wb::cam::cross;
using wb::cam::dot;
using wb::cam::length;
using wb::cam::unit;
using wb::cabin::Quat;
using wb::replay::rotate;
using wb::replay::turned;

struct Input { double steer = 0, gas = 0, brake = 0; bool hand = false, back = false; };

struct Car {
    // What it is.
    double mass = 1400, grip = 1.15, power = 7200, lock = 0.6;
    Vec inertia{2300, 620, 2600};                       // about its right, forward and up axes
    std::function<double(double, double)> ground = [](double, double) { return 0.0; };
    // Where it is.
    Vec pos{0, 0, 0.6}, vel, w;                         // w: about the world's axes, rad/s
    Quat q;
    double wheel = 0;                                   // the front wheels, rad, + right
    double spin[4] = {}, load[4] = {}, slip[4] = {};
    bool frozen = false;
    int onGround = 0;

    static constexpr double kRadius = 0.33;
    Vec normal(double x, double y) const {
        const double h = 0.05;
        return unit({ground(x - h, y) - ground(x + h, y), ground(x, y - h) - ground(x, y + h), 2 * h});
    }
    void step(const Input& in, double dt) {
        if (frozen) { vel = w = {}; return; }
        constexpr double kStep = 1.0 / 240;
        for (double left = dt; left > 1e-9; left -= kStep) sub(in, std::min(left, kStep));
    }

private:
    void sub(const Input& in, double dt) {
        const Vec r = rotate(q, {1, 0, 0}), f = rotate(q, {0, 1, 0}), u = rotate(q, {0, 0, 1});
        const double ahead = dot(vel, f);
        // The game turns the wheels at a pace, and less far when fast.
        const double want = in.steer * lock / (1 + std::fabs(ahead) / 28);
        wheel += std::clamp(want - wheel, -1.6 * dt, 1.6 * dt);
        Vec force{0, 0, -9.81 * mass}, torque;
        force = force - vel * (0.42 * length(vel));
        onGround = 0;
        for (int i = 0; i < 4; ++i) {
            const bool front = i < 2, left = i % 2 == 0;
            const Vec at = r * (left ? -0.78 : 0.78) + f * (front ? 1.32 : -1.3) + u * 0.05;
            const Vec top = pos + at;
            // The spring reaches down along the car's own up; the ground is nearly level under one wheel.
            const double height = (top.z - ground(top.x, top.y)) * std::max(0.2, u.z);
            const double in_ = 0.42 + kRadius - height;
            load[i] = slip[i] = 0;
            double tq = 0;
            if (!front) tq = (in.back ? -0.5 : 1.0) * in.gas * power * kRadius / 2 / (1 + std::max(0.0, std::fabs(spin[i]) * kRadius - 12) / 14);
            const double hold = in.brake * 3300 + (in.hand && !front ? 5200 : 0) + 25;
            if (in_ > 0 && u.z > 0.1) {
                ++onGround;
                const Vec pv = vel + cross(w, at);
                const Vec n = normal(top.x, top.y);
                double push = 42000 * std::min(in_, 0.45) + 4200 * -dot(pv, u);
                if (in_ > 0.35) push += 180000 * (in_ - 0.35);
                push = std::clamp(push, 0.0, 30000.0);
                load[i] = push;
                const double a = front ? wheel : 0;
                Vec wf = f * std::cos(a) + r * std::sin(a);
                wf = unit(wf - n * dot(wf, n));
                const Vec wr = cross(wf, n);
                const double along = dot(pv, wf), side = dot(pv, wr);
                const double sx = spin[i] * kRadius - along, sy = -side, s = std::hypot(sx, sy);
                const double ref = std::max(2.0, std::fabs(along)), much = s / ref;
                const double k = s > 1e-6 ? grip * push * std::tanh(11 * much) * (much > 0.25 ? std::max(0.75, 1.12 - 0.5 * much) : 1.0) / s : 0;
                const Vec tyre = wf * (sx * k) + wr * (sy * k);
                slip[i] = s;
                const Vec all = tyre + n * push;
                force = force + all;
                torque = torque + cross(at - u * std::max(0.05, height - 0.05), all);
                tq -= sx * k * kRadius;
            }
            const double inertia_ = 1.5;
            double next = spin[i] + tq / inertia_ * dt;
            const double stop = hold / inertia_ * dt;
            next = std::fabs(next) <= stop ? 0 : next - std::copysign(stop, next);
            spin[i] = next;
        }
        vel = vel + force * (dt / mass);
        // The turning, in the car's own axes.
        const Vec t{dot(torque, r), dot(torque, f), dot(torque, u)};
        w = w + r * (t.x / inertia.x * dt) + f * (t.y / inertia.y * dt) + u * (t.z / inertia.z * dt);
        w = w * (1 - 0.05 * dt);
        pos = pos + vel * dt;
        q = turned(q, w * dt);
        const double low = ground(pos.x, pos.y) + 0.12;       // the floor of the car
        if (pos.z < low) { pos.z = low; if (vel.z < 0) vel.z = 0; }
    }
};

// A road to drive: hills, a crest and bumps.
inline double hills(double x, double y) {
    return 2.2 * std::sin(x * 0.021) + 1.6 * std::sin(y * 0.027 + 0.7) + 0.02 * std::sin(x * 0.9) * std::sin(y * 0.7) +
           1.1 * std::exp(-((x - 150) * (x - 150) + (y - 40) * (y - 40)) / 90.0);
}

// Somebody at the wheel: a course of points, as fast as it goes, with a pull on
// the handbrake here and there.
struct Driver {
    std::vector<Vec> course{{0, 60, 0}, {40, 110, 0}, {110, 120, 0}, {165, 70, 0}, {150, 40, 0}, {140, -10, 0}, {90, -50, 0}, {30, -40, 0}, {0, 10, 0}};
    size_t next = 0;
    double top = 24, t = 0;
    int laps = 0;
    Input drive(const Car& c, double dt) {
        t += dt;
        Input in;
        const Vec f = rotate(c.q, {0, 1, 0}), r = rotate(c.q, {1, 0, 0});
        Vec to = course[next] - c.pos;
        to.z = 0;
        if (length(to) < 14) { if (++next == course.size()) { next = 0; ++laps; } to = course[next] - c.pos; to.z = 0; }
        const double v = dot(c.vel, f), fast = std::hypot(c.vel.x, c.vel.y);
        const double angle = std::atan2(dot(to, r), dot(to, f));
        const double slide = fast > 4 ? std::atan2(dot(c.vel, r), std::max(0.5, v)) : 0;      // the way it goes, from the nose
        in.steer = std::clamp((angle * 0.9 + slide * 1.1 + c.w.z * 0.18) * 1.6, -1.0, 1.0);
        const double want = std::max(9.0, top - std::fabs(angle) * 13);
        in.gas = std::clamp((want - v) * 0.35, 0.0, 1.0) * (std::max(c.slip[2], c.slip[3]) > 2.5 ? 0.15 : 1.0);
        in.brake = std::clamp((v - want - 2) * 0.12, 0.0, 1.0);
        const double phase = std::fmod(t, 11.0);
        in.hand = phase > 9.5 && phase < 10.0 && v > 10;
        if (in.hand) { in.gas = 0; in.steer = angle > 0 ? 1 : -1; }
        return in;
    }
};
}  // namespace replaycar
