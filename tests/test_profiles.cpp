// Profiles.h: what a profile holds, its file, its name, the ready-made ones.
#include "Profiles.h"
#undef NDEBUG
#include <cassert>
#include <fstream>
#include <set>
#include <sstream>
using namespace wb::profile;

int main() {
    // Never what belongs to the wheel, the pedals or the buttons.
    for (const char* k : {"ForceFeedback.Strength", "ForceFeedback.Invert", "ForceFeedback.MinimumForce", "Steering.WheelRotation", "Steering.Invert",
                          "Gearbox.ShiftUpButton", "Gearbox.ClutchBite", "Gearbox.ClutchAxis", "Throttle.Rest", "Buttons.Shifter1", "Camera.SeatHeight",
                          "HUD.X", "Menu.Key", "Wheel.VendorId", "Preset", "", ".Gain", "Steering."}) assert(!belongs(k));
    for (const char* k : {"ForceFeedback.Damper", "Steering.Gain", "Preset.Futo.Weight", "Camera.Fov", "Telemetry.Drift", "Assists.ABS"}) assert(belongs(k));

    // The ready-made ones: only known settings of the ini, each once.
    std::ifstream in("config/WheelBridge.ini"); std::set<std::string> known; std::string line, sec;
    while (std::getline(in, line)) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == ';') continue;
        if (line[0] == '[') sec = line.substr(1, line.find(']') - 1); else known.insert(sec + "." + line.substr(0, line.find('=')));
    }
    std::set<std::string> seen;
    for (const Row& r : kRows) {
        assert(belongs(r.key) && seen.insert(r.key).second);
        if (!known.empty() && !known.count(r.key) && std::string(r.key) != "Drift2.Mode") { std::fprintf(stderr, "not in the ini: %s\n", r.key); assert(false); }
    }
    for (int i = 0; i < kReadyCount; ++i) assert(ready(i, 900).size() == std::size(kRows));
    assert(ready(-1, 900).empty() && ready(kReadyCount, 900).empty());
    assert(racingRatio(900) == 11.5 && racingRatio(540) == 7 && racingRatio(490) == 6 && racingRatio(180) == 5 && racingRatio(0) == 12);
    assert(ready(2, 490).at("Steering.Ratio") == 6 && ready(0, 490).at("Steering.Ratio") == 12);

    // Names.
    assert(cleanName("  Touge   night. ") == "Touge night" && cleanName("a/b\\c:*?\"<>|=;[]%d") == "abcd" && cleanName("\x01\xE3\x81\x82").empty());
    assert(cleanName(std::string(80, 'x')).size() == kNameMax);
    assert(fileStem("Touge") == "Touge" && fileStem("con") == "_con" && fileStem("COM1") == "_COM1" && fileStem("nul.x") == "_nul.x" && fileStem("Comet") == "Comet");
    assert(freeName("Touge", {}) == "Touge" && freeName("touge", {"Touge", "Touge 2"}) == "touge 3");
    assert(freeName("Racing ready", {}) == "Racing ready 2" && freeName("", {}) == "My profile" && freeName("", {"My profile"}) == "My profile 2");
    { const std::string n = freeName(std::string(kNameMax, 'y'), {std::string(kNameMax, 'y')}); assert(n.size() <= kNameMax && n.substr(n.size() - 2) == " 2"); }

    assert(before("My 4", "my 40") && before("My 9", "My 10") && !before("My 10", "My 9") && before("a", "B") && !before("x", "X") && before("My", "My 2") && before("a01b", "a2") && !before("7", "007"));

    // The file, there and back.
    File f{"Touge night", ready(1, 900)}, g;
    f.values["Preset.Futo.Weight"] = 95; f.values["Camera.LookDown"] = -2.5;
    assert(read(write(f), "x", g) && g.name == f.name && g.values == f.values);
    // From someone else: nothing outside a profile gets in.
    assert(read("\xEF\xBB\xBFProfile=1\nForceFeedback.Strength=100\nForceFeedback.Damper=40\nSteering.Gain=abc\nSteering.Ratio=nan\nHUD.X=3\nSteering.SpeedBoost=\nBad\n=4\n", "From Bob", g));
    assert(g.name == "From Bob" && g.values.size() == 1 && g.values.at("ForceFeedback.Damper") == 40);
    assert(!read("ForceFeedback.Damper=40\n", "x", g) && !read("Profile=1\n", "x", g) && !read("", "x", g) && !read("Profile=2\nForceFeedback.Damper=4", "x", g));
    std::puts("profiles ok");
}
