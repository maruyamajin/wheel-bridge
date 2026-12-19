#pragma once

// Driving assists, as pure logic (no game or device calls), so each can be
// tested on its own. The wheel thread feeds them the pedals, the gear and the
// car's speed and revs, and sends what they return to the game.
//
// Gear numbers follow the wheel thread: -2 no manual gearbox, -1 neutral,
// 0 reverse, 1.. forward gears.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wb {

// ---------------------------------------------------------------------------
// Creep: a real engine at idle pulls the car along in 1st, 2nd and reverse
// once the clutch is out. The game has no idle torque, so a little throttle
// stands in for it, through the clutch, and fades out near walking pace.
// Any brake stops it (holding the car with the brake in gear and the clutch
// out is then a stall, as in a real car).
constexpr double kCreepKmh[3] = {5.0, 7.0, 10.0};   // reverse, 1st, 2nd

inline double creepThrottle(int gear, double speedMs, double brake, double coupling, double strength) {
    if (!(strength > 0.0) || gear < 0 || gear > 2 || brake > 0.05 || !(coupling > 0.0)) return 0.0;
    const double target = kCreepKmh[gear];
    const double kmh = std::fabs(speedMs) * 3.6;
    if (!(kmh < target)) return 0.0;
    const double ramp = std::clamp((target - kmh) / (target * 0.5), 0.0, 1.0);   // eases off over the last half
    const double base = std::clamp(strength, 0.0, 0.5) * (gear == 2 ? 0.7 : 1.0);
    return base * ramp * std::clamp(coupling, 0.0, 1.0);
}

// ---------------------------------------------------------------------------
// Shift assists. Ignition cut: an upshift with the throttle held cuts it for a
// moment, so the next gear goes in without a lurch (flat shifting). Auto-blip:
// a downshift off the brake gets a short blip of throttle (rev matching).
// The game has no real clutch, so a blip always reaches the wheels: never
// while braking, and only a light one.
constexpr uint64_t kCutMs = 80, kBlipMs = 140, kShiftWindowMs = 1500;
constexpr double kBlipLevel = 0.35;

struct ShiftAssist {
    int lastForward = 0;        // the last forward gear (0 = none yet)
    uint64_t leftAt = 0;        // when it was left (through neutral, say)
    uint64_t cutUntil = 0, blipUntil = 0, blippedAt = 0;

    // Call every pass with the current gear. Returns +1 when an upshift was
    // seen, -1 for a downshift, 0 otherwise.
    int onGear(int gear, uint64_t now, double throttle, double brake, bool cutOn, bool blipOn) {
        int shift = 0;
        // Cancel pending pulses when leaving forward drive or changing gear.
        // Keep lastForward through neutral for H-pattern shift detection.
        if (gear < 1 || gear != lastForward) cutUntil = blipUntil = 0;
        if (!cutOn) cutUntil = 0;
        if (!blipOn || brake >= 0.05) blipUntil = 0;
        if (gear >= 1) {
            const bool recent = lastForward >= 1 && (leftAt == 0 || now - leftAt <= kShiftWindowMs);
            if (recent && gear > lastForward) {
                shift = 1;
                if (cutOn && throttle > 0.5) cutUntil = now + kCutMs;
            } else if (recent && gear < lastForward) {
                shift = -1;
                if (blipOn && brake < 0.05 && throttle < 0.3) { blipUntil = now + kBlipMs; blippedAt = now; }
            }
            lastForward = gear;
            leftAt = 0;
        } else if (gear == -1) {
            if (lastForward >= 1 && leftAt == 0) leftAt = now;   // through neutral: still the same shift
        } else {
            lastForward = 0;                                     // reverse or no manual gearbox
            leftAt = 0;
        }
        return shift;
    }

    // coupling: how far the clutch is engaged (1 = out). With the clutch in,
    // a real blip only revs the engine; here it would push the car, so it
    // goes through only as far as the clutch is out.
    double apply(double throttle, uint64_t now, double brake, double coupling = 1.0) const {
        if (now < cutUntil) return 0.0;
        if (now < blipUntil && brake < 0.05) return std::max(throttle, kBlipLevel * std::clamp(coupling, 0.0, 1.0));
        return throttle;
    }

    bool blippedRecently(uint64_t now) const { return blippedAt && now - blippedAt < 300; }
};

// ---------------------------------------------------------------------------
// Launch control. Stopped in 1st, floor the throttle with the clutch in (or
// the brake held): it arms. Let go of the clutch (or the brake): the engine
// is held around the launch revs, so the tyres bite instead of spinning up
// to the limiter, until 2nd gear, 60 km/h, a lift or a brake.
// The game cannot free-rev with the clutch in, so this holds the revs after
// the start, which is what stops the wheelspin.
enum class LaunchState { Off, Armed, Launching };

struct LaunchControl {
    LaunchState state = LaunchState::Off;
    uint64_t since = 0;

    struct Out {
        double throttle;   // to send (after the clutch)
        bool changed;      // the state changed this pass
    };

    // revsKnown: engine/top are fresh. clutchIn: pressed past the bite point.
    Out step(uint64_t now, bool enabled, int gear, double speedMs, double pedal, double throttle,
             bool clutchIn, double brake, bool revsKnown, double engine, double top, double launchPct) {
        const LaunchState before = state;
        const double kmh = std::fabs(speedMs) * 3.6;
        if (!enabled || gear < 1) {
            state = LaunchState::Off;
        } else if (state == LaunchState::Off) {
            if (gear == 1 && kmh < 2.0 && pedal >= 0.9 && (clutchIn || brake > 0.3)) { state = LaunchState::Armed; since = now; }
        } else if (state == LaunchState::Armed) {
            if (gear != 1 || pedal < 0.8 || kmh > 5.0) state = LaunchState::Off;
            else if (!clutchIn && brake < 0.05) { state = LaunchState::Launching; since = now; }
        } else {   // Launching
            if (gear >= 2 || kmh > 60.0 || pedal < 0.5 || brake > 0.1 || now - since > 5000) state = LaunchState::Off;
        }
        double out = throttle;
        if (state == LaunchState::Armed) {
            out = 0.0;   // held: no burnout on the brake, nothing through the clutch
        } else if (state == LaunchState::Launching && revsKnown && top > 1.0) {
            const double target = std::clamp(launchPct, 0.3, 0.95) * top;
            if (engine > target) {
                const double over = (engine - target) / (0.10 * top);
                out = throttle * std::clamp(1.0 - over, 0.2, 1.0);
            }
        }
        return {out, state != before};
    }
};

// ---------------------------------------------------------------------------
// Counter-steer assist: in a slide, the steering sent to the game is moved
// part of the way toward opposite lock (the front wheels along the travel).
// It only ever adds counter-steer: steering past it, or back, is yours.
// stick and target are the game's stick values (-32767..32767).
inline double counterSteerAssist(double stick, double target, double amount, double boost) {
    const double k = std::clamp(boost, 0.0, 1.0) * std::clamp(amount, 0.0, 1.0);
    if (!(k > 0.0) || target == 0.0) return stick;
    if ((target - stick) * (target > 0.0 ? 1.0 : -1.0) <= 0.0) return stick;   // already there or past it
    return std::clamp(stick + k * (target - stick), -32767.0, 32767.0);
}

// ---------------------------------------------------------------------------
// Holding a speed: cruise control (holds the speed it was set at) and the
// speed limiter (caps the throttle at a speed). A PI controller on the
// throttle; it only learns while it is the one in charge.
struct SpeedHold {
    double i = 0.0;
    static constexpr double kP = 0.08, kI = 0.04, kMaxI = 0.7;

    void reset(double start = 0.0) { i = std::clamp(start, 0.0, kMaxI); }

    // The throttle it would send to hold setMs. learn: it is in charge.
    double throttle(double setMs, double speedMs, double dt, bool learn) {
        const double e = setMs - speedMs;
        if (learn && dt > 0.0 && dt < 0.25) i = std::clamp(i + kI * e * dt, 0.0, kMaxI);
        return std::clamp(kP * e + i, 0.0, 1.0);
    }
};

// Cruise: set at the current speed (20 km/h and up, in a forward gear),
// off with the brake, the clutch or its button. The pedal can always ask for
// more; letting go returns to the set speed.
inline bool cruiseCanSet(double speedMs, int gear) { return std::fabs(speedMs) * 3.6 >= 20.0 && gear != 0 && gear != -1; }
inline bool cruiseCancels(double brake, bool clutchIn, int gear) { return brake > 0.05 || clutchIn || gear == 0 || gear == -1; }

// ---------------------------------------------------------------------------
// Force feedback: ABS pulse and standstill weight.
// ABS: braking hard at speed pulses the rim (0..1 of the setting).
inline double absPulse(double brake, double speedMs, bool airborne) {
    if (airborne) return 0.0;
    const double press = std::clamp((brake - 0.6) / 0.3, 0.0, 1.0);
    const double fast = std::clamp((std::fabs(speedMs) * 3.6 - 15.0) / 20.0, 0.0, 1.0);
    return press * fast;
}
constexpr double kAbsHz = 14.0;

// Standstill: the tyres scrub on the road, so the wheel is heavy to turn when
// stopped and lighter as the car rolls (gone by 3.5 m/s). Extra damping, %.
inline double standstillDamper(double damperPct, double extraPct, double speedMs) {
    const double low = std::clamp(1.0 - std::fabs(speedMs) / 3.5, 0.0, 1.0);
    return std::clamp(damperPct + std::max(0.0, extraPct) * low, 0.0, 100.0);
}

} // namespace wb
