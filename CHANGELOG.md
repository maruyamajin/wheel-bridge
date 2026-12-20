# Changelog

## 0.8.1-beta (in progress)

### Road feel and Drift Mode 2.0 combined test
- Sample vertical motion independently of heading to catch bumps on straights.
- Optional Tyre load detail adds a vibration cue from short changes in all four wheel loads. It starts off and adds no directional steering torque.
- Record road test saves up to 45 seconds of local telemetry. See [road test notes](docs/research/ROAD.md).
- Retains the cabin branch fix for releasing old menu key claims on reload.

### Drift Mode 2.0 (unreleased test)
- Adds Simulation, Street Drift and Training alongside Classic.
- Adds linked slides, entry estimates, recovery hints and optional tandem distance.
- Reads vehicle mass where available. Estimates steering load from acceleration and softens countersteering for front saturation or lockup.
- Optional clutch load shapes partial engagement. No changes to the car handling data.
- Replaces the forced ViceHook update prompt with a log note for affected versions.

### Cabin test (unreleased)
- Optional indicator clicks, gear grind and shift beep under Cabin. Volume starts at zero.
- Optional game notifications for driving assists and missing SDL3.
- Register the menu shortcut with ViceHook and fix a crash when changing it.
- Create a local report ZIP from the settings menu. Review the logs and configuration before sharing.
- Reset camera acceleration on stale samples and improve tracking and pedal diagnostics.

### Force feedback limits (menu > Force feedback > Limits)
- **Soft clipping (on, from 80%):** strong forces bend smoothly toward the
  limit instead of stopping at a flat wall, so a hard corner still builds a
  little and the rim never goes dead at the top. It also keeps room for the
  road, kerb, ABS and engine shakes the wheel adds on top (up to 30%), so
  they still come through when you're leaning on the tyres. `SoftClip=0`
  turns it off. The telemetry force bar now turns red only when the force
  you asked for reaches the limit.
- **Steering lock endstop (on, 60%):** past the car's full steering lock
  (where turning further does nothing for your steering speed and the
  current high-speed boost), the rim pushes back like a steering rack at its
  end. It firms up over 6 degrees and glides as speed changes the lock.
  Only with a steering speed above 1x. `Endstop=0` turns it off.

### Cameras (test, menu > Camera, ini [Camera])
- **One button for every camera:** the change camera button (Button mapping >
  Back / View - change camera) goes through the game's car cameras, then
  Wheel Bridge's **cockpit camera**, then the **head-tracked** one (with
  head tracking on), and back to the game. Every game view still comes round
  each time, whichever one you start on. Set how many views the game has
  under Game camera views (3).
- **Cockpit camera:** fixed to the car at the driver's eyes (found from where
  the driver sits in each car), with sliders for field of view, seat forward
  / back, height, left / right and look down. Look behind turns it round.
  It steps aside for the aiming camera and for cutscenes, and comes back.
- **A driver's head that moves** (our own take on what Assetto Corsa's
  NeckFX does): in a drift it turns toward where the car is going; it looks
  a little into corners; cornering, braking and speeding up sway and nod
  it; it holds the horizon steadier than the car leans; and a neck you can
  make looser so it swings past and settles. Each one has its own slider.
- **Your own head hidden:** the camera leaves out what's right in front of
  your eyes (hair, a cap's brim, your face) and keeps your hands on the
  wheel. **Hide the driver** hides the whole driver while the cockpit camera
  shows, and brings them back as soon as it doesn't.
- **The game's own first person, improved:** turn on the game's hidden
  first-person view (VODKA's F7 or Kerosene) in a car and Wheel Bridge
  learns that car's eye point and field of view from it, saves them, and
  takes its place with the head movement and head tracking added. F7 or the
  change camera button gives the game's view back. The phone doesn't count
  (with the phone out the game's camera also sits at the driver's eyes), and
  the cockpit camera steps aside while the phone is out, like it does for
  aiming and cutscenes.
- **Head tracking with opentrack:** in opentrack choose the output "UDP over
  network" to 127.0.0.1 port 4242. Head turn, lean, smoothing and invert
  settings in the menu. Wheel Bridge listens on this computer only.

### Input check (issue #7)
- **No SDL3 in VODKA:** SDL3 is an optional runtime in VODKA, and without it
  Wheel Bridge's virtual controller can't exist, so the wheel's throttle,
  brake and steering never reach the game (pedal calibration, the menu and
  the gearbox still work, which made it look like a pedal problem). Wheel
  Bridge now says so on screen once you sit in a car, and the log says what
  to do: install SDL3 under System > Runtimes in VODKA's launcher, then
  restart the game.
- If Wheel Bridge sends throttle or brake but neither the engine nor the car
  responds, it now says so once on screen and in `WheelBridge.log`. That
  means the game is taking its triggers from another controller, and the
  log line names the usual causes to check: VODKA's controller settings,
  another wheel mod, Steam Input, DS4Windows, a G HUB game profile.
  Steering and clutch can still work then, as they don't use the triggers.
  It only checks a fresh press in a forward gear with nothing (ignition,
  launch control, cruise, limiter, creep) holding the pedals on purpose.

### Newer ViceHook
- **Please update ViceHook** to the latest (0.25.0). Wheel Bridge says so
  once on screen when yours is older (it still runs).
- **The menu on a gamepad no longer moves the game's menus:** while the
  Wheel Bridge menu is open, a newer ViceHook keeps the pad's D-pad, A and
  B from the game. Sticks and triggers still reach it, so park first.
- **Update notices:** `WheelBridge.manifest.ini` (next to the ASI) lets
  ViceHook's own update check tell you when a newer Wheel Bridge is out, if
  you turned that check on in ViceHook. Nothing is downloaded.

### Logitech rev lights (test, off by default)
- **RPM LEDs > Logitech rev lights (test):** lights the five rev-light steps
  on a Logitech G27, G29 or G923 for PlayStation/PC, following the same
  start, full and flash settings as MOZA. Wheel Bridge sends the wheel's own
  rev-light command through its USB connection; G HUB can stay open. The
  G920 and the G923 for Xbox/PC use a different command and aren't
  supported yet. Please tell us if it works on your wheel.

## 0.8.0-beta (2026-12-20)

Our biggest update yet: tyre force feedback from the game's own tyre data,
driving assists, and the menu on a gamepad.

### Driving assists (menu > Driving assists, ini [Assists])
- **Launch control:** stopped in 1st, hold the clutch (or the brake) and
  floor the throttle: it arms. Let go: the revs are held at a launch target
  (65% of the redline, adjustable) so the tyres bite instead of spinning up,
  until 2nd gear, 60 km/h, a lift or a brake.
- **Ignition cut on upshifts:** upshifting with the throttle held cuts it
  for 80 ms, so the next gear goes in cleanly (flat shifting).
- **Auto-blip on downshifts:** off the brake, a downshift gets a short blip
  of throttle (only as far as the clutch is out, so it never pushes the car
  with the clutch in), and no shift kick in the rim. It is cancelled by any
  gear change, braking or leaving forward gears, and never sent while the
  engine button keeps a parked car's pedals blocked.
- **Cruise control** (needs a button): holds the speed you set it at, from
  20 km/h. The brake or the clutch switches it off; the throttle can always
  ask for more.
- **Speed limiter** (needs a button): caps your speed at the set limit
  (50 km/h by default).
- **Counter-steer assist** (off by default): in a slide, part of the way to
  opposite lock is added to your steering. It only ever adds counter-steer.
- **Creep** (off by default): with the manual gearbox, the engine running
  and the clutch out, the car rolls off at walking pace in 1st, 2nd and
  reverse. The game has no idle torque, so the stand-in throttle also revs
  the engine a little.
- Speedometer skins can show `cruise`, `limiter` and `launch` lights.

### Force feedback
- **ABS pulse:** braking hard at speed pulses the rim (30%, adjustable).
- **Standstill weight:** the wheel is heavier to turn when stopped (the
  tyres scrubbing) and lightens as you roll, gone by 12 km/h (30%).

### Tyre force feedback: the game's own tyre data (new, on by default)
Wheel Bridge now reads each tyre's forces straight from the car: how hard it
pushes sideways and forward or back, how much weight it carries, and how fast
its wheel turns against the road (found and checked on a rear-wheel-drive
Cheetah and an all-wheel-drive Elegy; `docs/research/TYRES.md`). The wheel's
weight now comes from what the tyres are really doing. Prefer the older
feel? Force feedback > Tyre force feedback off (or `TyreData=0`). Tell us how
it feels: it is still being tuned.
- The weight comes from the front tyres: it builds as they work and goes
  light as they reach their limit (understeer) or lock; braking loads them
  and the wheel gets heavier.
- Lock-up judder and a short wheelspin rumble from the real wheel speeds
  (wheels off the ground ignored).
- Each car model's grip is learned in settled cornering, in three speed
  bands (grip grows with speed), and kept (`[Learned] TyreSideGrip.*`).
- Losing the tyre values (a jump, a glitch) stops the cues at once and eases
  back to the usual feel; any car whose tyres cannot be read, or a bike,
  uses the usual feel.
- **Tyres panel** in the telemetry: each tyre filled by the grip it uses,
  green to yellow to red, blue while it locks, orange while it spins.

### Menu with a gamepad
- **DualSense / DualShock / Xbox pads drive the menu**: hold the touchpad
  button (Xbox: View + Menu) for half a second to open or close it; D-pad to
  move and change values, Cross / A to select, Circle / B to go back.
  Using the pad in the menu does not pause the wheel. (The game sees the pad
  too: park first.)
- **Hold to go faster**: a held direction repeats, quicker the longer it is
  held, and a held Left / Right on a value takes bigger steps, so a slider
  fills fast (keyboard arrows too).

### Wheels other than MOZA
- **No more MOZA port scans on other wheels.** With RPM LEDs on (the
  default), Wheel Bridge looked for a MOZA serial port every 5 s on the
  input thread whatever the wheel was (seen on the G923 in #6). It now looks
  only when the wheel is a MOZA; other wheels get one log line and the
  on-screen shift light.
- **The RPM LEDs have their own thread**: a slow or stuck port can no
  longer delay steering, only the latest state is ever sent, and a failed
  write no longer counts as sent.
- **A device swap is noticed** even when the number of devices stays the
  same (one unplugged, another plugged in).
- Button assignments on extra devices name the device and its own button
  number ("Extra device 2 ('VirtualMeter-Shift') button 0 ... saved as 128").

### For developers
- `tools/tyre_replay.cpp` replays a wheel research recording through the
  tyre model; `tests/test_assists.cpp` and `tests/test_tyres.cpp` added.
- Reviewed by Codex (OpenAI) before release: the blip fix and tests are
  Codex's patch; the tyre, LED and device findings were fixed from its audits.

## 0.7.3-beta (2026-12-20)

### Logitech wheels (#5, #6)
- **Fixed force feedback and control cutting out every few seconds** with
  Logitech wheels on G HUB. Wheel Bridge listed all controllers every 3 s to
  notice newly plugged-in devices; with G HUB that takes up to a second, and
  the wheel froze meanwhile. It now lists them only when a device is plugged
  in or out.
- **Smoother force feedback on the G920** (experimental): fewer spring
  updates and effect restarts. `G920SmoothFFB=0` in `[ForceFeedback]` goes
  back to the old timing. Thanks to @GPTSol6-1 for the report and
  measurements in #5.
- **H-shifters plugged into the wheel base** (Logitech Driving Force Shifter
  on a G29/G920/G923) now report neutral. Paddle shifts still switch to
  sequential shifting.
- **Pedal calibration is kept for the whole session.** The devices reopen
  after every pause, and a pedal held down at that moment could be taken as
  its resting end, so a released throttle read as full throttle.

### Menu and car recognition
- **The in-game menu no longer freezes the game while it saves.** It rewrote
  every setting (about 150 rewrites of WheelBridge.ini) after each change;
  it now writes only what changed.
- **No more taking a nearby car's gearbox after a game freeze.** After a
  hitch, a nearby car could update before yours and be taken as yours. Wheel
  Bridge now waits until the game is running normally again.

### Engine (with "Engine only with its button")
- **A car whose engine is off stays off until your Engine button.** While
  you get in, the car already reports its engine speed: a running car is
  left running, a car that is off is told not to start by itself. Once
  seated, an engine confirmed off (or stopped with the button) is kept off,
  but only while it is really off: a running engine is never cut.
- **A held Engine button does nothing when you sit down**: release it first.
  In the first 2 seconds, hold it for half a second to stop the engine, so a
  tap while getting in never switches a running car off.
- Cars are remembered on or off when you get out.

### Gearbox and pedals
- A refused H-pattern downshift is tried again while the stick stays in
  gear, also when the engine drops to idle with the clutch pressed.
- Quick clutch releases use your bite point and travel instead of a fixed
  15%.
- A USB handbrake keeps its rest position after a reconnect.
- The latency meter only times normal throttle presses in forward gears.

### For testers
- `[Debug] WheelResearch=1` records car data for the tyre force-feedback
  research (changes nothing in the game).

## 0.7.2-beta

- Entering a vehicle no longer issues an engine stop before seating or on a timer. Fresh RPM overrides remembered state even on same-car re-entry.
- Release a held Engine button after taking the seat. Hold for half a second to stop during the first two seconds, on controller takeover or with stale RPM. A tap still starts a stopped engine.
- Button-only mode limits pedal input when parked and confirmed off. It no longer fights the game or other controllers by repeatedly shutting down an engine.
- The log distinguishes key requests, pedal suppression and a loss of RPM after entry.

## 0.7.0-beta (2026-12-19)

### Your car, found at once
- **The car keeps its manual gearbox when the game swaps the gearbox.** The
  game gives a car a new gearbox now and then while you drive (measured by
  trevorkinzer in #4), and Wheel Bridge lost the car for 2 to 20 s each time
  (stock automatic, dead clutch). Now, on your first drive, it learns which
  part of the car holds its gearbox, from the game code that updates it,
  checks that on other cars and saves it (`[Learned] GearboxLink`). After
  that, the car's new gearbox is taken over in about 0.15 s.
- **Cars recognised as soon as their gearbox starts.** It also learns where a
  car keeps its position (found at one stop, checked at another and on other
  cars; `[Learned] CarPositionLink`). A car you get into is then recognised
  at its first gearbox update, with no need to press the throttle.
- **No learning drive needed:** the link learned on build 1.0.2.1
  (`r14+0x2A8`, `r14+0x290`) ships as the default, so cars are recognised
  at once from the first drive. It is still checked on every car, and
  learned again if it ever stops holding.
- Getting back into the car you left, after its gearbox was swapped while
  parked, takes it at once too.
- Fixed a rare false "the car's gearbox stopped updating" (two threads'
  clocks). The old position-near-the-gearbox probe is removed: it never
  found anything.

### Driving
- Manual clutch travel scales throttle through the bite zone. Lug stalls require at least 85% engagement. Clutch dumps can still stall the engine.
- Counter-steer feedback uses estimated rear slip and front axle travel. Pull fades at low forward speed and extreme angles, with quicker release during transitions.
- **Drift pull guides instead of holding.** In a slide the wheel still pulls
  toward opposite lock, but on a softer spring, so it no longer parks the rim
  at 10 or 2 o'clock in a drift or a U-turn; it fades out at low speed.

- **The engine remembers:** getting in no longer switches the engine off. A
  car you switched off with the Engine button stays off when you come back
  to it; others keep the engine as the game left it.
- **Engine button starts reliably:** it starts an engine that is not running
  and stops one that is (read from the revs), and a second press while the
  engine cranks no longer switches it straight back off.

### Setup and devices
- **Calibrate pedals** from the main menu or the guide. Press each pedal
  once, review the axes and save. Works with inverted travel and an optional
  clutch. Steering and pedal previews also work on foot.
- Separate pedals, shifters, handbrakes and controllers can wake the input
  worker directly. The fallback interval for active devices that require
  polling is 4 ms. Optional controllers share a discovery scan.
- Reconnecting an accessory leaves the other open devices in their current
  button slots. Added recognition for E-Brake and EBrake device names.
- Gearbox position matches require two distinct updates. A timeout rechecks
  the current car and its last update before restarting the search.
- **Picking up a controller keeps the wheel paused** until you use the wheel
  on purpose: turn the rim 10 degrees, press a pedal a quarter of the way,
  press a button or change gear. Pedal noise and a settling rim no longer take
  it back (the log names what did).

- **Latency meter:** the log shows how long a sharp throttle press takes to
  reach the game ("Latency: ..."), measured where the game's gearbox
  receives it, with a summary every 10 presses.

### Fixes
- **Fixed freezes of up to 6 s while driving with "Hide when paused" on**
  (#4). Hiding and showing the overlay no longer waits for the game's window,
  and it only reacts after 1.5 s without the game running (it was 0.4 s, which
  a normal hitch could reach). The setting is now off by default while it is
  tested.
- **Turtle Beach VelocityOne Race wheel is recognised as the wheel** (#3). Every
  Turtle Beach device used to count as a shifter; now only the Multi-Shift does.
- A shifter or handbrake of a wheel brand (such as a Thrustmaster TH8A) is
  never picked as the wheel, and a device named "Wheel & Pedals" is not skipped
  as pedals.

## 0.6.1-beta (2026-12-18, pre-release)

- **Wheel, pedals, shifter and handbrake together:** up to three shifters and
  handbrakes are read at once (it was one), for example a TH8A next to a
  separate USB handbrake. Their buttons are numbered 64+, 128+ and 192+ in a
  fixed order, so existing mappings for a single shifter stay the same.
- **Separate handbrakes work without setup:** a device named like a handbrake
  applies the game's handbrake when you pull it. New setting Shifter >
  Handbrake device picks the device by hand; the Button test page shows which
  device and axis moves.
- Shifters and handbrakes are found when plugged in later, and found again
  together after one is unplugged.
- **The speedometer gets out of the way:** it fades out on loading screens,
  fades to black and character switches, and when the phone comes up for a
  call or a message (or dims instead: Speedometer > With the phone out). In the
  pause menu it no longer stays frozen on screen (Hide when paused).

## 0.6.0-beta (2026-12-17)

- **New look for the menu, in two themes** (Speedometer > Menu look > Menu
  theme):
  - **Racing** (main): black, white and red, the Wheel Bridge logo, Montserrat
    text and spaced capitals for headings.
  - **Neon**: pink, purple and cyan with the Fredoka font.
  - Both: icons for every page, switches for On / Off settings, sliders for
    numbers, a selection that slides between rows, a fade-in when the menu
    opens, a dot on values you changed, a help box and styled
    messages. Drawn from `WheelBridge\menu\<theme>` (tools/make-menu.py);
    without it the plain menu shows.
- The pink and cyan Fredoka fonts now have every character (skins can use
  them for any text).
- **New default speedometer skin, "Racing":** the racing dash in black, white
  and red with the // Wheel Bridge logo and Montserrat numbers, matching the
  menu. The other skins stay in the list; your chosen skin is kept.
- **Reloads (Insert) are clean:** an old copy lets the wheel, the gamepad and
  the LED port go the moment a reloaded copy starts, and stops reacting to
  keys, instead of holding them for seconds.
- **Turn signals cancel themselves** once the wheel has turned toward that
  side and comes back, like the game does, so the speedometer's indicator
  light goes off with them.
- No more on-screen messages for car buttons (engine, headlights, high beam)
  or the gearbox toggle: the car and the speedometer show it.
- No more ViceHook pop-ups at the bottom left (such as "Saved"): settings save
  quietly, and the few remaining messages show only in Wheel Bridge's own style.
- New driving feel presets: **City**, a light, easy kei car (after the Daihatsu
  Mira Tocot) with a manual gearbox (choosing it turns the manual gearbox on);
  **Muscle** (heavy V8, RWD), **Supercar** (mid-engine grip), **Rally** (AWD,
  made to slide) and **SUV** (big, soft, calm).
- High beam stays on: the game used to switch it off after a second (it now
  also turns the headlights on with it, even by day in auto mode).
- The setup guide, the gear badge (bottom right) and the Button test line use
  the menu theme too.
- **Brand-neutral file names:** `WheelBridge.asi`, `WheelBridge.ini`,
  `WheelBridge.log`. Coming from 0.5 or older, the first start moves your
  settings from `MozaWheelBridge.ini` and switches the old
  `MozaWheelBridge.asi` off (`.disabled`); start the game once more after that.

## 0.5.0-beta

Getting in and driving off feels like a real car, the wheel and a controller
share nicely, and the menu is easier to find your way around.

### Getting in and starting
- **Cars are recognised faster.** Getting back into the same car is instant.
  A new car is found by where it stands (learned once from the first car,
  [Learned] CarPositionOffset), or in about a second when it is the only car
  nearby; with traffic it still matches your throttle as before. The log notes
  how each car was found and how long it took.
- **Engine only with its button** (Car functions, on once an Engine on / off
  button is set): an engine that is off - switched off, stalled, or off when
  you get in - stays off until that button. The pedal no longer starts it.
  Loading the plugin (or Insert) while sitting in a running car leaves it on.
- **Manual cars start in neutral.** A connected H-shifter decides the gear from
  the moment you sit down, so the stick in the middle is neutral.

### Wheel and controller
- **Controller pauses the wheel** (Steering page, on by default): pick up a
  DualSense / Xbox pad and the wheel lets go (no steering, pedals or forces;
  the game's own gearbox). Touch the wheel, a pedal, a wheel button or the
  shifter to take over again. "Show wheel / controller switch" puts a short
  message on screen (off by default).
- **Game stutters no longer drop the wheel:** it rides out hitches of up to
  1.5 s instead of going to neutral and back.
- **Impact kick only on a real hit:** the car has to stop at 2 g or harder
  (brakes manage about 1 g), so braking, slides, wheelspin or revving at the
  limit no longer jerk the wheel. Ignored twitches are logged with FeelLog.

### Menu (\\ key)
- Long pages scroll, with "more above / below" hints and a "7 / 27" position.
- Pages are split into small headings (Basics, Pull back to center, Road and
  grip, Slides and crashes...).
- The first page shows each page's state: steering 1.35x, force feedback
  100%, Manual, the skin, buttons set.
- Values you changed from the default are amber; the help line shows the
  default. Del puts a setting back to its default (or clears a button).
- Holding Left / Right speeds up (x5, then x20). Holding a key no longer flips
  toggles back and forth. Esc on the first page saves and closes.

### Speedometer
- Fades in and out instead of popping on and off.
- The gear no longer flicks between 1 and 2 at the rev limit.
- The NOS bar stays full and lit (the game does not report nitro).
  Speedometer > Nitro bar > "Nitro bar follows nitro" turns on an estimate
  measured in game: 3 s of nitro, 30 s to refill.
- New skin values: `nitro_firing`, `nitro_empty`.

### Removed
- The first-person view button (it never worked; use your first-person mod's
  own key). Speedometer > Hide in first person stays.

## 0.4.0-beta (2026-12-16, pre-release)

- First-run setup guide: the first time the menu opens, a few steps set the wheel rotation, steering speed, force feedback, driving feel preset, pedals (live bars), gears and speedometer. Skip with Esc; run it again from the menu (Setup guide).
- Clutch to shift (Shifter menu, optional): H-pattern gears go in only with the clutch pressed; without it the gear grinds (a buzz through the wheel) and stays out.
- A downshift that would over-rev buzzes the wheel while it waits in neutral for the revs to drop.
- Drift meter on the telemetry panel: slide angle, a drift score with a multiplier for holding the slide (up to x5), banked when the slide ends, lost in a crash; best score of the session.

- Shifter support: a separate shifter / handbrake (e.g. Turtle Beach VelocityOne Multi-Shift) is found next to the wheel; its buttons work in every mapping (numbers 64 and up).
- H-pattern gearbox: map gears 1-7 and reverse (menu: Shifter) and the gear follows the stick, neutral when nothing is engaged; over-revving downshifts wait in neutral, reverse only near a stop. Sequential mode hands back to Shift up / Shift down.
- Settings save themselves a moment after each change in the menu, so a reload (Insert, or an update) never loses them. Undo and Close without saving go back to how things were when the menu was opened.
- A shifter plugged in after the game started is found within a few seconds.
- Counter-steer and the impact kick work from the start, using GTA's usual directions; driving confirms them (corners from about 2 degrees/s of yaw count) and would correct them if a game build differs.
- The shifter's analog handbrake works the game's handbrake (Shifter > Handbrake axis); the Button test page shows shifter buttons and which axis moves.

## 0.3.1-beta (2026-12-16, pre-release)

- Fix: the car's turning was under-read (often to a fraction of the real rate at high frame rates), so the cornering weight was too light and counter-steer and the impact kick never learned the game's directions. The turn rate is now measured on the game's physics steps with a high-resolution clock.
- Counter-steer learns from ordinary steering (from about 13 degrees of wheel turn), not only big turns. With [Debug] FeelLog=1 the log shows its progress.
- Engine vibration is off by default (it buzzed all the time); turn it on in Force feedback if you want it.
- Note: corners now carry the weight they were meant to. If the wheel feels heavier than before, lower Cornering weight or Centering a little.

## 0.3.0-beta (2026-12-16, pre-release)

Driving feel for every car, and driving feel presets: Elegy and Futo.

- Not yet tested in game: please report how the new driving feel feels.
- Driving feel presets for any car (menu: Driving feel preset): Off, Elegy or Futo, each customisable and saved with your changes; strength-like values are % of your own settings.
- Elegy preset: a grippy AWD feel tuned after the R32 Skyline GT-R: heavier hydraulic steering and nose, firm unwinding, more road feel, smooth straight-six hum, AWD pull under power in a slide, 1.0 g grip limit with drop-off, notchy shift kicks, shift point at 95%, optional real 936 degree steering lock.
- Futo preset: a drift feel tuned after the AE86: light quick rack with road feel, low damping, strong counter-steer pull, little speed boost, 0.85 g grip, buzzy four, stiff solid-axle chassis, short shift kicks, shift point at 96%.
- Impact kick: a hit that shoves the nose sideways yanks the wheel that way for a moment (Impact kick in Force feedback).
- Counter-steer: in a slide the wheel pulls toward opposite lock (where the front wheels line up with the travel) instead of only going light. The game's directions are learned from your driving first and saved under [Learned].
- Tyre limit: steering weight peaks just before the front grip limit and drops off past it (Front grip limit, Front grip drop-off).
- Engine vibration through the rim, following revs and throttle, with a rev-limiter bounce; character by cylinder count.
- Bumps and landings: a thump over kerbs, potholes and crests, and a hit sized to the landing after a jump.
- Gear shift kick when a gear engages.
- Light when airborne: the wheel goes light while the car is in the air.
- Surface feel: road texture buzzes fast on fine grain and thuds slower on rough ground.
- Fix: the RPM LEDs now get engine revs with the speedometer off (they needed the speedometer or the manual gearbox on).
- Newer ViceHooks used when present (nothing changes on 0.3.2): on 0.7+ the menu's keys are kept from the game while it is open; on builds with the reload handler (newer than 0.9.1) a car stalled by the manual gearbox gets its engine back before Insert reloads Wheel Bridge; the log names the ViceHook build.
- [Debug] FeelLog=1 logs bumps, landings, shift kicks and peak sideways g, for tuning.

## 0.2.0 (2026-12-15)

Speedometer, telemetry, RPM LEDs, car functions and realistic steering feel. Tested on a MOZA R5 with game build 1.0.2.1, VODKA 0.7.0 and ViceHook 0.3.2; some features are new (see Known issues).

- Car functions on wheel buttons: headlights, high beam, flash to pass, indicators, hazard lights, interior light, doors, hood, trunk, windows, engine on/off.
- High-speed steering boost: steering gets quicker with speed (adjustable up to 300%).
- Speedometer HUD with skins (Racing dash, Dash center, Dash round, Classic): rev needle, speed, gear, shift light, estimated NOS bar, warning lights, animated portrait slot (bobs with the revs, hops on gear changes, shakes on crashes, pulses with nitro; optional blink, hit and excited pictures), a see-through picture inside the dial (Portrait opacity), Fredoka font; size, position, units and first-person hiding in the menu.
- Telemetry panel: clutch, brake, throttle and force feedback bars (force feedback turns red when clipping), steering bar, g-meter, and a 5-second graph of throttle, brake, steering and speed. Size, position, opacity and each part in the menu.
- RPM LEDs on MOZA wheels follow the engine revs (start, full and flash points in the menu; needs MOZA Pit House closed).
- Realistic centering style (now the default): no auto-centering at a standstill, the wheel unwinds to center once rolling (caster, full by about 20 km/h), weight from cornering, light when sliding; classic spring and off still available.
- Smoother speedometer: the needle glides between positions, smoothing is frame-rate independent, and the speed number no longer flickers.
- Settings menu opens with the backslash key (was Page Up), changeable in the menu (Change menu key). Saving shows a green confirmation.
- Speedometer and telemetry are off by default.
- Fix: the game's low-health heartbeat rumble no longer shakes the wheel (crashes still do); adjustable in Force feedback.
- Wheel buttons are saved as soon as you assign them in the menu.
- Skins can be hidden from the menu (`Hidden=1` in a skin's `[Skin]` section).
- Known issue: the first-person view button is not working at the moment and is turned off.
- Nitro research scanner ([Debug] NitroScan=1, read-only) for finding the game's nitro value.

## 0.1.0-alpha (2026-12-14)

First public pre-release. Tested on one wheel and pedal setup with game build 1.0.2.1, VODKA 0.7.0 and ViceHook 0.3.2.

- Steering and pedals as a virtual SDL3 gamepad inside VODKA; active only in a driver seat.
- Automatic wheel detection (MOZA, Logitech, Thrustmaster, Fanatec) with per-brand pedal profiles and hot-plugging.
- Force feedback: speed-sensitive self-centering through the wheel's own spring, cornering weight, lighter when sliding, road texture, game rumble; fade-in on entry, self-expiring forces, runaway guard.
- Manual gearbox: sequential R - N - 1 - 2 ..., clutch, neutral, brake-only braking with pedal translation for reverse, refused over-revving downshifts, optional stall, optional stock brake-reverse, gear display.
- In-game menu on Page Up with live settings, descriptions, button mapping and test pages, clutch detection, button profiles per wheel, save and undo.
