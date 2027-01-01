#undef NDEBUG
#include "TvCameras.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace wb::tv;
using wb::cam::length; using wb::cam::dot; using wb::cam::unit;
int main() {
    Car c; c.pos = {100, 200, 30}; c.vel = {0, 30, 0};
    {   // looking ahead: straight on, and round a corner to the proper side
        assert(length(ahead(c, 2) - Vec{100, 260, 30}) < 1e-6);
        c.turn = 0.4; Vec h; const Vec l = ahead(c, 2, &h); assert(l.x < 95 && h.x < -0.1 && std::fabs(length(h) - 1) < 1e-9);
        c.turn = -0.4; assert(ahead(c, 2).x > 105); c.turn = 0;
    }
    for (double v : {0.0, 2.0, 8.0, 20.0, 40.0, 90.0}) for (Kind k : {kRoadside, kLow, kCrane}) for (int side : {-1, 1}) for (int i = 0; i < kTries; ++i) {
        Car q = c; q.vel = {v, 0, 0}; q.forward = {1, 0, 0};
        const Place p = place(q, k, i, side);
        const double off = length(p.at - q.pos);
        assert(off > 4.5 && off < 125 && p.height > 0.3 && (v < 3 || length(p.at - p.aim) > 3.9));       // never on top of the car
        if (v >= 3) assert(p.at.x > q.pos.x + 5);                                                         // ahead of it
        assert(place(q, k, i, side).at.y == p.at.y && (v < 3 || (place(q, k, i, -side).at.y - 200) * (p.at.y - 200) < 0));
    }
    {   // ground
        const Place p = place(c, kRoadside, 0, 1);
        assert(groundOk(c, p, 29.5) && groundOk(c, p, 35) && !groundOk(c, p, 80) && !groundOk(c, p, -20) && !groundOk(c, p, NAN));
    }
    {   // beside a drop: still over the road, on a bank: over the bank
        const Place p = place(c, kRoadside, 0, 1);
        assert(std::fabs(standAt(p, 26) - (p.aim.z + 1.2)) < 1e-9 && std::fabs(standAt(p, 33) - 34.7) < 1e-9);
    }
    {   // the drone: behind, lagging in a corner, never closer than the car is long
        Drone d; Body b; for (int i = 0; i < 100; ++i) d.step(c, 0.03);
        Vec o = d.offset(kFollow, b, false, 1); assert(o.y < -9 && o.z > 3 && std::fabs(o.x) < 1.1);
        assert(d.offset(kBeside, b, false, 1).x > 6 && d.offset(kBeside, b, false, -1).x < -6);
        assert(d.offset(kFollow, b, true, 1).z < 1.6);
        Car t = c; t.vel = {30, 0, 0}; const Vec was = d.heading; d.step(t, 0.03);
        assert(length(d.heading - was) < 0.08); for (int i = 0; i < 200; ++i) d.step(t, 0.03); assert(d.heading.x > 0.99);
        t.vel = {0, -30, 0}; d.step(t, 0.03); assert(std::fabs(length(d.heading) - 1) < 1e-9);            // straight back: no blow-up
        t.vel = {}; t.forward = {0, 0, 1}; d.step(t, 0.03); assert(std::isfinite(d.heading.x));
    }
    for (const Body& b : {Body{}, Body{1.3, 4.5, -5.0, 2.6, -1.0}, Body{0.4, 1.1, -1.1, 0.7, -0.5}}) for (int i = 0; i < kMounts; ++i) {
        assert(b.ok()); const Mount m = mount(i, b);                     // outside the body, over the road
        assert(std::fabs(m.eye.x) > b.side || m.eye.y > b.front || m.eye.y < b.rear || m.eye.z > b.top);
        assert(m.eye.z > b.bottom + 0.3 && length(m.target - m.eye) > 0.6);
    }
    assert(!Body({0, 0, 0, 0, 0}).ok() && !Body({NAN, 2, -2, 1, -1}).ok());
    assert(zoomFor(10, 50) > zoomFor(60, 50) && zoomFor(30, 100) < zoomFor(30, 0) && zoomFor(0, 0) <= 58 && zoomFor(500, 100) >= 7);
    {   // the zoom glides
        Zoom z; z.step(40, 0.03); assert(z.fov == 40); z.step(20, 0.03); assert(z.fov > 38 && z.fov < 40);
    }
    {   // a phone in somebody's hands: late, catching up, never losing the car; the zoom in steps
        for (double v : {5.0, 20.0, 45.0, 70.0}) for (double tick : {0.016, 0.032}) for (double shake : {0.0, 0.5}) {
            Hand h; double most = 0, fovWas = 0, fovTo = 0, zoomJump = 0; int pulls = 0; bool first = true; const Vec eye{5.5, 0, 1.55};
            for (double t = -6; t < 8; t += tick) {
                const Vec car{0, v * t, 0.5}; const double far_ = length(car - eye), fov = h.zoom(zoomFor(far_, 50), tick); const double to = h.to;
                const Vec off = h.step(eye, car, tick, shake); const double flat = std::hypot(car.x - eye.x, car.y - eye.y), ang = length(off) / flat;
                assert(std::isfinite(off.x + off.y + off.z) && fov >= 10 && fov <= 58 && ang < 0.33 * fov * wb::cam::kDeg + 0.02);      // still in the picture
                if (!first) { zoomJump = std::max(zoomJump, std::fabs(fov - fovWas) / tick); pulls += to != fovTo; } fovTo = to; fovWas = fov; first = false; most = std::max(most, ang);
            }
            assert(pulls >= 1 && pulls < 9 && zoomJump < 140 && (v < 10 || most > 0.02));
            Hand s; double rest = 0; for (double t = 0; t < 5; t += tick) { s.zoom(30, tick); rest = std::max(rest, length(s.step(eye, {0, 30, 0.5}, tick, 0))); } assert(rest < 1e-9);
        }
        for (double x : {-0.37, 0.37, 0.0}) for (int i = 0; i < kLooks; ++i) { const Look l = look(i, {x, -0.15, 0.75}); assert(l.eye.x * (x < 0 || x == 0 ? 1 : -1) > 0 || x == 0); assert(length(l.target - l.eye) > 0.4 && l.fov > 30 && l.seconds > 2); }
    }
    {   // whole drives, winding road: every shot has its time, nothing is lost for long, all kinds show
        for (double v : {6.0, 16.0, 35.0, 60.0}) for (int mode = kDirector; mode < kModes; ++mode) for (double tick : {0.016, 0.05}) {
            Car q; q.pos = {0, 0, 10}; double head = 0, t = 0; Order order; Shot s; int shots = 0; unsigned kinds = 0; double shortest = 99, longest = 0;
            auto cut = [&] {
                const Kind k = order.next(mode); kinds |= 1u << k;
                const Place p = place(q, k, 0, order.side);
                s.begin(k, standing(k) ? Vec{p.at.x, p.at.y, 10 + p.height} : Vec{}); ++shots;
            };
            q.vel = {0, v, 0}; cut();
            for (; t < 240; t += tick) {
                q.turn = 0.5 * std::sin(t * 0.7) * std::min(1.0, 16 / v); head += q.turn * tick;
                q.vel = {-std::sin(head) * v, std::cos(head) * v, 0}; q.pos = q.pos + q.vel * tick;
                const auto end = s.step(q, 1, tick, 9);
                assert(end != Shot::kLost && end != Shot::kFar);
                if (end) { shortest = std::min(shortest, s.age); longest = std::max(longest, s.age); cut(); }
            }
            assert(shots > (mode == kPhone ? 10 : 14) && shots < 110 && shortest > 2.1 && longest < 13.6);
            assert(mode != kDirector || kinds == 0x3F);
        }
    }
    {   // standing still: a shot stays its time; hidden: gone soon; a teleport at once
        Car q; Shot s; s.begin(kRoadside, {8, 0, 2}); double t = 0; while (!s.step(q, 1, 0.03, 9)) t += 0.03; assert(t > 8.9 && t < 9.2);
        s.begin(kLow, {8, 0, 2}); s.age = 2; t = 0; while (s.step(q, 0, 0.03, 9) != Shot::kLost) t += 0.03; assert(t > 0.7 && t < 0.9);
        s.begin(kFollow, {}); for (int i = 0; i < 100; ++i) assert(s.step(q, i % 10 ? 1 : 0, 0.03, 9) == Shot::kGoes);    // a lamp post now and then
        s.begin(kRoadside, {8, 0, 2}); q.pos = {900, 0, 0}; assert(s.step(q, 1, 0.03, 9) == Shot::kFar);
    }
    std::puts("tv cameras ok");
}
