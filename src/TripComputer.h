#pragma once

// Trip computer: distance, time and fuel since the last reset, across cars,
// and how far this car's fuel still goes. Distance is speed over time, fuel is
// what left the car's own tank. Pure maths (tests/test_trip.cpp).

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace wb {

class TripComputer {
public:
    double km = 0, litres = 0, seconds = 0;      // since the reset (seconds: while moving)

    void reset() { km = litres = seconds = 0; }  // the range keeps what this car taught it
    // Another car, or its tank can't be read: no fuel is counted across the change.
    void newCar() { fuel_ = -1; carKm_ = nearKm_ = nearLitres_ = 0; }

    // Every tick: seconds since the last one, speed (m/s), litres left (< 0: can't be read).
    void step(double dt, double speed, double fuel) {
        if (!(dt > 0) || dt > 1.0 || !std::isfinite(speed)) { fuel_ = fuel >= 0 ? fuel : -1; return; }
        speed = std::fabs(speed);
        if (speed > 0.3 && speed < 200) {
            const double d = speed * dt / 1000.0, keep = std::exp(-d / kNearKm);
            km += d; carKm_ += d; seconds += dt;
            nearKm_ = nearKm_ * keep + d;
            nearLitres_ *= keep;
        }
        if (!(fuel >= 0)) { fuel_ = -1; return; }
        if (fuel_ >= 0) {
            const double used = fuel_ - fuel;
            if (used > 0 && used < 1.0) { litres += used; nearLitres_ += used; }   // more at once: not the engine
        }
        fuel_ = fuel;
    }
    double averageKmh() const { return seconds > 1 ? km / seconds * 3600.0 : 0.0; }
    // Litres per 100 km over the trip; -1 until there is enough to say.
    double per100km() const { return km > 0.1 && litres > 0 ? litres / km * 100.0 : -1.0; }
    // Kilometres left at how this car used fuel over its last few; -1 until it did 500 m.
    double rangeKm() const {
        return fuel_ >= 0 && carKm_ > 0.5 && nearLitres_ > 0.001 ? fuel_ / (nearLitres_ / nearKm_) : -1.0;
    }

    std::string save() const { char s[80]; std::snprintf(s, sizeof(s), "%.3f %.3f %.0f", km, litres, seconds); return s; }
    bool load(const std::string& s) {
        double a = 0, b = 0, c = 0;
        if (std::sscanf(s.c_str(), "%lf %lf %lf", &a, &b, &c) != 3 || !(a >= 0 && a < 1e6) || !(b >= 0 && b < 1e6) || !(c >= 0 && c < 1e9)) return false;
        km = a; litres = b; seconds = c;
        return true;
    }
private:
    static constexpr double kNearKm = 3.0;
    double fuel_ = -1, carKm_ = 0, nearKm_ = 0, nearLitres_ = 0;
};

constexpr double kKmPerMile = 1.609344;
inline double milesPerGallon(double litresPer100km) { return litresPer100km > 0 ? 235.2146 / litresPer100km : -1.0; }

}  // namespace wb
