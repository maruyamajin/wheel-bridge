// Button names in the menu's texts, for whatever was pressed last: keyboard,
// PlayStation or Xbox controller (a wheel's menu buttons are its A and B).
// The texts hold places such as {ok}; they are filled in when drawn. Pure
// text, no Windows, so it is tested on any platform.
#pragma once

#include <algorithm>
#include <string>
#include <string_view>

namespace wb::names {

enum Hint { kKeyboard = 0, kSony = 1, kXbox = 2 };

// {kb:...} is there for the keyboard only, {pad:...} for controllers only.
// An unknown place stays as it is.
inline std::string fill(std::string_view text, int hint, const std::string& menuKey) {
    const int h = std::clamp(hint, 0, 2);
    struct Name { const char* place; const char* is[3]; };
    static const Name kNames[] = {
        {"ok", {"Enter", "Cross", "A"}},
        {"back", {"Backspace", "Circle", "B"}},
        {"bk", {"Bksp", "Circle", "B"}},
        {"esc", {"Esc", "Circle", "B"}},
        {"lr", {"Left / Right", "D-pad left / right", "D-pad left / right"}},
        {"ud", {"Up / Down", "D-pad up / down", "D-pad up / down"}},
        {"left", {"Left", "D-pad left", "D-pad left"}},
        {"right", {"Right", "D-pad right", "D-pad right"}},
        {"up", {"Up", "D-pad up", "D-pad up"}},
        {"menu", {nullptr, "R1 + D-pad right", "View + Menu (held)"}},
        {"gallery", {"Shift + ", "R1 + D-pad down", "View + D-pad down"}},
        {"switch", {"Ctrl + ", "Ctrl + ", "Ctrl + "}},      // on the keyboard only
    };
    std::string out;
    out.reserve(text.size() + 32);
    for (size_t i = 0; i < text.size();) {
        const size_t end = text[i] == '{' ? text.find('}', i) : text.npos;
        if (end == text.npos) { out += text[i++]; continue; }
        const std::string_view in = text.substr(i + 1, end - i - 1);
        bool known = false;
        if (in.substr(0, 3) == "kb:") { known = true; if (h == kKeyboard) out += in.substr(3); }
        else if (in.substr(0, 4) == "pad:") { known = true; if (h != kKeyboard) out += in.substr(4); }
        else for (const Name& n : kNames) if (in == n.place) {
            known = true;
            const char* const s = n.is[h];
            out += s ? s : "";
            if (!s || (*s && s[std::char_traits<char>::length(s) - 1] == ' ')) out += menuKey;
            if (in == "switch" && h != kKeyboard) out += " on the keyboard";
        }
        if (!known) out += text.substr(i, end - i + 1);
        i = end + 1;
    }
    return out;
}

}  // namespace wb::names
