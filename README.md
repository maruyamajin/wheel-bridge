<a id="top"></a>
<div align="center">

# Wheel Bridge

**Steering wheels, pedals and manual gearboxes for GTA VI**

Feel the clutch bite on a hill. Catch the rear as it steps out.<br>
Open the drive report and see what happened in the second before the spin.

<a href="https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.7-beta/WheelBridge-0.9.7-beta.zip"><img alt="Download Wheel Bridge for Windows x64" src="docs/buttons/download.svg"></a>
<a href="https://github.com/maruyamajin/wheel-bridge/releases/tag/0.9.7-beta"><img alt="0.9.7 release notes" src="docs/buttons/release-notes.svg"></a>
<a href="https://discord.gg/p3cAEgYJYh"><img alt="Join the Wheel Bridge Discord" src="docs/buttons/discord.svg"></a>
<a href="#building"><img alt="Build from source with CMake" src="docs/buttons/build.svg"></a>

<a href="https://youtu.be/kjk8xyQRXvA"><img width="100%" src="docs/wheel-bridge-drift-loop.gif" alt="Night drift with the game and MOZA R5 wheel cam side by side. Click to watch with game audio."></a>

**[Watch the full drift with sound](https://youtu.be/kjk8xyQRXvA)** · [Uncut H-shifter drive](https://youtu.be/OppZ_-Zfwko) · [Wheel cam](docs/wheel-bridge-drift-phone.mp4)

[![Public version](https://img.shields.io/github/v/release/maruyamajin/wheel-bridge?include_prereleases&label=release&color=00a99d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![Total release downloads](https://img.shields.io/github/downloads/maruyamajin/wheel-bridge/total?color=ec377d)](https://github.com/maruyamajin/wheel-bridge/releases)
[![GitHub stars](https://img.shields.io/github/stars/maruyamajin/wheel-bridge?style=flat&color=ffb428)](https://github.com/maruyamajin/wheel-bridge/stargazers)
<a href="LICENSE"><img height="20" alt="GPL 3 or later" src="docs/buttons/license.svg"></a>

[Install](#install) · [Check your wheel](#supported-hardware) · [First drive](#first-drive) · [My MOZA R5 settings](#my-r5-settings) · [Get help](#troubleshooting)

</div>

## 0.9.7 beta · Wheel fixes and car setup

Force feedback stays on after full lock. A smashed car no longer turns your wheel by itself. The Futo stays in one piece. And if you like to tinker, you can now change how your own car drives.

| What's better | |
|---|---|
| **Force feedback stays on.** Holding the wheel at full lock could switch the centering off until you restarted the game. | Fixed |
| **A parked car leaves your wheel alone.** With a burst tyre or a bent corner it turned itself to full lock. | Fixed |
| **The Futo, and other cars like it.** The car came apart, and the seat and hands were in the wrong place. | Fixed |
| **Car setup.** Brakes, handbrake, grip and the length of every gear, kept for each car. It's a test, and off by default. | **Driving → Car setup** |
| **Cars without fixed gears** drive as automatics by themselves. | On by itself |
| **One switch turns the whole mod off,** and replays still work. | Top of the menu |
| **The right button names.** The menu shows keyboard, PlayStation or Xbox buttons, whichever you pressed last. | On by itself |

<div align="center">
<img width="440" src="docs/car-setup-menu.jpg" alt="The Car setup page: brakes, handbrake, grip and gear length for the car you're in">
</div>

### Watch your last drive again

<div align="center">
<img width="400" src="docs/replay.gif" alt="A replay in GTA VI: a car drifts down a mountain road, filmed from beside the road, from close up and from a drone, with the replay tools along the bottom.">

*My last drive, played back in the game. Wheel Bridge picks the cameras. Filmed off my monitor.*
</div>

Your car drives the same line again on the real road, with the traffic that was around you, and TV cameras film it. Pause it, slow it down, find the best drift, race your last run as a ghost, and save what you like. Open the gallery with **R1 + D-pad down** on a DualSense or **Shift + the menu key** on the keyboard.

![The replay gallery: saved drives as maps of the road, with details and actions on the right](docs/replay-gallery.jpg)

*The replay gallery, shown with sample drives. After you've watched a drive, it gets a photo.*

[Full changelog](CHANGELOG.md) · [How replays work](DRIVER-GUIDE.md#replay-and-tv-cameras) · [Controls](#controls) · [Menu map](#the-menu) · [HUD and telemetry](#hud-and-telemetry)

## Install

**Windows 10/11 x64** · **GTA VI 1.0.2.1** · **Larp More Better 0.9.1** or **VODKA 0.7.0+** ([other runtimes](#other-runtimes)) · **Story mode** ([multiplayer mods](#multiplayer-mods) untested) · Unofficial

1. Close the game. Get [ViceHook 0.29.2 or newer](https://github.com/0x000NULL/vicehook/releases) and put it into your runtime's `mods` folder.
2. Check **SDL3**. The wheel needs it to reach the game.
   - **Larp More Better:** nothing to do, `SDL3.dll` comes with it.
   - **VODKA:** turn on **System → Runtimes → SDL3** in the launcher.
3. Download [WheelBridge-0.9.7-beta.zip](https://github.com/maruyamajin/wheel-bridge/releases/download/0.9.7-beta/WheelBridge-0.9.7-beta.zip). Open the ZIP’s outer folder and copy what's inside into `mods`, so that `WheelBridge.asi` sits beside `ViceHook.dll`.
   - **Larp More Better:** `mods` is beside `larp-launcher.exe`.
   - **VODKA:** choose **Mods → Open folder**, then switch `WheelBridge.asi` on in **Mods**.
4. Release your pedals and handbrake, then start the game.

```text
mods/
├── ViceHook.dll
├── WheelBridge.asi
├── WheelBridge.manifest.ini
├── WheelBridge.ini
└── WheelBridge/          menus, skins, sounds, tools (drive report)
```

> [!TIP]
> **Updating?** First back up all Wheel Bridge files somewhere outside `mods`. Then replace the ASI, copy the manifest beside it, merge the `WheelBridge` folder and **keep your own INI** so your bindings and calibration stay. New settings start at their defaults. To roll back, restore the backup.

**To uninstall**, close the game and move the Wheel Bridge files and folder out of `mods`. Leave ViceHook and your other mods in place.

## First drive

1. **Start gently:** low force, 900° rotation, and your wheel software's centring spring off. Park before opening the menu.
2. **Open the menu:**

   | Keyboard | DualSense | Xbox |
   |:---:|:---:|:---:|
   | <kbd>&#92;</kbd> | R1 + D-pad right | Hold View + Menu |

3. **Calibrate the pedals:** **Setup & tools → Calibrate pedals**. Release every pedal, press **Right**, then press and release each pedal on its own. Check the bars and press **Enter**.
4. **Check the direction:** make a slow turn. If the wheel pulls away from centre, turn on **Wheel & force feedback → Force feedback → Invert force direction**.
5. **Tune the force:** run **Auto-tune force (drive 45 s)** on a normal drive.
6. **Go full manual** when you're ready:
   - **Driving → Gearbox & clutch → Manual gearbox** and **Clutch to shift**.
   - **Driving → Stalls & hill starts → Engine can stall**.
   - Map your shifter under **Button mapping → Gear buttons**. **Map gears with the shifter** asks for each gear in turn.

   Save your game before trying the manual gearbox.

## Supported hardware

Community reports cover MOZA, Logitech, Thrustmaster, Fanatec, Simucube, Simagic, Asetek, Cammus, VRS, PXN and others. A racing wheel that isn't on the list is still used, starting at a safe 20% strength. USB pedals, shifters and handbrakes are recognised by their USB ids, including VNM, Heusinkveld, Simsonn, Leo Bodnar and the VelocityOne Multi-Shift. Check your exact model for known issues.

**[Check your wheel and shifter](DRIVER-GUIDE.md#supported-hardware)** · [Send a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)

## My R5 settings

I use a **MOZA R5** with a **VelocityOne Multi-Shift**. Park, open the menu, select **Futo** under **Wheel & force feedback → Driving feel preset**, and turn on **Setup & tools → Show advanced settings** to see every slider.

| Page | My settings |
|---|---|
| Steering | Wheel rotation **900°**, steering speed **1.45×**, center dead zone **0%**, small-turn boost **26%** |
| Steering at speed | High-speed steering boost **200%**, boost complete at **80 km/h** |
| Force feedback | Centering **55%**, damper **40%**, lighter when sliding **70%**, road texture **45%**, crash jolt **60%** |
| Simulation | Steering rack friction **30%**, steering rack weight **20%**, braking weight **50%**, tyre scrub **40%**, kerb kicks **50%**, front thump **50%**, rear vibration **40%**, surface feel **50%** |
| Gearbox & clutch | Manual **on**, clutch to shift **on** |
| Stalls & hill starts | Engine can stall **on**, hill load **100%**, roll back on hills **on**, rough clutch shock **70%**, creep **off** |
| Camera | Head swing **on**, head turn limit **20°**, Wheel D-pad **Look around** |
| Cabin | Hands turn the wheel **on**, hands shift gears **on**, feet on the pedals **on** |
| Speedometer | **km/h**, size **24%**, position **79% / 84%**, shift light **92%** |

Keep your own pedal calibration, bindings and force direction. If the car feels twitchy, reduce the high-speed boost first. If you have your own setup, share it with **Copy setup code**.

## Compatibility

### Other runtimes

**Larp More Better 0.9.1 is now confirmed working**, beside **VODKA**. On Larp More Better, steering, pedals, the H-pattern gearbox, reverse, the handbrake and replays work with a MOZA R5, also with a DualSense plugged in.

I'll test and improve the other runtimes one by one. Those for the Xbox Series build 1.0.2.1 should already work if they run **ViceHook** and load **SDL3.dll**, but they're untested so far. Please [send a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml) if you try one.

| Runtime | Status | Mods folder | SDL3 |
|---|---|---|---|
| **VODKA** | Confirmed | **Mods → Open folder** in the launcher | **System → Runtimes → SDL3** in the launcher |
| **Larp More Better (LMB) and larp** | LMB 0.9.1 confirmed, larp untested | `mods` in the main folder (LMB: beside `larp-launcher.exe`), or `%LOCALAPPDATA%\larp\mods` | `SDL3.dll` beside `larp.exe`, or its folder in `LARP_SDL_PATH`. LMB brings it: 0.9 has it in the main folder, older ones in `bin` |
| **Tequila** | Works with a MOZA R5 (1.1.0), and for a player with a Logitech G923 | `mods` beside `tequila.exe`, not inside the game folder | **Runtimes** in the launcher, with **SDL** as the controller input |
| **Vodka Continued** | Works with a MOZA R5 and a DualSense, native renderer | `mods` beside `vodka-continued.exe` | `SDL3.dll` beside `vodka-continued.exe` |
| **Darner** | Works for a player on LibertyCity | `%DARNER_HOME%\mods`, else `%LOCALAPPDATA%\darner\mods` | As the runtime provides it |
| **Project ReVIve** | Untested | `mods` beside `revive-runtime.exe`, or `%LOCALAPPDATA%\VictoryX\mods` | `SDL3.dll` beside `revive-runtime.exe`, or its folder in `VICTORYX_SDL_PATH` |
| **Kelvaroq** | Untested | `%LOCALAPPDATA%\Kelvaroq\mods`, with ViceHook's Kelvaroq adapter (`ViceHookKelvaroq.dll`) | `SDL3.dll` beside the engine, or its folder in `KELVAROQ_SDL_PATH` |
| **VIctory and its forks** | Untested | The runtime's mods folder, where ViceHook goes | As the runtime provides it |

**On Larp More Better:** its game listens to one controller only, so Wheel Bridge gives your steering and pedals to the car directly there (**Direct input**, on by itself). Restart the game after you update Wheel Bridge or edit its INI: a reload with Insert doesn't pick up the new file.

`WheelBridge.log` names the runtime it found on its `Runtime:` line. If the pedals move in the menu but not in the car, the log says where that runtime expects `SDL3.dll`.

### Multiplayer mods

Wheel Bridge has no multiplayer of its own and sends nothing over the network. (SimHub output, if you turn it on, stays inside your PC.) It's meant to work inside multiplayer and co-op mods such as [VI:MP](https://github.com/VI-MP/VI-MP), FasterMP, AmericasM, ReVIvedMP and 4PlayersCoop. None of them is tested yet.

- **Some features will be missing there.** Many multiplayer mods bring their own, often older, ViceHook, so some features are off. VI:MP does this: there, the menu mouse, the 1:1 in-car wheel, the gear stick, cabin sounds and the car-weight reading don't work. `WheelBridge.log` lists exactly what's off. Driving, force feedback and the manual gearbox still work.
- **VI:MP server owners:** add Wheel Bridge's SHA-256 to `vimp_allowed_files` in `server.cfg`. For 0.9.7 beta's `WheelBridge.asi` that's `17d38a5cf419a633b6fccd8558bcbe28e45a4763595e0d3c0ab89e9fdfca9669`.

## Why

I started Wheel Bridge because I wanted to do something ordinary in GTA VI. Wait at a red light, find first gear and ease off the clutch when the light turns green.

Try that on a hill with **Engine can stall** and **Roll back on hills** enabled. Take your foot off the brake with the clutch down and the car rolls back. Find the bite point, give it a little throttle and pull away. Then try it in second. You’ll feel why you usually pick first.

The same settings follow you from city traffic to a mountain road. If the rear steps out, the drift meter can follow the slide anywhere. Scoring never changes how the car drives.

## How the car behaves

Stalling and clutch-required shifts start off. Turn them on when you’re ready for the [full manual setup](#first-drive).

### ⚙️ Engine and clutch
- **A real clutch pedal.** It has a bite point and engagement travel. Slip it to pull away smoothly; dump it and the car lurches, the engine judders and the wheel kicks (**Rough clutch shock**).
- **Stalling** (Engine can stall). If the revs fall too low in gear, the engine dies. Restart with the clutch in or in neutral, like most manual cars. Starting in gear with the clutch up is refused.
- **Engine braking and clutch inertia** you can feel (Simulation).
- **Engine vibration from real torque** (off by default). Light when you cruise, strong on boost, lumpy when the engine struggles.
- **Full throttle at.** The game's turbo builds boost only at exactly full throttle, and most pedals stop just short. The last 10% of travel counts as full, so turbo cars pull as they should. You can change the point.

### 🕹️ Gearbox
- **A real manual.** Use H-pattern gates, a sequential lever or paddles, in any combination.
- **Clutch to shift.** Every shift needs the clutch past the bite point, otherwise it grinds and stays out.
- **Quick shifts.** The game waits up to a third of a second inside every gear change. With manual gears your hand and foot already took that time, so Wheel Bridge skips the wait. You can switch it off.
- **Rev-matched shifts.** With an H-pattern shifter you can also shift without the clutch, like in a real car: pull it out of gear, get the revs right and the next gear slides in. Get them wrong and it grinds.
- **Safety refusals.** Downshifts that would over-rev are refused, and reverse goes in only when you're (nearly) stopped.
- **Per car.** The manual or automatic choice is remembered for each car model. The automatic still works.

### ⛰️ Hills and weight
- **Roll back on hills.** Clutch in and off the brake on a slope, and the car rolls back. Stalled in gear, it holds.
- **Hill load.** Pulling away uphill in a tall gear, the engine labours.
- **Idle creep** in 1st, 2nd and reverse.
- **Weight transfer and braking weight** change how heavy the steering feels.

### 🛞 Tyres and road
- **Tyre force feedback** is built from the game's own tyre forces. The rim goes light at the front grip limit, pulls into counter-steer in a slide and buzzes on wheelspin.
- **The road through the wheel.** Each wheel's suspension is read:
  - A kerb under one front wheel kicks the rim toward it.
  - Landings thump, and crests go light.
  - Each surface has its own feel: cobbles chatter, gravel crunches, grass wobbles.
- **Wet roads.** The steering goes lighter in rain, and heavy rain at speed can make the front float.
- **Crash jolt and impact kick** when you hit something, and a **nitro kick** the moment nitro fires.
- **Damage feel.** A hard hit bends a corner: the steering pulls to that side and the wheel wobbles until the car is repaired. A burst front tyre pulls too.

### 🎯 Steering
- **Steering lock.** Match your rim rotation to the car with **Real steering lock**. Steering gain and speed settings also affect the response.
- **Steering feel.** Rack friction and weight, a softer feel around centre, small-turn boost and speed-sensitive steering.
- **Center weight** (off by default) builds a pull from the first degrees, for a wheel that feels floaty around centre.
- **Real steering ratio** (optional). The game turns the front wheels less and less as you go faster. This takes that out: the front wheels turn by your rim's angle divided by a ratio you choose, such as 12:1, the same at any speed and in every car, like a real steering rack.
- **Undo the game's steering help** (off by default). The game quietly turns the front wheels 20 to 40% less than you steer and points them into a slide for you. This reads the real front wheels and gives back as much as you want, from 0 to 100%.
- **True tyres** (Force feedback → Centering style). No centring spring: the pull is the real force on your car's two front tyres. It builds in a corner and goes light just before the front slides. With the tail out, it pulls into the slide like the Realistic style. Left and right count separately, so a wheel on grass, uneven braking and driven front wheels tug the rim, and parked tyres twist and spring back.
- **Direct input.** Your steering, throttle and brake go straight to the car: full precision, and no stick dead zone to skip. It comes on by itself on Larp More Better and wherever the game ignores the virtual controller. Elsewhere it is a test, off by default.
- **Driving feel presets** (Futo, City, SUV and more), each with its own force and steering character.
- **Auto-tune force** and **Wheel type** settings suit gear, belt and direct-drive bases.

### 🎥 Cockpit
- **First person from the driver's eyes** in any car, with your own field of view and a seat position kept for each car.
- **The game's own camera** (off by default). Wheel Bridge's camera gets too bright at speed. Turn on **Use the game's own camera** and first person uses the game's instead, where the light stays right. On VODKA, its field of view is under **F10 → Display → Camera**.
- **The driver's hands** (experimental, off by default) hold the wheel and turn with yours. They let go on big turns, go to the gear stick for a shift or pull a paddle in cars without one, and the feet work the pedals. They also work in another mod's first person.

  <img width="100%" src="docs/hands-game-and-real.gif" alt="A night drift. On the left the driver's hands in the game, on the right real hands on a MOZA R5. They move together.">

  *Left: GTA VI. Right: my MOZA R5, at the same moment.*
- **Driver sits still** (off by default): none of the game's own driver animation, in every view. No arm on the window, no leaning, no crash moves. Only the hands and feet you turn on still move.
- **Your own head stays out of the view:** no hair, cap or face.
- **Look around** from the wheel's D-pad or any button, by as many degrees as you like.
- **Head swing.** The head turns toward where the car slides and into corners, and sways with G-force. In a big drift it keeps looking where you slide, even past sideways. Set how sensitive, how smooth and how wide it is. It turns back to the road faster than it turned away. It needs Wheel Bridge's own camera.
- **opentrack head tracking.**
- **The in-car steering wheel turns 1:1** with yours, and **the gear stick follows your gear**.
- **Recording views.** Eight fixed cameras inside the car for filming: passenger seat, over the shoulder, wheel and hands, the driver's face, gear stick, pedals, rear seat and dashboard. Switch with one button, move each one to taste, or let them cut by themselves.
- **TV cameras.** Your car from outside, cut like a race broadcast while you drive: cameras beside the road, a drone, mounts on the car, or a director that mixes them all. They find their own places on any road.
- **Replay.** Your last minutes of driving once more, on the real road and filmed by the TV cameras. Open the **replay gallery** (R1 + D-pad down on a DualSense, Shift + the menu key on the keyboard): your last drive and all saved ones on one screen, with their best moments, and two drives side by side. Choose one and watch it. Your own car drives the same line again, and the traffic that was around you, the damage, the light and the weather are there as they were. Pause, go back, slow it down, jump to the drifts and hits, set your own cameras, cut a clip and loop it, fly a free camera, save it for another day, or race it as a ghost. Afterwards you have your car back where it stood.
- **Cabin sounds** (shift, grind, indicators) are optional, and so are **turbo sounds**: a spool whistle and a blow-off that follow the game's real boost, in cars that have a turbo.

### 🎮 DualSense
- **DualSense effects** (off by default). Driving with the controller, the triggers push back like pedals, shake as the tyres lock or spin, buzz on the rev limiter and kick on a gear change. The light bar is a shift light. Use a USB cable; Bluetooth is a test.
- **Gyro steering** (off by default). Tilt the DualSense like a steering wheel.
- **Look around in first person** with the right stick.
- **Manual gears with the DualSense** (off by default). Shift with two buttons, or a single one if you prefer. Automatic clutch, no stalling.
- The speedometer, telemetry, car radar, cameras, look around, cabin sounds, SimHub and profiles work with a controller too.

### 🛟 Optional assists
- **ABS and traction control**, Sport or Street. In this game a locked or spinning tyre still has the most force, so they keep the car steering; they don't stop it sooner.
- Steering assist modes: Custom, Off, Street, Training.
- Counter-steer assist.
- Auto-blip on downshifts, ignition cut on upshifts and launch control.
- Cruise control and a speed limiter.

### 🔧 Car setup

- **Your car, your setup** (off by default). Brake strength and balance, handbrake, tyre grip, wheelspin and gear length, under **Driving → Car setup**. Each model keeps its own, traffic stays as it is, and one switch makes the car stock again. Always off in multiplayer.

### 🧰 Setup and sharing
- **Profiles**: switch how everything drives and feels in one go. **Easy drive** for the city, **Drift ready**, **Racing ready**, and as many of your own as you like. Each of yours is one small file you can share.
- **Setup guide** on first start: rotation, how you want to drive, force, pedals and gears, step by step. It also maps your buttons. Skip any of it.
- **Auto-tune force** sets your force level by driving for 45 s. **Wheel type** picks starting settings for gear, belt or direct-drive bases.
- **Setup codes:** copy your tuning as a WB1 code and paste someone else's. It never includes bindings, strength or calibration, and **Undo changes** brings yours back.
- **Button layouts** are saved per wheel brand, up to 3 each, and the controller can take over at any time (the wheel pauses and comes back).
- **Local report ZIP** collects your log and settings for a bug report. Nothing is sent anywhere.

## The menu

![The Wheel Bridge menu in the game, in the Neon theme](docs/menu-in-game.jpg)

*The Neon theme. The Racing theme is the calmer one; switch under Setup & tools → Menu theme. (Picture from 0.9.3: Profiles, Replays and the On / Off switch are new since then. The character speedometer is a separate skin, not in the download.)*

The first page has **Profiles**, the replay gallery and six folders, plus Save, Undo, Save & close and Close without saving. Esc goes back one level. Every setting has a description underneath, and a page's current state shows there too.

| Folder | Pages |
|---|---|
| **Profiles** | Easy drive · Drift ready · Racing ready · your own |
| **Wheel & force feedback** | Steering · Force feedback · Driving feel preset · Simulation · DualSense |
| **Driving** | Gearbox & clutch · Stalls & hill starts · Assists · Handbrake · Car setup |
| **View** | Replay · Camera · Cabin |
| **HUD** | Speedometer · RPM LEDs · Telemetry |
| **Button mapping** | Gear buttons · Car buttons · Camera buttons · Controller buttons · Button test |
| **Setup & tools** | Setup guide · Calibrate pedals · Show advanced settings · Copy / Read / Apply setup code · Record drive (advanced) · Create local report ZIP · Change menu key · Menu theme |

With **Show advanced settings** off, each page shows only its main settings.

The **switch at the top of the menu** turns the whole mod off without removing it, for example to play with a controller. Everything else in the menu is greyed then, but replays still work. **Ctrl + the menu key** does the same while you play.

- **Mouse:** click to change settings, and use **EDIT HUD** to drag the HUD around.
- **Sharing a setup:** **Copy setup code** puts your tuning on the clipboard as a WB1 code. It doesn't include your bindings, strength or calibration.

## Controls

Under **Button mapping**, select a function and press **Enter**. Most functions accept three kinds of input.

- **A wheel or shifter button.** If the function already has one, the new button is added as a second. That way your wheel paddles and your shifter's sequential lever both shift.
- **A key.** Wheel Bridge takes the key away from the game only while you drive, and warns you if the game uses it, for example H for headlights.
- **Two controller buttons held together**, such as Touchpad + Square. Wheel Bridge can't hide a controller press from the game, so a single button would do two jobs at once. Each button alone keeps its game job. The menu's own R1 + D-pad right combo can't be used.

Press **Left** on a function to clear all its bindings. The H-pattern gears and the controller-button pages use wheel buttons only.

**Shifters with H and sequential on the same buttons** (VelocityOne Multi-Shift): map both. Wheel Bridge tells them apart by how you press:
- **A quick tap is a sequential shift.** After the first tap, later taps shift instantly.
- **A hold is the H gear.** The first time, gears that share a button with the sequential lever take about a quarter of a second to engage; after that, holds go straight in.

**Button test** shows every connected device like a sim's controller page:
- its eight axes, with the travel you've reached so far and what each one drives;
- a numbered button grid that lights when you press a button and is tinted for buttons that already have a job.

## HUD and telemetry

![The HUD editor: telemetry blocks along the bottom, the speedometer on the right](docs/hud-editor-in-game.jpg)

*EDIT HUD: drag any block to move it, scroll to resize it.*

- **Make your own speedometer** without coding: needles, arcs, bars and lights from a few lines of text, live in the game while you edit. [Step-by-step guide](docs/MAKE-A-SPEEDOMETER.md).

  ![Two speedometers made only of text and shapes](docs/speedometer/examples.png)
- **Minimal** skin: only gear, speed and a thin rev line, for when you want to see the road.
- **Speedometer skins** with a shift light, mph or km/h, auto brightness and portrait and nitro bars. **EDIT HUD** (or <kbd>H</kbd> in the menu while parked) lets you drag and resize everything with the mouse.
- **Telemetry blocks:** pedals and force feedback, G-meter, drift meter, tyres, a 5-second graph, a **car radar**, **engine data**, a **trip computer** and a **dyno sheet**.
  - Each block moves and resizes on its own in the HUD editor. **JOIN** puts them back in one strip.
  - Telemetry is on by default, showing the drift meter and the radar.
- **Car radar:** a spotter showing cars within 20 m from above. The side a car is alongside glows orange.
- **Drift meter.** **Points** is the score, a ×5 multiplier for holding a slide plus links. **Analysis** shows your signed angle, speed, time held and steering during a slide, then afterwards how it went: entry and exit speed, the angle you held, the peak, transitions and the outcome.
- **Engine data:** power, torque and temperature, fuel left in litres, the boost gauge of a turbo car and the nitro left. These are the game's own values, not estimates, and they work with a controller too. They need ViceHook 0.28.1 or newer.
- **Fuel gauge.** Every speedometer skin shows the car's own tank, with the pump in red when it is nearly empty, and a light when the engine overheats.
- **Shift light for each car.** Wheel Bridge learns a car's real torque curve while you drive, and lights up when the next gear would pull harder.
- **Dyno sheet:** that curve as power and torque over the revs, with the peak of each, kept for every car you drive.
- **Trip computer:** distance, driving time, average speed, fuel use and range.
- **Nitro bar.** The speedometer's nitro bar shows the game's own nitro: how much is left, and lit exactly while it fires.
- **RPM LEDs** on wheels that have them. Logitech rev lights are an opt-in test.

### SimHub, phone and tablet dashes

**SimHub output** (HUD → Telemetry → SimHub, off by default) sends your car to [SimHub](https://www.simhubdash.com/) on the same PC about 60 times a second, in the Forza Horizon "Data Out" format. SimHub then drives its dashboards, phone and tablet dashes, shift lights and bass shakers from it. Packets go only to 127.0.0.1, and nothing is received.

1. In Wheel Bridge, turn on **SimHub output**. **SimHub port** is 5300 by default.
2. In SimHub, pick **Forza Horizon 5** and set its UDP port (Game config) to the same number. If SimHub offers to configure the game, dismiss it.
3. **Phone or tablet:** in SimHub open **Dash Studio**, choose a dashboard and press **Open in phone or tablet**. Scan the QR code with the phone on the same Wi-Fi.

It works with a wheel or a controller. What's sent:

- **Engine, from the game itself:** revs, idle and redline, torque and power (negative while the engine brakes), boost for cars with a turbo, and which wheels are driven. Torque, power, boost and idle need ViceHook 0.28.1 or newer, the driven wheels 0.29.2. A turbo's boost shows once it has first pushed the car.
- **Driving:** speed, gear (reverse 0, neutral 11), throttle, brake, clutch, handbrake and steering. With a controller they're what the game takes from it; the game itself holds a stopped car on the handbrake.
- **Motion:** g-forces, velocity, yaw, pitch and roll with their rates, position, distance and time in the car.
- **Each wheel:** spin, slip and grip use (when the tyres are read) and suspension compression.

Anything that can't be read is sent as 0: tyre temperatures, laps and car class. The fuel gauge is the car's own tank: GTA VI cars really burn fuel. It reads full only when the tank can't be read.

### Drift challenge

**Can you hold a slide for eight seconds and drive out cleanly?** Try the Futo on a stretch of road you know. Start above 20 km/h with at least 10° of sideslip. Choose **Points** for a running combo or **Analysis** to see how you caught it.

- **Outcomes:** each slide ends as a controlled exit, recovered, stopped, spin, impact or interrupted.
- **Personal bests:** only clean slides set one, and records are kept per car, input, assist setting and scoring version. A spin or a crash loses the run, and a bad data sample can't erase your best.
- **Fair scoring:** there's no line, proximity or wall bonus, and the score never changes how the car drives.

## Record a drive

> **What happened in the Futo?** In one of my controller runs, throttle fell from 100% to 44% while sideslip grew from 24° to 93° in just over a second. The car then travelled backwards. The report marked it as a spin. The trace shows the timing, but it can’t tell us whether lifting caused the spin.

1. Open **Setup & tools** and turn on **Show advanced settings**.
2. Select **Record drive**. Drive normally, then select it again to save `WheelBridge-session-<n>.csv` in `mods`.
3. Open `mods\WheelBridge\tools\drive-report.html` in your browser and choose the CSV. The recording stays on your PC.

| Question | What to compare in the report |
|---|---|
| Did I catch the slide? | Scan the three seconds before the slide, the angle you held, your steering corrections and the outcome. |
| When did the rear settle? | Compare when wheelspin settled with when the body straightened. The two can happen at different times. |
| Did steering feel late? | Compare the requested input, the game’s response and the estimated front steering angle by speed range. Check the sample interval before interpreting small delays. |
| Did I run out of feedback? | Look for clipping in the force Wheel Bridge requested and check how the rim unwound. Actual motor torque depends on the wheelbase. |
| What did each axle do? | Compare left and right drive and transfer readings. The transfer values use unverified game units. |

[How the report separates observed, estimated and modeled data](docs/drive-analysis.md)

## Troubleshooting

| Problem | First check |
|---|---|
| Lights or indicators don't show on the speedometer | The icons follow Wheel Bridge's own switches. Set them in **Button mapping → Car buttons**. |
| No fuel, torque or boost readings | Update ViceHook to 0.29.2 or newer. |
| Pedal bars move but the car stays still | **VODKA:** install SDL3 in the launcher and restart the game. **Larp More Better:** use Wheel Bridge 0.9.6 or newer and ViceHook 0.29.2 or newer. |
| A new version or an INI change does nothing after Insert | On Larp More Better, restart the game. |
| A replay says it is in another kind of car | Get into the same model and play it again. |
| Steering pulls away from centre | **Force feedback → Invert force direction**. |
| A shift grinds and stays out | **Clutch to shift** is on. Press the clutch past the bite point, or turn it off under **Driving → Gearbox & clutch**. |
| The engine won't start | You're in gear. Press the clutch or shift to neutral, then press Engine. |
| The car rolls back on a hill | That's **Roll back on hills**. Hold the brake until the clutch bites, or turn it off. |
| A button does two things | It may also be bound as a key or second button. Select the function and press **Left** to clear it, then map it again. |
| First person is too bright at speed | Turn on **View → Camera → Use the game's own camera**. |
| The driver's hands sit beside the rim | Move them with **Hands: rim size** and **Hands: toward you** under **View → Cabin**. Each car keeps its own. |
| Forces feel clipped or weak | Run **Auto-tune force (drive 45 s)**. |
| The centering feels weak or floaty whatever I set | Some bases ignore the way the pull is sent. Set **Force feedback > Centering sent as** to **Direct force** (automatic for Simagic), then stand still with your hands off the wheel for three seconds. |
| The wheel pauses when I touch the controller | That's on purpose (the controller takes over). Turn it off with **Controller pauses the wheel** under Steering. |

[Full driver guide](DRIVER-GUIDE.md) · [Report a bug](https://github.com/maruyamajin/wheel-bridge/issues/new/choose) · [Ask on Discord](https://discord.gg/p3cAEgYJYh)

## Share a drive

**Show me a moment you had to work for.** A hill start in traffic, a missed shift or a drift you barely saved. Fifteen seconds is plenty. If you can, get the wheel and screen in the same shot.

- **[Share a clip or setup](https://github.com/maruyamajin/wheel-bridge/issues/new?template=community_drive.yml)**: link your video or paste your WB1 setup code, with your wheel model.
- **[Report a wheel test](https://github.com/maruyamajin/wheel-bridge/issues/new?template=wheel_test.yml)**: even if everything works.

**[Join the Discord](https://discord.gg/p3cAEgYJYh)** for clips (#clips), setup codes (#setups-and-presets) and help (#help). GitHub and Discord are public, so keep personal details out of screenshots and check an INI before you share it.

## Building

Build **0.9.7 beta** from its release tag with Git, CMake and Visual Studio's x64 C++ tools.

```powershell
git clone https://github.com/maruyamajin/wheel-bridge.git
cd wheel-bridge
git switch --detach 0.9.7-beta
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
