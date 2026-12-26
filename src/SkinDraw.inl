// Values only the skins use, and drawing a skin's layers (SkinFile.inl).
bool skinValue(const std::string& v, double& out) {
    const HudState& h = g_hudState;
    if (v == "seconds") { out = h.time; return true; }
    if (v == "shift_at") { out = shiftPoint(g_cfg) / 100.0; return true; }
    if (v == "gear_number") { const int g = h.demo ? demoGear(h.time) : h.gear; out = g == 0 ? -1 : g < 0 ? 0 : g; return true; }
    const char* const mine[] = {"power_kw", "power_hp", "torque", "turbo", "throttle", "brake", "clutch", "steer", "handbrake", "g_side", "g_front", "drift_angle", "drifting",
                                "trip_km", "trip_minutes", "average_kmh", "range_km", "rain", "boost"};
    if (std::none_of(std::begin(mine), std::end(mine), [&](const char* m) { return v == m; })) return false;
    if (h.demo) {                                          // the preview runs each through its range, at its own pace
        const auto* i = wb::skin::findValue(v);
        const double wave = .5 - .5 * std::cos(h.time * (1.1 + .13 * (v[0] % 7)));
        out = i->hi == 1 && i->lo == 0 && (v == "turbo" || v == "handbrake" || v == "drifting") ? (v == "turbo" || wave > .7) : i->lo + (i->hi - i->lo) * wave;
        return true;
    }
    const uint64_t now = GetTickCount64();
    const GameCar& g = g_gameCar; const bool engine = g.fresh(now) && g.engineOk;
    const DashInputs in = dashInputs(now);
    out = 0;
    if (v == "power_kw") out = engine ? g.engine.watts() / 1000.0 : 0;
    else if (v == "power_hp") out = engine ? g.engine.watts() / 745.7 : 0;
    else if (v == "torque") out = engine ? g.engine.torque : 0;
    else if (v == "turbo") out = g.turbo.fitted() ? 1 : 0;
    else if (v == "boost") out = engine && g.turbo.fitted() ? g.engine.boost : 0;
    else if (v == "throttle") out = in.throttle;
    else if (v == "brake") out = in.brake;
    else if (v == "clutch") out = in.clutch;
    else if (v == "steer") out = in.steer;
    else if (v == "handbrake") out = ageMs(now, g_handbrakeAt.load()) < 150 ? 1 : 0;
    else if (v == "g_side") out = g_gLat.load();
    else if (v == "g_front") out = g_gLong.load();
    else if (v == "drift_angle") out = g_speedMs.load() > 3 ? g_sideslip.load() : 0;
    else if (v == "drifting") out = g_speedMs.load() > 3 && std::fabs(g_sideslip.load()) > 10 ? 1 : 0;
    else if (v == "trip_km") out = g_trip.km;
    else if (v == "trip_minutes") out = g_trip.seconds / 60.0;
    else if (v == "average_kmh") out = g_trip.averageKmh();
    else if (v == "range_km") out = g_trip.rangeKm();
    else if (v == "rain") out = g_rain.load();
    return true;
}
std::string skinWord(const std::string& w) {
    char b[24] = "";
    if (w == "unit") return g_cfg.hud.mph ? "mph" : "km/h";
    if (w == "profile") return g_profileActive;
    if (w == "gear") { const int g = static_cast<int>(hudValue("gear_number")); if (g > 0) std::snprintf(b, sizeof(b), "%d", g); else return g < 0 ? "R" : "N"; return b; }
    if (w == "trip_time") { const long m = std::lround(hudValue("trip_minutes")); std::snprintf(b, sizeof(b), "%ld:%02ld", m / 60, m % 60); return b; }
    SYSTEMTIME t; GetLocalTime(&t);
    if (w == "clock12") std::snprintf(b, sizeof(b), "%d:%02d", (t.wHour + 11) % 12 + 1, t.wMinute);
    else std::snprintf(b, sizeof(b), "%02d:%02d", t.wHour, t.wMinute);
    return b;
}

// Canvas pixels to the screen: position, size, and the whole HUD's opacity.
struct Canvas { float ox, oy, kx, ky, alpha; double dt; };
uint32_t faded(uint32_t rgba, float alpha) {
    const auto a = static_cast<uint32_t>((rgba & 0xFF) * std::clamp(alpha, 0.0f, 1.0f) + 0.5f);
    return (rgba & 0xFFFFFF00) | std::min(a, 255u);
}
void drawPolygon(const wb::skin::Poly& p, uint32_t rgba, const Canvas& c, float alpha) {
    rgba = faded(rgba, alpha);
    if (p.size() < 3 || p.size() > 64 || !(rgba & 0xFF) || !g_skinApi.poly) return;
    float xy[128];
    for (size_t i = 0; i < p.size(); ++i) { xy[i * 2] = c.ox + p[i].x * c.kx; xy[i * 2 + 1] = c.oy + p[i].y * c.ky; }
    g_skinApi.poly(xy, static_cast<int>(p.size()), rgba);
}
void drawArc(const HudLayer& L, double from, double to, bool round, uint32_t rgba, const Canvas& c, float alpha) {
    for (const auto& p : wb::skin::arcs(L.x, L.y, L.radius, L.thick, from, to, round, (faded(rgba, alpha) & 0xFF) == 0xFF)) drawPolygon(p, rgba, c, alpha);
}
void drawWords(const HudLayer& L, const std::string& text, float x, float y, bool alt, const Canvas& c, float alpha) {
    const std::wstring& fontDir = (alt && !L.altFont.empty()) ? L.altFont : L.font;
    if (!fontDir.empty()) {
        GlyphFont& gf = glyphFont(fontDir);
        if (gf.ok) {
            // Size is the line height in canvas pixels; widths scale with the canvas x scale.
            drawGlyphText(gf, text, c.ox + x * c.kx, c.oy + y * c.ky, L.size * c.ky, L.size * c.kx, L.align, alpha);
            return;
        }
    }
    uint32_t color = faded(alt ? L.altColor : L.color, alpha);
    if (!(color & 0xFF)) return;
    if (L.face >= 0) g_skinApi.textFont(text.c_str(), c.ox + x * c.kx, c.oy + y * c.ky, L.size * c.ky, color, L.align, L.face);
    else g_ui.text(text.c_str(), c.ox + x * c.kx, c.oy + y * c.ky, L.size * c.ky, color, L.align);
}
void drawShape(HudLayer& L, double v, bool alt, const Canvas& c, float alpha) {
    using namespace wb::skin;
    const double f = L.value.empty() ? 1.0 : fraction(v, L.lo, L.hi), red = std::clamp(L.altFrom, 0.0, 1.0);
    const uint32_t main = alt ? L.altColor : L.color;
    auto angle = [&](double t) { return L.from + (L.to - L.from) * t; };
    switch (L.kind) {
        case HudLayer::kNeedle: drawPolygon(needle(L.x, L.y, angle(f), L.length, L.tail, L.width, L.tip), main, c, alpha); break;
        case HudLayer::kArc:
            if (L.back) drawArc(L, L.from, L.to, L.round, L.back, c, alpha);
            drawArc(L, L.from, angle(std::min(f, red)), L.round, main, c, alpha);
            if (f > red) drawArc(L, angle(red), angle(f), L.round, L.altColor, c, alpha);
            break;
        case HudLayer::kBar: {
            const Box b{L.x, L.y, L.w, L.h};
            // The lean is the whole bar's: each part starts where the one before ended.
            auto piece = [&](double a, double z, uint32_t col) { const Box p = part(b, L.way, a, z); const double lean = L.h > 0 ? L.slant * p.h / L.h : 0; drawPolygon(box(p.x + L.slant * (1 - (p.y + p.h - L.y) / std::max(0.01f, L.h)), p.y, p.w, p.h, L.corner, lean), col, c, alpha); };
            if (L.back) piece(0, 1, L.back);
            if (f > 0.001) piece(0, std::min(f, red), main);
            if (f > red) piece(red, f, L.altColor);
            break;
        }
        case HudLayer::kLights: {
            const Box b{L.x, L.y, L.w, L.h}; const int on = static_cast<int>(std::floor(f * L.count + 1e-6));
            for (int i = 0; i < L.count; ++i) {
                const Box p = light(b, L.way, i, L.count, L.gap);
                const uint32_t col = i < on || alt ? (alt || (i + 1.0) / L.count > red + 1e-6 ? L.altColor : L.color) : L.back;
                if (col) drawPolygon(box(p.x, p.y, p.w, p.h, L.corner, L.slant), col, c, alpha);
            }
            break;
        }
        case HudLayer::kTicks:
            for (int i = 0; i < L.count; ++i) {
                const double t = L.count > 1 ? double(i) / (L.count - 1) : 0; const uint32_t col = alt || t >= red - 1e-6 ? L.altColor : L.color;
                if (L.length > 0) { const Point a = around(L.x, L.y, L.radius, angle(t)), z = around(L.x, L.y, L.radius - L.length, angle(t)); drawPolygon(line(a.x, a.y, z.x, z.y, L.width), col, c, alpha); }
                if (i < static_cast<int>(L.names.size()) && !L.names[i].empty()) {
                    const Point p = around(L.x, L.y, L.numberRadius > 0 ? L.numberRadius : L.radius - L.length - L.size * 0.8, angle(t));
                    drawWords(L, L.names[i], p.x, p.y - L.size * 0.55f, col == L.altColor, c, alpha);
                }
            }
            break;
        case HudLayer::kBox: drawPolygon(box(L.x, L.y, L.w, L.h, L.corner, L.slant), main, c, alpha); break;
        case HudLayer::kLine: drawPolygon(line(L.x, L.y, L.x2, L.y2, L.width), main, c, alpha); break;
        case HudLayer::kCircle: if (L.thick > 0) drawArc(L, 0, 360, false, main, c, alpha); else drawPolygon(circle(L.x, L.y, L.radius), main, c, alpha); break;
        default: break;
    }
}
void drawSkin(const Canvas& c) {
    static const wb::skin::Formula::Read read = [](const std::string& n) { return hudValue(n); };
    const HudState& hs = g_hudState;
    for (HudLayer& L : g_skin.layers) {
        if (!L.visible.empty() && L.visible.get(read) <= 0.5) { L.started = false; continue; }
        double v = L.value.empty() ? 0.0 : L.value.get(read);
        if (L.smooth > 0) { L.shown = L.started ? wb::skin::ease(L.shown, v, c.dt, L.smooth) : v; L.started = true; v = L.shown; }
        const bool alt = !L.altWhen.empty() && L.altWhen.get(read) > 0.5;
        float alpha = c.alpha * L.opacity;
        if (L.kind >= HudLayer::kNeedle) { drawShape(L, v, alt, c, alpha); continue; }
        if (L.kind == HudLayer::kText) {
            std::string text;
            if (!L.pieces.empty()) {
                for (const auto& p : L.pieces) {
                    if (p.decimals < 0) { text += p.text; continue; }
                    if (!p.word.empty()) { text += skinWord(p.word); continue; }
                    char buf[64]; std::snprintf(buf, sizeof(buf), "%.*f", p.decimals, std::clamp(p.value.get(read), -1e12, 1e12)); text += std::strcmp(buf, "-0") == 0 ? "0" : buf;
                }
            } else if (!L.names.empty()) {
                const int i = std::clamp(static_cast<int>(std::lround(std::clamp(v, -1.0, 1e6))), 0, static_cast<int>(L.names.size()) - 1);
                text = L.names[i];
            } else {
                char buf[128]; std::snprintf(buf, sizeof(buf), L.format.c_str(), v * L.scale + L.offset); text = buf;
            }
            if (alpha > 0.003f) drawWords(L, text, L.x, L.y, alt, c, alpha);
            continue;
        }
        if (L.portrait) alpha *= static_cast<float>(g_cfg.hud.portraitOpacity / 100.0);
        if (alpha <= 0.01f) continue;
        const int last = static_cast<int>(L.tex.size()) - 1;
        int f = 0;
        if (L.kind == HudLayer::kFrames && last >= 0) {
            const double pos = std::clamp(v * L.scale + L.offset, 0.0, static_cast<double>(last));
            if (L.blend && L.names.empty() && last > 0) {
                // Between two frames: draw both, faded by how close each is,
                // so a needle glides instead of stepping.
                const int f0 = static_cast<int>(std::floor(pos)), f1 = std::min(f0 + 1, last);
                const float t = static_cast<float>(pos - f0);
                const float x = c.ox + L.x * c.kx, y = c.oy + L.y * c.ky, w = L.w * c.kx, h = L.h * c.ky;
                auto one = [&](int k, float a) { if (L.tex[k] >= 0 && a > 0) g_hudApi.image(L.tex[k], x, y, w, h, a); };
                if (t < 0.02f || f1 == f0) one(f0, alpha);
                else if (t > 0.98f) one(f1, alpha);
                else { one(f0, alpha * (1.0f - t)); one(f1, alpha * t); }
                continue;
            }
            f = static_cast<int>(std::lround(pos));
        }
        if (f < 0 || f > last || L.tex[f] < 0) continue;
        float lx = L.x, ly = L.y, lw = L.w, lh = L.h;
        if (g_cfg.hud.animatePortrait && (L.bob || L.hop || L.shake || L.pulse)) {
            const float g = 1.0f + (hs.grow - 1.0f) * L.pulse / 100.0f;
            lx -= lw * (g - 1) / 2; ly -= lh * (g - 1) / 2; lw *= g; lh *= g;
            lx += hs.dx * L.shake;
            ly += hs.dy * L.bob + hs.hopDy * L.hop + hs.shakeY * L.shake;
        }
        // Direction on a picture: only the part the value has reached.
        const bool cut = L.reveal && L.kind == HudLayer::kImage && !L.value.empty() && g_skinApi.clipBegin && g_skinApi.clipEnd;
        if (cut) {
            const auto p = wb::skin::part({lx, ly, lw, lh}, L.way, 0, wb::skin::fraction(v, L.lo, L.hi));
            if (p.w < 0.5 || p.h < 0.5) continue;
            g_skinApi.clipBegin(static_cast<float>(c.ox + p.x * c.kx), static_cast<float>(c.oy + p.y * c.ky), static_cast<float>(p.w * c.kx), static_cast<float>(p.h * c.ky));
        }
        g_hudApi.image(L.tex[f], c.ox + lx * c.kx, c.oy + ly * c.ky, lw * c.kx, lh * c.ky, alpha);
        if (cut) g_skinApi.clipEnd();
    }
}
// Under the preview's title: what is wrong with the skin, for whoever makes it.
void drawSkinProblems() {
    float y = .135f; int n = 0;
    for (const auto& p : g_skin.problems) {
        if (++n > 6) { g_ui.text("... more in WheelBridge.log", .30f, y, .018f, 0xFFC36BFF, 1); return; }
        g_ui.rect(.06f, y - .003f, .48f, .024f, 0x0E1116D0);
        g_ui.text(p.c_str(), .30f, y, .018f, 0xFFC36BFF, 1); y += .026f;
    }
}
