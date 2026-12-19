# Wheel Bridge · Racing wheels for GTA VI

<a id="night-drift-on-the-moza-r5"></a>
<p align="center">
  <a href="https://youtu.be/kjk8xyQRXvA"><img src="docs/wheel-bridge-drift-loop.gif" width="100%" alt="A night drift in GTA VI alongside the driver catching the slide on a MOZA R5"></a>
</p>

<p align="center">
  <strong><a href="https://youtu.be/kjk8xyQRXvA">Watch the full night drift on YouTube</a></strong> · MOZA R5 · <a href="https://raw.githubusercontent.com/maruyamajin/wheel-bridge/main/docs/wheel-bridge-drift-phone.mp4">Wheel cam only (14s)</a>
</p>

<p align="center">
  <strong><a href="https://github.com/maruyamajin/wheel-bridge/releases/download/0.8.0-beta/WheelBridge-0.8.0-beta.zip">Download 0.8 beta (ZIP)</a> · <a href="https://github.com/maruyamajin/wheel-bridge/releases/tag/0.8.0-beta">Release notes</a> · <a href="#install">Install</a> · <a href="#supported-hardware">Check your wheel</a> · <a href="https://github.com/maruyamajin/wheel-bridge/issues/new/choose">Report a test</a></strong>
</p>

I wanted to use my turn signal, stop at a red light and pull away in first. I also wanted to take the next corner sideways.

**Wheel Bridge lets you drive in GTA VI with a real wheel, pedals and shifter.** Feel the front tyres load up in a corner and let go at the limit, read straight from the game's own tyre forces. Work the clutch yourself, shift with paddles or leave it in automatic. When you get out, pick up your controller and carry on.

Free and open source · ViceHook for VODKA · Windows x64 · Unofficial · Single-player only

> **[0.8 beta is out: our biggest update yet](https://github.com/maruyamajin/wheel-bridge/releases/tag/0.8.0-beta)** · The wheel now feels what the game's tyres are really doing. Plus launch control, cruise control, a speed limiter and the menu on your DualSense. [Jump to the changes](#whats-new-in-08-beta).

**New in 0.8** · [Tyre force feedback](#tyre-feedback) · [Driving assists](#driving-assists) · [Menu on a gamepad](#in-game-settings-menu) · [What the recordings show](#what-the-recordings-show)

## See it in action

**[Night drift with a direct drive wheel](https://youtu.be/kjk8xyQRXvA)**

Watch the white stripe on the rim as the rear steps out. You can see me catch the slide on the R5 while the gameplay and telemetry run alongside it. This was a freestyle session in the truck yard. [Try the drift challenge](#drift-challenge) on your next run.

### First to fifth with an H-shifter

[![Shifting from first to fifth on a MOZA R5 and H-shifter, with the wheel camera and gameplay in sync](docs/demo.gif)](https://youtu.be/OppZ_-Zfwko)

**[Watch the uncut drive on YouTube · 6:37](https://youtu.be/OppZ_-Zfwko)** · [Watch the short clip on GitHub](https://github.com/user-attachments/assets/1da4ce9a-03c9-48a1-a9f5-b9b06e02ed29)

## Drift challenge

**Eight seconds to ×5.** Press `\` to open the menu. Pick **Futo** under **Driving feel preset**, then open **Telemetry** and enable **Telemetry on** and **Drift meter**.

Carry a slide through one corner, catch the wheel and send it back the other way. The meter scores angle and speed while you're moving forward at **20 km/h or more** with **10° to 90°** of slip. Every two seconds of scored sliding adds a multiplier step.

| Scored slide time | Start | 2 seconds | 4 seconds | 6 seconds | 8 seconds |
|---|:---:|:---:|:---:|:---:|:---:|
| Multiplier | ×1 | ×2 | ×3 | ×4 | **×5** |

Now try to keep those points. Link the next corner within **1.5 seconds** to keep the combo alive. Straighten up for longer to bank it. Crash before you bank it and you lose the combo.

## What's new in 0.8 beta

**Our biggest update yet.** Until now, Wheel Bridge guessed the steering weight from how the car moved. 0.8 reads it from the tyres: each tyre's sideways and braking force, the weight on it and how fast its wheel turns, straight from the game.

| Behind the wheel | What changed |
|---|---|
| **Tyre force feedback** | The rim loads up as the front tyres work, lets go as they reach their grip (understeer), gets heavier as braking loads them and goes light when they lock, with a judder you can catch. Each car's grip is learned as you drive. On by default. [How it works](#tyre-feedback) |
| **Launch control** | Stopped in first, hold the clutch (or brake) and floor it until "Launch control armed", then let go. The revs hold at a launch target so the tyres bite. |
| **Shifting** | A brief throttle cut on full-throttle upshifts and a rev-matching blip on downshifts. |
| **Cruise control and speed limiter** | Give each a wheel button and set a highway cruise or a town limit. The brake or clutch cancels cruise. |
| **ABS and standstill feel** | The rim pulses under hard braking, and the wheel is heavier to turn when you're stopped. |
| **Menu on a gamepad** | Hold the DualSense touchpad (Xbox: View + Menu) to open the menu. Hold a direction to scroll faster; sliders fill quickly. |
| **Logitech and other wheels** | No more MOZA LED port scans on other brands (another stutter with G HUB), LEDs on their own thread, and a swapped USB device is noticed. |

Thanks to Codex for reviewing this release before it went out.

[Download the full ZIP](https://github.com/maruyamajin/wheel-bridge/releases/download/0.8.0-beta/WheelBridge-0.8.0-beta.zip) · [Release notes](https://github.com/maruyamajin/wheel-bridge/releases/tag/0.8.0-beta) · [Changelog](CHANGELOG.md)

## What's new in 0.7.3 beta

Some Logitech drivers felt the wheel freeze mid-turn. The giveaway was the three-second rhythm. That's how often Wheel Bridge asked Windows for a list of controllers. With G HUB, each check could take a full second.

**Wheel Bridge now checks for controllers when you plug a device in or unplug it.** Thanks to [@ThamaKlara](https://github.com/maruyamajin/wheel-bridge/issues/6) for reporting the pattern and [@GPTSol6-1](https://github.com/maruyamajin/wheel-bridge/issues/5) for measuring the G920 feedback skips and tracking down the missing neutral.

| Behind the wheel | What changed |
|---|---|
| **Logitech shifters** | The Driving Force Shifter now finds neutral when connected directly to a G29, G920 or G923 wheelbase. Paddles still take over when you use them. |
| **G920 force feedback** | Experimental timing spaces out spring updates and restarts effects less often. [Compare both settings](#force-feedback). |
| **Pausing with a pedal down** | Calibration lasts the whole session. A held pedal no longer becomes the new resting position when you resume. |
| **Getting into a car** | With button-only ignition, a running car stays running and an engine that's off waits for you. The bridge remembers how you left each car. [Engine controls](#car-functions-on-wheel-buttons) |
| **Clutch and downshifts** | Quick releases follow your bite point and travel. Hold an early downshift and the bridge keeps checking it through neutral, even as the engine drops to idle. |
| **Changing settings** | The menu saves only the settings you changed, removing the hitch from rewriting the whole INI. |
| **Recovering from a freeze** | Wheel Bridge waits for normal updates before identifying your car again, so a nearby car's gearbox doesn't take over. |
| **USB handbrake and diagnostics** | A reconnected lever keeps its rest position. The latency meter counts normal throttle presses in forward gears. |

[0.7.3 release notes](https://github.com/maruyamajin/wheel-bridge/releases/tag/0.7.3-beta-logitech) · [All releases](https://github.com/maruyamajin/wheel-bridge/releases)

## Find your driving feel

The **City** preset is based on my daily driver, a little Daihatsu Mira Tocot. Mine's an automatic. In GTA VI, I finally gave it a clutch.

Choose any of the seven presets in any car. They tune your steering, wheel feedback and shift cues. The game still decides how much grip the tyres have; tyre force feedback lets you feel it.

| Preset | What you'll feel |
|---|---|
| **City** | Light parking, gentle return and early shifts. Choosing City turns on the manual gearbox. |
| **Futo** | A quick, light wheel with very little damping so you can catch a slide and change direction. |
| **Elegy** | A heavier sports car rack, a firm return to centre and an optional straight-six hum. |
| **Muscle** | Slow steering, an optional V8 pulse and a thump when the next gear goes in. |
| **Supercar** | Short steering travel, a sharp drop in weight near the grip limit and late shift cues. |
| **Rally** | Fast changes of direction, gravel through the rim and a kick when you land. |
| **SUV** | A long steering rack and a softer ride over rough roads. |

<p align="center">
  <img src="docs/menu-preview.png" alt="Wheel Bridge settings in the Racing theme" width="49%">
  <img src="docs/speedometer-preview.png" alt="Racing speedometer with gear display and shift light" width="49%">
</p>

## Supported hardware

These are results from earlier builds and community tests. Hardware testing for 0.8 is open: [report how your wheel does](https://github.com/maruyamajin/wheel-bridge/issues/new/choose).

| Hardware | What we know |
|---|---|
| **MOZA R5** | My demo setup. MOZA RPM LEDs are supported. Other MOZA bases are recognised by vendor ID. |
| **Logitech G920 + Driving Force Shifter** | [Community test on 0.6.1 with local fixes](https://github.com/maruyamajin/wheel-bridge/issues/5). The new feedback timing still needs confirmation. |
| **Thrustmaster T300 RS GT + T3PA GT + TH8A** | [Trevor tested](https://github.com/maruyamajin/wheel-bridge/issues/2) steering, pedals, clutch, feedback and shifting. |
| **Turtle Beach VelocityOne Multi-Shift** | Tested as a separate accessory. |
| **Turtle Beach VelocityOne Race wheelbase** | Detection added. [Waiting for confirmation on the wheelbase](https://github.com/maruyamajin/wheel-bridge/issues/3). |
| **Logitech G923 (PlayStation / PC) + Shifter** | [Community test](https://github.com/maruyamajin/wheel-bridge/issues/6): steering, pedals, clutch, feedback and shifting work. The G HUB cutouts it found are fixed. |
| **Logitech G29, G27, G25 and Driving Force GT** | Detection included. Driving tests welcome. |
| **Other Thrustmaster and Fanatec DirectInput wheels** | Recognised by vendor ID. Driving tests welcome. |

You can select another DirectInput wheel by setting `NameContains` under `[Wheel]` in `WheelBridge.ini`. For separate USB pedals, set `SeparateDevice=1` and a matching `NameContains` under `[Pedals]`, then reload before calibration.

## Install

The documented setup is **Windows 10/11 x64**, **GTA VI build 1.0.2.1**, **VODKA 0.7.0** and **ViceHook 0.3.2 or newer**. The manual gearbox checks the game build. Install your wheel's own software, such as MOZA Pit House or Logitech G HUB. Wheel Bridge uses VODKA's built-in SDL3 support, so you can skip external remapping tools.

1. Close the game. Download [WheelBridge-0.8.0-beta.zip](https://github.com/maruyamajin/wheel-bridge/releases/download/0.8.0-beta/WheelBridge-0.8.0-beta.zip), extract it and open the **WheelBridge-0.8.0-beta** folder. The three items you need are inside.
2. In the VODKA launcher, choose **Mods → Open folder**. Copy the three items directly beside `ViceHook.dll` as shown below.
3. Enable `WheelBridge.asi` in **Mods**. Start with low wheel strength, 900° rotation and your wheel software's own centring spring off.
4. Leave the pedals and handbrake released when connecting. Start the game and press `\` for the setup guide.

```text
mods/
├── ViceHook.dll
├── WheelBridge.asi
├── WheelBridge.ini
└── WheelBridge/
    ├── menu/
    └── skins/
```

**Updating** · Back up all three Wheel Bridge items outside `mods` first. Replace the ASI and merge the `WheelBridge` folder. Keep your own INI to preserve calibration and bindings. New 0.8 settings start at their defaults (tyre force feedback on).

**Removing or rolling back** · Close the game. Move the ASI, INI and `WheelBridge` folder out of `mods`. Restore your backup together to roll back. Leave ViceHook and other mods in place.

<details>
<summary>Upgrading from MozaWheelBridge 0.5 or earlier</summary>

Copy the new ASI and folder, leaving out the new INI. Start the game twice. The first start disables `MozaWheelBridge.asi` and migrates the old settings. The second loads Wheel Bridge on its own.

</details>

## Using it

Press `\` to open or close the menu. **↑ / ↓** moves between settings, **← / →** changes values, **Enter** selects or maps a button, and **Backspace** goes back. You can change the menu key in the menu itself.

**On a gamepad**, hold the DualSense touchpad button (Xbox: **View + Menu**) for half a second. The D-pad moves and changes values, **Cross / A** selects and **Circle / B** goes back or closes. Hold a direction and it speeds up, so a slider fills in a moment. The game also sees the pad, so park first.

### Setup guide

1. Park or stand on foot. Open **Calibrate pedals** from the main menu or **Setup guide → Pedals**. Driving input is muted on this page.
2. Release everything and press **Right**. Fully press and release the throttle, brake and clutch one at a time. Pause briefly after each release. With two pedals, press **Enter** at the clutch prompt to disable clutch input for this profile.
3. Check the live bars. Each pedal needs a separate axis. Release the pedals and press **Enter** to save, **Right** to retry or **Esc** to cancel.
4. For paddles, map **Shift up** and **Shift down** under **Button mapping**. For a stick, map each gear under **Shifter**. Then turn on **Gearbox & clutch → Manual gearbox** and choose **Save & close**.

Save your game before trying manual mode. If the wheel pulls away from centre, stop driving, get out of the car and check **Force feedback → Invert force direction**.

## Why Wheel Bridge exists

I love Racing Miku, racing games and driving my little kei car.

Of all things, it was the traffic that made me want a wheel in GTA VI. Someone signals, a pedestrian steps off the kerb, the light changes, and suddenly I want to be doing all those little things myself. Check the road, find first, ease off the clutch. That's where this started.

## Documentation

[Steering](#steering-and-pedals) · [Force feedback](#force-feedback) · [Tyre feedback](#tyre-feedback) · [Assists](#driving-assists) · [Clutch](#manual-gearbox-optional) · [Shifters](#shifter-h-pattern-and-sequential) · [Ignition](#car-functions-on-wheel-buttons) · [HUD](#speedometer-hud) · [Settings](#settings-reference) · [Known issues](#known-issues) · [Building](#building)

## Features in detail

### Steering and pedals

Wheel Bridge reads DirectInput devices and creates a virtual gamepad inside VODKA. By default it only sends driving input while you're in the driver's seat. Pick up a controller to hand driving back to the game. Turn the wheel, press a pedal deliberately, shift or press a wheel button to take over again.

Match **Wheel rotation** to your wheel software. Adjust gain, inversion and inner deadzone to suit the wheel. **Deadzone compensation** helps small movements get past the game's stick deadzone. **High-speed steering boost** adds steering as speed rises, leaving parking manoeuvres alone. The game still applies its own steering filters.

### Force feedback

**Realistic** steering starts light when parked. As you roll, cornering builds weight in the rim. Approach the estimated front grip limit and the weight drops away. When the rear starts to slide, counter-steer uses estimated rear slip and front axle motion to guide the wheel towards opposite lock. That pull fades at low forward speed and in a spin.

Choose **Classic** for a steady pull to centre. You can also turn centring off. Adjust damping, road texture, rumble, bumps and landings, shift kicks and impact feedback separately. Optional engine vibration follows revs and throttle.

**G920 timing test** · Since 0.7.3, a gentler timing is on by default for the Logitech G920 (`046D:C262`) only. It spaces spring changes at least 16 ms apart and renews effects less often. Steering input sampling and the strength setting stay the same.

1. Start at low strength. Make a slow turn with the default setting and note any skipping.
2. In `WheelBridge.ini`, set `G920SmoothFFB=0` under `[ForceFeedback]`. Reload and repeat the same turn in the same car.
3. [Tell me which felt better](https://github.com/maruyamajin/wheel-bridge/issues/5) with your G HUB version. Set it back to `1` and reload to restore the gentler timing.

Spring and damper effects last 300 ms **after their last renewal**. The plugin can keep renewing them during a short game stall for up to 1.5 seconds.

**ABS pulse** · Brake hard at speed and the rim pulses. With tyre feedback it follows the real lock-up of the front tyres. **Standstill weight** · Stopped, the wheel is heavier to turn, as the tyres scrub on the road. It lightens as you roll away.

### Tyre feedback

**New in 0.8, on by default**

When I turn into a corner and the car starts to run wide, I want to feel the front tyres give up through the rim. When I brake too hard, I want to feel them lock.

0.8 reads the load, forces and wheel speed at each tyre, straight from the game. The steering weight builds as the front tyres work and is full at about 80% of their grip. Push past that and it lets go (**Light at the grip limit**, 50%), before the front washes wide. Braking loads the fronts and the wheel gets heavier; lock them and it goes light, with a judder in the rim. Breaking traction gives a short rumble, kept quiet through a drift.

Each car's grip is learned as you drive, in settled corners at three speed ranges (grip rises with speed), and kept for next time. Until a car has learned it, the wheel may lighten a little early at the limit. If the readings drop out, after a jump or on a car or bike it can't read, the weight blends back to the estimated feel. The game still controls how much grip the car has; Wheel Bridge lets you feel it. Prefer the old feel? Turn off **Force feedback → Tyre force feedback**.

#### What the recordings show

We compared a rear-wheel-drive **Cheetah** with an all-wheel-drive **Elegy**. The recordings helped us identify sideways force, driving and braking force, vertical load and wheel speed at each corner.

| In the test runs | What we want you to feel |
|---|---|
| In steady turns, load shifted to the outside tyres. | Steering weight that builds as the front tyres load up and eases as they lose grip. |
| Under hard braking, the Cheetah's front wheels briefly turned at about half the speed expected from road speed. | A clearer warning through the rim as the fronts approach lock-up. |
| Under acceleration, the Cheetah's rear wheels spun about 3% faster than expected from road speed. | A cue when the rear tyres start to spin under power. |

These are results from two cars. Tell me how other cars feel, especially after a jump, in a long slide and when switching cars. [Read the tyre research notes](docs/research/TYRES.md)

### Driving assists

Set cruise control for a highway run, switch on a speed limiter in town or try launch control from a standstill. With the manual gearbox, a brief throttle cut on full-throttle upshifts lets the next gear go in cleanly, and a blip on downshifts matches the revs.

- **Launch control** · Stopped in first, hold the clutch (or the brake) and floor the throttle until **Launch control armed**, then let go. The revs hold at 65% of the redline until second gear or 60 km/h.
- **Cruise control and speed limiter** · Map a button for each under **Driving assists**. Cruise works from 20 km/h; the brake or the clutch cancels it and the throttle can always ask for more. The limiter caps you at 50 km/h by default.
- **Ignition cut and auto-blip** are on with the manual gearbox. Turn either off under **Driving assists**.

**Creep and counter-steer assist are off by default.** Creep adds a little throttle in first, second or reverse when you let the clutch out. Counter-steer assist adds steering input during a slide. Leave it off if you want to catch the drift yourself and just feel the rim guide you.

### Manual gearbox (optional)

Start in neutral. Use the paddles to go through **R → N → 1 → 2 → 3** and up, or select a gear with the stick. In manual mode the brake normally just brakes. Select **R** and use the throttle to reverse. **Brake reverses (stock)** restores the game's original behaviour.

With the default clutch settings, releasing the pedal through **50%** starts the bite. At **35%** half the throttle gets through. By **20%** you have full drive. Set **Clutch travel** to zero for a simple switch. Wheel Bridge approximates slip by scaling throttle through the bite zone. Flywheel inertia is outside this model; idle creep is an option under **Driving assists**.

**Engine stall** is optional. Dumping the clutch, stopping in gear or lugging the engine can stall it. With a mapped **Engine** button, press it to restart. The gear display shows the selected gear and **M** or **A**.

### Driving feel presets

[Compare all seven presets](#find-your-driving-feel). Tune a preset's steering ratio, damping, return, road texture, counter-steer, shift point and other settings, and it remembers those changes. Choose **Off** to use your base settings.

### Shifter (H-pattern and sequential)

- **H-pattern** maps first through seventh and reverse. A rejected downshift waits in neutral while the stick stays in gear. The estimate uses road speed and the last coupled gear reading when available, with an RPM fallback. Wheelspin can affect it.
- **Paddles and sequential shifters** use **Shift up** and **Shift down**. A paddle takes over until you select a gear on the stick again.
- **Clutch to shift** adds a clutch requirement. A missed shift gives a buzz through the wheel.
- **Separate accessories** can occupy up to three slots, with button ranges starting at 64, 128 and 192. Reconnecting one during a session leaves the others in their slots.
- **Handbrakes** can use automatic detection or **Shifter → Handbrake device** and **Handbrake axis**. Check **Button test** while pulling the lever. A digital lever can map to **A - handbrake**.

### Car functions on wheel buttons

Map indicators, hazards, headlights, high beam, flash to pass, cabin light, windows, doors, hood and trunk. Horn, camera, look behind and exit are under **Button mapping**.

**Engine on / off** · If you held the button while getting in, release it first. Tap to start a stopped engine. During the first two seconds after entry, on controller takeover or when RPM data is stale, hold for **half a second** to stop a running engine.

**Engine only with its button** checks engine speed as you get in. It leaves a running engine alone and keeps a stopped engine off until you press **Engine**. Wheel Bridge remembers whether you left each car running or switched off.

### Speedometer HUD

Turn on **Speedometer** and pick Racing, Racing dash, Dash center, Dash round or Classic. Choose km/h or mph, size, opacity, position and shift point. The dial includes revs, gear, shift light and warning lights. You can hide it in first person, dim it when using the phone or enable hiding on pause.

<details>
<summary>Custom portraits, skins and the nitro bar</summary>

Put `portrait.png` in a compatible racing skin's folder. **Animate portrait** responds to revs, shifts and impacts. Optional files are `portrait_dial.png`, `portrait_blink.png`, `portrait_hit.png` and `portrait_excited.png`. Bring your own artwork.

A skin lives under `mods\WheelBridge\skins`. Start with `skins/default/skin.ini` for the layer format and `tools/make-skins.py` for examples. The game doesn't report nitro, so the bar stays full by default. **Nitro bar follows nitro** estimates three seconds of boost and a 30-second refill.

</details>

### RPM LEDs (MOZA)

The wheel LEDs follow engine RPM and flash at your shift point. Close MOZA Pit House while playing so Wheel Bridge can use the base's serial port. If the lights stay dark, try the other **RPM LEDs → LED message type** for your firmware. Other wheels use the speedometer's shift light; rev lights on Logitech wheels are [on the roadmap](#also-coming).

### Telemetry

Turn on **Telemetry** for pedal and steering inputs, a force feedback bar that turns red when clipping, a G-meter, the [drift meter](#drift-challenge), **Tyres** and a five-second graph of throttle, brake, steering and speed. Tyres shows each tyre filled by the grip it's using: green, yellow from 70%, red at the limit, blue while locking and orange while spinning. Choose the panels, size, position and opacity you want.

### In-game settings menu

Pick **Racing** or **Neon** under **Speedometer → Menu look → Menu theme**. Use **Button test** to identify inputs, then save layouts by wheel brand. **Del** resets one setting. **Undo** restores the settings from when you opened the menu. Holding a direction speeds up, and a held **← / →** takes bigger steps on a slider. You can also [use a DualSense or Xbox pad](#using-it). The menu saves to `WheelBridge.ini` beside the ASI.

### Reliability

You can reconnect the wheel while the game runs. The plugin releases input after a prolonged pause and resumes when the game starts ticking again. Use **Insert** for a ViceHook reload after editing the INI.

The latency log measures the interval from sending throttle to the game's gearbox receiving it. It collects quick presses after 300 ms at rest, excludes braking and reverse, and reports ten samples at a time. Display latency and pedal hardware delay are outside that measurement.

## Settings reference

<details>
<summary>Show common defaults for 0.8 beta</summary>

These are base values. Presets and saved profiles can change how the wheel feels.

| Setting | Default | What it does |
|---|---|---|
| Steering gain | 1.3 | How much the car steers for a given wheel angle |
| High-speed steering boost | 150% | Extra steering at speed, where the game cuts steering |
| Boost complete at | 80 km/h | Speed where the boost reaches full strength |
| Deadzone compensation | 24% | Skips the game's stick deadzone so small turns steer |
| Force feedback strength | 100% | Overall force level |
| Centering | 80% | Self-centering at full speed |
| Centering at standstill | 30% | Pull when stopped in Classic mode |
| Full force at | 60 km/h | Speed where centering reaches full strength |
| Full force angle | 90° | Wheel angle where centering force reaches its maximum |
| Stiffness | 55% | How quickly force builds off center |
| Damper | 60% | Resistance to fast wheel movement |
| Cornering weight | 50% | Share of centering that comes from cornering load |
| Grip loss | 70% | How much lighter the wheel gets when sliding |
| Road texture | 45% | Bump and surface vibration |
| Rumble | 70% | Game rumble strength |
| Manual gearbox | Off | Enable paddles or a mapped stick |
| Brake reverses (stock) | Off | Original brake-to-reverse behaviour in manual |
| Engine stall | Off | Engine can stall in manual |
| Gear display | On | Gear indicator at the bottom right |
| Centering style | Realistic | The wheel starts unwinding as the car rolls |
| Engine only with its button | On | Block wheel pedal starts when parked and confirmed off |
| Controller pauses the wheel | On | Picking up a gamepad lets the wheel go |
| Menu theme | Racing | How the menu looks (Racing or Neon) |
| Gearbox log | Off | Logs the gearbox state once a second (for bug reports) |
| Clutch bite point | 50% | First contact as you release the clutch |
| Clutch travel | 30% | Travel from first contact to full drive |
| G920SmoothFFB | 1 | Experimental Logitech G920 timing in `[ForceFeedback]` |
| Tyre force feedback | On | Steering weight from the game's own tyre forces |
| Light at the grip limit | 50% | How much the wheel lets go as the front tyres reach their grip |
| ABS pulse | 30% | Rim pulse under hard braking and lock-up |
| Standstill weight | 30% | Extra weight when stopped |
| Wheelspin rumble | 10% | Short rumble as the tyres break loose |
| Launch control | On | Revs held for a standing start (manual gearbox) |
| Ignition cut / auto-blip | On / On | Clean upshifts / rev-matched downshifts (manual gearbox) |
| Creep / counter-steer assist | Off / Off | Idle creep / steering help in a slide |
| Speed limit | 50 km/h | The speed limiter's cap |
| Hide when paused | Off | Hide the speedometer during a pause |

</details>

## Known issues

| What you notice | What to check |
|---|---|
| Manual mode or RPM features unavailable | The gearbox hook checks game build 1.0.2.1. Another build can disable manual shifting, the rev needle, engine vibration and RPM LEDs. |
| Inputs feel filtered | The game applies stick smoothing and speed-sensitive steering. Tune gain and speed boost in small steps. |
| Wheel feels different from a racing sim | 0.8 reads the steering weight from the game's tyre forces on build 1.0.2.1; road surfaces and kerbs still come from body motion until [0.9](#roadmap). Tyre feedback is new and still being tuned: tell me how it feels. Prefer the old feel? Turn it off under Force feedback. |
| The wheel lightens early in a new car | Tyre feedback learns each car's grip in its first hard corners, then keeps it. |
| Menu on a gamepad also moves the game | The game sees the pad too. Park before using it. |
| Only the right indicator flashes with Hazard lights | Reported on one setup and being looked into. |
| No force feedback | Another application may be holding exclusive access to the wheel. Check your wheel software and close other driving applications. |
| Menu keys also move the game | Older ViceHook versions can pass arrow keys and Enter through. ViceHook 0.7 or newer supports capturing the menu keys. |
| Car recognition takes a few seconds | If the saved gearbox link fails validation, the plugin can fall back to matching your throttle while it learns again. |
| Indicators are reversed | Try **Car functions → Swap indicators**. |
| RPM lights stay dark | Wheel LED output currently supports MOZA only. Close Pit House and check the LED message type. |

## Roadmap

**0.8 beta is the current download:** tyre force feedback, driving assists and the menu on a gamepad. Here's what I'm working on next.

### Next: 0.9, the road through the wheel

0.8 lets you feel the tyres' grip. 0.9 is about the road under them.

- **Bumps on straights.** Today a kerb you hit dead straight can slip past the bump detector; it only looked closely while you were turning. Already fixed in development.
- **Kerbs and seams, wheel by wheel.** Using each tyre's own load, a kerb under your left wheels should feel different from one under your right.
- **Surfaces.** Asphalt, dirt and gravel told apart by what the tyres feel, not only by how the body bounces.
- **Better recordings.** Capturing at the game's physics rate, so short hits show up in the data.
- **Tyre feedback tuning** across more cars and wheels, from your reports: how much weight, how much warning at the limit, how the lock-up feels.

### Also coming

- **Rev lights on Logitech wheels** (G29, G923), as an opt-in test first. The G923's LED command still needs confirming on real hardware.
- **Hazard lights** flashing on both sides for everyone.
- **More wheel tests**, especially the G920 and VelocityOne Race, then better starting settings per wheel and a setup guide that catches reversed feedback and a busy MOZA serial port.

### Longer-term plans

More wheel tests are welcome, especially on the G920 and VelocityOne Race. I'd like to get better starting settings for each wheel and make the setup guide catch problems like reversed feedback and a busy MOZA serial port.

Longer-term ideas include a wheel-button lap timer with splits, movable HUD layouts, rev lights for more wheel brands, more car controls and support for additional runtimes and game builds. I'd love to cruise with friends on wheels one day. The current plugin is for single-player use.

## Reporting issues

**[Share a wheel test or report a bug](https://github.com/maruyamajin/wheel-bridge/issues/new/choose)**. Include your wheelbase, pedals, shifter, how they're connected, and the versions of Wheel Bridge, VODKA and ViceHook. Tell me what you did, what you expected and what happened.

For gearbox problems, set `GearboxLog=1` under `[Debug]` in the INI. For pedal issues, use `LogRawAxes=1`. Reload, reproduce the problem and attach `WheelBridge.log` and `ViceHook.log` from `mods`. Check for personal details such as folder names before sharing. Turn the extra logging back off afterwards.

The optional `WheelResearch=1` setting under `[Debug]` records vehicle data for analysis; it only records and changes nothing you feel. Keep raw research recordings private and review any logs before sharing them. With `FeelLog=1`, the log also notes the tyre readings every two seconds, which helps with feedback reports.

### Community credits

- Thanks to [@ThamaKlara](https://github.com/ThamaKlara) for reporting the regular wheel cutouts in [#6](https://github.com/maruyamajin/wheel-bridge/issues/6).
- Thanks to [@GPTSol6-1](https://github.com/GPTSol6-1) for tracking down the G920's missing neutral and measuring feedback updates in [#5](https://github.com/maruyamajin/wheel-bridge/issues/5).
- Thanks to Trevor [@trevorkinzer](https://github.com/trevorkinzer) for the [T300 and TH8A test](https://github.com/maruyamajin/wheel-bridge/issues/2) and [six sessions investigating gearbox delays and freezes](https://github.com/maruyamajin/wheel-bridge/issues/4).
- Thanks to [@TheKidiKehT](https://github.com/TheKidiKehT) for flagging the [VelocityOne Race detection problem](https://github.com/maruyamajin/wheel-bridge/issues/3).
- Thanks to Codex (OpenAI) for code reviews and audits of 0.7.3 and 0.8, including the downshift blip fix.

## Building

<details>
<summary>Build the Windows x64 plugin and run the tests</summary>

To build **0.8 beta**, use the [release source at `0.8.0-beta`](https://github.com/maruyamajin/wheel-bridge/tree/0.8.0-beta). To play, download the [packaged ZIP](https://github.com/maruyamajin/wheel-bridge/releases/download/0.8.0-beta/WheelBridge-0.8.0-beta.zip).

With CMake and Visual Studio's x64 C++ tools, run the following from the project root.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

To cross-compile from Linux with MinGW-w64, use the following command.

```sh
x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -DUNICODE -D_UNICODE -static -static-libgcc -static-libstdc++ -s \
  src/WheelBridge.cpp -o WheelBridge.asi -ldinput8 -ldxguid -luser32 -lsetupapi -ladvapi32 -lpsapi
```

For individual tests on Linux x86-64, run the following commands.

```sh
g++ -std=c++17 -Isrc tests/test_mapping.cpp -o test_mapping && ./test_mapping
g++ -std=c++17 -O2 -Isrc tests/test_hook.cpp tests/fake_update.S -o test_hook && ./test_hook
g++ -std=c++17 -O2 -Isrc tests/test_link.cpp -o test_link && ./test_link
for t in ignition driver_input downshift handbrake latency assists tyres padmenu; do
  g++ -std=c++17 -O2 -Isrc tests/test_$t.cpp -o test_$t && ./test_$t
done
g++ -std=c++17 -O2 -Isrc tools/tyre_replay.cpp -o tyre_replay   # replays a research recording
```

| Path | Contents |
|---|---|
| `src/WheelBridge.cpp` | Game script, input worker, feedback, menu and gearbox integration |
| `src/WheelMapping.h` | Steering, pedals, feedback and gearbox calculations |
| `src/WheelHook.h` and `src/WheelLink.h` | Gearbox hook and vehicle identification |
| `src/TyreFeel.h` | Tyre feedback from each tyre's forces, load and wheel speed |
| `src/Assists.h` | Launch control, ignition cut, auto-blip, cruise, limiter and creep |
| `src/PadMenu.h` | The menu on a gamepad |
| `docs/research/` | Where the game keeps tyre forces, loads and wheel speeds |
| `tools/tyre_replay.cpp` | Replays a research recording through the tyre model |
| `config/WheelBridge.ini` | Default settings |
| `tests/` | Tests for input, mapping and vehicle behaviour |
| `tools/input-probe/` | Standalone viewer for wheel axes and buttons |

</details>

## License

GPL-3.0-or-later. See [LICENSE](LICENSE) for the terms and [NOTICE.md](NOTICE.md) for third-party credits and trademark notices.
