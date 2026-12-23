#ifdef NDEBUG
#undef NDEBUG
#endif
#include "SimHubOut.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace wb::simhub;

// Reads back at the offsets the Forza documentation gives, independently of pack().
template <class T> static T at(const uint8_t* p, size_t off) { T v; std::memcpy(&v, p + off, sizeof v); return v; }

int main() {
    {   // An empty frame: 324 bytes, all zero (race off).
        Frame f; uint8_t b[kPacketSize]; std::memset(b, 0xAB, sizeof b);
        assert(pack(f, b) == 324);
        for (uint8_t c : b) assert(c == 0);
    }
    {   // Every field lands at its documented offset.
        Frame f;
        f.raceOn = 1; f.timestampMs = 123456;
        f.maxRpm = 7500; f.idleRpm = 800; f.rpm = 4321;
        f.accel[0] = 1; f.accel[1] = 2; f.accel[2] = 3;
        f.velocity[0] = 4; f.velocity[1] = 5; f.velocity[2] = 6;
        f.angular[0] = 7; f.angular[1] = 8; f.angular[2] = 9;
        f.yaw = 0.5f; f.pitch = -0.25f; f.roll = 0.125f;
        for (int w = 0; w < 4; ++w) {
            f.suspensionNorm[w] = 0.1f * w; f.slipRatio[w] = 1.0f + w; f.wheelSpeed[w] = 10.0f + w;
            f.rumbleStrip[w] = w & 1; f.puddle[w] = 0.01f * w; f.surfaceRumble[w] = 0.02f * w;
            f.slipAngle[w] = 0.3f * w; f.combinedSlip[w] = 0.4f * w; f.suspensionM[w] = 0.05f * w;
            f.tyreTemp[w] = 150.0f + w;
        }
        f.carOrdinal = 0x1234567; f.carClass = 3; f.performanceIndex = 650; f.drivetrain = 1; f.cylinders = 6;
        f.position[0] = -100; f.position[1] = 20; f.position[2] = 300;
        f.speed = 33.3f; f.power = 1000; f.torque = 400;
        f.boost = 1.5f; f.fuel = 1.0f; f.distance = 999.5f;
        f.bestLap = 61; f.lastLap = 62; f.currentLap = 12; f.raceTime = 80;
        f.lap = 0x0102; f.racePosition = 4;
        f.throttle = 200; f.brake = 100; f.clutch = 50; f.handbrake = 255; f.gear = 3;
        f.steer = -64; f.drivingLine = 5; f.aiBrake = -5;
        uint8_t b[kPacketSize];
        assert(pack(f, b) == kPacketSize);
        assert(at<int32_t>(b, 0) == 1 && at<uint32_t>(b, 4) == 123456);
        assert(at<float>(b, 8) == 7500 && at<float>(b, 12) == 800 && at<float>(b, 16) == 4321);
        assert(at<float>(b, 20) == 1 && at<float>(b, 28) == 3 && at<float>(b, 32) == 4 && at<float>(b, 40) == 6);
        assert(at<float>(b, 44) == 7 && at<float>(b, 48) == 8 && at<float>(b, 52) == 9);
        assert(at<float>(b, 56) == 0.5f && at<float>(b, 60) == -0.25f && at<float>(b, 64) == 0.125f);
        assert(at<float>(b, 68 + 12) == f.suspensionNorm[3] && at<float>(b, 84) == 1.0f && at<float>(b, 96) == 4.0f);
        assert(at<float>(b, 100) == 10.0f && at<float>(b, 112) == 13.0f);
        assert(at<int32_t>(b, 116) == 0 && at<int32_t>(b, 120) == 1 && at<int32_t>(b, 128) == 1);
        assert(at<float>(b, 132 + 8) == f.puddle[2] && at<float>(b, 148 + 12) == f.surfaceRumble[3]);
        assert(at<float>(b, 164 + 4) == f.slipAngle[1] && at<float>(b, 180 + 8) == f.combinedSlip[2]);
        assert(at<float>(b, 196 + 12) == f.suspensionM[3]);
        assert(at<int32_t>(b, 212) == 0x1234567 && at<int32_t>(b, 216) == 3 && at<int32_t>(b, 220) == 650);
        assert(at<int32_t>(b, 224) == 1 && at<int32_t>(b, 228) == 6);
        for (size_t i = 232; i < 244; ++i) assert(b[i] == 0);   // Horizon bytes
        assert(at<float>(b, 244) == -100 && at<float>(b, 248) == 20 && at<float>(b, 252) == 300);
        assert(at<float>(b, 256) == 33.3f && at<float>(b, 260) == 1000 && at<float>(b, 264) == 400);
        assert(at<float>(b, 268) == 150 && at<float>(b, 280) == 153);
        assert(at<float>(b, 284) == 1.5f && at<float>(b, 288) == 1.0f && at<float>(b, 292) == 999.5f);
        assert(at<float>(b, 296) == 61 && at<float>(b, 300) == 62 && at<float>(b, 304) == 12 && at<float>(b, 308) == 80);
        assert(at<uint16_t>(b, 312) == 0x0102 && b[314] == 4);
        assert(b[315] == 200 && b[316] == 100 && b[317] == 50 && b[318] == 255 && b[319] == 3);
        assert(at<int8_t>(b, 320) == -64 && at<int8_t>(b, 321) == 5 && at<int8_t>(b, 322) == -5 && b[323] == 0);
        // The enum names agree with the documented numbers.
        static_assert(kSpeed == 256 && kGear == 319 && kSteer == 320 && kPosition == 244 && kPad == 323, "offsets");
    }
    {   // Not-a-number never reaches SimHub.
        Frame f; f.rpm = NAN; f.speed = INFINITY; f.accel[1] = -INFINITY;
        uint8_t b[kPacketSize]; pack(f, b);
        assert(at<float>(b, 16) == 0 && at<float>(b, 256) == 0 && at<float>(b, 24) == 0);
    }
    {   // Conversions.
        assert(unitByte(0) == 0 && unitByte(1) == 255 && unitByte(0.5) == 128 && unitByte(2) == 255 && unitByte(-1) == 0 && unitByte(NAN) == 0);
        assert(steerByte(-1) == -127 && steerByte(1) == 127 && steerByte(0) == 0 && steerByte(5) == 127 && steerByte(NAN) == 0);
        assert(gearByte(0) == 0 && gearByte(1) == 1 && gearByte(6) == 6 && gearByte(12) == 10);
        assert(gearByte(-1) == kGearNeutral && gearByte(-2) == kGearNeutral);
        assert(std::fabs(rpmOf(2 * 3.14159265358979323846 * 100) - 6000) < 0.01 && rpmOf(-5) == 0 && rpmOf(NAN) == 0);
        assert(slipOf(0.1) == 1.0f && slipOf(-1) == -10.0f && slipOf(0) == 0 && slipOf(NAN) == 0 && slipOf(50) == 10.0f);
        assert(std::fabs(radOf(180) - 3.14159265f) < 1e-5 || std::fabs(radOf(180) + 3.14159265f) < 1e-5);
        assert(std::fabs(radOf(270) + 3.14159265f / 2) < 1e-5 && std::fabs(radOf(-90) + 3.14159265f / 2) < 1e-5);
        assert(std::fabs(angleStep(350, 10) - 20) < 1e-9 && std::fabs(angleStep(10, 350) + 20) < 1e-9);
    }
    std::puts("simhub_out ok");
}
