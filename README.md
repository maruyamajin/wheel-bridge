<a id="top"></a>
<div align="center">

# WHEEL BRIDGE

**Racing wheels, pedals and H-shifters for GTA VI**

<a href="https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.0/WheelBridge-0.9.0-beta.zip"><img alt="Download Wheel Bridge for Windows x64" src="https://img.shields.io/badge/Download_0.9_Beta-Windows_x64-00C7AC?style=for-the-badge&amp;logo=github"></a>
<a href="https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.0"><img alt="0.9 release notes" src="https://img.shields.io/badge/Release_notes-0.9-F64187?style=for-the-badge"></a>
<a href="https://discord.gg/p3cAEgYJYh"><img alt="Join the Wheel Bridge Discord" src="https://img.shields.io/badge/Discord-Join_us-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white"></a>
<a href="#building"><img alt="Build from source with CMake" src="https://img.shields.io/badge/Build-CMake-8255E7?style=for-the-badge&amp;logo=cmake&amp;logoColor=white"></a>

<a href="https://youtu.be/kjk8xyQRXvA"><img width="100%" src="docs/wheel-bridge-drift-loop.gif" alt="Night drift with the game and MOZA R5 wheel cam side by side. Click to watch with game audio."></a>

**[Watch the full drift with sound](https://youtu.be/kjk8xyQRXvA)** · [Uncut H-shifter drive](https://youtu.be/OppZ_-Zfwko) · [Wheel cam](docs/wheel-bridge-drift-phone.mp4)

[![Public version](https://img.shields.io/github/v/release/maruyamajin/wheel-bridge?include_prereleases&label=release&color=00a99d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![Total release downloads](https://img.shields.io/github/downloads/maruyamajin/wheel-bridge/total?color=ec377d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![GitHub stars](https://img.shields.io/github/stars/maruyamajin/wheel-bridge?style=flat&color=ffb428)](https://github.com/maruyamajin/wheel-bridge/stargazers)
[![GPL 3 or later](https://img.shields.io/badge/license-GPL_3.0_or_later-7954cf)](LICENSE)

[Install](#install) · [My R5 settings](#my-r5-settings) · [Share a drive](#share-a-drive) · [Wheel support](#supported-hardware) · [Drift challenge](#drift-challenge) · [Help](#troubleshooting) · [Discord](https://discord.gg/p3cAEgYJYh) · [Support](#support)

</div>

## 1K downloads · Thank you!

I started Wheel Bridge because I wanted to do something ordinary in GTA VI. Wait at a red light, find first gear and ease off the clutch when the light turns green.

Some of you sent logs from wheels I’ve never owned. Trevor drove six test sessions to help track down gearbox delays. Others spotted things as small as a controller stick drifting enough to steal the steering. **Thank you for helping me get the little things right.**

## Wheel Bridge 0.9 beta · Feel the road

**[Download the Windows x64 ZIP](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.0/WheelBridge-0.9.0-beta.zip)** · [Release notes](https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.0) · [First drive](#first-drive)

**Try the same stretch of road twice.** Keep both front tyres on the asphalt on your first pass. On the second, let one run along the shoulder. Wheel Bridge reads suspension travel at each corner and uses it to shape what you feel through the rim.

| On the road | At the wheel |
|---|---|
| 🟢 **One front tyre clips a kerb** | A short tug toward that side. Hit a speed bump straight on for a more even thump. |
| 🟠 **Asphalt gives way to gravel** | The surface effect learns from the bumps under your tyres. Give it a couple of seconds. |
| 🔵 **Rain sets in** | The wet-road effect lightens the steering. Adjust it under **Simulation**. |
| 🟣 **The rear steps out** | Watch the slip angle and catch the slide. The in-car steering wheel follows your rotation. |

The road effects use **Tyre force feedback**. You can dial each effect down to zero. Stick drift no longer takes control from the wheel. Fresh installs start with auto-blip and launch control off.

[Read the changelog](https://github.com/maruyamajin/wheel-bridge/blob/2c3b4c040317587fba299a2aed52e16774cf11d0/CHANGELOG.md) · [Explore the tyre data](docs/research/TYRES.md) · [How suspension works](https://github.com/maruyamajin/wheel-bridge/blob/2c3b4c040317587fba299a2aed52e16774cf11d0/docs/SUSPENSION.md)

## Install

**Windows 10/11 x64** · **GTA VI 1.0.2.1** · **VODKA 0.7.0+** · **Single-player only** · Unofficial

1. Close the game. Install [ViceHook 0.27.1 or newer](https://github.com/0x000NULL/vicehook/releases) and enable **System → Runtimes → SDL3** in the VODKA launcher.
2. Download [WheelBridge-0.9.0-beta.zip](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.0/WheelBridge-0.9.0-beta.zip). Use this package to play. The source archives attached to the tag contain older code.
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
> **Updating?** Back up all Wheel Bridge files outside `mods` first. Replace the ASI, copy the manifest beside it, merge the asset folder and **keep your INI** for bindings and calibration.

**To uninstall**, close the game and move the Wheel Bridge files and folder out of `mods`. Leave ViceHook and other mods in place. Restore your backup together to roll back.

## First drive

Start with low force, 900° rotation and your wheel driver’s centring spring off. Park before opening the menu.

| Keyboard | DualSense | Xbox |
|:---:|:---:|:---:|
| Press <kbd>&#92;</kbd> | Hold the touchpad button | Hold View + Menu |

Open **Setup guide → Pedals**. Release all pedals, press **Right**, then press and release each pedal separately. With two pedals, press **Enter** at the clutch prompt. Check the bars and press **Enter** to save.

Make a slow turn. If the wheel pulls away from centre, stop and check **Force feedback → Invert force direction**. Save your game before trying the manual gearbox.

## My R5 settings

I use a **MOZA R5** with a **VelocityOne Multi-Shift**. Here are the settings people have been asking for. Park, open the menu with <kbd>&#92;</kbd> and select **Futo** under **Driving feel preset** first. Turn on **Show advanced settings** at the bottom of the main menu to see all the sliders.

| Menu | My settings |
|---|---|
| Steering | Wheel rotation **900°**, steering speed **1.45×**, center dead zone **0%**, small-turn boost **26%** |
| Steering at speed | High-speed steering boost **200%**, boost complete at **80 km/h** |
| Force feedback | Centering **55%**, damper **40%**, lighter when sliding **70%**, road texture **45%** |
| Simulation | Steering rack friction **30%**, steering rack weight **20%**, braking weight **50%**, tyre scrub **40%** |
| Suspension | Kerb kicks **50%**, front thump **50%**, rear vibration **40%**, surface feel **50%** |
| Speedometer | **km/h**, size **24%**, horizontal position **79%**, vertical position **84%**, shift light **92%** |

These are my in-game values. Keep your own pedal calibration, bindings and force direction. Start with low force and try the steering at low speed before adding the high-speed boost. If the car feels twitchy, reduce that boost first.

## Supported hardware

Community reports cover Thrustmaster, Logitech and other devices. Check your exact model for known issues, especially the G923 cutouts and VelocityOne Race detection.

**[Check your wheel and shifter](DRIVER-GUIDE.md#supported-hardware)** · [Send a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)

## Drift challenge

**Can you hold a slide for eight seconds?** Select **Futo**, then enable **Telemetry on** and **Drift meter** under **Telemetry**. Drive forward at 20 km/h or more, keep the slip angle between 10° and 90° and watch the multiplier climb to **×5**.

| [Choose a driving preset](DRIVER-GUIDE.md#find-your-driving-feel) | [Set up your HUD](DRIVER-GUIDE.md#speedometer-hud) |
|:---:|:---:|
| <img src="docs/menu-preview-neon.png" width="415" alt="Wheel Bridge settings in the Neon theme"> | <img src="docs/speedometer-preview.png" width="415" alt="Custom speedometer and RPM display"> |

[Challenge rules](DRIVER-GUIDE.md#drift-challenge) · [Manual gearbox](DRIVER-GUIDE.md#manual-gearbox-optional) · [Force feedback](DRIVER-GUIDE.md#force-feedback) · [Telemetry](DRIVER-GUIDE.md#telemetry)

## Share a drive

**Show me what you drive.** A clean parking job, a missed shift or a drift you barely saved all count. A 15-second phone clip is plenty. If you can, get the wheel and screen in the same shot.

- **[Share a clip or setup](https://github.com/maruyamajin/wheel-bridge/issues/new?template=community_drive.yml)** · Link your video or post the few settings that made the biggest difference. Include your wheel model so another driver can try them.
- **[Report a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)** · Even if everything works, tell me. Try a slow turn, brake, open the map and go back to driving. Did the steering come straight back?

**[Join the Wheel Bridge Discord](https://discord.gg/p3cAEgYJYh)** for clips, setups and quick help. Post clips in #clips, share settings in #setups-and-presets, and ask in #help. GitHub posts and Discord are both public, so keep personal details out of screenshots and check an INI before you share it.

## Troubleshooting

| Problem | First check |
|---|---|
| Pedal bars move but the car stays still | Install SDL3 in VODKA and restart the game. |
| Game stopped launching with ViceHook 0.25.0 | [Update ViceHook](https://github.com/0x000NULL/vicehook/releases/tag/v0.27.1) before changing wheel settings. |
| Steering pulls away from centre | Stop and check **Force feedback → Invert force direction**. |

[Full driver guide](DRIVER-GUIDE.md) · [Settings reference](DRIVER-GUIDE.md#settings-reference) · [Troubleshooting](DRIVER-GUIDE.md#troubleshooting) · [Report a bug](https://github.com/maruyamajin/wheel-bridge/issues/new/choose) · [Ask on Discord](https://discord.gg/p3cAEgYJYh)

## Building

For **0.9 beta**, use the [source used for the published ZIP](https://github.com/maruyamajin/wheel-bridge/tree/2c3b4c040317587fba299a2aed52e16774cf11d0). The current release tag points to older source. Run these commands with Git, CMake and Visual Studio’s x64 C++ tools.

```powershell
git clone https://github.com/maruyamajin/wheel-bridge.git
cd wheel-bridge
git switch --detach 2c3b4c040317587fba299a2aed52e16774cf11d0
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
