#pragma once
// Car radar: the cars around yours, seen from above. The game's script looks at them about
// 30 times a second and not evenly; the screen draws more often. So each car keeps its last
// few places with their times, and is drawn where it was a moment ago, between two of them.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace wb::radar {
constexpr double kPi = 3.14159265358979323846;
constexpr float kFull = 18.5f, kGone = 21.0f;    // metres: fully drawn, and no longer drawn

struct Size { float half = 0.95f, front = 2.25f, rear = 2.25f; };   // metres from its middle point
inline Size sane(float half, float front, float rear) {
    if (!std::isfinite(half) || !std::isfinite(front) || !std::isfinite(rear) || half < 0.1f || front + rear < 0.8f) return {};
    return {std::clamp(half, 0.3f, 1.8f), std::clamp(front, 0.2f, 14.0f), std::clamp(rear, 0.2f, 14.0f)};
}
// A car in your car's own frame: x right, y ahead, turn in degrees (+ left), as the game's headings.
struct Seen { uint64_t id = 0; float x = 0, y = 0, turn = 0; Size size; };
struct Drawn { float x, y, turn; Size size; float alpha; bool beside; };

// One number for both halves of the game's handle.
inline uint64_t idOf(uint64_t a, uint64_t b) {
    uint64_t h = b * 0x9E3779B97F4A7C15ull;
    return (h ^ (h >> 29)) * 0xBF58476D1CE4E5B9ull ^ a;
}

inline float turnStep(float from, float to) {
    float d = std::fmod(to - from, 360.0f);
    return d > 180 ? d - 360 : d < -180 ? d + 360 : d;
}
// How far its body reaches sideways and lengthwise, as it is turned.
struct Reach { float side, ahead, behind; };
inline Reach reach(const Size& s, float turn) {
    const float t = float(turn * kPi / 180), c = std::cos(t), n = std::fabs(std::sin(t));
    const float len = std::max(s.front, s.rear);
    return {std::fabs(c) * s.half + n * len, (c >= 0 ? s.front : s.rear) * std::fabs(c) + n * s.half,
            (c >= 0 ? s.rear : s.front) * std::fabs(c) + n * s.half};
}

class Cars {
public:
    std::vector<Seen> last;                       // as the game has them now
    int came = 0, went = 0, missed = 0;           // for the log
    void clear() { last.clear(); tracks_.clear(); at_ = frame_ = -1; glowL_ = glowR_ = 0; }

    void sample(double t, std::vector<Seen> seen) {
        if (at_ >= 0 && t <= at_) { if (t < at_ - 1) clear(); else return; }
        if (at_ >= 0 && t - at_ > 0.5) tracks_.clear();          // a pause: no gliding across it
        else if (at_ >= 0) every_ += (std::clamp(t - at_, 0.005, 0.12) - every_) * 0.1;
        at_ = t;
        // One the game doesn't name for a moment stays where it was: it is only gone after 0.4 s.
        for (Track& k : tracks_)
            if (k.here && std::none_of(seen.begin(), seen.end(), [&](const Seen& s) { return s.id == k.id; })) {
                ++missed;
                if (t - k.p[k.n - 1].t > 0.4) { k.here = false; ++went; }
            }
        for (const Seen& s : seen) {
            auto k = std::find_if(tracks_.begin(), tracks_.end(), [&](const Track& o) { return o.id == s.id; });
            if (k == tracks_.end()) { tracks_.push_back({}); k = tracks_.end() - 1; k->id = s.id; }
            // Put somewhere else (not driven there): it starts over.
            if (k->n && std::hypot(s.x - k->p[k->n - 1].x, s.y - k->p[k->n - 1].y) > 12) { k->n = 0; k->alpha = 0; }
            if (k->n == kKeep) { std::copy(k->p + 1, k->p + kKeep, k->p); --k->n; }
            // Standing still is standing still: the last digits of its place don't make it shiver.
            Place at{t, s.x, s.y, s.turn};
            if (k->n) { const Place& o = k->p[k->n - 1]; if (std::hypot(at.x - o.x, at.y - o.y) < 0.02f && std::fabs(turnStep(o.turn, at.turn)) < 0.3f) at = {t, o.x, o.y, o.turn}; }
            k->p[k->n++] = at;
            k->size = s.size; came += !k->here; k->here = true;
        }
        last = std::move(seen);
    }

    // What to draw at `now`. left and right: how strongly each side glows (0..1).
    const std::vector<Drawn>& draw(double now, const Size& you, float& left, float& right) {
        const double dt = frame_ >= 0 ? std::clamp(now - frame_, 0.0, 0.1) : 0.0;
        frame_ = now;
        drawn_.clear();
        late_ += std::clamp(every_ * 1.5 - late_, -dt * 0.05, dt * 0.05);      // slowly, or the cars would speed up and slow down
        const double when = now - late_;
        float wantL = 0, wantR = 0;
        for (size_t i = 0; i < tracks_.size();) {
            Track& k = tracks_[i];
            const float away = (k.here ? 1.0f : 0.0f);
            k.alpha += std::clamp(away - k.alpha, float(-dt / 0.2), float(dt / 0.15));
            if (!k.here && k.alpha <= 0) { k = tracks_.back(); tracks_.pop_back(); continue; }
            const Place p = k.at(when);
            const float far_ = std::hypot(p.x, p.y);
            float edge = std::clamp((kGone - far_) / (kGone - kFull), 0.0f, 1.0f);
            edge = edge * edge * (3 - 2 * edge);
            // Alongside: next to you, with at most a lane of air. On and off at different
            // distances, so a car at the limit doesn't make the glow blink.
            const Reach r = reach(k.size, p.turn);
            const float more = k.beside ? 0.6f : 0.0f;
            const float gap = std::fabs(p.x) - r.side - you.half;
            k.beside = k.here && std::fabs(p.x) > 0.8f && gap < 2.4f + more &&
                       p.y - r.behind < you.front + more && p.y + r.ahead > -you.rear - more;
            if (k.beside) (p.x < 0 ? wantL : wantR) = 1;
            if (k.alpha * edge > 0.01f) drawn_.push_back({p.x, p.y, p.turn, k.size, k.alpha * edge, k.beside});
            ++i;
        }
        const auto ease = [&](float& g, float want) { g += std::clamp(want - g, float(-dt / 0.3), float(dt / 0.1)); };
        ease(glowL_, wantL); ease(glowR_, wantR);
        left = glowL_; right = glowR_;
        return drawn_;
    }

private:
    static constexpr int kKeep = 6;
    struct Place { double t; float x, y, turn; };
    struct Track {
        uint64_t id = 0; Place p[kKeep]{}; int n = 0; Size size; float alpha = 0; bool here = false, beside = false;
        Place at(double t) const {
            if (n == 1 || t <= p[0].t) return p[0];
            int k = 1;
            while (k < n - 1 && p[k].t < t) ++k;
            const Place &a = p[k - 1], &b = p[k];
            // Past the newest one (the game is late): on for a moment at the same speed.
            const double end = b.t + 0.06;
            const float f = float((std::min(t, k == n - 1 ? end : b.t) - a.t) / std::max(1e-4, b.t - a.t));
            return {t, a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.turn + turnStep(a.turn, b.turn) * f};
        }
    };
    std::vector<Track> tracks_;
    std::vector<Drawn> drawn_;
    double at_ = -1, frame_ = -1, every_ = 0.033, late_ = 0.05;
    float glowL_ = 0, glowR_ = 0;
};

// The four corners of a turned box, in screen units with y down: x, y, x, y...
inline void corners(float cx, float cy, float turn, const Size& s, float scale, float (&xy)[8]) {
    const float t = float(turn * kPi / 180), c = std::cos(t), n = std::sin(t);
    const float a[4] = {-s.half, s.half, s.half, -s.half}, b[4] = {s.front, s.front, -s.rear, -s.rear};
    for (int k = 0; k < 4; ++k) { xy[k * 2] = cx + (a[k] * c - b[k] * n) * scale; xy[k * 2 + 1] = cy - (a[k] * n + b[k] * c) * scale; }
}
// A turned box out of level strips (for a ViceHook without drawPoly). In screen
// units with y down; `line` is the height of a strip. put(x, y, w, h).
template <class Put>
void box(float cx, float cy, float turn, const Size& s, float scale, float line, float lo, float hi, Put put) {
    const float t = float(turn * kPi / 180), c = std::cos(t), n = std::sin(t);
    const float half = s.half * scale, front = s.front * scale, rear = s.rear * scale;
    // Its corners: across (right), along (ahead). Turned to the left: ahead = (-sin, cos).
    const float a[4] = {-half, half, half, -half}, b[4] = {front, front, -rear, -rear};
    float x[4], y[4], top = 1e9f, end = -1e9f;
    for (int k = 0; k < 4; ++k) {
        x[k] = cx + a[k] * c - b[k] * n; y[k] = cy - (a[k] * n + b[k] * c);
        top = std::min(top, y[k]); end = std::max(end, y[k]);
    }
    top = std::max(lo, std::round(top / line) * line); end = std::min(hi, std::round(end / line) * line);
    float fromY = 0, l0 = 0, r0 = 0; bool open = false;
    const auto close = [&](float y1) { if (open && r0 > l0) put(l0, fromY, r0 - l0, y1 - fromY); open = false; };
    const int rows = std::min(400, int((end - top) / line + 0.5f));
    for (int k = 0; k < rows; ++k) {
        const float y0 = top + k * line, m = y0 + line / 2;
        float l = 1e9f, r = -1e9f;
        for (int e = 0; e < 4; ++e) {
            const int o = (e + 1) % 4;
            if ((y[e] <= m) == (y[o] <= m)) continue;
            const float at = x[e] + (x[o] - x[e]) * (m - y[e]) / (y[o] - y[e]);
            l = std::min(l, at); r = std::max(r, at);
        }
        if (l > r) { close(y0); continue; }
        l = std::clamp(l, lo, hi); r = std::clamp(r, lo, hi);
        if (open && std::fabs(l - l0) < line / 4 && std::fabs(r - r0) < line / 4) continue;   // the same strip, longer
        close(y0);
        fromY = y0; l0 = l; r0 = r; open = true;
    }
    close(top + rows * line);
}
}  // namespace wb::radar
