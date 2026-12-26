#pragma once

// Speedometer skins: the file (skin.ini), its small formulas, and the shapes
// drawn without a picture (needles, arcs, bars, lights, ticks). Pure logic,
// tested on any platform. docs/MAKE-A-SPEEDOMETER.md explains it to people.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace wb {
namespace skin {

// ---- What a skin can show ---------------------------------------------------
struct ValueInfo { const char* name; double lo, hi; const char* about; };   // lo..hi: what the preview runs through
constexpr ValueInfo kValues[] = {
    // Speed and engine
    {"speed", 0, 200, "Speed as a whole number, in the unit picked in the menu"},
    {"speed_kmh", 0, 300, "Speed in km/h"},
    {"speed_mph", 0, 190, "Speed in mph"},
    {"rpm", 0, 8000, "Engine revs per minute"},
    {"rpm_frac", 0, 1, "Revs from 0 to 1, 1 is the redline"},
    {"redline", 8000, 8000, "The car's redline in revs per minute"},
    {"shift_at", 0.93, 0.93, "Where the shift light comes on, 0 to 1 of the redline"},
    {"power_kw", 0, 300, "Engine power in kW"},
    {"power_hp", 0, 400, "Engine power in hp"},
    {"torque", 0, 500, "Engine torque in N m"},
    {"boost", -1, 1, "Turbo boost, -1 to 1. 0 in a car without a turbo"},
    {"turbo", 0, 1, "On in a car with a turbo"},
    {"engine_temp", 60, 120, "Engine temperature in C"},
    // Gears
    {"gear", 0, 11, "For Names: 0 is R, 1 is N, 2 is 1st, 3 is 2nd..."},
    {"gear_number", -1, 10, "-1 in reverse, 0 in neutral, 1 in 1st..."},
    {"manual", 0, 1, "On with manual gears"},
    {"shift_on", 0, 1, "On past the shift point"},
    {"shift", 0, 1, "Blinks past the shift point"},
    // Pedals and steering
    {"throttle", 0, 1, "Throttle, 0 to 1"},
    {"brake", 0, 1, "Brake, 0 to 1"},
    {"clutch", 0, 1, "Clutch pedal, 0 to 1"},
    {"steer", -1, 1, "Steering, -1 left to 1 right"},
    {"handbrake", 0, 1, "On with the handbrake pulled"},
    // Fuel and nitro
    {"fuel_level", 0, 1, "Fuel left, 0 to 1"},
    {"fuel_litres", 0, 60, "Fuel left in litres"},
    {"fuel_on", 0, 1, "On when the fuel can be read and Fuel gauge is on in the menu"},
    {"fuel_low", 0, 1, "On when the tank is nearly empty"},
    {"nitro_level", 0, 1, "Nitro left, 0 to 1"},
    {"nitro", 0, 1, "On while nitro fires or is ready and held"},
    {"nitro_firing", 0, 1, "On only while nitro fires"},
    {"nitro_empty", 0, 1, "On when the nitro is used up"},
    // Movement
    {"g_side", -1.5, 1.5, "Cornering force in g, right is +"},
    {"g_front", -1.2, 1.2, "Braking force in g, braking is +"},
    {"drift_angle", -50, 50, "How far the car slides sideways, in degrees, right is +"},
    {"drifting", 0, 1, "On during a slide of more than 10 degrees"},
    // Trip
    {"trip_km", 0, 40, "Distance since the trip was reset, in km"},
    {"trip_minutes", 0, 60, "Driving time since then, in minutes"},
    {"average_kmh", 0, 90, "Average speed over the trip, in km/h"},
    {"range_km", 0, 400, "How far the fuel lasts, in km. -1 until it's known"},
    // Lights
    {"indicator_left", 0, 1, "Blinks with the left indicator"},
    {"indicator_right", 0, 1, "Blinks with the right indicator"},
    {"hazards", 0, 1, "On with the hazard lights"},
    {"headlights", 0, 1, "On with the headlights"},
    {"high_beam", 0, 1, "On with the high beam"},
    {"engine_off", 0, 1, "On when the engine is off or stalled"},
    {"stalled", 0, 1, "On when the engine has stalled"},
    {"overheat", 0, 1, "Blinks when the engine is too hot"},
    {"abs", 0, 1, "On while ABS works"},
    {"tc", 0, 1, "On while traction control works"},
    {"launch", 0, 1, "On with launch control"},
    {"cruise", 0, 1, "On with cruise control"},
    {"limiter", 0, 1, "On with the speed limiter"},
    // Units, weather, clock
    {"mph", 0, 1, "On when the menu is set to mph"},
    {"kmh", 0, 1, "On when the menu is set to km/h"},
    {"rain", 0, 1, "How hard it rains, 0 to 1"},
    {"seconds", 0, 1e9, "Counts up all the time, for your own animations"},
    // Portrait pictures
    {"blink", 0, 1, "On for a moment every few seconds (closed eyes)"},
    {"hit", 0, 1, "On right after a crash"},
    {"excited", 0, 1, "On at the shift point or with nitro"},
    {"idle", 0, 1, "On when standing still"},
    {"calm", 0, 1, "On when nothing special happens"},
};
inline const ValueInfo* findValue(const std::string& n) { for (const auto& v : kValues) if (n == v.name) return &v; return nullptr; }

// Words for Text={...} that aren't numbers.
constexpr const char* kWords[] = {"gear", "unit", "clock", "clock12", "trip_time", "profile"};

// ---- Formulas ---------------------------------------------------------------
// "speed_kmh > 100 & !manual", "engine_temp * 1.8 + 32". A name alone is its value.
class Formula {
public:
    using Read = std::function<double(const std::string&)>;
    bool empty() const { return code_.empty(); }
    const std::string& error() const { return error_; }
    static Formula parse(const std::string& s) {
        Formula f; f.s_ = s; f.p_ = 0;
        f.space();
        if (f.p_ == s.size()) return f;
        f.orOp();
        if (f.error_.empty() && f.p_ < s.size()) f.fail("\"" + s.substr(f.p_) + "\" doesn't fit there");
        if (f.error_.empty()) { int depth = 0; for (const Op& o : f.code_) { depth += o.k == 'n' || o.k == 'v' ? 1 : o.k == 'N' || o.k == '~' || o.k == 'A' || o.k == 'R' ? 0 : -1; if (depth > 30) f.fail("too long"); } }
        if (!f.error_.empty()) { f.code_.clear(); f.code_.push_back({'n', 0, {}}); }       // reads as 0
        return f;
    }
    double get(const Read& read) const {
        double st[32]; int n = 0;
        for (const Op& o : code_) {
            if (o.k == 'n') { st[n++] = o.v; continue; }
            if (o.k == 'v') { st[n++] = read(o.name); continue; }
            double& a = st[n - 1];
            if (o.k == 'N') { a = a > 0.5 ? 0 : 1; continue; }
            if (o.k == '~') { a = -a; continue; }
            if (o.k == 'A') { a = std::fabs(a); continue; }
            if (o.k == 'R') { a = std::round(a); continue; }
            const double b = a; --n; double& l = st[n - 1];
            switch (o.k) {
                case '+': l += b; break;
                case '-': l -= b; break;
                case '*': l *= b; break;
                case '/': l = b != 0 ? l / b : 0; break;
                case '<': l = l < b; break;
                case '>': l = l > b; break;
                case 'l': l = l <= b; break;
                case 'g': l = l >= b; break;
                case '=': l = std::fabs(l - b) < 1e-6; break;
                case '#': l = std::fabs(l - b) >= 1e-6; break;
                case '&': l = l > 0.5 && b > 0.5; break;
                case '|': l = l > 0.5 || b > 0.5; break;
                case 'm': l = std::min(l, b); break;
                case 'M': l = std::max(l, b); break;
                default: break;
            }
        }
        return n && std::isfinite(st[0]) ? st[0] : 0;
    }
private:
    struct Op { char k; double v; std::string name; };
    std::vector<Op> code_;
    std::string s_, error_;
    size_t p_ = 0;
    int deep_ = 0;
    void fail(const std::string& e) { if (error_.empty()) error_ = e; p_ = s_.size(); }
    void space() { while (p_ < s_.size() && (s_[p_] == ' ' || s_[p_] == '\t')) ++p_; }
    bool eat(const char* t) { space(); const size_t n = std::char_traits<char>::length(t); if (s_.compare(p_, n, t) != 0) return false; p_ += n; space(); return true; }
    void op(char k) { code_.push_back({k, 0, {}}); }
    void orOp() { andOp(); while (error_.empty() && (eat("||") || eat("|"))) { andOp(); op('|'); } }
    void andOp() { compare(); while (error_.empty() && (eat("&&") || eat("&"))) { compare(); op('&'); } }
    void compare() {
        sum();
        for (const auto& [t, k] : {std::pair{"<=", 'l'}, {">=", 'g'}, {"==", '='}, {"!=", '#'}, {"<", '<'}, {">", '>'}, {"=", '='}})
            if (error_.empty() && eat(t)) { sum(); op(k); return; }
    }
    void sum() { product(); for (;;) { if (!error_.empty()) return; if (eat("+")) { product(); op('+'); } else if (eat("-")) { product(); op('-'); } else return; } }
    void product() { one(); for (;;) { if (!error_.empty()) return; if (eat("*")) { one(); op('*'); } else if (eat("/")) { one(); op('/'); } else return; } }
    void one() {
        space();
        if (++deep_ > 40) { fail("too long"); return; }
        struct Up { int& d; ~Up() { --d; } } up{deep_};
        if (!error_.empty()) return;
        if (p_ >= s_.size()) { fail("something is missing at the end"); return; }
        if (s_[p_] == '!') { ++p_; one(); op('N'); return; }
        if (s_[p_] == '-') { ++p_; one(); op('~'); return; }
        if (s_[p_] == '(') { ++p_; orOp(); if (!eat(")")) fail("a ) is missing"); return; }
        const char c = s_[p_];
        if ((c >= '0' && c <= '9') || c == '.') {
            char* end = nullptr; const double v = std::strtod(s_.c_str() + p_, &end);
            if (end == s_.c_str() + p_) { fail("not a number"); return; }
            p_ = static_cast<size_t>(end - s_.c_str()); space(); code_.push_back({'n', v, {}}); return;
        }
        std::string n;
        while (p_ < s_.size() && (std::isalnum(static_cast<unsigned char>(s_[p_])) || s_[p_] == '_')) n += static_cast<char>(std::tolower(static_cast<unsigned char>(s_[p_++])));
        if (n.empty()) { fail(std::string("\"") + c + "\" doesn't fit there"); return; }
        if (eat("(")) {
            const bool two = n == "min" || n == "max";
            if (!two && n != "abs" && n != "round") { fail("there is no " + n + "( )"); return; }
            orOp();
            if (two) { if (!eat(",")) { fail(n + " needs two numbers"); return; } orOp(); }
            if (!eat(")")) { fail("a ) is missing"); return; }
            op(n == "min" ? 'm' : n == "max" ? 'M' : n == "abs" ? 'A' : 'R'); return;
        }
        if (!findValue(n)) { fail("there is no value called " + n); return; }
        space(); code_.push_back({'v', 0, n});
    }
};

// ---- Text -------------------------------------------------------------------
// printf formats come from a file: exactly one plain number format, or none.
// "%d" is taken as "%.0f". False: not usable.
inline bool safeFormat(const std::string& in, std::string& out) {
    out.clear(); int numbers = 0;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] != '%') { out += in[i]; continue; }
        if (i + 1 < in.size() && in[i + 1] == '%') { out += "%%"; ++i; continue; }
        std::string f = "%"; size_t k = i + 1, digits = 0; bool dot = false;
        while (k < in.size() && (in[k] == '+' || in[k] == '-' || in[k] == ' ' || in[k] == '.' || (in[k] >= '0' && in[k] <= '9'))) {
            if (in[k] == '.') dot = true;
            if (in[k] >= '0' && in[k] <= '9' && ++digits > 4) return false;
            f += in[k++];
        }
        if (k >= in.size() || ++numbers > 1) return false;
        if (in[k] == 'd' || in[k] == 'i') out += f + (dot ? "f" : ".0f");
        else if (in[k] == 'f' || in[k] == 'g' || in[k] == 'e') out += f + in[k];
        else return false;
        i = k;
    }
    return true;
}
// A frame file name: one %d (with a width) or, with names, one %s.
inline bool safeFrames(const std::string& in, bool names) {
    int n = 0;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] != '%') continue;
        size_t k = i + 1, digits = 0;
        while (k < in.size() && in[k] >= '0' && in[k] <= '9' && digits < 3) { ++k; ++digits; }
        if (k >= in.size() || in[k] != (names ? 's' : 'd') || ++n > 1) return false;
        i = k;
    }
    return n == 1;
}
// Text={speed_kmh:1} km/h: pieces of plain text, numbers with their decimals, and words.
struct Piece { std::string text; Formula value; int decimals = -1; std::string word; };
inline std::vector<Piece> splitText(const std::string& s, std::string& error) {
    std::vector<Piece> out; std::string plain;
    for (size_t i = 0; i < s.size(); ++i) {
        const size_t e = s[i] == '{' ? s.find('}', i) : std::string::npos;
        if (e == std::string::npos) { if (s[i] == '{') error = "a } is missing"; plain += s[i]; continue; }
        if (!plain.empty()) { Piece p; p.text = plain; out.push_back(std::move(p)); plain.clear(); }
        std::string in = s.substr(i + 1, e - i - 1); Piece p; p.decimals = 0;
        if (const size_t c = in.rfind(':'); c != std::string::npos) { p.decimals = std::clamp(std::atoi(in.c_str() + c + 1), 0, 6); in.resize(c); }
        for (const char* w : kWords) if (in == w) p.word = w;
        if (p.word.empty()) { p.value = Formula::parse(in); if (!p.value.error().empty()) error = p.value.error(); if (p.value.empty()) error = "{ } is empty"; }
        out.push_back(std::move(p)); i = e;
    }
    if (!plain.empty()) { Piece p; p.text = plain; out.push_back(std::move(p)); }
    return out;
}

// RRGGBB or RRGGBBAA, with or without #.
inline bool color(std::string s, uint32_t& out) {
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    if (s.size() != 6 && s.size() != 8) return false;
    for (char c : s) if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
    out = static_cast<uint32_t>(std::strtoul(s.c_str(), nullptr, 16));
    if (s.size() == 6) out = (out << 8) | 0xFF;
    return true;
}

// ---- skin.ini ---------------------------------------------------------------
// UTF-8 text, keys in any case. As Windows reads it: the first of two wins.
class File {
public:
    struct Entry { std::string value; mutable bool used = false; };
    std::map<std::string, std::map<std::string, Entry>> sections;      // names in lower case
    std::vector<std::string> twice;
    static std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
    static std::string trim(const std::string& s) {
        const size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
        return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    }
    static File parse(std::string text) {
        File f; bool skip = false; std::map<std::string, Entry>* sec = nullptr;
        if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);
        for (size_t at = 0; at <= text.size();) {
            size_t e = text.find('\n', at); if (e == std::string::npos) e = text.size();
            const std::string line = trim(text.substr(at, e - at)); at = e + 1;
            if (line.empty() || line[0] == ';' || line[0] == '#') continue;
            if (line[0] == '[') {
                const std::string raw = trim(line.substr(1, line.find(']') == std::string::npos ? std::string::npos : line.find(']') - 1)), n = lower(raw);
                skip = f.sections.count(n) != 0;
                if (skip) f.twice.push_back(raw); else sec = &f.sections[n];
                continue;
            }
            const size_t q = line.find('=');
            if (q == std::string::npos || skip || !sec) continue;
            std::string v = trim(line.substr(q + 1));
            if (v.size() > 1 && (v[0] == '"' || v[0] == '\'') && v.back() == v[0]) v = v.substr(1, v.size() - 2);
            sec->emplace(lower(trim(line.substr(0, q))), Entry{v});
        }
        return f;
    }
    bool has(const std::string& sec) const { return sections.count(sec) != 0; }
    std::string text(const std::string& sec, const char* key, const char* def = "") const {
        const auto s = sections.find(sec); if (s == sections.end()) return def;
        const auto k = s->second.find(lower(key)); if (k == s->second.end()) return def;
        k->second.used = true; return k->second.value.empty() ? std::string(def) : k->second.value;
    }
    double number(const std::string& sec, const char* key, double def) const {
        const std::string v = text(sec, key); char* e = nullptr; const double d = std::strtod(v.c_str(), &e);
        return !v.empty() && e != v.c_str() && std::isfinite(d) ? d : def;
    }
    std::vector<std::string> unused(const std::string& sec) const {
        std::vector<std::string> o; const auto s = sections.find(sec);
        if (s != sections.end()) for (const auto& [k, e] : s->second) if (!e.used) o.push_back(k);
        return o;
    }
};

// ---- Shapes -----------------------------------------------------------------
// Canvas pixels in, polygons of canvas points out (at most 64 each).
// Angles: degrees, 0 is up, 90 right, -90 left, 180 down.
struct Point { float x, y; };
using Poly = std::vector<Point>;
constexpr double kDeg = 3.14159265358979 / 180.0;
inline Point around(double cx, double cy, double r, double deg) { return {static_cast<float>(cx + r * std::sin(deg * kDeg)), static_cast<float>(cy - r * std::cos(deg * kDeg))}; }

inline Poly needle(double cx, double cy, double deg, double length, double tail, double width, double tip) {
    const Point a = around(cx, cy, length, deg), b = around(cx, cy, -tail, deg);
    const Point s = around(0, 0, 1, deg + 90);
    auto off = [&](Point p, double w) { return Point{static_cast<float>(p.x + s.x * w), static_cast<float>(p.y + s.y * w)}; };
    return {off(b, -width / 2), off(a, -tip / 2), off(a, tip / 2), off(b, width / 2)};
}
// A band of `thick` pixels inside the radius `r`, from one angle to another.
inline Poly arc(double cx, double cy, double r, double thick, double from, double to, bool roundFrom, bool roundTo) {
    Poly p; if (std::fabs(to - from) < 0.02 || r <= 0 || thick <= 0) return p;
    thick = std::min(thick, r);
    const int cap = 6, n = std::clamp(static_cast<int>(std::ceil(std::fabs(to - from) / 4.0)), 1, 31 - (roundFrom ? cap / 2 : 0) - (roundTo ? cap / 2 : 0));
    for (int i = 0; i <= n; ++i) p.push_back(around(cx, cy, r, from + (to - from) * i / n));
    const double mid = r - thick / 2, dir = to > from ? 1 : -1;
    auto end = [&](double at, double side) {
        const Point c = around(cx, cy, mid, at);
        for (int i = 1; i <= cap; ++i) {                                     // half a circle, outside to inside (or back)
            const double t = 180.0 * i / (cap + 1);
            p.push_back(side > 0 ? around(c.x, c.y, thick / 2, at + dir * t) : around(c.x, c.y, thick / 2, at + 180 + dir * t));
        }
    };
    if (roundTo) end(to, 1);
    if (thick >= r - 0.01) p.push_back({static_cast<float>(cx), static_cast<float>(cy)});
    else for (int i = n; i >= 0; --i) p.push_back(around(cx, cy, r - thick, from + (to - from) * i / n));
    if (roundFrom && thick < r - 0.01) end(from, -1);
    return p;
}
// A long arc in pieces of at most 90 degrees, so it stays round. Solid colours
// overlap a little: no hairline between the pieces.
inline std::vector<Poly> arcs(double cx, double cy, double r, double thick, double from, double to, bool round = false, bool solid = true) {
    std::vector<Poly> out; const double turn = std::clamp(to - from, -360.0, 360.0);
    const int n = std::max(1, static_cast<int>(std::ceil(std::fabs(turn) / 90.0 - 1e-6)));
    for (int i = 0; i < n; ++i) {
        const double a = from + turn * i / n, b = from + turn * (i + 1) / n, more = solid && i + 1 < n ? (turn > 0 ? 0.4 : -0.4) : 0;
        Poly p = arc(cx, cy, r, thick, a, b + more, round && i == 0, round && i + 1 == n);
        if (p.size() >= 3) out.push_back(std::move(p));
    }
    return out;
}
inline Poly circle(double cx, double cy, double r) {
    Poly p; const int n = r < 6 ? 16 : r < 40 ? 32 : 64; if (r <= 0) return p;
    for (int i = 0; i < n; ++i) p.push_back(around(cx, cy, r, 360.0 * i / n));
    return p;
}
// A box with round corners and/or leaning to the right (slant: pixels at the top).
inline Poly box(double x, double y, double w, double h, double corner = 0, double slant = 0) {
    Poly p; if (w <= 0 || h <= 0) return p;
    corner = std::clamp(corner, 0.0, std::min(w, h) / 2);
    auto add = [&](double px, double py) { p.push_back({static_cast<float>(px + slant * (1 - (py - y) / h)), static_cast<float>(py)}); };
    if (corner < 0.5) { add(x, y); add(x + w, y); add(x + w, y + h); add(x, y + h); return p; }
    const double c[4][3] = {{x + w - corner, y + corner, 0}, {x + w - corner, y + h - corner, 90}, {x + corner, y + h - corner, 180}, {x + corner, y + corner, 270}};
    for (const auto& q : c) for (int i = 0; i <= 7; ++i) { const Point t = around(q[0], q[1], corner, q[2] + 90.0 * i / 7); add(t.x, t.y); }
    return p;
}
inline Poly line(double x1, double y1, double x2, double y2, double width) {
    const double dx = x2 - x1, dy = y2 - y1, l = std::hypot(dx, dy); if (l < 1e-6 || width <= 0) return {};
    const double nx = -dy / l * width / 2, ny = dx / l * width / 2; auto P = [](double a, double b) { return Point{static_cast<float>(a), static_cast<float>(b)}; };
    return {P(x1 + nx, y1 + ny), P(x2 + nx, y2 + ny), P(x2 - nx, y2 - ny), P(x1 - nx, y1 - ny)};
}
enum class Way { Right, Left, Up, Down };
inline bool way(const std::string& s, Way& w) {
    const std::string l = File::lower(s);
    if (l == "right") w = Way::Right; else if (l == "left") w = Way::Left; else if (l == "up") w = Way::Up; else if (l == "down") w = Way::Down; else return false;
    return true;
}
struct Box { double x, y, w, h; };
// The part of a box between two fractions of the way.
inline Box part(const Box& b, Way w, double from, double to) {
    switch (w) {
        case Way::Right: return {b.x + b.w * from, b.y, b.w * (to - from), b.h};
        case Way::Left: return {b.x + b.w * (1 - to), b.y, b.w * (to - from), b.h};
        case Way::Down: return {b.x, b.y + b.h * from, b.w, b.h * (to - from)};
        default: return {b.x, b.y + b.h * (1 - to), b.w, b.h * (to - from)};
    }
}
// Light i of n in a row, with a gap in pixels between them.
inline Box light(const Box& b, Way w, int i, int n, double gap) {
    const double len = w == Way::Right || w == Way::Left ? b.w : b.h, one = (len - gap * (n - 1)) / n, at = i * (one + gap);
    return len > 0 && one > 0 ? part(b, w, at / len, (at + one) / len) : Box{b.x, b.y, 0, 0};
}
inline double fraction(double v, double lo, double hi) { return hi == lo ? 0 : std::clamp((v - lo) / (hi - lo), 0.0, 1.0); }
inline double ease(double now, double target, double dt, double ms) { return ms <= 0 || dt <= 0 ? target : now + (target - now) * (1 - std::exp(-dt * 1000.0 / ms)); }

}  // namespace skin
}  // namespace wb
