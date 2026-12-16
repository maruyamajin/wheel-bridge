# Contributing

Thanks for helping! The most useful things right now:

- **Testing other wheels.** Open a [Wheel test report](../../issues/new/choose) with your wheel model and the log file.
- **Bug reports** with the log file and what you did.
- **Skins** for the speedometer, and **driving feel presets** for more kinds of car.

## Building

Windows with CMake (MSVC or MinGW), or MinGW from Linux; see [Building](README.md#building). The unit tests need no Windows:

```sh
g++ -std=c++17 -O2 -Isrc tests/test_mapping.cpp -o test_mapping && ./test_mapping
```

## Code layout

| Path | What it is |
|---|---|
| `src/` | The plugin (one translation unit), the pure math (mapping, force feedback, gearbox) and the gearbox hook |
| `tests/` | Unit tests for the math and the hook |
| `config/` | The default settings shipped in the release |
| `skins/` | Speedometer skins and the Fredoka glyph fonts |
| `tools/` | Scripts that draw the skins, menu artwork and banner (Python, `pip install cairocffi`) |

## Skins

A skin is a folder in `mods\WheelBridge\skins` with images and a `skin.ini` that lists layers (images, frame strips and text bound to values like `speed`, `revs`, `gear`). `skins/default/skin.ini` documents the format; `tools/make-skins.py` shows how the included ones are drawn. Please only submit artwork you made yourself.

## Driving feel presets

Presets live in the plugin (`presetDefaults`) and the user's settings (`[Preset.Name]`). Each value is relative to the player's own settings (100% = unchanged). Describe the car you tuned it after and what it should feel like.

## Style

- Plain, short comments that say why.
- Never write the user's whole settings file: change single keys.
- Anything that reads game memory checks the page first and fails safe.

By contributing you agree your work is licensed under GPL-3.0-or-later.
