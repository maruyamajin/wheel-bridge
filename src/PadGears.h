#pragma once

// Manual gears with the DualSense (menu: DualSense > Manual gears, off by
// default). The controller has no clutch and no lever, so: forward gears only,
// one step at a time, no neutral. Reverse is the game's own: stop, then hold
// the brake. Pure logic, tested on any platform.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include "WheelMapping.h"

namespace wb {
namespace padgears {

// What shifts. Two buttons together never set off the game's own action of
// either; a single button does its usual job too.
struct Choice { const char* name; int up, down, with; };          // DirectInput buttons of a Sony pad, D-pad 32..35; with: held too, -1 none
constexpr int kChoices = 6;
constexpr Choice kChoice[kChoices] = {
    {"Touchpad + R1 / L1", 5, 4, 13},
    {"R1 / L1", 5, 4, -1},
    {"Circle / Square", 2, 0, -1},
    {"D-pad right / left", 33, 35, -1},
    {"R3 / L3", 11, 10, -1},
    {"Button mapping only", -1, -1, -1},
};

// The held buttons (bits 0..35) -> +1 up, -1 down on a fresh press.
class Buttons {
public:
    int step(uint64_t held, int choice) {
        const Choice& c = kChoice[std::clamp(choice, 0, kChoices - 1)];
        auto on = [&](int b) { return b >= 0 && ((held >> b) & 1) && (c.with < 0 || ((held >> c.with) & 1)); };
        const bool up = on(c.up), down = on(c.down);
        const bool fresh = choice == choice_ && seen_;
        const int out = !fresh ? 0 : up && !up_ && !down ? 1 : down && !down_ && !up ? -1 : 0;
        up_ = up; down_ = down; choice_ = choice; seen_ = true;
        return out;
    }
    void reset() { seen_ = false; }                               // held while it starts: not a press
private:
    bool up_ = false, down_ = false, seen_ = false; int choice_ = -1;
};

struct In {
    int engaged = 0, first = 0, highest = 0, reverse = -1;        // gear indexes, as the game has them
    const float* ratios = nullptr;
    double engine = 0, top = 0, overRev = 1.15;                    // rad/s; how far past the redline a downshift may go
    double speed = 0, gas = 0, brake = 0;                          // m/s, 0..1
};
struct Out { int held = 0, shown = 1; bool refused = false; };

// One gearbox update: `held` the gear held so far (-1: just taken over).
inline Out step(int held, int request, const In& in) {
    Out o;
    const int hi = std::max(in.first, in.highest);
    const bool forward = in.engaged >= in.first && in.engaged != in.reverse;
    if (held < in.first || held > hi || held == in.reverse) held = forward ? std::clamp(in.engaged, in.first, hi) : in.first;
    for (; request != 0; request += request > 0 ? -1 : 1) {
        const int next = stepGear(held, request, in.first, hi);
        if (next == held) break;
        if (request < 0 && in.ratios && forward && overRevs(in.engine, in.ratios[in.engaged], in.ratios[next], in.top, in.overRev)) { o.refused = true; break; }
        held = next;
    }
    if (held > in.first && dropToFirstForReverse(in.speed, in.brake, in.gas)) held = in.first;   // stopped on the brake: 1st, so the game can reverse
    o.held = held;
    o.shown = in.reverse >= 0 && in.engaged == in.reverse && held == in.first ? 0 : held - in.first + 1;
    return o;
}

}  // namespace padgears
}  // namespace wb
