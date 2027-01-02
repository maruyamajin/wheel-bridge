<a id="top"></a>
<div align="center">

# Wheel Bridge

**Steering wheels, pedals and manual gearboxes for GTA VI**

Feel the clutch bite on a hill. Catch the rear as it steps out.<br>
Then watch it again from the side of the road.

<a href="https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.8-beta/WheelBridge-0.9.8-beta.zip"><img alt="Download Wheel Bridge for Windows x64" src="docs/buttons/download.svg"></a>
<a href="https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.8-beta"><img alt="0.9.8 release notes" src="docs/buttons/release-notes.svg"></a>
<a href="https://discord.gg/p3cAEgYJYh"><img alt="Join the Wheel Bridge Discord" src="docs/buttons/discord.svg"></a>
<a href="#building"><img alt="Build from source with CMake" src="docs/buttons/build.svg"></a>

<a href="https://youtu.be/kjk8xyQRXvA"><img width="100%" src="docs/wheel-bridge-drift-loop.gif" alt="Night drift with the game and MOZA R5 wheel cam side by side. Click to watch with game audio."></a>

**[Watch the full drift with sound](https://youtu.be/kjk8xyQRXvA)** · [Uncut H-shifter drive](https://youtu.be/OppZ_-Zfwko) · [Wheel cam](docs/wheel-bridge-drift-phone.mp4) · [All videos](#videos)

[![Public version](https://img.shields.io/github/v/release/maruyamajin/wheel-bridge?include_prereleases&label=release&color=00a99d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![Total release downloads](https://img.shields.io/github/downloads/maruyamajin/wheel-bridge/total?color=ec377d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![GitHub stars](https://img.shields.io/github/stars/maruyamajin/wheel-bridge?style=flat&color=ffb428)](https://github.com/maruyamajin/wheel-bridge/stargazers)
[![YouTube: @mrmJin](https://img.shields.io/badge/YouTube-%40mrmJin-e02f2f)](https://www.youtube.com/@mrmJin)
<a href="LICENSE"><img height="20" alt="GPL 3 or later" src="docs/buttons/license.svg"></a>

[Install](#install) · [First drive](#first-drive) · [What it does](#what-it-does) · [Videos](#videos) · [Runtimes](#other-runtimes) · [Get help](#troubleshooting)

</div>

## New in 0.9.8 beta

- **Ghost race** (new, test): race your own last drive. You're taken to the start, then **3, 2, 1, go**. Set your own finish line, lean on the ghost, and see how far away it is.
- **Works on cnf,** with a small loader of our own.
- **Mirror checks** (new, test): hold Look left or right in first person to see what's behind you.
- **Replays show the right weather,** and cars that weren't there fade out.
- **Force feedback stays on** after you hold full lock. Before, it could go missing until a restart.
- **A damaged car leaves your wheel alone** when it's parked.
- **Car setup** (test, off by default): brakes, handbrake, grip and gear length of your own car.
- **One switch** at the top of the menu turns everything off. Replays still work.

[Full changelog](CHANGELOG.md)

## What it does

### Drive a real manual

<img width="100%" src="docs/listing/gallery-1-shifting.jpg" alt="Driving through the city in GTA VI, with a camera on the wheel and the H-pattern shifter in the corner">

- H-pattern, sequential lever or paddles, and a clutch with a bite point
- Stall it, grind it, roll back on a hill. Or keep the automatic.
- **Start easy:** pick **Easy drive**, **Drift ready** or **Racing ready** under **Profiles**

### Feel the road

- Force feedback from the game's own tyres: light when the front slides, pulling into the counter-steer
- Kerbs, cobbles, gravel, rain, crashes and a bent wheel
- Presets for cars like the Futo, and **Auto-tune force** for your wheel

### Sit in the car

<img width="100%" src="docs/hands-game-and-real.gif" alt="A night drift. On the left the driver's hands in the game, on the right real hands on a MOZA R5. They move together.">

*Left: GTA VI. Right: my MOZA R5, at the same moment.*

- First person from the driver's seat, with a steering wheel that turns 1:1 with yours
- The driver's hands, feet and gear stick follow you (off by default)
- Head swing, look around and opentrack head tracking

### Watch it again

<div align="center">
<img width="360" src="docs/replay.gif" alt="A replay in GTA VI: a car drifts down a mountain road, filmed from beside the road, from close up and from a drone.">

*My last drive, played back in the game. Filmed off my monitor.*
</div>

- Your car drives the same line again on the real road, filmed by TV cameras
- Slow motion, clips, your own cameras and best moments
- **Race your ghost:** a real start with a countdown, standing or rolling, your own start and finish line, and a score
- Open it with **R1 + D-pad down** (DualSense), **View + D-pad down** (Xbox) or **Shift + the menu key**

![The replay gallery: saved drives as maps of the road, with details and actions on the right](docs/replay-gallery.jpg)

*The replay gallery, shown with sample drives.*

### Make the screen yours

| Speedometer | Move everything with the mouse |
|:---:|:---:|
| <img alt="The Wheel Bridge speedometer: revs, gear, speed, lights and nitro" src="docs/speedometer-preview.png"> | <img alt="The HUD editor: telemetry blocks along the bottom, the speedometer on the right" src="docs/hud-editor-in-game.jpg"> |

*The character speedometers in some pictures are separate skins, not in the download.*

- Speedometers with fuel, nitro and a shift light. [Make your own](docs/MAKE-A-SPEEDOMETER.md) from a few lines of text.
- Car radar, G-meter, drift meter, tyres, engine data, dyno sheet and trip computer
- **SimHub** for phone and tablet dashes ([how to](docs/FEATURES.md#simhub-phone-and-tablet-dashes))
- A [drive report](docs/FEATURES.md#record-a-drive) that shows what happened before the spin

### Set it up in the game

| The menu | Car setup | Ghost race |
|:---:|:---:|:---:|
| <img alt="The first page of the menu, with the on/off switch on top" src="docs/menu.jpg"> | <img alt="The Car setup page: brakes, handbrake, grip and gear length" src="docs/car-setup-menu.jpg"> | <img alt="The ghost race settings: start, finish line, contact, minimap and distance" src="docs/ghost-race-menu.jpg"> |

- No files to edit. Every setting has a description.
- Share your setup as a short code
- **No wheel?** The DualSense gets trigger effects, gyro steering and manual gears (off by default)
- Optional ABS, traction control, steering help, launch control, cruise control and speed limiter

**[See everything in detail](docs/FEATURES.md)** · [Controls](docs/FEATURES.md#controls) · [Menu map](docs/FEATURES.md#the-menu) · [My MOZA R5 settings](docs/FEATURES.md#my-r5-settings)

## Videos

Real drives with a real wheel, from my channel **[@mrmJin on YouTube](https://www.youtube.com/@mrmJin)**.

| | |
|:---:|:---:|
| <a href="https://youtu.be/ysHIom-j3qY"><img width="100%" alt="Watch: Two-lap race at Gellhorn Raceway" src="https://i.ytimg.com/vi/ysHIom-j3qY/maxresdefault.jpg"></a><br>**[Two-lap race at Gellhorn Raceway](https://youtu.be/ysHIom-j3qY)**<br>4:34 · P3 until 11 seconds before the finish, with [Formula GTA](https://github.com/pancakeofwallst/formulagta) by pancakeofwallst | <a href="https://youtu.be/bZTdpMgnUEU"><img width="100%" alt="Watch: Night touge, 5 tries" src="https://i.ytimg.com/vi/bZTdpMgnUEU/maxresdefault.jpg"></a><br>**[Night touge, 5 tries](https://youtu.be/bZTdpMgnUEU)**<br>3:15 · Uncut. From try 5 my real hands are in the corner |
| <a href="https://youtu.be/kjk8xyQRXvA"><img width="100%" alt="Watch: Night drift" src="https://i.ytimg.com/vi/kjk8xyQRXvA/maxresdefault.jpg"></a><br>**[Night drift](https://youtu.be/kjk8xyQRXvA)**<br>1:42 · Direct drive wheel, with the wheel cam beside the game | <a href="https://youtu.be/OppZ_-Zfwko"><img width="100%" alt="Watch: Full drive in the Elegy" src="https://i.ytimg.com/vi/OppZ_-Zfwko/maxresdefault.jpg"></a><br>**[Full drive in the Elegy](https://youtu.be/OppZ_-Zfwko)**<br>6:37 · Uncut, from getting in the car to the end of the run |
| <a href="https://youtu.be/8sobdpLVmoo"><img width="100%" alt="Watch: Wheel and H-shifter demo" src="https://i.ytimg.com/vi/8sobdpLVmoo/maxresdefault.jpg"></a><br>**[Wheel and H-shifter demo](https://youtu.be/8sobdpLVmoo)**<br>1:01 · 1st to 5th gear on a MOZA R5 | **Shorts**<br>[11 seconds from a podium](https://www.youtube.com/shorts/1aslcvEHdG0)<br>[It took me 5 tries](https://www.youtube.com/shorts/36i4l2CXK_M)<br>[Drifting with a real wheel](https://www.youtube.com/shorts/VTO7Pjyjq8o)<br>[Downshifts in the tunnel](https://www.youtube.com/shorts/hk2CvDYXZok)<br>[Traffic with an H-shifter](https://www.youtube.com/shorts/DWaCv9pQv14)<br><br>**[More on YouTube: @mrmJin](https://www.youtube.com/@mrmJin)** |

## Install

**Windows 10/11 x64** · **GTA VI 1.0.2.1** · **VODKA 0.7.0+**, **Vodka Continued**, **Larp More Better 0.9.1**, **Tequila**, **Darner** or **cnf** ([all runtimes](#other-runtimes)) · **Story mode** ([multiplayer mods](#multiplayer-mods) untested) · Unofficial

1. Close the game. Get [ViceHook 0.29.2 or newer](https://github.com/0x000NULL/vicehook/releases) and put it into your runtime's `mods` folder.
2. Check **SDL3**. The wheel needs it to reach the game.
   - **Larp More Better:** nothing to do, `SDL3.dll` comes with it.
   - **VODKA:** turn on **System → Runtimes → SDL3** in the launcher.
3. Download [WheelBridge-0.9.8-beta.zip](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.8-beta/WheelBridge-0.9.8-beta.zip). Open the ZIP’s outer folder and copy what's inside into `mods`, so that `WheelBridge.asi` sits beside `ViceHook.dll`.
   - **Larp More Better:** `mods` is beside `larp-launcher.exe`.
   - **VODKA:** choose **Mods → Open folder**, then switch `WheelBridge.asi` on in **Mods**.
4. Release your pedals and handbrake, then start the game.

**On cnf** it goes differently: take [cnf-WheelBridge-0.9.8-beta.zip](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.8-beta/cnf-WheelBridge-0.9.8-beta.zip), copy its `bin` folder into your cnf folder, and put `ViceHook.dll` (0.39.0 or newer) into `bin\mods`.

```text
mods/
├── ViceHook.dll
├── WheelBridge.asi
├── WheelBridge.manifest.ini
├── WheelBridge.ini
└── WheelBridge/          menus, skins, sounds, tools (drive report)
```

> [!TIP]
> **Updating?** Back up your Wheel Bridge files outside `mods`. Replace the ASI and the manifest, merge the `WheelBridge` folder and **keep your own INI**.

**To uninstall**, close the game and move the Wheel Bridge files and folder out of `mods`. Leave ViceHook and your other mods in place.

## First drive

1. Turn off the centring spring in your wheel software and set 900° rotation.
2. Park, then **open the menu:** <kbd>&#92;</kbd> on the keyboard, **R1 + D-pad right** on a DualSense, or hold **View + Menu** on Xbox. The setup guide starts the first time.
3. **Calibrate the pedals** under **Setup & tools**.
4. Make a slow turn. If the wheel pulls away from centre, turn on **Invert force direction** under **Wheel & force feedback → Force feedback**.
5. Run **Auto-tune force** and drive for 45 seconds.
6. **For a manual gearbox,** save your game first. Then turn on **Driving → Gearbox & clutch → Manual gearbox** and map your shifter under **Button mapping → Gear buttons**. For the full experience, add **Clutch to shift** and **Engine can stall**.

## Supported hardware

**MOZA, Logitech, Thrustmaster, Fanatec, Simucube, Simagic, Asetek, Cammus, VRS, PXN** and others, with separate USB pedals, shifters and handbrakes. A wheel that isn't on the list still works, starting at a safe 20% strength.

**[Check your wheel](DRIVER-GUIDE.md#supported-hardware)** · [Send a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)

<a id="compatibility"></a>

## Other runtimes

**Confirmed working: VODKA, Vodka Continued, Larp More Better 0.9.1, Tequila, Darner and cnf.**

I'll go through the others one by one. Those for the Xbox Series build 1.0.2.1 should already work if they run **ViceHook** and load **SDL3.dll**, but they're untested so far. Please [send a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml) if you try one.

| Runtime | Status | Mods folder | SDL3 |
|---|---|---|---|
| **VODKA** | Confirmed | **Mods → Open folder** in the launcher | **System → Runtimes → SDL3** in the launcher |
| **Larp More Better (LMB) and larp** | LMB 0.9.1 confirmed, larp untested | `mods` in the main folder (LMB: beside `larp-launcher.exe`), or `%LOCALAPPDATA%\larp\mods` | `SDL3.dll` beside `larp.exe`, or its folder in `LARP_SDL_PATH`. LMB brings it: 0.9 has it in the main folder, older ones in `bin` |
| **Tequila** | Confirmed (1.0.0 and 1.1.0) | `mods` beside `tequila.exe`, not inside the game folder | **Runtimes** in the launcher, with **SDL** as the controller input |
| **Vodka Continued** | Confirmed | `mods` beside `vodka-continued.exe` | `SDL3.dll` beside `vodka-continued.exe` |
| **Darner** | Confirmed | `%DARNER_HOME%\mods`, else `%LOCALAPPDATA%\darner\mods` | As the runtime provides it |
| **cnf** | Confirmed (`ee424ca0e9`) | `bin\mods` beside `cnf.exe`. cnf loads no mods by itself: the cnf zip brings our [small loader](extras/cnf) | Comes with it |
| **Project ReVIve** | Untested | `mods` beside `revive-runtime.exe`, or `%LOCALAPPDATA%\VictoryX\mods` | `SDL3.dll` beside `revive-runtime.exe`, or its folder in `VICTORYX_SDL_PATH` |
| **Kelvaroq** | Untested | `%LOCALAPPDATA%\Kelvaroq\mods`, with ViceHook's Kelvaroq adapter (`ViceHookKelvaroq.dll`) | `SDL3.dll` beside the engine, or its folder in `KELVAROQ_SDL_PATH` |
| **VIctory and its forks** | Untested | The runtime's mods folder, where ViceHook goes | As the runtime provides it |

**On Larp More Better:** its game listens to one controller only, so Wheel Bridge gives your steering and pedals to the car directly there (**Direct input**, on by itself). Restart the game after you update Wheel Bridge or edit its INI: a reload with Insert doesn't pick up the new file.

`WheelBridge.log` names the runtime it found on its `Runtime:` line. If the pedals move in the menu but not in the car, the log says where that runtime expects `SDL3.dll`.

## Multiplayer mods

Wheel Bridge has no multiplayer of its own and sends nothing over the network. It's meant to work inside [VI:MP](https://github.com/VI-MP/VI-MP), FasterMP, AmericasM, ReVIvedMP and 4PlayersCoop, but none of them is tested yet. Many bring an older ViceHook, so some features are off there. `WheelBridge.log` lists which.

**VI:MP server owners:** add this SHA-256 to `vimp_allowed_files` in `server.cfg` (0.9.8 beta):

```text
021e6a822cbbc912dd4194e08c8c670d3939694260d5faebfc78bd6a991bdf44
```

## Troubleshooting

| Problem | Try this first |
|---|---|
| The pedals move in the menu but not in the car | Check **SDL3** for your runtime in the [table](#other-runtimes), then restart the game |
| The wheel pulls away from centre | Turn on **Force feedback → Invert force direction** |
| The force is weak or clipped | Run **Auto-tune force** |
| The centering feels weak whatever I set | Set **Force feedback → Centering sent as** to **Direct force** |
| A shift grinds and stays out | Press the clutch further, or turn off **Clutch to shift** |
| The engine won't start | Press the clutch or go to neutral, then press Engine |
| First person is too bright at speed | Turn on **View → Camera → Use the game's own camera** |
| No fuel, torque or boost | Update ViceHook |

[More problems and fixes](docs/FEATURES.md#troubleshooting) · [Report a bug](https://github.com/maruyamajin/wheel-bridge/issues/new/choose) · [Ask on Discord](https://discord.gg/p3cAEgYJYh)

## Share a drive

**Show me a moment you had to work for.** A hill start in traffic, a missed shift or a drift you barely saved. Fifteen seconds is plenty. If you can, get the wheel and screen in the same shot.

- **[Share a clip or setup](https://github.com/maruyamajin/wheel-bridge/issues/new?template=community_drive.yml)**: link your video or paste your WB1 setup code, with your wheel model.
- **[Report a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)**: even if everything works.

**[Join the Discord](https://discord.gg/p3cAEgYJYh)** for clips (#clips), setup codes (#setups-and-presets) and help (#help). GitHub and Discord are public, so keep personal details out of screenshots and check an INI before you share it.

## Building

Build **0.9.8 beta** from its release tag with Git, CMake and Visual Studio's x64 C++ tools.

```powershell
git clone https://github.com/maruyamajin/wheel-bridge.git
cd wheel-bridge
git switch --detach 0.9.8-beta
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The drive report has its own test: `node tests/js/drive-analysis.test.js`. [Build guide](DRIVER-GUIDE.md#building) · [Contributing](CONTRIBUTING.md) · [Roadmap](DRIVER-GUIDE.md#roadmap)

## Credits and support

**Thank you** to everyone who sent logs from wheels I've never owned, drove test sessions, or spotted things as small as a controller stick drifting enough to steal the steering. You helped me get the little things right.

Wheel Bridge stays **free and open source**. The **softer centre** and the extra hardware recognition come from [trevorkinzer's Linux port](https://github.com/trevorkinzer/wheel-bridge). The cabin wheel's pose hook follows ViceHook's pose code by Ethan Aldrich (MIT). Full credits are in [NOTICE.md](NOTICE.md).

If you enjoy driving with it, you can support me as an independent developer. Every feature stays available to everyone.

[![Buy me a coffee on Ko-fi](docs/buttons/ko-fi.svg)](https://ko-fi.com/mrmjin)

A star, a driving clip or a test report from your wheel helps too.

[GPL-3.0-or-later](LICENSE) · [Third-party credits](NOTICE.md) · [Back to top ↑](#top)
