#pragma once

// The car's own numbers, from the game: engine, turbo, nitro, gear, driver
// inputs and drivetrain, the same whether you drive with a wheel or a
// controller. Pure decoding, no game calls, so it is tested on bytes recorded
// from the game (tests/test_game_car.cpp). Read only.
//
// Where the values are (build 1.0.2.1; how each was confirmed is in
// docs/research/CAR-OBJECT.md):
//   car object  (the tyres' object, TyreFeel.h)
//     +0x1A8 throttle (negative while reversing)  +0x1AC brake  +0x1B4 handbrake
//     +0x1B8 front wheel angle, rad (+ left)      +0x1BC steering input (+ left)
//     +0x1C4 the angle again, negated
//     +0x260 right, +0x270 forward, +0x280 up, +0x290 position
//     +0x2A0 pointer to the engine object         +0x2A8 pointer to the gearbox
//   engine object
//     +0x30 throttle  +0x34 speed  +0x3C torque, N m  +0x44 boost gauge, -1..1
//     +0x68 temperature, deg C  +0x70 redline  +0x74 idle  +0x78 rated torque, N m
//     +0xBC nitro's extra power (0 = not firing)  +0xD0 rev limit factor
//   drive part, which holds the engine object at its +0xF8
//     +0xA4 nitro left, 0..1   +0xD0 fuel tank, litres   +0xD4 fuel left, litres
//     +0xF0 pointer to the engine object
// Speeds in rad/s. ViceHook gives speed, idle and redline by name as well
// (vehicle.engine.*): the engine object is only believed when they agree.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wb {
namespace gamecar {

constexpr int kCarOff = 0x1A8;                    // one read: +0x1A8 .. +0x2B0
constexpr size_t kCarLen = 0x2B0 - 0x1A8;
constexpr int kEngineOff = 0x30;                  // one read: +0x30 .. +0xD4
constexpr size_t kEngineLen = 0xD4 - 0x30;
constexpr int kDriveBack = 0xF8;                  // the drive part starts this far before the engine object
constexpr size_t kDriveLen = 0xF8;

struct Engine {
    double throttle = 0, speed = 0, torque = 0, boost = 0, temperature = 0;
    double redline = 0, idle = 0, ratedTorque = 0, nitroPower = 0, revLimit = 1;
    bool nitro() const { return nitroPower > 0.01; }
    double watts() const { return torque * speed; }     // N m x rad/s; negative = engine braking
};

struct Car {
    double throttle = 0;     // 0..1, whichever way the car goes
    double brake = 0;        // 0..1
    bool handbrake = false;  // on; the game also holds a stopped car with it
    double steer = 0;        // -1 left .. 1 right
    double wheelDeg = 0;     // front wheels, + right
    uint64_t engine = 0;     // its engine object
};

namespace detail {
inline double at(const uint8_t* p, size_t off) { float f; std::memcpy(&f, p + off, sizeof f); return f; }
inline bool in(double v, double lo, double hi) { return std::isfinite(v) && v >= lo && v <= hi; }
inline uint64_t ptr(const uint8_t* p, size_t off) { uint64_t v; std::memcpy(&v, p + off, sizeof v); return v; }
}  // namespace detail

// `p`: kCarLen bytes from the car object +0x1A8. `gearbox`: the player's.
// False (out untouched) unless the object holds that gearbox and everything
// in it is what a car has: a parked car's address can be stale.
inline bool decodeCar(const uint8_t* p, size_t n, uint64_t gearbox, Car& out) {
    using namespace detail;
    if (!p || n < kCarLen || !gearbox) return false;
    auto f = [&](int off) { return at(p, static_cast<size_t>(off - kCarOff)); };
    if (ptr(p, 0x2A8 - kCarOff) != gearbox) return false;
    const uint64_t engine = ptr(p, 0x2A0 - kCarOff);
    if (engine < 0x10000 || engine >= 0x800000000000ull || (engine & 7)) return false;
    // Three unit directions at right angles.
    double d[3][3];
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < 3; ++i) {
            d[k][i] = f(0x260 + 0x10 * k + 4 * i);
            if (!in(d[k][i], -1.01, 1.01)) return false;
        }
    auto dot = [&](int a, int b) { return d[a][0] * d[b][0] + d[a][1] * d[b][1] + d[a][2] * d[b][2]; };
    for (int k = 0; k < 3; ++k)
        if (std::fabs(dot(k, k) - 1.0) > 0.02 || std::fabs(dot(k, (k + 1) % 3)) > 0.02) return false;
    const double gas = f(0x1A8), brake = f(0x1AC), hand = f(0x1B4), angle = f(0x1B8), steer = f(0x1BC), mirror = f(0x1C4);
    // The front wheel angle is there twice, once negated.
    if (!in(gas, -1.01, 1.01) || !in(brake, -0.01, 1.01) || !in(hand, -0.01, 1.01) || !in(steer, -1.01, 1.01) ||
        !in(angle, -1.4, 1.4) || !std::isfinite(mirror) || std::fabs(angle + mirror) > 0.001) return false;
    out.throttle = std::min(1.0, std::fabs(gas));
    out.brake = std::clamp(brake, 0.0, 1.0);
    out.handbrake = hand > 0.05;       // pulled: 0.3 to 0.55 depending on the car, else 0
    out.steer = std::clamp(-steer, -1.0, 1.0);
    out.wheelDeg = -angle * 180.0 / 3.14159265358979323846;
    out.engine = engine;
    return true;
}

// `p`: kEngineLen bytes from the engine object +0x30. False (e untouched)
// unless every value is one an engine can have.
inline bool decodeEngine(const uint8_t* p, size_t n, Engine& e) {
    using namespace detail;
    if (!p || n < kEngineLen) return false;
    auto f = [&](int off) { return at(p, static_cast<size_t>(off - kEngineOff)); };
    Engine q;
    q.throttle = f(0x30); q.speed = f(0x34); q.torque = f(0x3C); q.boost = f(0x44); q.temperature = f(0x68);
    q.redline = f(0x70); q.idle = f(0x74); q.ratedTorque = f(0x78); q.nitroPower = f(0xBC); q.revLimit = f(0xD0);
    if (!in(q.redline, 100, 3000) || !in(q.idle, 0, 400) || q.idle > 0.7 * q.redline) return false;
    if (!in(q.speed, -1, 1.5 * q.redline) || !in(q.throttle, -1.01, 1.01) || !in(q.boost, -1.01, 1.01)) return false;
    if (!in(q.torque, -20000, 20000) || !in(q.ratedTorque, 1, 20000) || !in(q.temperature, -60, 400)) return false;
    if (!in(q.nitroPower, 0, 10) || !in(q.revLimit, 0.2, 5)) return false;
    q.throttle = std::clamp(q.throttle, 0.0, 1.0);
    q.speed = std::max(0.0, q.speed);
    e = q;
    return true;
}

constexpr int kNitroAt = 0xA4, kFuelAt = 0xD4;    // floats in the drive part: how much is left
struct Tanks {
    double nitro = 0;        // left, 0..1
    double fuel = 0, tank = 0;   // litres; tank 0: this vehicle has none
    double fuelLevel() const { return tank > 0 ? std::clamp(fuel / tank, 0.0, 1.0) : 1.0; }
};
// `p`: kDriveLen bytes from the engine object - kDriveBack. False unless the
// part points at that engine and holds what it should.
inline bool decodeTanks(const uint8_t* p, size_t n, uint64_t engine, Tanks& out) {
    using namespace detail;
    if (!p || n < kDriveLen || !engine || ptr(p, 0xF0) != engine) return false;
    const double nitro = at(p, kNitroAt), tank = at(p, 0xD0), fuel = at(p, kFuelAt);
    if (!in(nitro, -0.001, 1.001) || !in(tank, 0, 20000) || !in(fuel, -0.01, tank + 0.01)) return false;
    out.nitro = std::clamp(nitro, 0.0, 1.0);
    out.tank = tank;
    out.fuel = std::clamp(fuel, 0.0, tank);
    return true;
}

// The engine object is the player's when its fixed values are the ones the
// game gives by name for the player's car, and it turns as fast (read a
// moment apart, so not exactly).
inline bool sameEngine(const Engine& e, double speed, double idle, double redline) {
    return std::isfinite(speed) && std::isfinite(idle) && std::isfinite(redline) && redline > 1 &&
           std::fabs(e.idle - idle) < 0.05 && std::fabs(e.redline - redline) < 0.05 &&
           std::fabs(e.speed - speed) < 0.15 * redline;
}

// Every car has the boost gauge, but only a turbo makes torque with it. A
// turbo engine pushes past its rated torque (an Elegy: 1.4 times it on full
// boost); one without never does (five cars, full throttle at every speed: at
// most 1.000 times it). Seen once, it holds for that car.
class Turbo {
public:
    void newCar() { fitted_ = false; above_ = 0; }
    void remember() { fitted_ = true; }     // back in a car whose turbo was seen
    // One reading, any rate; each has to be a new one.
    bool step(const Engine& e) {
        if (fitted_) return true;
        above_ = !e.nitro() && e.boost > 0.1 && e.torque > 1.02 * e.ratedTorque ? above_ + 1 : 0;
        if (above_ >= 3) fitted_ = true;
        return fitted_;
    }
    bool fitted() const { return fitted_; }
private:
    bool fitted_ = false;
    int above_ = 0;
};

// The game's gauge runs from -1 (full vacuum) to 1, which is what bar means
// on a boost gauge. Forza sends PSI.
constexpr double kPsiPerBar = 14.5038;

// Handing the game its controls directly (SET_CONTROL_VALUE_NEXT_FRAME): what
// to ask for so the car gets `steer` (-1..1) or `pedal` (0..1). The game bends
// steering (control^1.2, no dead zone) and skips the first 3% of a pedal, as
// recorded: 0.20 -> 0.143, 0.60 -> 0.542; pedal 0.14 -> 0.11, 0.72 -> 0.71.
inline double steerControl(double steer) {
    if (!std::isfinite(steer)) return 0.0;
    return std::copysign(std::pow(std::min(1.0, std::fabs(steer)), 1.0 / 1.2), steer);
}
inline double pedalControl(double pedal) {
    if (!(pedal > 0.0)) return 0.0;
    return 0.03 + 0.97 * std::min(1.0, pedal);
}
// And back: how far a pedal the game was asked for that way moves the car.
inline double pedalOf(double control) { return control > 0.03 ? std::min(1.0, (control - 0.03) / 0.97) : 0.0; }
// The car's own pedals (pressed past the controller) for what the driver does.
// They aren't triggers: the brake only ever brakes and the gas drives in the
// gear that is in, reverse too. A trigger means the other one going backward.
// With the game's own gears it is the game that turns the brake trigger into
// reverse: near standstill and backward its controls are left to do that (off).
struct CarPedals { bool on = false; double gas = 0, brake = 0; };
inline CarPedals carPedals(bool manual, bool reverseGear, double throttle, double brake, double rt, double lt, double forwardMs) {
    auto unit = [](double v) { return v > 0.0 ? std::min(1.0, v) : 0.0; };
    if (manual) return {true, unit(throttle), unit(reverseGear ? brake : std::max(brake, lt))};
    if (forwardMs < -0.3 || (lt > 0.01 && forwardMs < 1.0)) return {};
    return {true, unit(rt), unit(lt)};
}
// The game's triggers from the pedals when the gear says which way to go, not the
// pedals: the gas drives that way, the brake only brakes. The game brakes with the
// trigger against the motion; standing still the handbrake holds the car instead,
// because there either trigger would drive it off.
struct Triggers { double right = 0, left = 0; bool hold = false; };
inline Triggers gearTriggers(bool reverse, double throttle, double brake, bool stopped, bool backward) {
    Triggers t{reverse ? 0.0 : throttle, reverse ? throttle : 0.0, false};
    if (brake > 0.02) {
        if (stopped) t.hold = true;
        else if (backward) t.right = std::max(t.right, brake);
        else t.left = std::max(t.left, brake);
    }
    return t;
}
// An automatic car's R and D on the shift paddles: only (nearly) standing still,
// D in every car you get into.
class PaddleReverse {
public:
    bool reverse() const { return reverse_; }
    void reset() { reverse_ = false; }
    bool step(bool up, bool down, bool toggle, double speedMs) {   // true when it changed
        if (std::fabs(speedMs) > 1.5) return false;
        const bool was = reverse_;
        if (toggle) reverse_ = !reverse_;
        if (down) reverse_ = true;
        if (up) reverse_ = false;
        return reverse_ != was;
    }
private:
    bool reverse_ = false;
};
// The car's "driving backward" flag: a byte of its driver inputs (part 0x0C).
// On, the gas goes to the gearbox below zero and its clutch closes in reverse;
// off, the clutch stays open there and only the engine revs (23 December).
constexpr int kBackwardAt = 0x14E;
// The clutch for reverse, closed by hand where the game leaves it open (Larp More
// Better: its target stays 0 with the gas down). Once each physics step (about 140
// a second): from where the game has it to closed in a third of a second.
class ReverseClutch {
public:
    // What to set; `game` back unchanged when it is closed further already.
    float step(bool on, float game) {
        if (!on || !std::isfinite(game)) { at_ = 0; return game; }
        at_ = std::min(1.0f, std::max(at_, std::clamp(game, 0.0f, 1.0f)) + 0.02f);
        return std::max(game, at_);
    }
private:
    float at_ = 0;
};
// Reverse on a game that ignores the controls. The ways to ask for it, tried in
// turn while the gas is held and the car stands still; what moves it is kept.
class ReverseWay {
public:
    enum { kFlag, kControls, kBoth, kFlagAlone, kWays };
    // The gas pressed and the car's own pedals used?  Ours in kFlag and kFlagAlone.
    bool pedals() const { return way_ == kFlag || way_ == kFlagAlone; }
    bool flag() const { return way_ != kControls; }
    bool controls() const { return way_ != kFlagAlone; }     // the triggers handed over as well
    int way() const { return way_; }
    bool found() const { return found_; }
    // Each script tick in reverse. 1: this way moves the car (said once), -1: on to the next way, -2: the last one failed too, 0: nothing new.
    int step(uint64_t now, double gas, double forwardMs, double speedMs) {
        if (gas < 0.4 || now - last_ > 300) since_ = 0;
        last_ = now;
        if (found_ || gas < 0.4) return 0;
        if (forwardMs < -0.6) { if (!since_ || !stood_) return 0; found_ = true; return 1; }
        if (std::fabs(speedMs) > 0.6) { since_ = 0; stood_ = false; return 0; }     // still rolling forward
        if (!since_) { since_ = now; stood_ = true; return 0; }
        if (now - since_ < 1500) return 0;
        since_ = now;
        const bool last = way_ + 1 >= kWays;
        way_ = last ? 0 : way_ + 1;
        return last ? -2 : -1;
    }
private:
    int way_ = kFlag;
    bool found_ = false, stood_ = false;
    uint64_t since_ = 0, last_ = 0;
};
// Does the car follow what it is asked for? Fed steady moments with the wheel
// turned; decides after 40: 1 follows, -1 does not, 0 not known yet.
class Follows {
public:
    void reset() { n_ = 0; err_ = size_ = 0; }
    int step(double asked, double got) {
        if (std::fabs(asked) < 0.1) return 0;
        err_ += std::fabs(asked - got); size_ += std::fabs(asked);
        if (++n_ < 40) return 0;
        const int r = err_ < 0.35 * size_ ? 1 : -1;
        error = err_ / n_;
        reset();
        return r;
    }
    double error = 0;
private:
    int n_ = 0;
    double err_ = 0, size_ = 0;
};

// After parking the game can carry on with the car in another object. The old one
// keeps the gearbox and everything else as it was, so it passes every check, but
// it stands still while the car drives. Fed the object's position (raw bytes).
class Frozen {
public:
    static constexpr int kPosOff = 0x290;
    // True once the position hasn't changed for 150 ms while the car moves.
    bool step(uint64_t object, const uint8_t (&pos)[12], double speedMs, uint64_t nowMs) {
        if (object != object_ || std::memcmp(pos, pos_, sizeof(pos_)) != 0 || !(std::fabs(speedMs) > 1.0)) {
            object_ = object; std::memcpy(pos_, pos, sizeof(pos_)); since_ = nowMs;
        }
        return nowMs - since_ > 150;
    }
private:
    uint64_t object_ = 0, since_ = 0;
    uint8_t pos_[12] = {};
};

// The game's gear numbers -> ours: 0 reverse, 1.. forward, -1 neutral / unknown.
inline int shownGear(int current, int first, int reverse) {
    if (first < 0 || current < 0) return -1;
    if (current == reverse) return 0;
    return current >= first ? current - first + 1 : -1;
}

// The gear to show while the game shifts by itself: the one it has chosen, from
// the start of the shift. The engaged one only follows once the shift is over,
// so a display of that lags every change.
inline int gearToShow(int engaged, int wanted, int count, int first, int reverse) {
    return shownGear(wanted >= 0 && wanted < count ? wanted : engaged, first, reverse);
}

// Which wheels are driven, from each wheel's share of the drive, the front
// wheels first: 0 front, 1 rear, 2 all (Forza's numbers), -1 unknown.
inline int drivetrain(const float* share, int wheels) {
    if (!share || wheels < 2 || wheels > 16) return -1;
    double front = 0, rear = 0;
    for (int i = 0; i < wheels; ++i) {
        if (!std::isfinite(share[i]) || share[i] < -0.001f || share[i] > 1.001f) return -1;
        (i < (wheels <= 3 ? 1 : 2) ? front : rear) += share[i];
    }
    const bool f = front > 0.01, r = rear > 0.01;
    return f && r ? 2 : f ? 0 : r ? 1 : -1;
}

}  // namespace gamecar
}  // namespace wb
