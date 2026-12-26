// SkinKit.h and PngLite.h. With arguments: the PNG files to read, each beside a
// .raw of what it should give (tools make them; the font letters are used too).
#undef NDEBUG
#include "PngLite.h"
#include "SkinKit.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace wb::skin;
static double val(const char* s) {
    const Formula f = Formula::parse(s); if (!f.error().empty()) { std::fprintf(stderr, "%s: %s\n", s, f.error().c_str()); assert(false); }
    return f.get([](const std::string& n) { return n == "speed_kmh" ? 120.0 : n == "engine_temp" ? 100.0 : n == "manual" ? 1.0 : 0.0; });
}
static std::vector<uint8_t> slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
int main(int argc, char** argv) {
    assert(val("speed_kmh") == 120 && val("engine_temp * 1.8 + 32") == 212 && val("(1+2)*3") == 9 && val("-3+5") == 2 && val("10-2-3") == 5 && val("8/0") == 0);
    assert(val("speed_kmh > 100 & manual") == 1 && val("speed_kmh>100&!manual") == 0 && val("!manual | speed_kmh >= 120") == 1 && val("speed_kmh != 120") == 0 && val("speed_kmh <= 119") == 0);
    assert(val("min(speed_kmh, 50) + max(1,2) + abs(-3) + round(1.6)") == 57 && val("SPEED_KMH = 120") == 1);
    assert(Formula::parse("").empty() && Formula::parse("  ").empty());
    for (const char* bad : {"speeed", "speed >", "(speed", "speed )", "speed speed", "foo(1)", "min(1)", "&", "1 +", "$", "speed_kmh > > 1", "max(1,2,3)"}) { const Formula f = Formula::parse(bad); assert(!f.error().empty() && f.get([](const std::string&) { return 1.0; }) == 0); }
    { std::string deep(5000, '('); assert(!Formula::parse(deep).error().empty()); deep.assign(5000, '!'); assert(!Formula::parse(deep + "speed").error().empty());
      std::string wide = "1"; for (int i = 0; i < 500; ++i) wide += "+1"; assert(val(wide.c_str()) == 501); std::string nest = "1"; for (int i = 0; i < 38; ++i) nest = "(1+" + nest + ")"; const Formula f = Formula::parse(nest); assert(!f.error().empty() || f.get([](const std::string&) { return 0.0; }) == 39); }

    std::string o;
    assert(safeFormat("%.0f", o) && o == "%.0f" && safeFormat("%d km", o) && o == "%.0f km" && safeFormat("%03d", o) && o == "%03.0f" && safeFormat("100%%", o) && safeFormat("WHEEL BRIDGE", o) && safeFormat("%+5.1f", o));
    for (const char* bad : {"%s", "%n", "%f %f", "%", "100%", "%*d", "%lf", "%99999f"}) assert(!safeFormat(bad, o));
    assert(safeFrames("n_%03d.png", false) && !safeFrames("n_%s.png", false) && safeFrames("g_%s.png", true) && !safeFrames("a.png", false) && !safeFrames("%d%d", false) && !safeFrames("%n", false));
    { std::string e; auto p = splitText("{speed_kmh:1} km/h {gear}", e); assert(e.empty() && p.size() == 3 && p[0].decimals == 1 && p[1].text == " km/h " && p[2].word == "gear");
      p = splitText("{speeed}", e); assert(!e.empty()); e.clear(); splitText("{speed", e); assert(!e.empty()); e.clear(); assert(splitText("SPORT", e).size() == 1 && e.empty()); }
    uint32_t c = 0; assert(color("FF8800", c) && c == 0xFF8800FF && color("#11223344", c) && c == 0x11223344 && !color("red", c) && !color("FFF", c));

    const File f = File::parse("\xEF\xBB\xBF; note\r\n[Skin]\r\nWidth = 300\r\nNAME=\"My dial\"\r\n[Layer1]\nX=5 ; five\nColour=red\nX=9\n[Layer1]\nX=7\n");
    assert(f.number("skin", "Width", 0) == 300 && f.text("skin", "name") == "My dial" && f.number("layer1", "X", 0) == 5 && f.number("layer1", "Y", 3) == 3 && f.has("layer1") && !f.has("layer2"));
    assert(f.twice.size() == 1 && f.unused("layer1").size() == 1 && f.unused("layer1")[0] == "colour");
    assert(File::parse("[").sections.size() == 1 && File::parse("X=1").sections.empty());

    auto near = [](double a, double b) { return std::fabs(a - b) < 0.01; };
    assert(near(around(100, 100, 50, 0).y, 50) && near(around(100, 100, 50, 90).x, 150) && near(around(100, 100, 50, -90).x, 50));
    { const Poly n = needle(100, 100, 90, 80, 10, 6, 2); assert(n.size() == 4 && near(n[1].x, 180) && near(std::fabs(n[1].y - n[2].y), 2) && near(n[0].x, 90)); }
    for (double to : {-130.0, 0.0, 135.0, 225.0}) for (bool r : {false, true}) for (double thick : {10.0, 500.0}) { const auto all = arcs(100, 100, 90, thick, -135, to, r); assert(!all.empty() && all.size() <= 4); for (auto& a : all) assert(a.size() >= 3 && a.size() <= 64); for (auto& a : all) for (auto p : a) assert(std::hypot(p.x - 100, p.y - 100) < 90.1); }
    assert(arcs(0, 0, 9, 1, 5, 5).empty() && arcs(0, 0, 9, 1, 0, 360).size() == 4 && circle(0, 0, 100).size() == 64 && box(0, 0, 10, 10).size() == 4 && box(0, 0, 10, 10, 3).size() == 32 && near(box(0, 0, 10, 10, 0, 4)[0].x, 4) && near(box(0, 0, 10, 10, 0, 4)[3].x, 0));
    { const Box b{10, 20, 100, 8}; const Box p = part(b, Way::Left, 0, 0.25); assert(near(p.x, 85) && near(p.w, 25)); const Box u = part({0, 0, 8, 100}, Way::Up, 0, 0.5); assert(near(u.y, 50) && near(u.h, 50));
      const Box l = light(b, Way::Right, 9, 10, 2); assert(near(l.x + l.w, 110) && near(light(b, Way::Right, 1, 10, 2).x - light(b, Way::Right, 0, 10, 2).x - l.w, 2)); assert(light(b, Way::Right, 0, 200, 5).w == 0); }
    assert(near(fraction(5, 0, 10), .5) && fraction(5, 3, 3) == 0 && near(fraction(2, 10, 0), .8) && ease(0, 1, 0.016, 0) == 1 && ease(0, 1, 0.1, 100) > .6 && ease(0, 1, 0.1, 100) < .64);
    for (const auto& v : kValues) assert(findValue(v.name) == &v && v.hi >= v.lo);

    int read = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string p = argv[i]; wb::png::Image im; auto file = slurp(p);
        assert(wb::png::decode(file, im)); auto raw = slurp(p + ".raw");
        if (!raw.empty()) { assert(raw.size() == im.bgra.size() * 4); for (size_t k = 0; k < raw.size(); ++k) assert(std::abs(int(raw[k]) - int(reinterpret_cast<uint8_t*>(im.bgra.data())[k])) <= 1); ++read; }
        for (size_t cut = 0; cut < file.size(); cut += 7) { auto bad = file; bad.resize(cut); wb::png::Image x; wb::png::decode(bad, x); bad = file; bad[cut] ^= 0x55; wb::png::decode(bad, x); }   // damaged: never a crash
    }
    { std::vector<wb::png::Image> in(40); for (int i = 0; i < 40; ++i) { in[i].w = 30 + i; in[i].h = 96; in[i].bgra.assign(size_t(in[i].w) * 96, 0xFF000000u + i); }
      wb::png::Sheet s; assert(s.pack(in, 512) && s.w == 512); for (int i = 0; i < 40; ++i) assert(s.bgra[size_t(s.at[i].y + 95) * s.w + s.at[i].x + in[i].w - 1] == 0xFF000000u + i); assert(!s.pack(in, 40) && !s.pack(in, 80, 300)); }
    std::printf("skin kit ok (%d pictures)\n", read);
}
