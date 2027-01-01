#pragma once

// Profiles: a named set of driving settings you can switch between (menu >
// Profiles). Three come ready-made; your own are files in
// mods\WheelBridge\profiles, one each, as many as you like. Pure logic: what a
// profile holds, its file, its name. The menu side is ProfileMenu.inl.
//
// A profile never holds what belongs to your wheel or your hands: strength,
// rotation, directions, pedals, clutch bite, button layouts, seat positions.

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace wb {
namespace profile {

using Values = std::map<std::string, double>;   // "Section.Key" -> the value as the menu shows it

inline bool belongs(const std::string& key) {
    const size_t dot = key.rfind('.');
    if (dot == std::string::npos || dot == 0 || dot + 1 == key.size()) return false;
    const std::string sec = key.substr(0, dot), k = key.substr(dot + 1);
    auto in = [&](std::initializer_list<const char*> names) { for (const char* n : names) if (k == n) return true; return false; };
    if (sec == "Steering") return !in({"WheelRotation", "Invert", "DirectInput", "Axis"});
    if (sec == "ForceFeedback") return !in({"Enabled", "Strength", "WheelType", "ForceLevel", "MinimumForce", "SoftClip", "Invert", "G920SmoothFFB"});
    if (sec == "Simulation" || sec == "Assists" || sec == "Drift2") return true;
    if (sec == "Feel") return k == "Preset";
    if (sec == "Gearbox") return in({"Manual", "QuickShift", "DownshiftRevLimit", "BrakeReverses", "EngineStall", "ClutchShock", "HillLoad", "HillRoll"});
    if (sec == "Shifter") return in({"ClutchToShift", "RevMatch"});
    if (sec == "Camera") return in({"Fov", "LookDown", "MotionBlur", "HeadSwing", "SwingGlide", "SwingAmount", "SwingSmooth", "DriftLook", "LookAhead", "GForce", "Swing", "ReturnSpeed", "HeadTurnLimit"});
    if (sec == "Cabin") return k == "RacingHands";
    if (sec == "Telemetry") return in({"Enabled", "Inputs", "GMeter", "Drift", "DriftStyle", "Graph", "Tyres", "Radar", "Engine", "Trip", "Dyno"});
    return sec.rfind("Preset.", 0) == 0;         // your own changes to the driving feel preset
}

// ---- Ready-made -----------------------------------------------------------
struct Ready { const char* name; const char* help; const char* line; };
constexpr int kReadyCount = 3;
constexpr Ready kReady[kReadyCount] = {
    {"Easy drive", "For a relaxed drive in the city: automatic gears, light steering that is calm around centre, ABS, traction control and a little help in a slide. You still feel the road: kerbs, bumps, tyres and wet roads.",
     "Automatic, light and calm, with a real feel of the road."},
    {"Drift ready", "The wheel spins freely into opposite lock and pulls there by itself. Manual gears, no driving assists, light steering with the Futo's feel.",
     "Free-spinning wheel, manual gears, no assists."},
    {"Racing ready", "For a circuit: a real, direct steering ratio set from your wheel's rotation, and True tyres, so the wheel goes light just before the front slides. Manual gears with auto-blip, no driving assists.",
     "Direct steering, tyre grip you can feel, manual gears."},
};

// Every ready-made profile sets the same keys, so going from one to another
// leaves nothing behind. Damper and spring stiffness suit the wheel base, and
// the camera and telemetry are taste: those stay as you have them.
struct Row { const char* key; double v[kReadyCount]; };
constexpr double kFromRotation = -1;            // Steering.Ratio: see racingRatio
constexpr Row kRows[] = {
    //                                         easy  drift racing
    {"Feel.Preset",                           { 0,     2,    0}},
    {"Cabin.RacingHands",                     { 0,     0,    1}},
    {"Steering.Gain",                         { 1.3,   1.45, 1.3}},
    {"Steering.GameDeadzoneCompensation",     {24,    24,   24}},
    {"Steering.SpeedBoost",                   {120,  200,  150}},
    {"Steering.BoostFullSpeedKmh",            {80,    80,   80}},
    {"Steering.UndoHiddenHelp",               { 0,     0,    0}},
    {"Steering.RealRatio",                    { 0,     0,    1}},
    {"Steering.Ratio",                        {12,    12,   kFromRotation}},
    {"Steering.CenterSoftness",               {20,     0,    0}},
    {"Steering.InnerDeadzone",                { 0,     0,    0}},
    {"ForceFeedback.CenteringStyle",          { 0,     0,    3}},
    {"ForceFeedback.Centering",               {60,    55,   70}},
    {"ForceFeedback.RollingReturn",           {60,    55,   55}},
    {"ForceFeedback.CenteringAtStandstill",   {30,    30,   30}},
    {"ForceFeedback.FullCenteringSpeedKmh",   {60,    60,   60}},
    {"ForceFeedback.FullForceAngle",          {90,   120,   90}},
    {"ForceFeedback.CenterWeight",            {25,     0,    0}},
    {"ForceFeedback.CorneringWeight",         {50,    50,   50}},
    {"ForceFeedback.GripLoss",                {60,    70,   70}},
    {"ForceFeedback.ContactDetail",           {50,    50,   50}},
    {"ForceFeedback.RoadTexture",             {50,    45,   35}},
    {"ForceFeedback.EngineVibration",         { 5,     5,    0}},
    {"ForceFeedback.BumpsAndLandings",        {60,    50,   50}},
    {"ForceFeedback.ShiftKick",               {15,    30,   35}},
    {"ForceFeedback.CounterSteer",            {35,    50,   30}},
    {"ForceFeedback.ImpactKick",              {50,    50,   50}},
    {"ForceFeedback.CrashJolt",               {60,    60,   60}},
    {"ForceFeedback.AbsPulse",                {20,    30,   30}},
    {"ForceFeedback.TyreData",                { 1,     1,    1}},
    {"ForceFeedback.TyreLimitLight",          {40,    40,   60}},
    {"ForceFeedback.WheelspinRumble",         {10,    15,   10}},
    {"Simulation.RackFriction",               {15,     0,   15}},
    {"Simulation.RackInertia",                {10,     0,   10}},
    {"Simulation.WeightTransfer",             {20,    30,   50}},
    {"Simulation.TorqueSteer",                {40,    30,   50}},
    {"Simulation.ParkingTwist",               {50,    50,   50}},
    {"Simulation.TyreScrub",                  {20,    20,   30}},
    {"Simulation.EngineBraking",              { 0,    30,   40}},
    {"Simulation.ClutchInertia",              { 0,     0,    0}},
    {"Simulation.WetRoads",                   {50,    50,   50}},
    {"Simulation.KerbKicks",                  {60,    40,   60}},
    {"Simulation.FrontThump",                 {60,    40,   50}},
    {"Simulation.RearVibration",              {45,    40,   45}},
    {"Simulation.ExtensionLight",             {50,    50,   50}},
    {"Simulation.SuspensionTexture",          {50,    35,   45}},
    {"Simulation.SurfaceFeel",                {60,    50,   40}},
    {"Gearbox.Manual",                        { 0,     1,    1}},
    {"Gearbox.EngineStall",                   { 0,     0,    0}},
    {"Shifter.ClutchToShift",                 { 0,     0,    0}},
    {"Assists.Creep",                         { 0,     0,    0}},
    {"Assists.AutoBlip",                      { 0,     0,    1}},
    {"Assists.IgnitionCut",                   { 1,     1,    1}},
    {"Assists.LaunchControl",                 { 0,     0,    0}},
    {"Assists.CounterSteerAssist",            { 0,     0,    0}},
    {"Assists.ABS",                           { 2,     0,    0}},
    {"Assists.TractionControl",               { 2,     0,    0}},
    {"Drift2.Mode",                           { 2,     1,    1}},   // steering assist: Street / Off / Off
};

// A racing ratio that still reaches 40 degrees at the front wheels at the end
// of your rim: 11.5 : 1 on 900 degrees, about 7 on 540. A fixed one is too slow on
// a wheel set to little rotation.
inline double racingRatio(double rotationDeg) {
    if (!(rotationDeg > 0)) return 12;
    return std::clamp(std::round(rotationDeg / 2 / 40 * 2) / 2, 5.0, 14.0);
}

inline Values ready(int i, double rotationDeg) {
    Values v;
    if (i < 0 || i >= kReadyCount) return v;
    for (const Row& r : kRows) v[r.key] = r.v[i] == kFromRotation ? racingRatio(rotationDeg) : r.v[i];
    return v;
}

// ---- Your own: the file -----------------------------------------------------
constexpr size_t kNameMax = 28;

// A name you typed: what a file name and the menu can show, no spaces at the ends.
inline std::string cleanName(const std::string& typed) {
    std::string out;
    for (unsigned char ch : typed) {
        if (ch < 32 || ch > 126 || std::strchr("\\/:*?\"<>|=;[]%", ch)) continue;
        if (ch == ' ' && (out.empty() || out.back() == ' ')) continue;
        if (out.size() < kNameMax) out += static_cast<char>(ch);
    }
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
    return out;
}
inline bool sameName(const std::string& a, const std::string& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}
// In the list: 4 before 40, capitals don't matter.
inline bool before(const std::string& a, const std::string& b) {
    size_t i = 0, j = 0;
    auto digit = [](char c) { return c >= '0' && c <= '9'; };
    while (i < a.size() && j < b.size()) {
        if (digit(a[i]) && digit(b[j])) {
            size_t p = i, q = j;
            while (p < a.size() && digit(a[p])) ++p;
            while (q < b.size() && digit(b[q])) ++q;
            while (i + 1 < p && a[i] == '0') ++i;
            while (j + 1 < q && b[j] == '0') ++j;
            if (p - i != q - j) return p - i < q - j;
            if (const int c = a.compare(i, p - i, b, j, q - j)) return c < 0;
            i = p; j = q;
            continue;
        }
        const int x = std::tolower(static_cast<unsigned char>(a[i++])), y = std::tolower(static_cast<unsigned char>(b[j++]));
        if (x != y) return x < y;
    }
    return a.size() - i < b.size() - j;
}
// The file's name: Windows keeps a few names for itself (CON, NUL, COM1...).
inline std::string fileStem(const std::string& name) {
    std::string base = name.substr(0, name.find('.'));
    for (char& ch : base) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    while (!base.empty() && base.back() == ' ') base.pop_back();
    const bool port = base.size() == 4 && (base.rfind("COM", 0) == 0 || base.rfind("LPT", 0) == 0) && base[3] >= '0' && base[3] <= '9';
    return base == "CON" || base == "PRN" || base == "AUX" || base == "NUL" || port ? "_" + name : name;
}
// Free: neither a ready-made one's nor one you have. "Touge" -> "Touge 2".
inline std::string freeName(const std::string& wanted, const std::vector<std::string>& taken) {
    auto used = [&](const std::string& n) {
        for (const Ready& r : kReady) if (sameName(n, r.name)) return true;
        for (const std::string& t : taken) if (sameName(n, t)) return true;
        return false;
    };
    std::string base = cleanName(wanted);
    if (base.empty()) base = "My profile";
    if (!used(base)) return base;
    for (int i = 2;; ++i) {
        const std::string tail = " " + std::to_string(i);
        std::string n = base.substr(0, kNameMax - tail.size());
        while (!n.empty() && n.back() == ' ') n.pop_back();
        if (!used(n + tail)) return n + tail;
    }
}

struct File { std::string name; Values values; };

inline std::string write(const File& f) {
    std::string out = "; Wheel Bridge profile. Share it: the file goes in mods\\WheelBridge\\profiles.\r\nProfile=1\r\nName=" + f.name + "\r\n";
    for (const auto& [k, v] : f.values) {
        if (!belongs(k) || !std::isfinite(v)) continue;
        char num[40];
        std::snprintf(num, sizeof(num), "%.4f", v);
        std::string s = num;
        while (s.back() == '0') s.pop_back();
        if (s.back() == '.') s.pop_back();
        out += k + "=" + s + "\r\n";
    }
    return out;
}

// Reads a file that may come from someone else: settings a profile doesn't hold
// and numbers that aren't numbers are left out. No name inside: the file's.
inline bool read(const std::string& text, const std::string& stem, File& f) {
    f = {};
    bool ours = false;
    size_t at = text.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
        const size_t eq = line.find('=');
        if (line.empty() || line[0] == ';' || eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq), val = line.substr(eq + 1);
        if (key == "Profile") { ours = val == "1"; continue; }
        if (key == "Name") { f.name = cleanName(val); continue; }
        if (!belongs(key) || val.empty()) continue;
        char* stop = nullptr;
        const double v = std::strtod(val.c_str(), &stop);
        if (stop && !*stop && std::isfinite(v)) f.values[key] = v;
    }
    if (f.name.empty()) f.name = cleanName(stem);
    return ours && !f.name.empty() && !f.values.empty();
}

}  // namespace profile
}  // namespace wb
