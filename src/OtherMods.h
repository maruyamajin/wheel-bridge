// Is another mod loaded that pushes the same wheel? Told by what its file can
// do, never by its name: it opens DirectInput itself and carries at least one
// of DirectInput's force effects, or it makes SDL force effects. Pure bytes,
// no Windows, so it is tested on any platform.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace wb::othermods {

// The effects' ids (constant force, spring, damper...) differ in the first
// byte only: 20 to 2B, then these fifteen.
inline constexpr uint8_t kEffectTail[15] = {0x1C, 0x54, 0x13, 0x33, 0x8E, 0xD0, 0x11, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35};

// What was found so far; a file is given to it part by part, each part with
// the last kOverlap bytes of the one before.
struct Found {
    static constexpr size_t kOverlap = 32;
    bool opensInput = false, effect = false, sdlEffect = false;
    void look(const uint8_t* data, size_t size) {
        const std::string_view all(reinterpret_cast<const char*>(data), size);
        if (!opensInput) opensInput = all.find("DirectInput8Create") != all.npos;
        if (!effect) {
            const std::string_view tail(reinterpret_cast<const char*>(kEffectTail), sizeof(kEffectTail));
            for (size_t at = all.find(tail); at != all.npos && !effect; at = all.find(tail, at + 1))
                effect = at > 0 && data[at - 1] >= 0x20 && data[at - 1] <= 0x2B;
        }
        if (!sdlEffect) sdlEffect = all.find("SDL_CreateHapticEffect") != all.npos || all.find("SDL_HapticNewEffect") != all.npos;
    }
    bool pushesWheel() const { return (opensInput && effect) || sdlEffect; }
};

// Only mods are looked at: an .asi, or a .dll in a mods folder. The game,
// Windows, wheel drivers and overlays are none of them. `path` in lower case.
inline bool isMod(std::wstring_view path) {
    auto ends = [&](std::wstring_view e) { return path.size() >= e.size() && path.substr(path.size() - e.size()) == e; };
    const size_t cut = path.find_last_of(L"\\/");
    const std::wstring_view name = cut == path.npos ? path : path.substr(cut + 1);
    if (name.substr(0, 3) == L"sdl" || name.substr(0, 8) == L"vicehook") return false;
    return ends(L".asi") || (ends(L".dll") && path.find(L"\\mods\\") != path.npos);
}

}  // namespace wb::othermods
