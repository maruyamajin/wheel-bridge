// Another force feedback mod is told by what its file can do, not by its name.
#include "OtherMods.h"

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace wb::othermods;

static std::string effect(uint8_t first) {
    return std::string(1, static_cast<char>(first)) + std::string(reinterpret_cast<const char*>(kEffectTail), sizeof(kEffectTail));
}
static bool pushes(const std::string& s) {
    Found f; f.look(reinterpret_cast<const uint8_t*>(s.data()), s.size()); return f.pushesWheel();
}

int main(int argc, char** argv) {
    if (argc > 1) {      // real files: one line each
        for (int i = 1; i < argc; ++i) {
            FILE* f = std::fopen(argv[i], "rb"); if (!f) continue;
            std::string s; char b[65536]; size_t n; while ((n = std::fread(b, 1, sizeof(b), f)) > 0) s.append(b, n); std::fclose(f);
            std::printf("%d %s\n", pushes(s), argv[i]);
        }
        return 0;
    }
    const std::string pad(5000, 'x');
    assert(pushes(pad + "DirectInput8Create" + pad + effect(0x20)));
    assert(pushes(effect(0x27) + pad + "DirectInput8Create"));
    assert(pushes(pad + "SDL_CreateHapticEffect"));
    assert(!pushes(pad + "DirectInput8Create"));           // reads controllers, no forces
    assert(!pushes(pad + effect(0x20)));
    assert(!pushes("DirectInput8Create" + effect(0x40)));  // another id of the family
    assert(!pushes("") && !pushes(pad));
    {   // Across a cut between two parts.
        const std::string s = pad + "DirectInput8Create" + pad + effect(0x23) + pad;
        for (size_t cut : {size_t(5007), size_t(10030), size_t(10025)}) {
            Found f; const auto* d = reinterpret_cast<const uint8_t*>(s.data());
            f.look(d, cut); f.look(d + cut - Found::kOverlap, s.size() - cut + Found::kOverlap);
            assert(f.pushesWheel());
        }
    }
    assert(isMod(L"d:\\game\\mods\\wheel.asi") && isMod(L"c:\\temp\\copy of it.asi") && isMod(L"d:\\game\\mods\\wheel.dll"));
    assert(!isMod(L"c:\\windows\\system32\\dinput8.dll") && !isMod(L"d:\\game\\larp.exe") && !isMod(L"d:\\game\\mods\\sdl3.dll"));
    assert(!isMod(L"d:\\game\\mods\\vicehook.dll") && !isMod(L"c:\\program files\\wheel driver\\ffb.dll") && !isMod(L""));
    std::puts("other mods: all tests passed");
}
