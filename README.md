# Wheel Bridge

Wheel Bridge is an experimental input bridge for racing wheels and pedals. It connects DirectInput hardware to a game running through the VODKA runtime and ViceHook plugin loader.

The project aims to make steering, pedals, force feedback, and manual shifting available through one configurable plugin. Its design is intended for a range of DirectInput wheel hardware; support across different makes and models is still being validated. The current alpha has been tested on one wheel and pedal setup.

## Current features

- Steering, throttle, and brake input from a DirectInput wheel and pedals.
- Configurable force feedback, including self-centering, cornering weight, slide response, road texture, and game rumble.
- Optional sequential manual shifting with clutch support.
- A controller menu for adjusting settings and mapping wheel buttons.
- Per-wheel input calibration and button profiles.

## Compatibility and status

This is an early alpha for Windows x64. It requires VODKA 0.7.0 and ViceHook 0.3.2 or newer. Features that depend on the game build may stop working after game updates.

The alpha has only been exercised on a single wheel setup. Other hardware compatibility is not yet confirmed. Force feedback is synthesized from available vehicle behavior rather than direct tire-force telemetry. Manual gearbox support is build-sensitive.

## Install

1. Close the game.
2. Copy the plugin and its configuration file from the release package into the VODKA `mods` folder.
3. Enable the plugin in the VODKA launcher and start the game.
4. Open the in-game settings menu to configure steering, pedals, force feedback, and shifting.

See the release notes for the exact file names and setup steps for each version.

## Reporting issues

Include your wheel model, what happened, and the plugin and ViceHook logs. Avoid sharing personal information in logs before posting them.

## Building

Windows with CMake (MSVC or MinGW):

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Or cross-compile from Linux with MinGW-w64:

```sh
x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -DUNICODE -D_UNICODE -static -static-libgcc -static-libstdc++ -s \
  src/MozaWheelBridge.cpp -o MozaWheelBridge.asi -ldinput8 -ldxguid -luser32
```

Tests:

```sh
g++ -std=c++17 -Isrc tests/test_mapping.cpp -o test_mapping && ./test_mapping
g++ -std=c++17 -O2 -Isrc tests/test_hook.cpp tests/fake_update.S -o test_hook && ./test_hook
```

For gearbox bug reports, set `GearboxLog=1` under `[Debug]` in the ini first; for pedal problems, `LogRawAxes=1`.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md) for license and third-party notices.
