<a id="top"></a>
<div align="center">

# WHEEL BRIDGE

**A realistic driving overhaul for GTA VI**

Racing wheels, pedals and shifters, and the car behaviour that makes them matter:<br>
a clutch you have to use, an engine that stalls, hills that roll you back, tyres you feel through the rim and a cockpit you can sit in.

<a href="https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.2-beta/WheelBridge-0.9.2-beta.zip"><img alt="Download Wheel Bridge for Windows x64" src="https://img.shields.io/badge/Download_0.9.2_Beta-Windows_x64-00C7AC?style=for-the-badge&amp;logo=github"></a>
<a href="https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.2-beta"><img alt="0.9.2 release notes" src="https://img.shields.io/badge/Release_notes-0.9.2-F64187?style=for-the-badge"></a>
<a href="https://discord.gg/p3cAEgYJYh"><img alt="Join the Wheel Bridge Discord" src="https://img.shields.io/badge/Discord-Join_us-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white"></a>
<a href="#building"><img alt="Build from source with CMake" src="https://img.shields.io/badge/Build-CMake-8255E7?style=for-the-badge&amp;logo=cmake&amp;logoColor=white"></a>

<a href="https://youtu.be/kjk8xyQRXvA"><img width="100%" src="docs/wheel-bridge-drift-loop.gif" alt="Night drift with the game and MOZA R5 wheel cam side by side. Click to watch with game audio."></a>

**[Watch the full drift with sound](https://youtu.be/kjk8xyQRXvA)** · [Uncut H-shifter drive](https://youtu.be/OppZ_-Zfwko) · [Wheel cam](docs/wheel-bridge-drift-phone.mp4)

[![Public version](https://img.shields.io/github/v/release/maruyamajin/wheel-bridge?include_prereleases&label=release&color=00a99d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![Total release downloads](https://img.shields.io/github/downloads/maruyamajin/wheel-bridge/total?color=ec377d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![GitHub stars](https://img.shields.io/github/stars/maruyamajin/wheel-bridge?style=flat&color=ffb428)](https://github.com/maruyamajin/wheel-bridge/stargazers)
[![GPL 3 or later](https://img.shields.io/badge/license-GPL_3.0_or_later-7954cf)](LICENSE)

[What it changes](#what-changes-in-the-car) · [Install](#install) · [What's new](#wheel-bridge-092-beta--the-cockpit) · [My R5 settings](#my-r5-settings) · [Share a drive](#share-a-drive) · [Wheel support](#supported-hardware) · [Help](#troubleshooting) · [Discord](https://discord.gg/p3cAEgYJYh) · [Support](#support)

</div>

## Why

I started Wheel Bridge because I wanted to do something ordinary in GTA VI. Wait at a red light, find first gear and ease off the clutch when the light turns green.

A wheel alone doesn't get you there. GTA's cars shift for you, never stall, stop dead on hills and tell your hands nothing about the road. So Wheel Bridge grew from a wheel driver into an overhaul of how the car behaves, and every part of it applies everywhere: city traffic, a mountain road, a car park drift. There are no drift zones, no gates and no separate "drift physics". It's one car, driven properly, on any road.

**Thank you** to everyone who sent logs from wheels I've never owned, drove test sessions, or spotted things as small as a controller stick drifting enough to steal the steering. You've helped me get the little things right.

## What changes in the car

| | What you get | Where |
|---|---|---|
| ⚙️ **Engine and clutch** | A clutch pedal with a bite point and travel. Dump it and the car lurches; slip it and it pulls away smoothly. Let the revs drop in gear and it stalls; restart with the clutch in or in neutral. Engine braking and clutch inertia. | Driving › Gearbox & clutch, Stalls & hill starts |
| 🕹️ **Gearbox** | A real manual: H-pattern gates, a sequential lever and paddles together, downshifts that would over-rev refused, clutch needed for every shift (or it grinds), reverse only when stopped. Remembered per car model. Automatic still works. | Driving › Gearbox & clutch |
| ⛰️ **Hills and weight** | Stop on a slope with the clutch in and the car rolls back. Pull away in a tall gear and it labours. Idle creep in 1st and reverse. Steering weight follows the car's mass and weight transfer. | Driving › Stalls & hill starts |
| 🛞 **Tyres and road** | Force feedback built from the game's own tyre forces: the rim goes light at the grip limit, pulls into counter-steer in a slide, kicks over kerbs, thumps on landings, chatters on cobbles, floats on wet roads. | Wheel & force feedback |
| 🎯 **Steering** | 1:1 rotation with real steering lock per car, rack friction and weight, softer-around-centre ratios, speed-sensitive steering. The in-car wheel turns exactly as far as yours. | Wheel & force feedback › Steering |
| 🎥 **Cockpit** | A first-person camera from the driver's eyes in any car, a head that looks into corners and slides and comes back to the road, opentrack head tracking, a gear stick that follows your gear. | View › Camera, Cabin |
| 🛟 **Assists, optional** | Auto-blip, ignition cut, launch control, counter-steer help, cruise and a speed limiter. All off unless you want them, and none of them ever drives for you. | Driving › Assists |
| 📊 **See what happened** | Telemetry (pedals, G-meter, tyres, drift analysis, a car radar) and **Record drive**: a report of every slide, tyre recovery, steering delay and force-feedback response from one drive. | HUD, Setup & tools › Record drive |

Everything is a setting. Each page has a short description of every slider, and realistic defaults you can soften.

## Wheel Bridge 0.9.2 beta · The cockpit

**[Download the Windows x64 ZIP](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.2-beta/WheelBridge-0.9.2-beta.zip)** · [Release notes](https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.2-beta) · [Changelog](CHANGELOG.md)

**Sit in the car and drive it.** First person no longer flickers at the roadside, the head looks into corners and slides and comes back to the road, and it works in any car.

| What | How |
|---|---|
| 🎥 **First person** | Head swing glides between two cameras (no flicker). Head turn limit, return speed and field of view in **View > Camera**. |
| 🎮 **Map anything, anywhere** | Every gear, car, camera, cruise and limiter function takes a wheel button, a second button, a key and a controller combo. **Button mapping** folder. |
| 🕹️ **One shifter, two modes** | H gates, the sequential lever and wheel paddles all work together; gate to gate without a stop in neutral. |
| 🦶 **Clutch matters** | With **Engine can stall** on: no clutch, no shift (it grinds). A rough release lurches the car. |
| 📊 **Record a drive** | **Setup & tools > Record drive**, then open `WheelBridge\tools\drive-report.html`: slides, tyre recovery, steering response and force feedback, explained. |
| 📡 **Car radar** | A spotter in the telemetry: cars beside you light up the side they're on. |

The menu is simpler: six folders, a description under every setting, and a **Button test** page that shows each device's axes and buttons. The HUD editor moves every telemetry block on its own.

[Read the full changelog](CHANGELOG.md) · [Drive recording and analysis](docs/drive-analysis.md)

## Install

**Windows 10/11 x64** · **GTA VI 1.0.2.1** · **VODKA 0.7.0+** ([other runtimes](#other-runtimes)) · **Story mode** ([multiplayer mods](#multiplayer-mods) untested) · Unofficial

1. Close the game. Install [ViceHook 0.27.1 or newer](https://github.com/0x000NULL/vicehook/releases) and enable **System → Runtimes → SDL3** in the VODKA launcher.
2. Download [WheelBridge-0.9.2-beta.zip](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.2-beta/WheelBridge-0.9.2-beta.zip). Use this package to play.
3. Choose **Mods → Open folder**. Extract the package and place the files below beside `ViceHook.dll`.
4. Enable `WheelBridge.asi` in **Mods**, release your pedals and handbrake, then start the game.

```text
mods/
├── ViceHook.dll
├── WheelBridge.asi
├── WheelBridge.manifest.ini
├── WheelBridge.ini
└── WheelBridge/
```

> [!TIP]
> **Updating?** Back up all Wheel Bridge files outside `mods` first. Replace the ASI, copy the manifest beside it, merge the asset folder and **keep your INI** for bindings and calibration. New settings start at their defaults.

### Other runtimes

VODKA is where Wheel Bridge is tested. Other runtimes for the Xbox Series build 1.0.2.1 should work when they run **ViceHook** and load **SDL3.dll**, because that's all Wheel Bridge needs from them. They're untested so far, so please [send a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml) if you try one. Put the same files beside `ViceHook.dll` in the runtime's mods folder.

| Runtime | Mods folder | SDL3 |
|---|---|---|
| **larp, larp-more-better and other larp forks** | `mods` beside `larp.exe`, or `%LOCALAPPDATA%\larp\mods` | `SDL3.dll` beside `larp.exe`, or its folder in `LARP_SDL_PATH` |
| **Project ReVIve** | `mods` beside `revive-runtime.exe`, or `%LOCALAPPDATA%\VictoryX\mods` | `SDL3.dll` beside `revive-runtime.exe`, or its folder in `VICTORYX_SDL_PATH` |
| **Kelvaroq** | `%LOCALAPPDATA%\Kelvaroq\mods`, with ViceHook's Kelvaroq adapter (`ViceHookKelvaroq.dll`) added on Kelvaroq's Mods page | `SDL3.dll` beside the engine, or its folder in `KELVAROQ_SDL_PATH` |
| **VIctory and its forks** (such as VIctory Bogdy) | The runtime's mods folder, where ViceHook goes | As the runtime provides it |

`WheelBridge.log` names the runtime it found on its `Runtime:` line. If the pedals move in the menu but not the car, the log says where that runtime expects `SDL3.dll`.

### Multiplayer mods

Wheel Bridge has no multiplayer of its own and sends nothing over the network. It's meant to work inside multiplayer and co-op mods such as [VI:MP](https://github.com/VI-MP/VI-MP), FasterMP, AmericasM, ReVIvedMP and 4PlayersCoop, driving your own car with the wheel, pedals, gearbox and force feedback as usual. None of them is tested yet, so a [wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml) from a multiplayer session is very welcome.

- **Expect some features to be missing.** Many multiplayer mods bring their own ViceHook, and often an older version than Wheel Bridge is built for. VI:MP does: there, the mouse in the menu and HUD editor, the 1:1 steering wheel in the car, cabin sounds and the car-weight reading are all off. Driving, force feedback and the manual gearbox don't need those. From the next version, `WheelBridge.log` lists exactly what's off.
- **Leave Wheel Bridge in `mods`.** A mod that swaps in its own `ViceHook.dll` while you play should put yours back afterwards.
- **VI:MP server owners:** VI:MP servers check the files in each player's `mods` folder. To let Wheel Bridge in, add its file name, or better its SHA-256, to `vimp_allowed_files` in `server.cfg`. For 0.9.2 beta's `WheelBridge.asi` that's `68cafddabb0ba46fa19bf6f2ce233ca8feb2ced0c9825a00266c9df364a4069f`.

**To uninstall**, close the game and move the Wheel Bridge files and folder out of `mods`. Leave ViceHook and other mods in place. Restore your backup together to roll back.

## First drive

Start with low force, 900° rotation and your wheel driver’s centring spring off. Park before opening the menu.

| Keyboard | DualSense | Xbox |
|:---:|:---:|:---:|
| Press <kbd>&#92;</kbd> | Press R1 + D-pad right | Hold View + Menu |

Open **Setup & tools → Calibrate pedals**. Release all pedals, press **Right**, then press and release each pedal separately. With two pedals, press **Enter** at the clutch prompt. Check the bars and press **Enter** to save.

Make a slow turn. If the wheel pulls away from centre, stop and check **Force feedback → Invert force direction**. Then try **Auto-tune force** on a normal drive.

For the full experience, turn on **Driving › Gearbox & clutch › Manual gearbox** and **Driving › Stalls & hill starts › Engine can stall**, map your shifter under **Button mapping › Gear buttons**, and drive into town. Save your game before trying the manual gearbox.

## My R5 settings

I use a **MOZA R5** with a **VelocityOne Multi-Shift**. Here are the settings people have been asking for. Park, open the menu with <kbd>&#92;</kbd> and select **Futo** under **Driving feel preset** first. Turn on **Show advanced settings** in **Setup & tools** to see all the sliders.

| Menu | My settings |
|---|---|
| Steering | Wheel rotation **900°**, steering speed **1.45×**, center dead zone **0%**, small-turn boost **26%** |
| Steering at speed | High-speed steering boost **200%**, boost complete at **80 km/h** |
| Force feedback | Centering **55%**, damper **40%**, lighter when sliding **70%**, road texture **45%**, crash jolt **60%** |
| Simulation | Steering rack friction **30%**, steering rack weight **20%**, braking weight **50%**, tyre scrub **40%** |
| Suspension (Simulation) | Kerb kicks **50%**, front thump **50%**, rear vibration **40%**, surface feel **50%** |
| Stalls & hill starts | Engine can stall **on**, hill load **100%**, roll back on hills **on**, creep **off** |
| Speedometer | **km/h**, size **24%**, horizontal position **79%**, vertical position **84%**, shift light **92%** |

These are my in-game values. Keep your own pedal calibration, bindings and force direction. Start with low force and try the steering at low speed before adding the high-speed boost. If the car feels twitchy, reduce that boost first. Got your own? Share it with **Copy setup code**.

## Supported hardware

Community reports cover MOZA, Logitech, Thrustmaster and other devices. Check your exact model for known issues. The Turtle Beach VelocityOne Race wheelbase still needs a confirmation.

**[Check your wheel and shifter](DRIVER-GUIDE.md#supported-hardware)** · [Send a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)

## Drift challenge

**Can you hold a slide for eight seconds?** Select **Futo** and drive. The drift meter is on by default in **HUD › Telemetry**. Drive forward at 20 km/h or more, keep the slip angle between 10° and 90° and watch the multiplier climb to **×5**. A spin or a crash loses the run; only clean slides set your personal record, kept per car. Prefer evidence to points? Set **Drift meter style** to **Analysis**.

| [Choose a driving preset](DRIVER-GUIDE.md#find-your-driving-feel) | [Set up your HUD](DRIVER-GUIDE.md#speedometer-hud) |
|:---:|:---:|
| <img src="docs/menu-preview-neon.png" width="415" alt="Wheel Bridge settings in the Neon theme"> | <img src="docs/speedometer-preview.png" width="415" alt="Custom speedometer and RPM display"> |

[Challenge rules](DRIVER-GUIDE.md#drift-challenge) · [Manual gearbox](DRIVER-GUIDE.md#manual-gearbox-optional) · [Force feedback](DRIVER-GUIDE.md#force-feedback) · [Telemetry](DRIVER-GUIDE.md#telemetry)

## Share a drive

**Show me what you drive.** A clean hill start, a missed shift or a drift you barely saved all count. A 15-second phone clip is plenty. If you can, get the wheel and screen in the same shot.

- **[Share a clip or setup](https://github.com/maruyamajin/wheel-bridge/issues/new?template=community_drive.yml)** · Link your video or paste your WB1 setup code. Include your wheel model so another driver can try it.
- **[Report a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)** · Even if everything works, tell me. Try a slow turn, brake, open the map and go back to driving. Did the steering come straight back?

**[Join the Wheel Bridge Discord](https://discord.gg/p3cAEgYJYh)** for clips, setups and quick help. Post clips in #clips, share setup codes in #setups-and-presets, and ask in #help. GitHub posts and Discord are both public, so keep personal details out of screenshots and check an INI before you share it.

## Troubleshooting

| Problem | First check |
|---|---|
| Pedal bars move but the car stays still | Install SDL3 in VODKA and restart the game. |
| Game stopped launching with ViceHook 0.25.0 | [Update ViceHook](https://github.com/0x000NULL/vicehook/releases/tag/v0.27.1) before changing wheel settings. |
| Steering pulls away from centre | Stop and check **Force feedback → Invert force direction**. |
| **CLUTCH IN TO START** | The car is in gear. Press the clutch or shift to neutral, then press Engine. |
| The car rolls back on a hill | That's **Roll back on hills**. Hold the brake until the clutch bites, or turn it off under **Driving › Stalls & hill starts**. |
| A shift grinds and stays out | **Clutch to shift** is on: press the clutch past the bite point to shift, or turn it off under **Driving › Gearbox & clutch**. |
| Forces feel clipped or weak | Run **Auto-tune force (drive 45 s)** under **Force feedback**. |

[Full driver guide](DRIVER-GUIDE.md) · [Settings reference](DRIVER-GUIDE.md#settings-reference) · [Troubleshooting](DRIVER-GUIDE.md#troubleshooting) · [Report a bug](https://github.com/maruyamajin/wheel-bridge/issues/new/choose) · [Ask on Discord](https://discord.gg/p3cAEgYJYh)

## Building

Build **0.9.2 beta** from its release tag. Run these commands with Git, CMake and Visual Studio’s x64 C++ tools.

```powershell
git clone https://github.com/maruyamajin/wheel-bridge.git
cd wheel-bridge
git switch --detach 0.9.2-beta
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

[Build guide and tests](DRIVER-GUIDE.md#building) · [Contributing](CONTRIBUTING.md) · [Roadmap](DRIVER-GUIDE.md#roadmap) · [Community credits](DRIVER-GUIDE.md#community-credits)

## Support

Wheel Bridge stays **free and open source**. If you enjoy driving with it, you can support me as an independent developer. Every feature and update is available to everyone.

[![Buy me a coffee on Ko-fi](https://img.shields.io/badge/Ko--fi-Buy_me_a_coffee-E63779?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/mrmjin)

A star, a driving clip or a test report from your wheel helps too. Come say hi on [Discord](https://discord.gg/p3cAEgYJYh).

[GPL-3.0-or-later](LICENSE) · [Third-party credits](NOTICE.md) · [Back to top ↑](#top)
