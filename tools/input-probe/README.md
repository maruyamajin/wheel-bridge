# Input probe

A small standalone Windows x64 tool that lists attached DirectInput game controllers, picks the first one whose name contains `MOZA`, and shows its axes and first 32 buttons live. It installs nothing and changes no game or VODKA files.

It was the first proof of concept for this project: it confirmed that the wheel, pedals and buttons can be read through DirectInput. It is still handy for checking which axis a pedal uses.

## Build

From a Visual Studio 2022 Developer PowerShell, in the repository root:

```powershell
cmake -S tools/input-probe -B tools/input-probe/build -A x64
cmake --build tools/input-probe/build --config Release
```

Run it with the wheel's software (for example MOZA Pit House) open, then move each pedal, turn the wheel and press the buttons to see which values change.
