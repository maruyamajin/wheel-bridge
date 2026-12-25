#undef NDEBUG
// True tyre steering, alone and in a loop: a simulated car, the game's steering
// (it slews the front wheels and reports late, some 35 times a second), the
// wheel base's spring as Wheel Bridge drives it, and a rim nobody holds.
#include "TrueSteer.h"
#include "WheelMapping.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <deque>
using namespace wb::steer;
static bool close_(double a, double b, double e) { return std::fabs(a - b) < e; }
static Front straight() { Front f; f.load[0] = f.load[1] = 4000; f.restLoad = 8000; f.mu = 1.1; return f; }

struct Rig {
    // Car: 1450 kg, 1.25 m + 1.35 m, tyres as measured in the game.
    double v = 30, vy = 0, yaw = 0, delta = 0;                    // m/s, m/s right, rad/s right, front wheels deg
    double rim = 0, rimV = 0;                                    // deg, deg/s
    double friction = 0.10, damping = 0.05, inertia = 0.035, torque = 5.5;   // N m, N m s/rad, kg m2, N m at full force
    double strength = 0.55, stiffness = 0.35, late = 0.03, rate = 1 / 36.0, muRoad = 1.1, rearGrip = 1.0, rearStiff = 1.45;   // the least stable car measured (docs/research/TYRES.md)
    double hold = 0;                                             // N m from a hand
    bool predict = true, guardOn = true, settled = true, slides = true;
    TyreTorque t; Settle settle; ShakeGuard guard; Settings set; Front seen; double offset = 0, clock = 0, readAt = 0, force = 0;
    std::deque<std::pair<double, Front>> line;
    static double tyre(double slipDeg, double load, double mu, double stiff = 1.0) { const double x = std::clamp(0.13 * stiff * slipDeg / mu / 1.5, -1.0, 1.0); return mu * load * 1.5 * (x - x * x * x / 3.0); }
    double lock() const { return wb::gameFrontLock(v); }
    double want() const { return std::clamp(rim / 450.0, -1.0, 1.0) * lock(); }
    void run(double seconds) {
        const double dt = 0.001, m = 1450, a = 1.25, b = 1.35, Iz = 2300, g = 9.81;
        for (double end = clock + seconds; clock < end; clock += dt) {
            // The game turns the wheels toward what was asked, at most 90 degrees a second.
            delta += std::clamp((want() - delta) * (1 - std::exp(-dt / 0.04)), -90 * dt, 90 * dt);
            const double Ff = m * g * b / (a + b), Fr = m * g * a / (a + b);
            const double sf = delta - std::atan2(vy + yaw * a, std::max(v, 1.0)) * 57.2958, sr = -std::atan2(vy - yaw * b, std::max(v, 1.0)) * 57.2958;
            const double Yf = tyre(sf, Ff, muRoad), Yr = tyre(sr, Fr, muRoad * rearGrip, rearStiff);
            vy += ((Yf + Yr) / m - v * yaw) * dt; yaw += (a * Yf - b * Yr) / Iz * dt;
            if (clock - readAt >= rate) {
                readAt = clock; Front f; f.restLoad = Ff; f.mu = 1.15; f.wheelDeg = delta;
                for (int w = 0; w < 2; ++w) { f.load[w] = Ff / 2; f.lat[w] = Yf / 2; }
                line.push_back({clock + late, f});
            }
            while (!line.empty() && line.front().first <= clock) { seen = line.front().second; line.pop_front(); }
            if (std::fmod(clock, 0.004) < dt) {                   // the wheel thread
                const double T = t.step(seen, predict ? want() : seen.wheelDeg, 0.004, set, slides ? tailOut(vy, v, -yaw, delta) : 0.0);
                const double k = guardOn ? guard.step(rim, 0.004) : 1.0;
                const double want1 = std::clamp((T + (settled ? settle.step(rim, v, 0.004) : 0.0)) * strength * k, -1.0, 1.0);
                const double pos = std::clamp(rim / 450.0, -1.0, 1.0);
                offset += (std::clamp(pos + want1 / stiffness, -1.0, 1.0) - offset) * (1 - std::exp(-0.004 / 0.03));
                sat = std::fabs(want1);
            }
            force = std::clamp(stiffness * (offset - std::clamp(rim / 450.0, -1.0, 1.0)), -sat, sat);
            double M = force * torque + hold - damping * rimV / 57.2958;
            const double fr = friction * std::tanh(rimV / 3.0);
            rimV += (M - fr) / inertia * 57.2958 * dt; rim += rimV * dt;
            if (rim > 450) { rim = 450; rimV = std::min(rimV, 0.0); } if (rim < -450) { rim = -450; rimV = std::max(rimV, 0.0); }
        }
    }
    double sat = 0;
    // The rim angle for this sideways pull (g) at this speed.
    double rimFor(double g) const { return std::min(120.0, g * 9.81 * 2.6 / (v * v) * 57.2958 / lock() * 450.0); }
    double swing(double seconds) { double lo = 1e9, hi = -1e9; for (double s = 0; s < seconds; s += 0.02) { run(0.02); lo = std::min(lo, rim); hi = std::max(hi, rim); } return hi - lo; }
};

int main(int argc, char**) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    // One reading at a time.
    Front f = straight(); Settings s; TyreTorque t;
    assert(t.step(f, 0, 0.004, s) == 0);
    auto at = [&](double lat, double load = 4000) { TyreTorque x; Front q = straight(); q.lat[0] = q.lat[1] = lat; q.load[0] = q.load[1] = load; return x.step(q, 0, 0.004, s); };
    assert(at(2000) < 0 && at(-2000) > 0 && close_(at(2000), -at(-2000), 1e-12));            // against the slip
    assert(std::fabs(at(1000)) < std::fabs(at(2800)) && std::fabs(at(2800)) > 0.97 && std::fabs(at(2800)) < 1.03);   // strongest before the limit
    assert(std::fabs(at(4400)) < 0.62 && std::fabs(at(4400)) > 0.4);                         // light at the limit
    s.limitLight = 1; assert(std::fabs(at(4400)) < 0.05); s.limitLight = 0; assert(std::fabs(at(4400)) > 0.85); s.limitLight = 0.5;
    assert(std::fabs(at(3500, 5000)) > 1.15 && at(500, 100) == 0);                           // more load, more pull; none in the air
    {   // Left and right: one tyre off the ground, one on ice, one dragging, drive on one side.
        TyreTorque a, b, c, d, e, h; Front q = straight(); q.lat[0] = q.lat[1] = 2500; const double both = a.step(q, 0, 0.004, s);
        q.load[0] = 0; q.lat[0] = 0; assert(close_(b.step(q, 0, 0.004, s), both / 2, 0.01));
        q = straight(); q.lon[0] = -2500; assert(c.step(q, 0, 0.004, s) < -0.2);             // left wheel drags on grass: left
        q = straight(); q.lon[0] = -3500; q.lon[1] = -1500; assert(d.step(q, 0, 0.004, s) < -0.2);   // braking: toward the grip
        q = straight(); q.lon[0] = q.lon[1] = 2500; const double fwd = e.step(q, 0, 0.004, s); assert(fwd > 0.05 && fwd < 0.2);   // front drive: a steady tug
        q.lon[0] = q.lon[1] = -4000; assert(h.step(q, 0, 0.004, s) == 0);                    // even braking: none
        Settings off = s; off.pull = 0; TyreTorque z; q = straight(); q.lon[0] = 2500; assert(z.step(q, 0, 0.004, off) == 0);
        TyreTorque lock; q = straight(); q.lat[0] = q.lat[1] = 1500; q.lon[0] = q.lon[1] = -4300; const double locked = std::fabs(lock.step(q, 0, 0.004, s)); assert(locked < 0.35);
    }
    {   // Between readings the rim itself is answered, and bad readings give nothing.
        TyreTorque x; Front q = straight(); assert(x.step(q, 2, 0.004, s) < -0.3 && x.step(q, -2, 0.004, s) > 0.3);
        q.lat[0] = q.lat[1] = 4400; TyreTorque y; const double lim = y.step(q, 0, 0.004, s); assert(close_(y.step(q, 3, 0.004, s), lim, 0.03));   // no grip left to answer with
        q.lat[0] = NAN; assert(x.step(q, 0, 0.004, s) == 0); q = straight(); q.restLoad = 0; assert(x.step(q, 0, 0.004, s) == 0);
        assert(x.step(straight(), NAN, 0.004, s) == 0);
    }
    {   // The limit: learned while sliding, not from a bump or a wrong sign.
        Limit l; assert(l.at(10) == 1.15 && l.at(50) == 1.8);
        Front q = straight(); q.lat[0] = q.lat[1] = 1.4 * 4000;
        for (int i = 0; i < 100; ++i) l.step(q, 12, 15, 0.028);
        assert(l.at(12) > 1.35 && l.at(12) < 1.41);
        q.lat[0] = q.lat[1] = 1.0 * 4000; for (int i = 0; i < 100; ++i) l.step(q, 12, 15, 0.028); assert(l.at(12) < 1.05);   // and down again
        const double was = l.at(12); q.lat[0] = q.lat[1] = 2.4 * 4000; l.step(q, 1, 15, 0.028); l.step(q, 5, 15, 0.028); assert(l.at(12) < was + 0.05);   // one jump
        q.lat[0] = q.lat[1] = 2000; for (int i = 0; i < 100; ++i) l.step(q, -12, 15, 0.028); assert(l.at(12) < was + 0.05 && l.at(12) > was - 0.01);      // the slip's sign is wrong
        q.lon[0] = q.lon[1] = 4000; for (int i = 0; i < 100; ++i) l.step(q, 12, 15, 0.028); assert(l.at(12) > was - 0.01);   // braking hard
    }
    {   // Parked.
        ParkedTwist p; assert(p.step(0, 0, 0.004) == 0);
        double r = 0; for (int i = 1; i <= 100; ++i) r = p.step(i * 0.02, 0, 0.004); assert(r < -0.6 && r > -0.8);   // 2 degrees: winding up
        for (int i = 1; i <= 500; ++i) r = p.step(2 + i * 0.02, 0, 0.004); assert(close_(r, -1, 1e-6));              // far: sliding
        for (int i = 1; i <= 200; ++i) r = p.step(12 - i * 0.02, 0, 0.004); assert(close_(r, 0, 0.01));              // sprung back
        p.step(11, 0, 0.004); for (int i = 0; i < 500; ++i) r = p.step(11, 3, 0.004); assert(std::fabs(r) < 0.01);   // rolling lets it go
    }
    {   // The guard: steering quickly is fine, a shaking rim is not.
        ShakeGuard g; double low = 1; for (int i = 0; i < 2500; ++i) low = std::min(low, g.step(120 * std::sin(i * 0.004 * 6.283 * 1.2), 0.004)); assert(low == 1 && !g.tripped);
        for (int i = 0; i < 250; ++i) low = std::min(low, g.step(12 * std::sin(i * 0.004 * 6.283 * 6), 0.004)); assert(low < 0.5 && g.tripped);
        for (int i = 0; i < 2500; ++i) low = g.step(3, 0.004); assert(low > 0.97);
    }
    // Nobody holds the rim. It is turned to 0.3 g and let go: it must come back and stay.
    auto loose = [&](double stiff, bool settled, bool predict, int& cases, double& worst) {
        int bad = 0; cases = 0; worst = 0;
        for (double kmh : {30., 60., 100., 150., 200., 260.}) for (double damp : {0.02, 0.05, 0.15}) for (double J : {0.02, 0.035, 0.07})
            for (double str : {0.55, 1.0}) for (double late : {0.02, 0.05}) {
                Rig r; r.rearStiff = stiff; r.settled = settled; r.predict = predict; r.guardOn = false;
                r.v = kmh / 3.6; r.damping = damp; r.inertia = J; r.strength = str; r.late = late; r.rim = r.rimFor(0.3);
                r.run(6); const double w = r.swing(1.5); ++cases; const bool ko = w > 4 || std::fabs(r.rim) > 30; bad += ko; worst = std::max(worst, w);
                if (argc > 1 && ko && settled && predict) std::printf("  %.0f km/h damping %.2f inertia %.3f strength %.2f late %.2f: swing %.1f at %.0f\n", kmh, damp, J, str, late, w, r.rim);
            }
        return bad;
    };
    int n = 0; double worst = 0;
    const int measured = loose(1.45, true, true, n, worst); std::printf("free rim, least stable car measured: %d of %d keep moving (most %.1f degrees)\n", measured, n, worst);
    const int beyond = loose(1.3, true, true, n, worst); std::printf("a less stable one: %d (most %.1f)\n", beyond, worst);
    std::printf("without damping: %d; ", loose(1.45, false, true, n, worst)); std::printf("without following the rim: %d\n", loose(1.45, true, false, n, worst));
    {   // Held in a corner, the weight builds and then falls as the front gives up.
        double top = 0, topAt = 0, last = 0; Rig r; r.v = 25;
        for (double a = 0; a <= 360; a += 10) { for (int i = 0; i < 200; ++i) { r.rim = a; r.rimV = 0; r.run(0.002); } const double fo = std::fabs(r.force); if (fo > top) { top = fo; topAt = a; } last = fo; if (argc > 1) std::printf(" %.0f:%.2f", a, fo); }
        std::printf("held at 90 km/h: heaviest %.2f at %.0f degrees of rim, %.2f at 360\n", top, topAt, last);
        assert(top > 0.4 && topAt > 40 && topAt < 250 && last < 0.86 * top);
    }
    {   // The tail steps out: a rim nobody holds turns into the slide by itself.
Rig r; r.v = 18;                                     // thrown in: held at 120 degrees while the rear lets go, then released
        r.rearGrip = 0.5; for (int i = 0; i < 450; ++i) { r.rim = 120; r.rimV = 0; r.run(0.002); }
        const double tail = -std::atan2(r.vy, r.v) * 57.2958; double most = 120;
        for (int i = 0; i < 40; ++i) { r.run(0.02); most = std::min(most, r.rim); }
        std::printf("tail %.0f degrees out, hands off: the rim goes from 120 to %.0f by itself\n", tail, most); assert(tail > 5 && most < -40);
    }
    {   // The same with a real wheel's weight and the strength a player had: before, the rim hardly moved.
        auto thrown = [](bool slides, double catches, double friction, double& back, double& ripple) {
            Rig r; r.v = 18; r.slides = slides; r.set.catches = catches; r.strength = 0.33; r.friction = friction; r.damping = 0.16; r.rearGrip = 0.5;
            for (int i = 0; i < 450; ++i) { r.rim = 120; r.rimV = 0; r.run(0.002); }
            double most = 120, at = 9; for (int i = 0; i < 60; ++i) { r.run(0.02); if (r.rim < 0 && at == 9) at = i * 0.02; most = std::min(most, r.rim); }
            r.rearGrip = 1.0; r.run(3); ripple = r.swing(1.5); back = at; return most;
        };
        double t0, t1, r0, r1; const double before = thrown(false, 0.5, 0.35, t0, r0), after = thrown(true, 0.5, 0.35, t1, r1);
        std::printf("heavy rim, tail out: before it reached %.0f deg (through the middle after %.2f s), now %.0f (%.2f s); swing once it grips %.1f / %.1f\n", before, t0, after, t1, r0, r1);
        assert(t1 < t0 * 0.75 && after < before - 15 && r1 < 6);
        for (double c : {0.0, 0.5, 1.0}) for (double fr : {0.05, 0.2, 0.5}) { double a, b; thrown(true, c, fr, a, b); if (b > 8) std::printf("catches %.1f friction %.2f: swing %.1f\n", c, fr, b); assert(b < 8); }
        assert(tailOut(0, 20, 0, 0) == 0 && tailOut(6, 15, 0, 20) > 0.95 && tailOut(-6, 15, 0, -20) > 0.95 && tailOut(1.2, 15, 0, 1) < 0.01);
        assert(tailOut(-1.35 * 0.8, 5, 0.8, 5) < 0.01 && tailOut(3, 1, 0, 0) == 0 && tailOut(4, 20, 0, 40) == 0);   // a tight corner, parking, the front washing wide
    }
    if (measured > 0 || beyond > n / 20) { std::puts("the free rim does not settle"); return 1; }
    std::puts("true_steer ok");
}
