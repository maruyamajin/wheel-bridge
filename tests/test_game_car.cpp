#ifdef NDEBUG
#undef NDEBUG
#endif
// The car decoder on bytes recorded from the game (build 1.0.2.1): the car
// object +0x1A8..+0x2B0 and its engine object +0x30..+0xD4 at one moment.
#include "GameCar.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace wb::gamecar;

struct Moment { const char* what; uint64_t gearbox; const char* car; const char* engine; };
static const Moment kMoments[] = {
    {"elegy, nitro firing", 0x260D75188ull,
     "0000803f000000000000000000000000508243bb031d7abc000000005082433b0000000002000000000000000000c43e0000000000000000"
     "0af74b41c1e130c22a72b73e8618d73d3d2abf3c251ae9bc409811be000000000af74b41c1e130c22a72b73e8618d73d3d2abf3c251ae9bc"
     "409811be00000000f51777bf68da80bee052913dcaa17f3c6ea5813ee9a177bf7be25e3c39a3483be88f853d00c2fe3cb8547f3f3266613e"
     "1db9a5425ff1804504197f411d70623bf41777bf66da80bedf52913dc9a17f3c6da5813ee7a177bf7ae25e3c39a3483be78f853dfcc1fe3c"
     "b6547f3f3066613e61b4a5421ff18045ce977b419ad937bdc882fe60020000008851d76002000000",
     "0000803f51a33b4400000000c097454484511b460000803f010000000000000001000000010000002883fe6002000000a082fe6002000000"
     "461ec04200000000121d3f448470d14296d4f74366409a439672f8430000000000000000000000000000000000000000000000000000c841"
     "000000000000c8419a99193f000000000000c841000000000000c8416666e63e00000000000000000000000000000000cdcc8c3f"},
    {"no turbo, full throttle", 0x260D7B590ull,
     "0000803f00000000000000000000000000000000000000000000000000000000000000000200000000000000000000000000000000000000"
     "b5c485c1caf77942cf41cc3fdf7014c350ff983db0a45dbe342422bdbda54d3eb5c485c1caf77942cf41cc3fdf7014c350ff983db0a45dbe"
     "342422bdbda54d3e728c773fd044823e9e9268bc781a903fa3f481be3374773ff9820f3d28871d3f9e6eb93c3308f8bc29d17f3fa39d6fbf"
     "2caf38c3212ca045658481415e311ec0708c773fcf44823e9c9268bc771a903fa2f481be3374773ff9820f3d28871d3f9f6eb93c3508f8bc"
     "2bd17f3fa59d6fbfdfb838c3a32da045ed578041a2b00cc05815ff600200000090b5d76002000000",
     "0000803f770c2244000000007cbd72443758dc450000803f01000000000000000100000001000000b815ff60020000003015ff6002000000"
     "2ec2964200000000efb630440a06b242e0f87544b1ff3a449cbae5430000000000000000000000000000000000000000000000000000c841"
     "000000000000c8419a99193f000000000000c841000000000000c84100000000000000000000000000000000000000000000803f"},
    {"reversing, steered", 0x2613B12A0ull,
     "ce5b59bf000000000000000000000000e12f05bfe12f05bf00000000e12f053f0000000002000000000000000000883e0000000000000000"
     "cd6b3bc0f3a449bf2cd162bc84b0b04011c5e53b2b752bbbc2142a3f00000000cd6b3bc0f3a449bf2cd162bc84b0b04011c5e53b2b752bbb"
     "c2142a3f00000000f5de0c3f9dbb55bfb18e463c7056beb826c1553fb6dd0c3f1502a9bbdc282438c6d21abbb54a543c51fa7f3f76a9f4bb"
     "ee0ad4c59b1d1e45057a64417dbe2e3ef2de0c3f9abb55bfaf8e463c6e56beb822c1553fb4dd0c3f1302a9bbda282438c0d21abbb44a543c"
     "50fa7f3f75a9f4bbc20ad4c5c71d1e4538f260416b6e303e7091626102000000a0123b6102000000",
     "6c9f433fe071154300000000c4141e43da096a47f89738bf00000000000000000100000001000000d0916261020000004891626102000000"
     "72fdbd4200000000121d3f448470d1422bd1ed43e90494439672f8430000000000000000000000000000000000000000000000000000c841"
     "000000000000c8419a99193f000000000000c841000000000000c84100000000000000000000000000000000000000000000803f"},
    {"elegy, handbrake", 0x260D74D68ull,
     "00000000a260073f000000006666e63ebb84f7be000080bf00000000bb84f73e0000000002000000000000000000c53e0000000000000000"
     "d8961bc1c2c941c10d3abebfb88de4404b8215becec753bed30881be33812d3fd8961bc1c2c941c10d3abebfb88de4404b8215becec753be"
     "d30881be33812d3f89c523bfdac1443f84669a3b2ce7753e2e9f43bfdca622bf6809e4bd31e428c04722a9bdb14199bdbf677e3f061362bf"
     "a5ebc1c55fe2024521928d425cca203e89c523bfdac1443f7f669a3b25e7753e2e9f43bfdca622bf6909e4bd31e428c04622a9bdb04199bd"
     "be677e3f051362bf86ebc1c5d4e20245352e8d425724b63ee89bfe6002000000684dd76002000000",
     "00000000d852b843000000000b2ff8c123940cc7000080bf00000000000000000100000001000000489cfe6002000000c09bfe6002000000"
     "8eadbc4200000000121d3f448470d1422bd1ed43e90494439672f843cdcccc3d00000000000000005ad8c33e00000000000000000000c841"
     "000000000000c8419a99193f000000000000c841000000000000c84100000000000000000000000000000000000000000000803f"},
    {"parked: not a car object", 0x260D734A8ull,
     "4027d7600200000000000000000000000000000000000000000000000000000000000000000000000000803f000000000000000000000000"
     "000000000000803f000000000000000000000000000000000000803f00000000000000000000000000000000000000000000000000000000"
     "00000000000000000000000000000000000000000000000000628cbe00000000000000000100000000000000000000001600000002000000"
     "d0acdfcb8500000040e4b53701000000d3868f3dd3868f3d192f694400000000192f694478fe75bff0acdfcb85000000b0f8982f01000000"
     "d101b83dd101b83de6177e4400000000e6177e44d9ffe5ff2811ff6002000000a834d76002000000",
     "000000008470d1420000000023460cc10000000018896cbf000100008080808001000000010000008811ff60020000000011ff6002000000"
     "74b0c84200000000121d3f448470d14296d4f74366409a439672f843cdcccc3d9cc7da410078643aec21c93e0000f1e50646213fd7cdc441"
     "ae47613e619a13429a99193f000000000000c841000000000000c8410000000000000000aad74a3d0000000082b4ab3c0000803f"},
};

static std::vector<uint8_t> bytes(const char* hex) {
    std::vector<uint8_t> v;
    for (size_t i = 0; hex[i]; i += 2) v.push_back(static_cast<uint8_t>(std::stoi(std::string(hex + i, 2), nullptr, 16)));
    return v;
}
static bool near_(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static void put(std::vector<uint8_t>& b, int off, int base, float v) { std::memcpy(b.data() + (off - base), &v, 4); }

int main() {
    std::vector<uint8_t> car[5], eng[5];
    for (int i = 0; i < 5; ++i) {
        car[i] = bytes(kMoments[i].car); eng[i] = bytes(kMoments[i].engine);
        assert(car[i].size() == kCarLen && eng[i].size() == kEngineLen);
    }
    Car c; Engine e;

    {   // The Elegy at 165 km/h, flat out with nitro firing: 45% more power,
        // the rev limit raised by 10%, the turbo at full boost.
        assert(decodeCar(car[0].data(), kCarLen, kMoments[0].gearbox, c));
        assert(near_(c.throttle, 1, 1e-6) && c.brake == 0 && !c.handbrake && near_(c.steer, 0.015, 0.001) && near_(c.wheelDeg, 0.17, 0.01));
        assert(decodeEngine(eng[0].data(), kEngineLen, e));
        assert(e.nitro() && near_(e.nitroPower, 0.45, 1e-6) && near_(e.revLimit, 1.1, 1e-6));
        assert(near_(e.speed, 750.6, 0.1) && near_(e.torque, 790.4, 0.1) && near_(e.boost, 1, 1e-6) && near_(e.temperature, 96.1, 0.1));
        assert(near_(e.redline * 9.5493, 7300, 1) && near_(e.idle * 9.5493, 1000, 1) && near_(e.ratedTorque, 495.7, 0.1));
        assert(near_(e.watts(), 790.4 * 750.6, 200));
        // The engine object is this car's: its fixed values are the named ones.
        assert(sameEngine(e, 745, 104.7198, 764.4542) && sameEngine(e, 700, 104.7198, 764.4542));
        assert(!sameEngine(e, 750.6, 89.0, 706.9));            // another car's
        assert(!sameEngine(e, 200, 104.7198, 764.4542));       // the same model, but not turning alike
        assert(!sameEngine(e, NAN, 104.7198, 764.4542) && !sameEngine(e, 750, 0, 0));
    }
    {   // A car without a turbo, flat out: the gauge reads full all the same.
        assert(decodeCar(car[1].data(), kCarLen, kMoments[1].gearbox, c) && decodeEngine(eng[1].data(), kEngineLen, e));
        assert(near_(e.boost, 1, 1e-3) && !e.nitro() && near_(e.torque, 971, 0.1) && near_(e.ratedTorque, 983.9, 0.1) && e.revLimit == 1);
        Turbo t;
        for (int i = 0; i < 100; ++i) assert(!t.step(e));
    }
    {   // Reversing with the wheels turned right: throttle is still throttle.
        assert(decodeCar(car[2].data(), kCarLen, kMoments[2].gearbox, c) && decodeEngine(eng[2].data(), kEngineLen, e));
        assert(near_(c.throttle, 0.849, 0.001) && c.brake == 0 && near_(c.steer, 0.52, 0.001) && near_(c.wheelDeg, 29.8, 0.1));
    }
    {   // Handbrake turn: rolling, handbrake and brake on, full steering, off the throttle.
        assert(decodeCar(car[3].data(), kCarLen, kMoments[3].gearbox, c) && decodeEngine(eng[3].data(), kEngineLen, e));
        assert(c.handbrake && near_(c.brake, 0.529, 0.001) && near_(c.steer, 1, 1e-6) && near_(c.wheelDeg, 27.7, 0.1) && c.throttle == 0);
        assert(e.torque < 0 && e.watts() < 0 && near_(e.boost, -1, 1e-6));   // engine braking, no boost
    }
    {   // Parked, the address belonged to something else that still held the
        // gearbox pointer: refused, and nothing is written.
        Car before; before.throttle = 0.25; c = before;
        assert(!decodeCar(car[4].data(), kCarLen, kMoments[4].gearbox, c) && c.throttle == 0.25);
    }
    {   // What a car object can't be.
        const uint64_t gb = kMoments[0].gearbox;
        auto refused = [&](auto change) { auto b = car[0]; change(b); return !decodeCar(b.data(), b.size(), gb, c); };
        assert(!decodeCar(car[0].data(), kCarLen, gb + 8, c));          // another car's gearbox
        assert(!decodeCar(car[0].data(), kCarLen, 0, c) && !decodeCar(nullptr, kCarLen, gb, c) && !decodeCar(car[0].data(), kCarLen - 1, gb, c));
        assert(refused([](auto& b) { put(b, 0x1A8, kCarOff, 1.5f); }));  // throttle
        assert(refused([](auto& b) { put(b, 0x1AC, kCarOff, NAN); }));
        assert(refused([](auto& b) { put(b, 0x1BC, kCarOff, -3.0f); }));
        assert(refused([](auto& b) { put(b, 0x1C4, kCarOff, 0.2f); }));  // the angle's copy disagrees
        assert(refused([](auto& b) { put(b, 0x264, kCarOff, 0.9f); }));  // directions not at right angles
        assert(refused([](auto& b) { std::memset(b.data() + (0x260 - kCarOff), 0, 0x30); }));
        assert(refused([](auto& b) { std::memset(b.data() + (0x2A0 - kCarOff), 0, 8); }));   // no engine
        std::vector<uint8_t> none(kCarLen, 0);
        assert(!decodeCar(none.data(), none.size(), gb, c));
    }
    {   // What an engine can't be; the last good one is left alone.
        assert(decodeEngine(eng[0].data(), kEngineLen, e));
        const double was = e.torque;
        auto refused = [&](int off, float v) { auto b = eng[0]; put(b, off, kEngineOff, v); return !decodeEngine(b.data(), b.size(), e); };
        assert(refused(0x34, 5000) && refused(0x34, NAN) && refused(0x3C, 1e9f) && refused(0x44, 7) && refused(0x70, 5) &&
               refused(0x74, 700) && refused(0x78, 0) && refused(0xBC, -1) && refused(0xD0, 0) && refused(0x68, 1e6f));
        assert(!decodeEngine(nullptr, kEngineLen, e) && !decodeEngine(eng[0].data(), kEngineLen - 1, e) && e.torque == was);
    }
    {   // Turbo: seen on the third reading past its rated torque, never from nitro.
        Engine t; t.ratedTorque = 500; t.boost = 0.6; t.torque = 600;
        Turbo u;
        assert(!u.step(t) && !u.step(t) && u.step(t) && u.fitted());
        t.boost = -1; t.torque = -60; assert(u.step(t));                 // and it stays seen
        u.newCar(); assert(!u.fitted());
        t.boost = 1; t.torque = 650; t.nitroPower = 0.3;
        for (int i = 0; i < 50; ++i) assert(!u.step(t));                 // nitro makes torque without a turbo
        t.nitroPower = 0; t.torque = 505;
        for (int i = 0; i < 50; ++i) assert(!u.step(t));                 // 1% over: not a turbo
        t.torque = 600; u.step(t); u.step(t); t.torque = 400; u.step(t); t.torque = 600; u.step(t); u.step(t);
        assert(!u.fitted());                                             // three in a row
    }
    {   // Gears: the game counts reverse as 0 and the first forward gear as 1 (or 2).
        assert(shownGear(0, 1, 0) == 0 && shownGear(1, 1, 0) == 1 && shownGear(6, 1, 0) == 6);
        assert(shownGear(2, 2, 0) == 1 && shownGear(1, 2, 0) == -1);      // a neutral between them
        assert(shownGear(0, 0, -1) == 1);                                // one speed, no reverse
        assert(gearToShow(2, 3, 7, 1, 0) == 3 && gearToShow(3, 3, 7, 1, 0) == 3 && gearToShow(1, 0, 7, 1, 0) == 0);   // during a shift: the new one
        assert(gearToShow(2, -1, 7, 1, 0) == 2 && gearToShow(2, 9, 7, 1, 0) == 2);
        assert(shownGear(-1, 1, 0) == -1 && shownGear(3, -1, 0) == -1);
    }
    {   // Drivetrain from the wheels' shares of the drive.
        const float fwd[4] = {0.5f, 0.5f, 0, 0}, rwd[4] = {0, 0, 0.5f, 0.5f}, awd[4] = {0.2f, 0.2f, 0.3f, 0.3f}, none[4] = {},
                    bad[4] = {NAN, 0, 0, 0}, bike[2] = {0, 1}, six[6] = {0, 0, 0.25f, 0.25f, 0.25f, 0.25f};
        assert(drivetrain(fwd, 4) == 0 && drivetrain(rwd, 4) == 1 && drivetrain(awd, 4) == 2);
        assert(drivetrain(none, 4) == -1 && drivetrain(bad, 4) == -1 && drivetrain(bike, 2) == 1 && drivetrain(six, 6) == 1);
        assert(drivetrain(nullptr, 4) == -1 && drivetrain(rwd, 1) == -1);
    }
    {   // Nitro and fuel, in the part the engine object sits in (an Elegy, 0.77 of its nitro and 33.8 of 50 litres left).
        std::vector<uint8_t> d(kDriveLen, 0); const uint64_t engine = 0x260FEFE50ull; Tanks k;
        std::memcpy(d.data() + 0xF0, &engine, 8); put(d, 0xA4, 0, 0.7724f); put(d, 0xD0, 0, 50); put(d, 0xD4, 0, 33.8f);
        assert(decodeTanks(d.data(), d.size(), engine, k) && near_(k.nitro, 0.7724, 1e-6) && near_(k.fuel, 33.8, 1e-5) && near_(k.fuelLevel(), 0.676, 1e-6));
        assert(!decodeTanks(d.data(), d.size(), engine + 8, k) && !decodeTanks(d.data(), d.size() - 1, engine, k) && !decodeTanks(nullptr, kDriveLen, engine, k));
        auto refused = [&](int off, float v) { auto b = d; put(b, off, 0, v); return !decodeTanks(b.data(), b.size(), engine, k); };
        assert(refused(0xA4, 1.5f) && refused(0xA4, NAN) && refused(0xD0, -1) && refused(0xD4, 60) && refused(0xD4, NAN));
        put(d, 0xD0, 0, 0); put(d, 0xD4, 0, 0);                                    // no tank: never shown empty
        assert(decodeTanks(d.data(), d.size(), engine, k) && k.fuelLevel() == 1);
    }
    {   // Direct input: the control that gives a steering or pedal value, against what the game made of it.
        assert(near_(steerControl(0.542), 0.60, 0.002) && near_(steerControl(-0.143), -0.20, 0.003) && near_(steerControl(0.301), 0.37, 0.003));
        assert(steerControl(0) == 0 && steerControl(1) == 1 && steerControl(-3) == -1 && steerControl(NAN) == 0);
        assert(near_(pedalControl(0.11), 0.14, 0.004) && near_(pedalControl(0.71), 0.72, 0.004) && pedalControl(0) == 0 && pedalControl(1) == 1 && pedalControl(NAN) == 0);
        Follows w; int r = 0;
        for (int i = 0; i < 200; ++i) assert(w.step(0.05, 0) == 0);                // straight ahead says nothing
        for (int i = 0; i < 40; ++i) r = w.step(0.4, 0.38);
        assert(r == 1 && near_(w.error, 0.02, 1e-9));
        for (int i = 0; i < 40; ++i) r = w.step(-0.4, 0);
        assert(r == -1);
    }
    {   // A copy of the car left behind when the game moved it to another object (24 December, 00:01:53).
        Frozen f; uint8_t p[12] = {1, 2, 3}, q[12] = {9};
        for (uint64_t t = 0; t < 5000; t += 30) assert(!f.step(0x1000, p, 0.0, t));       // parked: standing still is right
        assert(!f.step(0x1000, p, 5, 5000) && !f.step(0x1000, p, 5, 5100) && f.step(0x1000, p, 5, 5180));
        assert(!f.step(0x2000, q, 5, 5210));                                              // the live one
        for (uint64_t t = 5240; t < 9000; t += 30) { q[1] = uint8_t(t / 30); assert(!f.step(0x2000, q, 5, t)); }
    }
    {   // The car's own pedals. Reverse is the gas in reverse gear, never the brake (29 December, 22:14:48).
        auto is = [](CarPedals p, bool on, double g, double b) { return p.on == on && (!on || (near_(p.gas, g, 1e-9) && near_(p.brake, b, 1e-9))); };
        assert(is(carPedals(true, true, 1.0, 0, 0, 1.0, 0), true, 1, 0));                 // reverse gear, gas: the triggers say LT
        assert(is(carPedals(true, true, 0, 0.6, 0.6, 0, -3), true, 0, 0.6));              // braking while rolling backward: the triggers say RT
        assert(is(carPedals(true, false, 0.8, 0, 0.8, 0, 5), true, 0.8, 0) && is(carPedals(true, false, 0, 0.5, 0, 0.5, 5), true, 0, 0.5));
        assert(is(carPedals(true, false, 0, 0, 0, 0.12, 20), true, 0, 0.12));             // engine braking
        assert(is(carPedals(true, false, 0, 1, 0, 0, 0), true, 0, 1));                    // held at rest
        assert(is(carPedals(false, false, 0, 1, 0, 1, 0), false, 0, 0) && is(carPedals(false, false, 0, 1, 1, 0, -4), false, 0, 0));   // the game's own gears: it reverses
        assert(is(carPedals(false, false, 0, 1, 0, 1, 9), true, 0, 1) && is(carPedals(false, false, 1, 0, 1, 0, 0), true, 1, 0) && is(carPedals(true, false, NAN, -1, 0, 0, 0), true, 0, 0));
    }
    {   // Which way gets the car into reverse: tried in turn at rest, kept once it moves backward.
        ReverseWay w; uint64_t t = 1000;
        assert(w.pedals() && w.flag() && w.controls());
        for (int i = 0; i < 100; ++i) assert(w.step(t += 30, 0.1, 0, 0) == 0);            // no gas: nothing is judged
        for (int i = 0; i < 40; ++i) assert(w.step(t += 30, 1, 0.2, 0.2) == 0);
        for (int i = 0; i < 20; ++i) assert(w.step(t += 30, 1, 3, 3) == 0);               // rolling forward says nothing
        assert(w.way() == ReverseWay::kFlag);
        int r = 0, n = 0;
        while (!(r = w.step(t += 30, 1, 0, 0))) ++n;
        assert(r == -1 && n >= 49 && n <= 52 && w.way() == ReverseWay::kControls && !w.pedals() && !w.flag());
        while (!(r = w.step(t += 30, 1, 0, 0))) {}
        assert(r == -1 && w.way() == ReverseWay::kBoth && !w.pedals() && w.flag());
        while (!(r = w.step(t += 30, 1, 0, 0))) {}
        assert(r == -1 && w.way() == ReverseWay::kFlagAlone && !w.controls());
        while (!(r = w.step(t += 30, 1, 0, 0))) {}
        assert(r == -2 && w.way() == ReverseWay::kFlag && !w.found());
        assert(w.step(t += 30, 1, -0.3, 0.3) == 0 && w.step(t += 30, 1, -0.8, 0.8) == 1 && w.found());
        for (int i = 0; i < 200; ++i) assert(w.step(t += 30, 1, 0, 0) == 0);              // kept, also against a wall
        assert(w.way() == ReverseWay::kFlag);
        ReverseWay h; t = 9000;                                                           // already rolling backward down a hill proves nothing
        assert(h.step(t += 30, 1, -2, 2) == 0 && h.step(t += 30, 1, -3, 3) == 0 && !h.found());
    }
    {   // The clutch for reverse: closes smoothly, never opens what the game has closed, starts anew after a pause.
        ReverseClutch c; float was = 0; int n = 0;
        for (; was < 1.0f; ++n) { const float v = c.step(true, 0.0f); assert(v > was && v - was < 0.021f && v <= 1.0f); was = v; }
        assert(n >= 49 && n <= 52 && c.step(true, 0.0f) == 1.0f);                         // 50 physics steps
        assert(c.step(false, 0.3f) == 0.3f && c.step(true, 0.0f) < 0.03f);
        assert(c.step(true, 0.9f) >= 0.9f && c.step(true, 1.0f) == 1.0f && std::isnan(c.step(true, NAN)));
    }
    std::puts("game_car ok");
}
