#pragma once

// Recording views: fixed camera places inside the car for filming a drive,
// worked out from where this car's driver has their eyes. Car axes: x right,
// y forward, z up, metres. Pure (tests/test_record_views.cpp).

#include "Camera.h"

namespace wb::cam {

struct RecordView { const char* name; double fov; };
constexpr RecordView kRecordViews[] = {      // number 1..; 0 = off
    {"Passenger seat", 62}, {"Over the shoulder", 66}, {"Wheel and hands", 52}, {"Driver's face", 50},
    {"Gear stick", 48},     {"Pedals", 60},            {"Rear seat", 72},       {"Dashboard", 45}};
constexpr int kRecordCount = static_cast<int>(sizeof(kRecordViews) / sizeof(kRecordViews[0]));

// What you changed on a view: moved (cm), turned right / up and zoomed (degrees).
struct RecordAdjust {
    double forward = 0, up = 0, side = 0, turn = 0, tilt = 0, zoom = 0;
    bool none() const { return !forward && !up && !side && !turn && !tilt && !zoom; }
    bool operator==(const RecordAdjust& o) const {
        return forward == o.forward && up == o.up && side == o.side && turn == o.turn && tilt == o.tilt && zoom == o.zoom;
    }
};
struct RecordShot { Vec eye, target; double fov = 60; };

// View 1..kRecordCount in a car whose driver's eyes are at `e`.
inline RecordShot recordShot(int view, Vec e, const RecordAdjust& a) {
    if (std::fabs(e.x) < 0.15) e.x = e.x < 0 ? -0.15 : 0.15;     // a middle seat: keep a side to film from
    const double in = e.x > 0 ? -1.0 : 1.0;                     // toward the middle of the car
    const Vec wheel{e.x, e.y + 0.45, e.z - 0.38};
    RecordShot s;
    switch (view) {
        case 1: s.eye = {-e.x, e.y + 0.02, e.z + 0.02}; s.target = {e.x, e.y + 0.40, e.z - 0.22}; break;
        case 2: s.eye = {e.x + in * 0.26, e.y - 0.42, e.z + 0.06}; s.target = {e.x + in * 0.05, e.y + 0.90, e.z - 0.28}; break;
        case 3: s.eye = {e.x + in * 0.30, e.y + 0.02, e.z - 0.04}; s.target = wheel; break;
        case 4: s.eye = {e.x + in * 0.28, e.y + 0.62, e.z - 0.08}; s.target = {e.x, e.y - 0.08, e.z - 0.06}; break;
        case 5: s.eye = {e.x + in * 0.10, e.y + 0.02, e.z - 0.10}; s.target = {e.x + in * 0.40, e.y + 0.32, e.z - 0.62}; break;
        case 6: s.eye = {e.x + in * 0.18, e.y + 0.28, e.z - 0.48}; s.target = {e.x, e.y + 0.85, e.z - 0.98}; break;
        case 7: s.eye = {0, e.y - 0.75, e.z + 0.06}; s.target = {0, e.y + 1.20, e.z - 0.22}; break;
        default: s.eye = {e.x, e.y + 0.10, e.z - 0.02}; s.target = {e.x, e.y + 0.75, e.z - 0.30}; break;
    }
    s.fov = std::clamp(kRecordViews[std::clamp(view, 1, kRecordCount) - 1].fov - a.zoom, 15.0, 110.0);
    // Your changes: along the view's own forward and right (level with the car), then its aim.
    Vec d = s.target - s.eye;
    const double flat = std::max(1e-6, std::hypot(d.x, d.y)), far_ = length(d);
    const Vec fwd{d.x / flat, d.y / flat, 0}, right{fwd.y, -fwd.x, 0};
    s.eye = s.eye + fwd * (a.forward / 100.0) + right * (a.side / 100.0) + Vec{0, 0, a.up / 100.0};
    const double yaw = std::atan2(d.x, d.y) + a.turn * kDeg, pitch = std::clamp(std::atan2(d.z, flat) + a.tilt * kDeg, -1.5, 1.5);
    s.target = s.eye + Vec{std::sin(yaw) * std::cos(pitch), std::cos(yaw) * std::cos(pitch), std::sin(pitch)} * far_;
    return s;
}

}  // namespace wb::cam
