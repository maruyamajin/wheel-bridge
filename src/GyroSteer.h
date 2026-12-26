#pragma once
// Steering by tilting a DualSense like a steering wheel (menu: DualSense > Gyro
// steering, off by default). How far the left-right axis leans from level is the
// steering: gravity gives the true angle, so nothing drifts, and the gyro makes it
// quick. Works however the controller is held, flat or upright. Pure logic.
//
// The sensors in the controller's report as in the Linux kernel's hid-playstation:
// after the sticks, triggers and buttons, three gyro and three accelerometer values.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace wb::gyro {

struct Vec { double x = 0, y = 0, z = 0; };          // x right, y out of the face, z toward the player
struct Sample { Vec turn, pull; };                    // degrees a second, g

// One input report: USB 0x01 (64 bytes) or the full Bluetooth one, 0x31.
inline bool parse(const uint8_t* r, size_t n, Sample& s) {
    size_t at = 0;
    if (n >= 64 && r[0] == 0x01) at = 16; else if (n >= 78 && r[0] == 0x31) at = 17; else return false;
    auto v = [&](int i) { return double(int16_t(uint16_t(r[at + i * 2] | (r[at + i * 2 + 1] << 8)))); };
    s.turn = {v(0) / 16.384, v(1) / 16.384, v(2) / 16.384};
    s.pull = {v(3) / 8192.0, v(4) / 8192.0, v(5) / 8192.0};
    return true;
}

class Lean {
public:
    // Degrees, + = the right side down (steer right).
    double step(const Sample& in, double dt) {
        const double l = std::sqrt(in.pull.x * in.pull.x + in.pull.y * in.pull.y + in.pull.z * in.pull.z);
        if (!have_) { if (l > 0.5 && l < 1.5) { up_ = {in.pull.x / l, in.pull.y / l, in.pull.z / l}; was_ = up_; have_ = true; } return angle(); }
        if (!(dt > 0)) return angle();
        dt = std::min(dt, 0.05);
        // Lying still: what the gyro says then is its own error.
        const double raw = std::sqrt(in.turn.x * in.turn.x + in.turn.y * in.turn.y + in.turn.z * in.turn.z);
        still_ = raw < 4.0 && std::fabs(l - 1.0) < 0.05 ? still_ + dt : 0;
        if (still_ > 0.4) { const double k = 1 - std::exp(-dt / 0.5); bias_.x += (in.turn.x - bias_.x) * k; bias_.y += (in.turn.y - bias_.y) * k; bias_.z += (in.turn.z - bias_.z) * k; }
        const double r = 3.14159265358979 / 180 * dt;
        const Vec w{(in.turn.x - bias_.x) * r, (in.turn.y - bias_.y) * r, (in.turn.z - bias_.z) * r};
        const Vec d{-(w.y * up_.z - w.z * up_.y), -(w.z * up_.x - w.x * up_.z), -(w.x * up_.y - w.y * up_.x)};   // up, seen from the turning controller
        if (l > 0.8 && l < 1.2) {
            const Vec g{in.pull.x / l, in.pull.y / l, in.pull.z / l};
            // Which way round the gyro counts: gravity settles it.
            agree_ = std::clamp(agree_ + 400 * sign_ * ((g.x - was_.x) * d.x + (g.y - was_.y) * d.y + (g.z - was_.z) * d.z), -1.0, 1.0);
            if (agree_ < -0.9) { sign_ = -sign_; agree_ = 0; }
            was_ = g;
            up_.x += d.x * sign_; up_.y += d.y * sign_; up_.z += d.z * sign_;
            const double k = 1 - std::exp(-dt / (0.25 + 1.5 * std::min(1.0, std::fabs(l - 1.0) * 5)));
            up_.x += (g.x - up_.x) * k; up_.y += (g.y - up_.y) * k; up_.z += (g.z - up_.z) * k;
        } else { up_.x += d.x * sign_; up_.y += d.y * sign_; up_.z += d.z * sign_; }
        const double n = std::sqrt(up_.x * up_.x + up_.y * up_.y + up_.z * up_.z);
        if (n > 1e-6) { up_.x /= n; up_.y /= n; up_.z /= n; }
        return angle();
    }
    double angle() const { return std::asin(std::clamp(-up_.x, -1.0, 1.0)) * 180 / 3.14159265358979; }
    void reset() { *this = Lean{}; }
private:
    Vec up_{0, 1, 0}, was_{0, 1, 0}, bias_; bool have_ = false; double still_ = 0, agree_ = 0, sign_ = 1;
};

// The lean to steering, -1..1: nothing for a hand's tremble, all of it at `full` degrees.
inline double steer(double lean, double full, bool invert) {
    constexpr double kLevel = 1.5;
    const double a = std::clamp((std::fabs(lean) - kLevel) / (std::max(5.0, full) - kLevel), 0.0, 1.0);
    return std::copysign(std::pow(a, 1.15), invert ? -lean : lean);
}
// With the left stick: whichever steers more this way, together the other way.
inline double join(double gyro, double stick) {
    if (std::fabs(stick) < 0.12) stick = 0;
    return std::clamp(gyro + stick, -1.0, 1.0);
}

} // namespace wb::gyro
