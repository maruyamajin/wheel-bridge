// Input check for Wheel Bridge: notices when the throttle or brake it sends
// to the game has no effect (the engine doesn't rev, the car doesn't speed
// up or slow down). Another controller is one possible cause.
// Issue #7: the pedals read fine in the calibration screen but
// did nothing while driving. Pure logic, tested on any platform.
#pragma once

#include <cstdint>

namespace wb {

enum class InputProblem { None = 0, Throttle = 1, Brake = 2 };

struct InputWatch {
    uint64_t lastSample = 0;
    // Throttle: a fresh press (from released) to half or more, with the
    // engine running below 60% of its top revs, must raise the revs by 15%
    // or the speed by 1 m/s within 1.5 s.
    uint64_t thrSince = 0;
    double thrRevs0 = 0, thrSpeed0 = 0;
    bool thrArmed = true, thrReported = false;
    // What the game itself has for the pedal settles it: when that follows what
    // was sent, the pedal arrives, whatever the car does (a slide, a crash or a
    // tall gear keeps the revs down).
    int gearWas = 0;
    // Brake: half or more at 5 m/s or faster must slow the car by 1 m/s
    // within 1.2 s.
    uint64_t brkSince = 0;
    double brkSpeed0 = 0;
    bool brkReported = false;

    void reset() { *this = InputWatch{}; }

    // rt / lt: what goes to the game's triggers (0..1) for driving forward;
    // revs and top in rad/s (revsKnown false when not read); speed in m/s;
    // skip: something else holds the pedals on purpose (ignition block,
    // launch control, cruise, limiter, reverse, a paused wheel, the menu,
    // the car in the air, a loading screen). gotGas / gotBrake: the car's own
    // throttle and brake as the game has them (0..1), -1 when not read. gear:
    // a change starts the count again. Reports each problem once until the pedal is
    // released and it works again.
    InputProblem step(uint64_t now, double rt, double lt, bool revsKnown, double revs, double top,
                      double speed, bool skip, double gotGas = -1, double gotBrake = -1, int gear = 0) {
        InputProblem out = InputProblem::None;
        // A pause or device reconnect is not evidence of a held pedal.
        if (lastSample && now - lastSample > 250) {
            thrSince = brkSince = 0;
            thrArmed = rt < 0.2;
        }
        lastSample = now;
        if (gear != gearWas) { gearWas = gear; if (thrSince) { thrSince = now; thrRevs0 = revs; thrSpeed0 = speed; } }
        if (rt >= 0.5 && gotGas > 0.3 * rt) { thrSince = 0; thrArmed = false; thrReported = false; }
        if (lt >= 0.5 && gotBrake > 0.3 * lt) { brkSince = 0; brkReported = false; lt = 0; }
        // Only judge a sustained press. A partial lift cancels the timer.
        if (skip || !revsKnown || revs < 30.0 || rt < 0.5) {
            thrSince = 0;
            if (rt < 0.2) thrArmed = true;
            else if (rt >= 0.5) thrArmed = false;
        } else if (thrArmed && !thrSince) {
            thrArmed = false;
            if (!(top > 0.0) || revs < 0.6 * top) { thrSince = now; thrRevs0 = revs; thrSpeed0 = speed; }
        }
        if (thrSince) {
            if (revs > thrRevs0 * 1.15 + 5.0 || speed >= thrSpeed0 + 1.0) {
                thrSince = 0;
                thrReported = false;          // it works: report again if it stops working
            } else if (now - thrSince >= 1500) {
                thrSince = 0;
                if (!thrReported) { thrReported = true; out = InputProblem::Throttle; }
            }
        }
        // Brake.
        if (skip || lt < 0.5) {
            brkSince = 0;
        } else if (!brkSince && speed >= 5.0) {
            brkSince = now;
            brkSpeed0 = speed;
        }
        if (brkSince) {
            if (speed <= brkSpeed0 - 1.0) {
                brkSince = 0;
                brkReported = false;
            } else if (now - brkSince >= 1200) {
                brkSince = 0;
                if (!brkReported && out == InputProblem::None) { brkReported = true; out = InputProblem::Brake; }
            }
        }
        return out;
    }
};

}  // namespace wb
