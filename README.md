# Wheel Bridge

![Wheel Bridge: racing wheels for GTA VI](docs/banner.png)

**Play GTA VI with a real racing wheel, pedals and shifter.**

Wheel Bridge is a free mod that makes the game understand your wheel. Turn the wheel and the car steers, press the pedals to drive, and feel the road, the corners and the tyres through the wheel. Shift gears yourself with a clutch if you like. Everything is set up from a menu inside the game: no remapping tools or extra drivers. You still need the VODKA runtime with ViceHook, and your wheel's own software (such as MOZA Pit House or Logitech G HUB) for basic wheel settings; see [Supported hardware](#supported-hardware). Pick up a controller any time and the wheel steps aside; touch the wheel and it takes over again.

> **0.8.0-beta, our biggest update yet**, is the latest release: **[Download](../../releases/latest)** · [What's new](#whats-new-in-08) · [Supported hardware](#supported-hardware) · [Install](#install) · [Using it](#using-it) · [Roadmap](#roadmap) · [Report your setup](../../issues/new/choose). Unofficial, single-player only.

### What's new in 0.8

Our biggest update yet: the wheel now feels what the game's tyres are really doing.

- **Tyre force feedback from the game's own tyre data.** Wheel Bridge now reads each tyre's real forces from the game: how hard it pushes sideways and forward or back, the weight on it and how fast its wheel turns. The wheel gets heavier as the front tyres work, goes light at their grip limit or when they lock, and gets heavier under braking. On by default; Force feedback > Tyre force feedback turns it off. [More](#tyre-force-feedback-new-in-08)
- **Driving assists:** launch control, ignition cut on upshifts, auto-blip on downshifts, cruise control and a speed limiter. [More](#driving-assists)
- **ABS pulse** when braking hard, and a **heavier wheel at a standstill** (the tyres scrubbing).
- **The menu on a DualSense or Xbox pad:** hold the touchpad button (Xbox: View + Menu) to open it. Held directions speed up, and sliders fill fast.
- **Logitech and other wheels:** no more MOZA LED scans on other wheels (another cause of stutters with G HUB), LEDs on their own thread, device swaps detected.

Full list: [CHANGELOG.md](CHANGELOG.md).

### What it does

| | |
|---|---|
| **Steering and pedals** | Your wheel and pedals drive the car directly. Steering gets quicker at speed, so lane changes feel natural |
| **Force feedback** | Read from the game's own tyre forces: the wheel gets heavier as the front tyres work, goes light at their grip limit or when they lock, heavier under braking; plus bumps, kerbs, crashes and ABS |
| **Driving assists** | Launch control, ignition cut on upshifts, auto-blip on downshifts, cruise control and a speed limiter |
| **Gears** | Optional manual gearbox with clutch: paddles or an H-shifter, starting in neutral |
| **Driving feel presets** | Seven ready-made feels for any car: Elegy (grippy sports car), Futo (drift car), City (light, easy, manual), Muscle, Supercar, Rally and SUV |
| **On screen** | A speedometer with skins, live telemetry (with each tyre's grip), and rev lights on MOZA wheels |
| **In-game menu** | Press `\` (or hold the DualSense touchpad): every setting explained in plain words, a setup guide the first time, two looks (Racing and Neon) |

## See it in action

![Shifting from 1st to 5th on a MOZA R5 with an H-shifter, the hands in the corner and the game in sync](docs/demo.gif)

https://github.com/user-attachments/assets/1da4ce9a-03c9-48a1-a9f5-b9b06e02ed29

**Full uncut drive (6:37) on YouTube:** from walking to the car to the end of the run, no cuts, with chapters.

[![Wheel Bridge: a full drive in GTA VI with a racing wheel, uncut](https://img.youtube.com/vi/OppZ_-Zfwko/hqdefault.jpg)](https://youtu.be/OppZ_-Zfwko)

<p>
  <img src="docs/menu-preview.png" alt="The in-game menu" width="49%">
  <img src="docs/speedometer-preview.png" alt="The Racing speedometer" width="49%">
</p>

## Supported hardware

| Brand | Models | Status |
|---|---|---|
| MOZA | R5 (other MOZA bases by vendor ID) | **Tested** |
| Logitech | G920 and Driving Force Shifter | [Community report #5](../../issues/5) on 0.6.1 with local fixes; the smoother G920 force timing since 0.7.3 needs testing |
| Logitech | G923 (PlayStation / PC) | [Community report #6](../../issues/6): steering, pedals, clutch, force feedback and shifter work; the cut-outs with G HUB are fixed in 0.7.3 |
| Logitech | G29, G27, G25, Driving Force GT | Detected, **untested** |
| Thrustmaster | T300 RS GT with T3PA GT pedals and TH8A shifter | **Tested by a user** ([#2](../../issues/2)): steering, pedals, clutch, force feedback, shifter |
| Thrustmaster | Other DirectInput wheels (vendor ID 044F) | Detected, untested |
| Fanatec | DirectInput wheels (vendor ID 0EB7) | Detected, **untested** |
| Turtle Beach | VelocityOne Race wheelbase | Detection added in development. [Hardware confirmation pending](../../issues/3) |

Other DirectInput wheels can be chosen by name in the ini (`[Wheel] NameContains=`). Pedals connected as a separate USB device are supported too (`[Pedals] SeparateDevice=1`), and up to three extra devices (H-shifter, handbrake, button box) next to the wheel.

**Rev lights:** the LEDs on the wheel itself work on MOZA wheels. Other brands use the on-screen shift light in the speedometer; Logitech G29/G923 LEDs are on the [roadmap](#roadmap).

**You also need:**

- Windows 10/11 x64
- Game build **1.0.2.1** running under **VODKA 0.7.0**
- **ViceHook 0.3.2** or newer in VODKA's `mods` folder
- A DirectInput racing wheel and its own software (MOZA Pit House, Logitech G HUB, ...)

## Install

**Quick version:**

1. Download the latest zip from [Releases](../../releases).
2. Copy everything in it into VODKA's `mods` folder (launcher: Mods > Open folder).
3. Start the game, get in a car and press `\` for the setup guide.

**Step by step:**

1. Close the game.
2. Download the newest `WheelBridge-<version>.zip` from [Releases](../../releases).
3. Copy `WheelBridge.asi`, `WheelBridge.ini` and the `WheelBridge` folder (speedometer skins) into VODKA's `mods` folder, next to `ViceHook.dll`. In the VODKA launcher you can find it under Mods > Open folder.
4. In the launcher's Mods page, make sure `WheelBridge.asi` is enabled.
5. Start the game with your feet off the pedals.

**Wheel software settings:**
- Set the wheel rotation to 900 degrees as a starting point.
- Turn off the wheel software's own centering spring, so it doesn't fight the plugin's force feedback.
- Keep its damping, friction and inertia low.

**Updating:** copy in the new `WheelBridge.asi` and the `WheelBridge` folder. Keep your existing `WheelBridge.ini` so your settings and button mapping stay.

**Coming from 0.5 or older** (files named `MozaWheelBridge.*`): copy in the new files and start the game twice. On the first start the new plugin switches the old `MozaWheelBridge.asi` off (renamed to `.disabled`) and moves your settings from `MozaWheelBridge.ini` to `WheelBridge.ini`; from the second start on only Wheel Bridge runs. Don't copy the new `WheelBridge.ini` over if you want to keep your settings.

## Using it

| Keyboard | DualSense / DualShock | Xbox pad | Action |
|---|---|---|---|
| `\` (backslash) | Hold the touchpad button | Hold View + Menu | Open or close the settings menu (key changeable: menu > Change menu key) |
| Up / Down | D-pad up / down | D-pad up / down | Move in the menu (hold to go faster) |
| Enter | Cross | A | Open a category, run an action, or start mapping a button |
| Left / Right | D-pad left / right | D-pad left / right | Change a value (hold: it speeds up, so a slider fills fast) |
| Backspace / Esc | Circle | B | Back to the categories; on the first page, save and close |
| Del | | | Put a setting back to its default |

The game also sees the pad while the menu is open, so park before using it.

**Setting up the manual gearbox:**
1. Button mapping: set **Shift up** and **Shift down** by pressing the wheel buttons you want.
2. Gearbox & clutch: run **Detect clutch pedal** if you have a clutch.
3. Gearbox & clutch: turn **Manual gearbox** on.
4. **Save & close.**

The first switch to manual patches one game function. The plugin checks the game code first and refuses on any build other than 1.0.2.1.

**Launch control** (manual gearbox): stopped in 1st, hold the clutch (or the brake) and floor the throttle until "Launch control armed", then let go.

**Cruise control and the speed limiter:** give each a wheel button under Driving assists, then press it while driving (cruise from 20 km/h; the brake or clutch switches it off).

**If the wheel pulls away from center instead of toward it,** get out of the car and set Force feedback > **Invert force direction**.

## Why Wheel Bridge exists

I love Racing Miku and I love racing games. I love driving in real life too, even though I'm honestly not great at either.

When GTA VI came out, I was stunned by how real its roads are. Other drivers follow the rules and use their turn signals, cars have working lights and features, there are road signs everywhere, and the pedestrians are wonderfully unpredictable. It already felt like a real-life driving sim, just played on a controller.

So I wondered: what if it really was one? Sitting at a wheel, working the clutch, flicking the indicator before a turn and driving through that city the way you would for real. That's how Wheel Bridge started.

The **City** preset is my own everyday car, a little Daihatsu Mira Tocot, turned into a manual: the car I drive in real life, now in the game.

## Vision

A sim layer for GTA VI: the wheel, pedals and shifter feel right in every car, and the tools a driver wants are on screen.

Where it's heading:
- **The road through the wheel.** 0.8 reads the game's own tyre forces; next come kerbs, seams and surfaces felt wheel by wheel.
- **Driving together online.** Cruising and racing through traffic with friends on a wheel, the way No Hesi feels in Assetto Corsa, over the port's peer-to-peer sessions.
- **Every way to play the game.** Other port launchers besides VODKA, and the official PC release when it arrives.
- **Racing tools.** Lap timing, HUD layouts you can move and share, and rev lights on every wheel brand.

See the [Roadmap](#roadmap).

## Documentation

The rest of this page is the full reference: every feature in detail, every setting, known issues and how to build it.

- [Features in detail](#features-in-detail)
- [Settings reference](#settings-reference)
- [Known issues](#known-issues)
- [Roadmap](#roadmap)
- [Reporting issues](#reporting-issues)
- [Building](#building)
- [License](#license)

## Features in detail

### Steering and pedals
- The wheel and pedals appear to the game as a **virtual gamepad** created inside VODKA's own SDL3. You don't need any extra driver or remapping software.
- **Active only in a driver seat.** On foot or as a passenger the wheel does nothing, so the character doesn't turn or walk when you touch the wheel.
- **High-speed steering boost:** steering gets quicker as speed rises (up to 300%, default +150% by 80 km/h), so lane changes and corners at speed need less wheel. Parking and slow corners stay the same.
- **Small wheel movements steer.** Deadzone compensation skips the game's built-in stick deadzone, so the first few degrees of wheel rotation already turn the car.
- **Adjustable steering:** gain, deadzone compensation, inner deadzone, inversion and wheel rotation (degrees).
- **Pedal calibration:** automatic rest and full-press detection, or fixed values per axis.

### Tyre force feedback (new in 0.8)
Wheel Bridge reads each tyre's forces straight from the car, as the game computes them: how hard each tyre pushes sideways and forward or back, how much weight it carries, and how fast its wheel turns against the road (found and checked on a rear-wheel-drive and an all-wheel-drive car; [research notes](docs/research/TYRES.md)). The wheel's weight comes from that:
- **Cornering:** the weight builds as the front tyres work and is full at about 80% of their grip.
- **The grip limit:** as the fronts reach their limit the wheel goes light (understeer), before the front washes wide (Light at the grip limit, 50%).
- **Braking** loads the fronts and the wheel gets heavier; **locking them** makes it go light, and the rim judders with the real lock-up.
- **Wheelspin:** a short rumble as the tyres break loose, quiet through drifts.
- **Each car's grip is learned** as you drive (in settled corners, at three speed ranges, since grip grows with speed) and kept, so the second drive in a car feels right from the first corner.
- A car whose tyres can't be read, a bike, or a jump falls back to the estimated feel below, smoothly. Turn it off under Force feedback > Tyre force feedback.

### Force feedback

**Logitech G920** (046D:C262) uses a separate timing option. It limits spring changes to one per 16 ms and targets renewal at 160 ms while quiet or 224 ms while turning. Spring and damper still have a 300 ms effect duration. Set `G920SmoothFFB=0` under `[ForceFeedback]` and reload to compare with the original timing. This setting does not change steering input sampling or wheel strength.
Forces are built from what the car is doing:
- **Realistic steering weight (default):** no pull at a standstill, so the wheel stays where you leave it; moving, the weight comes from cornering and goes light when sliding, with a gentle return when rolling straight. Classic spring and Off are also in the menu.
- **Speed-sensitive self-centering (classic spring style):** light at a standstill, building to full strength at a set speed. Centering uses the wheel's own spring effect, so it's smooth and can't push the wheel away from center.
- **Cornering weight:** the wheel gets heavier as cornering load builds.
- **Grip loss:** the wheel goes lighter when the car slides.
- **Road texture:** vibration over bumps, dirt and rough ground. Fine grain buzzes fast; rough ground thuds slower.
- **Tyre limit:** the weight builds with cornering, peaks just before the front tyres' grip limit, then drops off: the wheel goes light as a warning before the front washes wide (Front grip limit, Front grip drop-off).
- **Engine vibration** (off by default): a hum through the rim that follows the revs and throttle, with a bounce on the rev limiter. Its character follows the engine (cylinders): a smooth inline-6, a lumpy V8.
- **Bumps and landings:** a thump over kerbs, potholes and crests, and a hit when the car lands after a jump, sized to how hard it came down.
- **Gear shift kick:** a short kick through the rim when a gear engages, stronger under throttle.
- **Light when airborne:** the wheel goes light while the car is in the air.
- **Impact kick:** a hit that shoves the car's nose sideways yanks the wheel the same way for a moment (the front tyres are pushed that way), then the counter-steer takes over as the car rotates. It needs a real hit (the car stopping harder than its brakes can), so braking, slides and revving never set it off.
- **Counter-steer:** in a slide the front tyres still grip and turn the steering toward where the car is travelling, so the wheel spins toward opposite lock by itself, the way drifters feel it, instead of just going light. It works from the start with GTA's usual directions; your driving confirms them (or corrects them, if a game build differs) and they are saved.
- **Game rumble:** collisions and other game rumble are passed through to the wheel.
- **ABS pulse:** braking hard at speed pulses the rim (with tyre force feedback: the real lock-up).
- **Standstill weight:** the wheel is heavier to turn when stopped (the tyres scrubbing on the road) and lightens as you roll.
- **Adjustable damper and stiffness** to tune how heavy or loose the wheel feels.
- **Safety:**
  - Forces fade in over a second when you get in.
  - Every effect expires by itself within 0.3 s if the game pauses, freezes or crashes.
  - A runaway guard cuts forces if the wheel keeps accelerating away from center.

### Manual gearbox (optional)
- **Sequential shifting** on two wheel buttons, in the order R - N - 1 - 2 - 3 - ...
- **Neutral** really disconnects the engine: the car coasts and the engine can rev freely.
- **Clutch pedal** disconnects drive at the bite point. With the default 50% bite and 30% travel, release the pedal through 50% for first contact, 35% for half throttle transmission and 20% for full drive. Set **Clutch travel** to 0 for switch behavior. This approximates clutch slip by scaling throttle in manual gears. It does not model flywheel inertia; idle creep is an option under Driving assists (off by default).
- **Drift feedback** uses estimated rear slip to build counter-steer pull and front axle motion to aim it. The pull fades at very low forward speed and in a spin. Adjust Counter-steer in the driving preset. The game still controls tyre grip.
- **The brake only brakes.** To reverse, shift to R and use the throttle. Optional *Brake reverses (stock)* mode brings back the original brake-to-reverse behaviour.
- **Over-rev protection** rechecks a held H-pattern downshift through neutral. It uses road speed and the last coupled gear ratio when available, falling back to engine RPM. Wheelspin can affect the estimate.
- **Starts in neutral:** getting into a car leaves it in N until you pick a gear.
- **Engine stall (optional, off by default):**
  - The engine can stall if you dump the clutch, stop in gear, or lug the engine at very low revs.
  - Restart by pressing the clutch and throttle, or with the Engine button.
- **Gear display:** current gear (R, N, 1, 2 ...) and mode (M/A) at the bottom right. It can be turned off.
- **Affects only your car.** Traffic and other cars keep their automatic gearboxes. Wheel Bridge knows how the game links a car to its gearbox and where the car stands (and checks it on every car), so a car is recognised as soon as its gearbox starts, and keeps its manual gearbox when the game swaps the gearbox mid-drive. Getting back into the same car is instant too.
- **Natural shifting:** the game's own gearbox does the actual shifting, so shift timing, the rev limiter and engine sounds stay natural.

### Driving feel presets
- **All the driving feel works in every car:** tyre limit, engine hum, bumps and landings, shift kick, counter-steer, impact kick and the rest.
- **Presets on top, for any car:** pick one in the menu under **Driving feel preset**: Off (your settings as they are), **Elegy**, **Futo**, **City**, **Muscle**, **Supercar**, **Rally** or **SUV**. It applies to whatever you drive.
- **Customisable:** the values under the preset (weight, return to center, damping, road texture, steering ratio, speed boost, grip limit, AWD pull, counter-steer, engine hum and cylinders, bumps, shift kick, shift point, real steering lock) change the chosen preset and are saved with it. Strength-like values are % of your own settings (100% = the same), so your taste stays the base.
- **Elegy:** a grippy all-wheel-drive sports car feel, tuned after the R32 Skyline GT-R: a heavier hydraulic rack and nose, firm unwinding, a stiff chassis that passes the road through, a smooth straight-six hum, all-wheel drive that pulls the nose straight under power in a slide, a 1.0 g limit with a clear drop-off before it pushes wide, notchy 5-speed shift kicks and a late shift point at 95%.
- **Futo:** a light rear-wheel-drive drift feel, tuned after the AE86: a light, quick rack with lots of road feel, low damping so the wheel spins freely into opposite lock, a strong counter-steer pull the moment the tail steps out, little high-speed steering boost (a predictable rack for drifting), skinny-tyre grip (0.85 g), a buzzy high-revving four, a solid-axle chassis that passes every bump, short direct shift kicks and a shift point at 96%.
- **City:** a light, easy everyday feel, tuned after my own car, a Daihatsu Mira Tocot (a little Japanese kei car), but with a manual gearbox, because mine is an automatic and I wanted to shift: parking-lot-light electric steering that is quick for junctions and calm at speed, a gentle return to centre, soft suspension that filters the road, narrow eco tyres (0.8 g) and front-drive understeer where the wheel goes light, a three-cylinder hum, light shifts and an early shift point at 85%. Choosing it turns the manual gearbox on.
- **Muscle:** a late-60s American V8 coupe: light, over-assisted steering that is vague on centre and slow (3.5 turns lock to lock), a heavy body, period tyres (0.85 g), a tail that steps out under power, a lumpy V8 at idle, heavy clunks into gear and an early shift point at 88%.
- **Supercar:** a modern mid-engine car: a quick, precise rack (2.2 turns), stable at high speed, wide tyres with lots of grip (1.3 g) that let go sharply with little warning, all-wheel drive helping put the power down, a smooth V10, a stiff chassis, fast dual-clutch shift bangs and a shift point at 97%.
- **Rally:** an all-wheel-drive gravel car: a quick rack (2.5 turns) with low damping so it flicks into opposite lock, lots of road feel, loose-surface grip (0.9 g), all-wheel drive pulling it straight under power, strong counter-steer, big thumps from jumps and ruts, a turbo four and dog-box shift kicks.
- **SUV:** a full-size SUV or pickup: slow, light steering (3.6 turns) with a lot of mass behind it, soft long-travel suspension that filters the road, tall all-season tyres (0.75 g) that push wide, four-wheel drive, a lazy V8 and smooth shifts at 85%.

### Setup guide

- **Calibrate pedals** opens the pedal page directly. You can also use **Setup guide → Pedals**. Steering and pedal bars work on foot. Wheel output is muted on the pedal page, so park before opening it.
- **Release all pedals and press Right.** Fully press and release throttle, brake and clutch one at a time. Pause briefly after each release. The guide learns the axis, direction and travel. If two inputs move together, release both and retry. Each pedal needs its own axis.
- **Two pedals:** Press Enter at the clutch prompt to disable clutch input for this profile. Run calibration again or use **Detect clutch pedal** to restore it.
- **Review:** Check the bars and axis names. Release the pedals and press Enter to save, Right to restart, or Esc to cancel. A disconnect cancels unfinished calibration. The active brand profile takes effect without a restart.
- **Separate USB pedals:** First select your pedal controller under `[Pedals]` with `SeparateDevice=1` and a matching `NameContains`, then reload. Axis X is available to pedals when steering comes from another device.

- **First start:** the first time you open the menu, a short guide walks through wheel rotation, steering speed, force feedback, the driving feel preset, your pedals (live bars), gears and the speedometer, each with its setting right there. Skip it with Esc; run it again any time from the menu (**Setup guide**).

### Shifter (H-pattern and sequential)

Shifters plugged into the wheelbase can use the wheel's own buttons. An open gate lasting at least 60 ms selects neutral. A paddle hands control to sequential shifting until another gear is selected. Leave the handbrake released when first connecting it. During the same session a recognized USB handbrake keeps its rest position on reconnect and must return to rest for 60 ms to rearm.
- **Shifters and handbrakes, up to three at once** (tested: Turtle Beach VelocityOne Multi-Shift; Thrustmaster TH8A) are detected alongside the wheel and pedals. Their button ranges start at 64, 128 and 192. Devices are sorted at startup. During play, newly connected devices take a free slot so the other devices keep their button numbers.
- **H-pattern:** map each gear (1-7 and reverse) in the menu under **Shifter**, turn on the manual gearbox, and the gear follows the stick: nothing engaged is neutral. A downshift that would over-rev waits in neutral until the revs drop; reverse engages only when (nearly) stopped. Cars with fewer gears stay in their top gear in 6th and 7th.
- **Sequential:** map Shift up / Shift down to the shifter's sequential buttons; switching the shifter to sequential mode hands the gear back to up/down shifting.
- **Analog handbrake:** a separate USB handbrake (named like one) works with no setup: pulling it applies the game's handbrake. For a shifter with a handbrake mode (VelocityOne), set its axis under Shifter > Handbrake axis; the Button test page shows which device and axis moves when you pull it. Shifter > Handbrake device picks the device by hand if needed. A handbrake that works as a button can be mapped to "A - handbrake".
- **Clutch to shift (optional):** gears go in only with the clutch pressed; without it they grind (a buzz through the wheel). A downshift that would over-rev buzzes while it waits for the revs to drop.

### Driving assists
In the menu under Driving assists (ini `[Assists]`). With the manual gearbox:
- **Launch control** (on): stopped in 1st, hold the clutch (or the brake) and floor the throttle until "Launch control armed", then let go. The revs are held at a launch target (65% of the redline) so the tyres bite instead of spinning up, until 2nd gear or 60 km/h.
- **Ignition cut** (on): upshifting with the throttle held cuts it for 80 ms, so the next gear goes in cleanly.
- **Auto-blip** (on): a downshift off the brake gets a short blip of throttle (rev matching), and no kick in the rim.
- **Creep** (off): with the clutch out the car rolls off at walking pace in 1st, 2nd and R.

With any gearbox:
- **Cruise control** and **speed limiter**: give each a wheel button on the same page. Cruise holds the speed you set (from 20 km/h); the brake or clutch switches it off and the throttle can always ask for more. The limiter caps your speed (50 km/h by default).
- **Counter-steer assist** (off): in a slide, part of the way to opposite lock is added to your steering.

### Car functions on wheel buttons
- **Lights:** headlights (on / off / automatic), high beam, flash to pass (while held), left and right indicators, hazard lights, interior light.
- **Body:** driver door, passenger door, hood, trunk, all windows down or up.
- **Engine on / off** starts the engine with a tap, including after a stall. In the first two seconds after sitting down, hold the button for half a second to turn off a running engine. The same protection applies when the button wakes the wheel from controller use or RPM data is stale. Release a button held through entry before pressing it again.
- **Engine only with its button** blocks the wheel pedals from starting a car when fresh RPM readings confirm it is parked and off. At rest, the bridge waits up to 350 ms for readings, or 1.2 seconds for a car remembered as off. A running reading immediately releases the pedal. The game and other controllers can still start the engine. Entry itself sends no engine commands.
- The horn, look behind, camera and exit vehicle are also mappable, under Button mapping.

### Speedometer HUD
- **Skins:** Racing (default, black, white and red with the Wheel Bridge logo), Racing dash, Dash center, Dash round and Classic, switchable in the menu. Each shows speed, a rev needle, gear (coloured at the shift point), a flashing shift light, AUTO/MANUAL, a NOS bar and warning lights (indicators, headlights, high beam, engine off).
- **Portrait slots:** the racing skins have a spot for your own picture (`portrait.png` in the skin's folder). It moves with the car: it bobs with the revs, hops on gear changes and shakes on crashes (Animate portrait). Optional extras: `portrait_dial.png`, a round picture inside the dial, drawn see-through (Portrait opacity); `portrait_blink.png`, the same picture with eyes closed, which makes it blink; and `portrait_hit.png` / `portrait_excited.png`, shown after a crash and at the shift light or with nitro. None are included.
- **Cute font:** skin text uses Fredoka, drawn from letter images, so a skin can use any font.
- **Off by default:** turn it on in the menu under Speedometer.
- **Settings:** km/h or mph, size, position, opacity, shift light point, hide in first person.
- **Gets out of the way:** fades out on loading screens and when the phone comes up for a call or a message (or dims: With the phone out), and is hidden in the pause menu instead of staying frozen on screen.
- **NOS bar:** the game does not report nitro, so the bar stays full and lit. Turn on **Nitro bar follows nitro** for an estimate measured in game (3 s of nitro, 30 s to refill).
- **Make your own skin:** a skin is a folder in `mods\WheelBridge\skins` with images and a `skin.ini` describing layers. See `skins/default/skin.ini` for the format, and `tools/make-skins.py` for how the included skins are drawn.

### RPM LEDs (MOZA)
- The shift lights on a MOZA wheel follow the car's engine revs: they fill up from "LEDs start at" to "LEDs full at" (% of the redline) and flash at the shift point.
- **Close MOZA Pit House while playing:** the LEDs talk to the wheel base over its USB serial port, which only one program can use at a time. Your wheel settings are stored in the base, so they stay.
- If the LEDs do nothing, try Menu (`\`) > RPM LEDs > LED message type (older or newer firmware).

### Telemetry
- **Pedals and steering:** bars for clutch, brake, throttle and force feedback (red when the force is clipping), plus the wheel position.
- **G-meter:** where the car pushes you, with rings at 1 g and 2 g.
- **Graph:** the last 5 seconds of throttle, brake, steering and speed.
- **Tyres:** each tyre filled by how much of its grip it is using, green, then yellow, red at the limit; blue while it locks, orange while it spins (with tyre force feedback).
- Off by default. Turn it and each part on or off, and set size, position and opacity in Menu (`\`) > Telemetry.

### In-game settings menu
- Open with the **`\`** (backslash) key; change it in the menu with **Change menu key**. All changes apply immediately.
- **With a gamepad:** hold the DualSense / DualShock **touchpad button** (Xbox: **View + Menu**) for half a second to open or close it; the **D-pad** moves and changes values, **Cross / A** selects, **Circle / B** goes back. Using the pad in the menu doesn't pause the wheel. The game sees the pad too, so park first.
- **Categories:** Steering, Force feedback, Driving feel, Shifter, Gearbox & clutch, Driving assists, Speedometer, RPM LEDs, Telemetry, Button mapping, Car functions, Button test.
- **Explanations:** every item shows a short description of what it does, and its default.
- **Two themes** (Speedometer > Menu look > Menu theme): **Racing**, black, white and red with the Wheel Bridge logo (the default), and **Neon**, pink, purple and cyan. Both have icons for every page, switches for On / Off settings, sliders for numbers and a selection that slides between rows.
- **Easy to read:** long pages scroll and are split into small headings; the first page shows each page's state at a glance; a dot marks values you changed. **Del** puts a setting back to its default. Holding a direction repeats faster the longer it is held, and a held Left / Right on a value takes bigger steps, so a slider fills quickly (keyboard or pad).
- **Button mapping:** select an action, then press the wheel button you want for it.
- **Button test page:** shows each wheel button as you press it, which confirms the wheel is connected. This is the only page that shows button presses.
- **Button profiles:** several saved button layouts per wheel brand.
- **Changes save by themselves**, and **Undo** returns to how things were when you opened the menu. A message at the top confirms saving.
- Settings are stored in `WheelBridge.ini` beside the plugin. The menu writes it, so manual editing is optional.

### Reliability

The latency log measures the time from sending throttle to receipt at the game's gearbox. It samples quick presses in a forward gear after 300 ms of rest, ignores braking and reverse, and reports batches of ten. It does not measure display or full pedal-to-screen latency.
- **Automatic wheel detection** by USB ID, with a per-brand pedal layout.
- **Hot-plugging:** the wheel can be connected or reconnected while the game runs.
- **Pause handling:** releases the wheel and the virtual gamepad when the game stops ticking, for example on a pause or the loading screen, and recovers afterwards. Short stutters (up to 1.5 s) are ridden out.
- **Controller and wheel together:** picking up a DualSense or Xbox pad pauses the wheel (no steering, pedals or forces, the game's own gearbox); touching the wheel, a pedal or a button takes over again. Turn it off under Steering > Controller pauses the wheel.
- **Safe reloads:** works with ViceHook's Insert-key reload without stacking duplicate gamepads.

## Settings reference

The default values are a tested starting point. All of them can be changed in the menu.

| Setting | Default | What it does |
|---|---|---|
| Steering gain | 1.3 | How much the car steers for a given wheel angle |
| High-speed steering boost | 150% | Extra steering at speed, where the game cuts steering |
| Boost complete at | 80 km/h | Speed where the boost reaches full strength |
| Deadzone compensation | 24% | Skips the game's stick deadzone so small turns steer |
| FFB strength | 100% | Overall force level |
| Centering | 80% | Self-centering at full speed |
| Centering at standstill | 30% | Self-centering when stopped |
| Full force at | 60 km/h | Speed where centering reaches full strength |
| Full force angle | 90° | Wheel angle where centering force reaches its maximum |
| Stiffness | 55% | How quickly force builds off center |
| Damper | 60% | Resistance to fast wheel movement |
| Cornering weight | 50% | Share of centering that comes from cornering load |
| Grip loss | 70% | How much lighter the wheel gets when sliding |
| Road texture | 45% | Bump and surface vibration |
| Rumble | 70% | Game rumble strength |
| Manual gearbox | Off | Sequential manual with clutch |
| Brake reverses (stock) | Off | Original brake-to-reverse behaviour in manual |
| Engine stall | Off | Engine can stall in manual |
| Gear display | On | Gear indicator at the bottom right |
| Tyre force feedback | On | Weight from the game's own tyre forces |
| Light at the grip limit | 50% | How much lighter the wheel gets as the fronts reach their grip |
| ABS pulse | 30% | Rim judder on hard braking / lock-up |
| Standstill weight | 30% | Extra weight when stopped |
| Wheelspin rumble | 10% | Short rumble as the tyres break loose |
| Launch control | On | Revs held on a launch (manual gearbox) |
| Ignition cut / Auto-blip | On / On | Clean upshifts / rev-matched downshifts (manual gearbox) |
| Creep / Counter-steer assist | Off / Off | Idle creep / steering help in slides |
| Centering style | Realistic | No pull when parked; the wheel unwinds once rolling |
| Engine only with its button | On | Block wheel pedal starts when parked and confirmed off |
| Controller pauses the wheel | On | Picking up a gamepad lets the wheel go |
| Menu theme | Racing | How the menu looks (Racing or Neon) |
| Gearbox log | Off | Logs the gearbox state once a second (for bug reports) |

## Known issues

| Issue | Details |
|---|---|
| Few wheels tested | MOZA R5 and Thrustmaster T300 RS GT have been tested; G923 and G920 users reported results. Tests on other hardware are welcome. |
| Game build sensitive | The manual gearbox only works on game build 1.0.2.1. After a game update it turns itself off until new offsets are found. Steering, pedals and force feedback don't depend on the build. |
| Steering response | The game still applies its own stick smoothing and speed-sensitive steering, so steering at speed is less direct than in a racing sim. |
| Tyre force feedback is new | It reads the game's tyre forces on build 1.0.2.1 (checked on two cars). Other builds, vehicles it can't read, and bikes use the estimated feel (speed, cornering, slip, bounce and rumble). Still being tuned: reports welcome. |
| Gamepad in the menu | The game also sees the pad's D-pad and buttons while the menu is open, so park before using it. |
| Driving assists are new | Launch control, ignition cut and auto-blip are on by default with the manual gearbox; each can be turned off under Driving assists. Reports welcome. |
| Hazard lights | One report shows only the right indicator flashing with Hazard lights; being looked into. |
| Menu keys also reach the game on older ViceHooks | ViceHook 0.3.2 can't take keys away from the game under VODKA, so the menu uses `\` (unused by the game) and its arrows and Enter also reach the game. On ViceHook 0.7 or newer, Wheel Bridge keeps the menu's keys from the game while the menu is open. |
| RPM LEDs | MOZA only for now, and MOZA Pit House must be closed while playing. Other wheels use the on-screen shift light; Logitech G29/G923 LEDs are planned. |
| NOS bar | The game does not report nitro, so the speedometer's NOS bar stays full and lit by default. Speedometer > Nitro bar follows nitro turns on an estimate (3 s of nitro, 30 s to refill). |
| Car recognition | The car link for game build 1.0.2.1 is built in and checked on every car; if it ever stops holding, it is learned again on a drive (a stop, a second stop at least 3 m away, some traffic around). Meanwhile, or for a vehicle type where it does not hold, a car is found from your throttle, which can take a few seconds in traffic. |
| Indicator sides | Left and right indicators may be swapped on some cars. If they are, turn on Car functions > Swap indicators. |
| Exclusive wheel access | Force feedback needs exclusive access to the wheel, so other programs can't send force feedback to it while the game runs. |

## Roadmap

**Done in 0.8:** tyre force feedback from the game's own tyre data, driving assists (launch control, ignition cut, auto-blip, cruise control, speed limiter), ABS pulse, the menu on a gamepad. See [CHANGELOG.md](CHANGELOG.md).

**Next: 0.9, the road through the wheel**
- **Bumps on straights:** a kerb hit is now caught whether or not the car is turning (built; needs testing in the game).
- **Kerbs and seams wheel by wheel:** from each tyre's own load, felt on the side that hit them; a kerb under the left wheels should feel different from one under the right.
- **Surfaces:** asphalt, dirt and gravel told apart from what the tyres feel, not just from the body bouncing.
- **Recording at the game's physics rate**, to measure short hits that the current 10-per-second recordings miss.
- **Tyre force feedback tuned:** the weight curve, the lightness at the limit and the lock-up feel, from your reports, per car type.

**Also coming**
- **Rev lights on Logitech wheels** (G29, G923): an opt-in test first, since the G923's LED command isn't confirmed yet.
- **Hazard lights:** both sides flashing on every car (one report shows only the right side).
- **More wheels tested:** reports from Logitech, Fanatec and Thrustmaster owners ([Wheel test report](../../issues/new/choose)), then tuned starting values per brand.
- **Setup guide, more:** warn if MOZA Pit House blocks the LEDs, test the force feedback direction automatically, "Reset to recommended".
- **A new front page:** a quicker start for new drivers (first drive, wheel check, upgrade and removal), and clips of each feature.

**After 1.0**
- **Online play with friends:** Wheel Bridge working in the port's peer-to-peer sessions, so a group can cruise and race through traffic together on wheels (No Hesi style), with each player's force feedback, gearbox and HUD working as in single player.
- **Other port launchers:** a portable core with a small adapter per launcher (VODKA first; other VIctory-based ports such as LarpCity next; new runtimes once they load plugins), and a "works with" table here.
- **Official PC release:** an adapter for the PC version's script loader once one exists, and the manual gearbox redone for the PC game builds.
- **Lap timer:** a start/finish line set with a wheel button, best lap, splits and a live delta bar.
- **HUD apps you can move and resize** (pedal bars, g-meter, tyres, telemetry graph, a force feedback clipping meter), with saved and shareable layouts.
- **More car function buttons:** sirens and emergency lights, radio, camera views, and a modifier button so one wheel button can do two jobs.
- **New game builds** as they release.

## Reporting issues

[Open an issue](../../issues) and include:
- your wheel and pedal model,
- what you did and what happened,
- `WheelBridge.log` and `ViceHook.log` from the `mods` folder.

For gearbox problems, set `GearboxLog=1` under `[Debug]` in the ini and reproduce the problem first. For pedal problems, set `LogRawAxes=1`. Check logs for personal information (such as folder names) before posting.

## Building

Windows with CMake (MSVC or MinGW):

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Or cross-compile from Linux with MinGW-w64:

```sh
x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -DUNICODE -D_UNICODE -static -static-libgcc -static-libstdc++ -s \
  src/WheelBridge.cpp -o WheelBridge.asi -ldinput8 -ldxguid -luser32 -lsetupapi -ladvapi32 -lpsapi
```

Tests (the mapping math on any platform; the hook machine code on x86-64 Linux):

```sh
g++ -std=c++17 -Isrc tests/test_mapping.cpp -o test_mapping && ./test_mapping
g++ -std=c++17 -O2 -Isrc tests/test_hook.cpp tests/fake_update.S -o test_hook && ./test_hook
g++ -std=c++17 -O2 -Isrc tests/test_link.cpp -o test_link && ./test_link
for t in ignition driver_input downshift handbrake latency; do g++ -std=c++17 -O2 -Isrc tests/test_$t.cpp -o test_$t && ./test_$t; done
g++ -std=c++17 -O2 -Isrc tests/test_assists.cpp -o test_assists && ./test_assists
g++ -std=c++17 -O2 -Isrc tests/test_tyres.cpp -o test_tyres && ./test_tyres
g++ -std=c++17 -O2 -Isrc tests/test_padmenu.cpp -o test_padmenu && ./test_padmenu
g++ -std=c++17 -O2 -Isrc tools/tyre_replay.cpp -o tyre_replay   # replays a research recording
```

**Project layout:**

| Path | Contents |
|---|---|
| `src/WheelBridge.cpp` | The plugin: game script, wheel thread, force feedback, menu, gearbox hook |
| `src/WheelMapping.h` | Steering, pedal, force feedback and gearbox math, with no Windows dependency |
| `src/WheelHook.h` | Machine code for the gearbox function hook |
| `src/WheelLink.h` | Finding a car's gearbox and position from the hook's caller (the car link) |
| `src/TyreFeel.h` | Tyre force feedback: the feel from each tyre's forces, load and wheel speed |
| `src/Assists.h` | Driving assists: launch control, ignition cut, auto-blip, cruise, limiter, creep |
| `src/PadMenu.h` | The menu on a gamepad (D-pad, buttons, held-key speed-up) |
| `src/Ignition.h`, `DriverInput.h`, `Downshift.h`, `Handbrake.h`, `ForceTiming.h`, `Latency.h`, `PedalLearn.h` | Engine button, shifter input, downshift checks, handbrake, G920 timing, latency meter, pedal calibration |
| `config/WheelBridge.ini` | Default settings shipped in the release |
| `tests/` | Unit tests for the math, the hook, the car link, the assists, the tyres and the gamepad menu |
| `tools/tyre_replay.cpp` | Replays a wheel research recording through the tyre model |
| `tools/input-probe/` | Standalone tool that shows a wheel's live axes and buttons |
| `docs/research/` | What the game keeps where: tyre forces, loads and wheel speeds (TYRES.md) |

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Third-party credits and trademark notices are in [NOTICE.md](NOTICE.md).
