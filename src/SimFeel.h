// Simulation feel for Wheel Bridge 0.9 (pure logic, tested on any platform):
// the steering rack's friction and mass, tyre scrub at the grip limit,
// weight transfer under braking and power, engine braking, and the clutch's
// inertia. Forces use the centering convention: positive pulls the axis up,
// a force against a motion has the opposite sign.
#pragma once
#include <algorithm>
#include <cmath>

namespace wb::sim {

constexpr double kPi = 3.14159265358979323846;
inline double smooth01(double lo, double hi, double v) {
    const double t = std::clamp((v - lo) / (hi - lo), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// The steering rack: friction that resists every movement (a smooth
// Coulomb, so it doesn't chatter at rest) and the mass of the rack and the
// front wheels (resists speeding up and slowing down the turn). `pos` is the
// rim's position, -1..1 of the full axis.
struct Rack {
    double held = 0, lastPos = 0, vel = 0, acc = 0;
    bool have = false;
    double step(double pos, double dt, double friction, double inertia) {
        if (dt == 0 && have && std::isfinite(pos)) return friction > 0 || inertia > 0 ? held : 0;
        if (!(dt > 0 && dt < 0.1) || !std::isfinite(pos)) { held = 0; have = false; vel = acc = 0; return 0; }
        if (!have) { have = true; lastPos = pos; return 0; }
        const double v = (pos - lastPos) / dt;
        lastPos = pos;
        const double nv = vel + (v - vel) * (1.0 - std::exp(-dt / 0.012));
        const double a = (nv - vel) / dt;
        vel = nv;
        acc += (a - acc) * (1.0 - std::exp(-dt / 0.03));
        // Friction: full by 0.05 of the axis a second (a slow turn).
        const double f = -friction * 0.12 * std::tanh(vel / 0.05);
        // Mass: 0.25 at full against an acceleration of 40 axis/s2.
        const double m = -inertia * std::clamp(acc / 40.0, -1.0, 1.0) * 0.25;
        return held = std::clamp(f + m, -0.35, 0.35);
    }
};

// Tyre scrub: past the front tyres' grip limit the rim buzzes, rougher the
// further past it and the faster the car goes. `use` is the fronts' share of
// their grip (1 = at the limit).
struct Scrub {
    double phase = 0, phase2 = 0, level = 0, held = 0;
    double step(double use, double speed, double dt, double amount) {
        if (!(amount > 0) || !(dt >= 0 && dt < 0.1) || !std::isfinite(use) || !std::isfinite(speed)) { *this = {}; return 0; }
        if (dt == 0) return held;
        const double want = amount * smooth01(0.92, 1.15, use) * smooth01(3.0, 12.0, std::fabs(speed));
        level += (want - level) * (1.0 - std::exp(-dt / 0.05));
        const double hz = 16.0 + std::min(std::fabs(speed), 40.0) * 0.5;
        phase = std::fmod(phase + dt * hz * 2 * kPi, 2 * kPi);
        // Two tones a little apart: grainy, not a clean hum.
        phase2 = std::fmod(phase2 + dt * hz * 1.618 * 2 * kPi, 2 * kPi);
        return held = level * 0.10 * (0.7 * std::sin(phase) + 0.3 * std::sin(phase2));
    }
};

// Weight transfer: braking loads the front tyres (heavier steering),
// accelerating unloads them (lighter). A multiplier on the centering.
struct Transfer {
    double held = 1;
    double lastSpeed = 0, accel = 0;
    bool have = false;
    double step(double speed, double dt, double amount) {
        if (dt == 0 && have && std::isfinite(speed)) return amount > 0 ? held : 1.0;
        if (!(dt > 0 && dt < 0.2) || !std::isfinite(speed)) { *this = {}; return 1.0; }
        if (!have) { have = true; lastSpeed = speed; return 1.0; }
        const double a = (speed - lastSpeed) / dt;
        lastSpeed = speed;
        accel += (std::clamp(a, -30.0, 30.0) - accel) * (1.0 - std::exp(-dt / 0.15));
        const double g = accel / 9.81;   // + speeding up
        return held = 1.0 + amount * std::clamp(-g * 0.6, -0.30, 0.45) * smooth01(1.0, 5.0, std::fabs(speed));
    }
};

// Engine braking: off the throttle in gear with the clutch up, the engine
// holds the car back, more at high revs and in the low gears. The brake to
// add, 0..0.35.
inline double engineBrake(double throttle, double coupling, int gear, double revs, double speed, double amount) {
    if (amount <= 0 || gear < 1 || !(speed > 3.0) || !std::isfinite(revs)) return 0;
    const double off = 1.0 - smooth01(0.02, 0.10, throttle);
    const double gearK = std::clamp(1.1 - 0.11 * gear, 0.4, 1.0);
    const double r = std::clamp(revs, 0.0, 1.0);
    return std::clamp(amount * 0.30 * off * std::clamp(coupling, 0.0, 1.0) * gearK * r * std::sqrt(r) * smooth01(3.0, 8.0, speed), 0.0, 0.35);
}

// Clutch inertia: the drivetrain takes a moment to take up the drive, longer
// the higher the revs (the flywheel's speed has to match). Engaging follows
// the pedal with a lag; letting go is instant.
struct ClutchLag {
    double out = 1.0;
    double step(double coupling, double revs, double dt, double amount) {
        if (!std::isfinite(coupling)) return out = 0;
        if (!std::isfinite(revs)) revs = 0;
        if (dt == 0 && amount > 0) return out = std::min(out, coupling);
        if (!(dt > 0 && dt < 0.2) || !std::isfinite(coupling)) { out = coupling; return coupling; }
        if (amount <= 0 || coupling < out) { out = coupling; return out; }
        const double tau = amount * (0.06 + 0.22 * std::clamp(revs, 0.0, 1.0));
        out += (coupling - out) * (1.0 - std::exp(-dt / std::max(tau, 1e-3)));
        return out;
    }
};

// Wet roads: a multiplier on the steering's weight. `wet` 0..1 (the road,
// not the rain), `t` a running clock for the aquaplaning waves.
inline double wetFactor(double wet, double speed, double t, double amount) {
    if (!(amount > 0) || !(wet > 0) || !std::isfinite(speed) || !std::isfinite(t)) return 1.0;
    const double w = std::clamp(wet, 0.0, 1.0) * std::clamp(amount, 0.0, 1.0);
    double k = 1.0 - 0.18 * w;   // less grip, lighter all the time
    // Aquaplaning: from 70 km/h in heavy wet, in slow waves, up to 60% lighter.
    const double a = smooth01(0.5, 1.0, wet) * smooth01(70 / 3.6, 130 / 3.6, std::fabs(speed)) * std::min(amount, 1.0);
    const double wave = 0.5 + 0.5 * std::sin(t * 1.7) * std::sin(t * 0.63 + 1.0);
    k *= 1.0 - std::clamp(a * (0.25 + 0.35 * wave), 0.0, 0.6);
    return std::clamp(k, 0.3, 1.0);
}

}  // namespace wb::sim
