<a id="top"></a>
<div align="center">

# WHEEL BRIDGE

**Racing wheels, pedals and H-shifters for GTA VI**

<a href="https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.1-beta/WheelBridge-0.9.1-beta.zip"><img alt="Download Wheel Bridge for Windows x64" src="https://img.shields.io/badge/Download_0.9.1_Beta-Windows_x64-00C7AC?style=for-the-badge&amp;logo=github"></a>
<a href="https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.1-beta"><img alt="0.9.1 release notes" src="https://img.shields.io/badge/Release_notes-0.9.1-F64187?style=for-the-badge"></a>
<a href="https://discord.gg/p3cAEgYJYh"><img alt="Join the Wheel Bridge Discord" src="https://img.shields.io/badge/Discord-Join_us-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white"></a>
<a href="#building"><img alt="Build from source with CMake" src="https://img.shields.io/badge/Build-CMake-8255E7?style=for-the-badge&amp;logo=cmake&amp;logoColor=white"></a>

<a href="https://youtu.be/kjk8xyQRXvA"><img width="100%" src="docs/wheel-bridge-drift-loop.gif" alt="Night drift with the game and MOZA R5 wheel cam side by side. Click to watch with game audio."></a>

**[Watch the full drift with sound](https://youtu.be/kjk8xyQRXvA)** · [Uncut H-shifter drive](https://youtu.be/OppZ_-Zfwko) · [Wheel cam](docs/wheel-bridge-drift-phone.mp4)

[![Public version](https://img.shields.io/github/v/release/maruyamajin/wheel-bridge?include_prereleases&label=release&color=00a99d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![Total release downloads](https://img.shields.io/github/downloads/maruyamajin/wheel-bridge/total?color=ec377d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![GitHub stars](https://img.shields.io/github/stars/maruyamajin/wheel-bridge?style=flat&color=ffb428)](https://github.com/maruyamajin/wheel-bridge/stargazers)
[![GPL 3 or later](https://img.shields.io/badge/license-GPL_3.0_or_later-7954cf)](LICENSE)

[Install](#install) · [What's new](#wheel-bridge-091-beta--hill-starts) · [My R5 settings](#my-r5-settings) · [Share a drive](#share-a-drive) · [Wheel support](#supported-hardware) · [Help](#troubleshooting) · [Discord](https://discord.gg/p3cAEgYJYh) · [Support](#support)

</div>

## 1K downloads · Thank you!

I started Wheel Bridge because I wanted to do something ordinary in GTA VI. Wait at a red light, find first gear and ease off the clutch when the light turns green.

Some of you sent logs from wheels I’ve never owned. Trevor drove six test sessions to help track down gearbox delays. Others spotted things as small as a controller stick drifting enough to steal the steering. **Thank you for helping me get the little things right.**

## Wheel Bridge 0.9.1 beta · Hill starts

**[Download the Windows x64 ZIP](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.1-beta/WheelBridge-0.9.1-beta.zip)** · [Release notes](https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.1-beta) · [Changelog](CHANGELOG.md)

**Stop on a hill in a manual car.** Press the clutch, lift off the brake and the car starts to roll back. Find the bite point with a little throttle and it holds. Drop the clutch in 2nd and it stalls. That's the ordinary driving 0.9.1 is about.

| On the hill | At the wheel |
|---|---|
| 🟢 **Clutch in, foot off the brake** | The car rolls back down the slope. Stalled in gear with the clutch up, it holds. |
| 🟠 **Pulling away in a taller gear** | The engine labours. 1st pulls, 2nd needs revs and a slipping clutch, 3rd stalls. |
| 🔵 **Revving with the clutch up** | It can't save you. A stopped car in gear can't rev, so dumping the clutch stalls. |
| 🟣 **Restarting after a stall** | Clutch in, or neutral, before the engine will turn over, like most manual cars. |

All of it lives on the new **Stalls & hill starts** page: **Engine can stall**, **Hill load**, **Roll back on hills** and idle creep. Stalling stays off until you turn it on. Roll back works with the manual gearbox, and braking while rolling backward now brakes instead of revving the engine.

### Easier setup

- **Auto-tune force.** In **Force feedback**, select **Auto-tune force (drive 45 s)** and drive normally. It sets **Force level** so the strongest forces stay just below clipping, and adjusts **Overall strength** so the wheel feels as strong as before.
- **Settings for your wheel type.** **Wheel type** detects gear, belt or direct drive from your wheel's name. **Use settings for this wheel type** sets minimum force, damper, spring stiffness and soft clipping to suit it. **Minimum force** lifts small forces past the dead band of gear-driven wheels such as the G29, G923 and T150.
- **Map gears with the shifter.** In **Shifter**, select **Map gears with the shifter**, then put the stick in each gear as the menu asks.
- **Share your setup as a code.** **Copy setup code** in the main menu puts your steering, feedback, simulation and HUD tuning on the clipboard as a WB1 code. Bindings, strength and calibration stay yours. Someone else parks, copies the code, then uses **Read setup code** and **Apply setup code**. **Undo changes** brings their own settings back.

### HUD and cars

- **Move the HUD with the mouse.** Park, open the menu and press <kbd>H</kbd> (or click **EDIT HUD**) to drag the speedometer and telemetry. <kbd>Enter</kbd> saves, <kbd>Esc</kbd> cancels. Needs ViceHook's mouse support.
- **Live preview** under **Speedometer** shows sample speed, gear and revs while you're parked on that page. **Auto brightness** dims the HUD in dark scenes and is off by default.
- **This car gearbox** (Gearbox & clutch) remembers Manual or Automatic for each car model.
- **Drift catches on road cars.** When the rim spins back fast during a slide, the pull eases just before the wheels line up with the car, so it doesn't overshoot. **Drift mode** is now **Steering assist**: Custom, Off, Street or Training.

0.9's road feel is all still here: kerb kicks, surface feel, wet roads and the crash jolt. [Read the full changelog](CHANGELOG.md) · [Explore the tyre data](docs/research/TYRES.md) · [How suspension works](docs/SUSPENSION.md)

## Install

**Windows 10/11 x64** · **GTA VI 1.0.2.1** · **VODKA 0.7.0+** ([other runtimes](#other-runtimes)) · **Story mode** ([multiplayer mods](#multiplayer-mods) untested) · Unofficial

1. Close the game. Install [ViceHook 0.27.1 or newer](https://github.com/0x000NULL/vicehook/releases) and enable **System → Runtimes → SDL3** in the VODKA launcher.
2. Download [WheelBridge-0.9.1-beta.zip](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.1-beta/WheelBridge-0.9.1-beta.zip). Use this package to play.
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
> **Updating?** Back up all Wheel Bridge files outside `mods` first. Replace the ASI, copy the manifest beside it, merge the asset folder and **keep your INI** for bindings and calibration. New settings start at their defaults, so **Roll back on hills** is on for you too. Turn it off under **Stalls & hill starts** if you prefer.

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
- **VI:MP server owners:** VI:MP servers check the files in each player's `mods` folder. To let Wheel Bridge in, add its file name, or better its SHA-256, to `vimp_allowed_files` in `server.cfg`. For 0.9.1 beta's `WheelBridge.asi` that's `051990860482a915ed6d061b45ea1a37d5c8300447b1db9e439a4f9418a7b01b`.

**To uninstall**, close the game and move the Wheel Bridge files and folder out of `mods`. Leave ViceHook and other mods in place. Restore your backup together to roll back.

## First drive

Start with low force, 900° rotation and your wheel driver’s centring spring off. Park before opening the menu.

| Keyboard | DualSense | Xbox |
|:---:|:---:|:---:|
| Press <kbd>&#92;</kbd> | Hold the touchpad button | Hold View + Menu |

Open **Setup guide → Pedals**. Release all pedals, press **Right**, then press and release each pedal separately. With two pedals, press **Enter** at the clutch prompt. Check the bars and press **Enter** to save.

Make a slow turn. If the wheel pulls away from centre, stop and check **Force feedback → Invert force direction**. Then try **Auto-tune force** on a normal drive. Save your game before trying the manual gearbox.

## My R5 settings

I use a **MOZA R5** with a **VelocityOne Multi-Shift**. Here are the settings people have been asking for. Park, open the menu with <kbd>&#92;</kbd> and select **Futo** under **Driving feel preset** first. Turn on **Show advanced settings** at the bottom of the main menu to see all the sliders.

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

**Can you hold a slide for eight seconds?** Select **Futo**, then enable **Telemetry on** and **Drift meter** under **Telemetry**. Drive forward at 20 km/h or more, keep the slip angle between 10° and 90° and watch the multiplier climb to **×5**.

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
| The car rolls back on a hill | That's **Roll back on hills**. Hold the brake until the clutch bites, or turn it off under **Stalls & hill starts**. |
| Forces feel clipped or weak | Run **Auto-tune force (drive 45 s)** under **Force feedback**. |

[Full driver guide](DRIVER-GUIDE.md) · [Settings reference](DRIVER-GUIDE.md#settings-reference) · [Troubleshooting](DRIVER-GUIDE.md#troubleshooting) · [Report a bug](https://github.com/maruyamajin/wheel-bridge/issues/new/choose) · [Ask on Discord](https://discord.gg/p3cAEgYJYh)

## Building

Build **0.9.1 beta** from its release tag. Run these commands with Git, CMake and Visual Studio’s x64 C++ tools.

```powershell
git clone https://github.com/maruyamajin/wheel-bridge.git
cd wheel-bridge
git switch --detach 0.9.1-beta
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
