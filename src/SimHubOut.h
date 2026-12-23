#pragma once

// SimHub output (opt-in, this computer only): the player's car sent as UDP
// packets in the Forza Horizon "Data Out" layout (324 bytes, little-endian),
// which SimHub reads as Forza Horizon 4 / 5. Pure packing, no game or network
// calls, so it is tested on its own.
//
// Layout: Forza Motorsport "Data Out" documentation (Sled + Dash fields) and
// the Forza Horizon 6 documentation (the same 324 bytes, with 12 Horizon bytes
// after NumCylinders and one pad byte at the end). Offsets are checked in
// tests/test_simhub_out.cpp.
//
// Axes as in Forza: car local, X right, Y up, Z forward. Speed m/s, wheel
// rotation rad/s, angles rad. Values Wheel Bridge doesn't know stay 0.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wb {
namespace simhub {

constexpr size_t kPacketSize = 324;
constexpr int kDefaultPort = 5300;
constexpr double kPeakSlip = 0.1;     // the tyre model's "rolling" limit: sent as 1.0 (Forza: above 1 = no grip)
constexpr uint8_t kGearNeutral = 11;  // Forza parsers' neutral (0 is reverse)

struct Frame {
    int32_t raceOn = 0;             // 1 driving a car, 0 on foot, paused or loading
    uint32_t timestampMs = 0;
    float maxRpm = 0, idleRpm = 0, rpm = 0;
    float accel[3] = {};            // m/s^2, X right, Y up, Z forward
    float velocity[3] = {};         // m/s, same axes
    float angular[3] = {};          // rad/s: pitch, yaw (+ turning right), roll
    float yaw = 0, pitch = 0, roll = 0;   // rad
    float suspensionNorm[4] = {};   // 0 stretched .. 1 compressed (not known: 0)
    float slipRatio[4] = {};        // normalized, |1| = the grip limit
    float wheelSpeed[4] = {};       // rad/s
    int32_t rumbleStrip[4] = {};
    float puddle[4] = {};
    float surfaceRumble[4] = {};
    float slipAngle[4] = {};
    float combinedSlip[4] = {};     // grip in use, 1 = all of it
    float suspensionM[4] = {};
    int32_t carOrdinal = 0, carClass = 0, performanceIndex = 0, drivetrain = 0, cylinders = 0;
    float position[3] = {};         // m, world (X east, Y up, Z north)
    float speed = 0, power = 0, torque = 0;
    float tyreTemp[4] = {};
    float boost = 0, fuel = 0, distance = 0;
    float bestLap = 0, lastLap = 0, currentLap = 0, raceTime = 0;
    uint16_t lap = 0;
    uint8_t racePosition = 0, throttle = 0, brake = 0, clutch = 0, handbrake = 0, gear = 0;
    int8_t steer = 0, drivingLine = 0, aiBrake = 0;
};

// Field offsets (bytes), as the documentation gives them.
enum Offset : size_t {
    kRaceOn = 0, kTimestamp = 4, kMaxRpm = 8, kIdleRpm = 12, kRpm = 16,
    kAccel = 20, kVelocity = 32, kAngular = 44, kYaw = 56, kPitch = 60, kRoll = 64,
    kSuspNorm = 68, kSlipRatio = 84, kWheelSpeed = 100, kRumble = 116, kPuddle = 132,
    kSurfaceRumble = 148, kSlipAngle = 164, kCombined = 180, kSuspM = 196,
    kCarOrdinal = 212, kCarClass = 216, kPi = 220, kDrivetrain = 224, kCylinders = 228,
    kHorizon = 232,   // 12 bytes, Horizon only (left 0)
    kPosition = 244, kSpeed = 256, kPower = 260, kTorque = 264, kTyreTemp = 268,
    kBoost = 284, kFuel = 288, kDistance = 292, kBestLap = 296, kLastLap = 300,
    kCurrentLap = 304, kRaceTime = 308, kLap = 312, kRacePosition = 314,
    kThrottle = 315, kBrake = 316, kClutch = 317, kHandbrake = 318, kGear = 319,
    kSteer = 320, kDrivingLine = 321, kAiBrake = 322, kPad = 323,
};

namespace detail {
struct Writer {
    uint8_t* out;
    size_t at = 0;
    template <class T> void put(T v) { std::memcpy(out + at, &v, sizeof v); at += sizeof v; }   // x86-64: little-endian
    void f(float v) { put(std::isfinite(v) ? v : 0.0f); }
    void f4(const float* v) { for (int i = 0; i < 4; ++i) f(v[i]); }
    void f3(const float* v) { for (int i = 0; i < 3; ++i) f(v[i]); }
    void i4(const int32_t* v) { for (int i = 0; i < 4; ++i) put(v[i]); }
    void zeros(size_t n) { std::memset(out + at, 0, n); at += n; }
};
}  // namespace detail

// Writes the packet; returns the bytes written (always kPacketSize).
inline size_t pack(const Frame& f, uint8_t (&out)[kPacketSize]) {
    detail::Writer w{out};
    w.put(f.raceOn); w.put(f.timestampMs);
    w.f(f.maxRpm); w.f(f.idleRpm); w.f(f.rpm);
    w.f3(f.accel); w.f3(f.velocity); w.f3(f.angular);
    w.f(f.yaw); w.f(f.pitch); w.f(f.roll);
    w.f4(f.suspensionNorm); w.f4(f.slipRatio); w.f4(f.wheelSpeed);
    w.i4(f.rumbleStrip); w.f4(f.puddle); w.f4(f.surfaceRumble);
    w.f4(f.slipAngle); w.f4(f.combinedSlip); w.f4(f.suspensionM);
    w.put(f.carOrdinal); w.put(f.carClass); w.put(f.performanceIndex); w.put(f.drivetrain); w.put(f.cylinders);
    w.zeros(12);
    w.f3(f.position);
    w.f(f.speed); w.f(f.power); w.f(f.torque);
    w.f4(f.tyreTemp);
    w.f(f.boost); w.f(f.fuel); w.f(f.distance);
    w.f(f.bestLap); w.f(f.lastLap); w.f(f.currentLap); w.f(f.raceTime);
    w.put(f.lap); w.put(f.racePosition);
    w.put(f.throttle); w.put(f.brake); w.put(f.clutch); w.put(f.handbrake); w.put(f.gear);
    w.put(f.steer); w.put(f.drivingLine); w.put(f.aiBrake);
    w.zeros(1);
    return w.at;
}

// 0..1 -> 0..255.
inline uint8_t unitByte(double v) {
    if (!std::isfinite(v)) return 0;
    return static_cast<uint8_t>(std::lround(std::clamp(v, 0.0, 1.0) * 255.0));
}
// -1 (left) .. 1 (right) -> -127..127.
inline int8_t steerByte(double v) {
    if (!std::isfinite(v)) return 0;
    return static_cast<int8_t>(std::lround(std::clamp(v, -1.0, 1.0) * 127.0));
}
// Wheel Bridge's shown gear (-2 none, -1 neutral, 0 reverse, 1.. forward) ->
// Forza's (0 reverse, 1..10 forward, 11 neutral).
inline uint8_t gearByte(int shown) {
    if (shown == 0) return 0;
    if (shown >= 1) return static_cast<uint8_t>(std::min(shown, 10));
    return kGearNeutral;
}
inline float rpmOf(double radS) {
    return std::isfinite(radS) && radS > 0.0 ? static_cast<float>(radS * 60.0 / (2.0 * 3.14159265358979323846)) : 0.0f;
}
// A wheel's slip ratio (-1 locked .. 0 rolling .. + spinning) in Forza's scale.
inline float slipOf(double ratio) {
    if (!std::isfinite(ratio)) return 0.0f;
    return static_cast<float>(std::clamp(ratio / kPeakSlip, -10.0, 10.0));
}
// Degrees -> radians, any angle wrapped to -pi..pi.
inline float radOf(double deg) {
    if (!std::isfinite(deg)) return 0.0f;
    double r = std::remainder(deg, 360.0) * 3.14159265358979323846 / 180.0;
    return static_cast<float>(r);
}
// The change of an angle in degrees, the short way round (-180..180).
inline double angleStep(double fromDeg, double toDeg) {
    return std::remainder(toDeg - fromDeg, 360.0);
}

}  // namespace simhub
}  // namespace wb
