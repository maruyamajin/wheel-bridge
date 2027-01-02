# Changelog

## 0.9.8-beta (2027-01-02)

- **Ghost race** (View > Replay > Ghost race, or **Race it as a ghost** in the gallery): choose a drive and race it like a real start.
  - You are taken to the start line, and **3, 2, 1, go**, with a tone for each. **Standing:** you start from a stand. **Rolling:** you start at the speed the ghost had there, and the screen names the gear to take. Or drive there yourself, as before.
  - **Finish line here** and **Start line here** set the race while you drive along the ghost's road.
  - **You can hit the ghost:** it is solid, but nothing moves it off its line. It turns solid once there is air between you, so the two cars never start inside each other.
  - A red dot on the minimap, and a mark above the ghost with the metres between you. Out of the picture, an arrow says left or right. The finish has them too.
  - Times at a third and two thirds of the way, a score (You 2 : 1 Ghost), **Race again**, and if you like the next race by itself after 5 seconds.
  - Each of these can be switched off. **Empty road in a race** keeps new traffic away.
- **Your last drive is saved by itself.** It is written to a file while you drive, in the background, so it is still there after the game closed or crashed. The gallery shows it as **Last drive (autosave)**, with the drive before it. **Save the last drive by itself** in View > Replay switches it off.
- **A replay brings its own car.** You no longer have to sit in the car of the drive: it is made as it was (model, paint, wheels and tuning are saved with the drive), you watch in it, and your own car waits for you. It works from on foot too. Replays saved before this have the model only.
- **Race any ghost in any car.** The ghost comes in its own car.
- **Engine sound** (View > Cabin > Sounds, off by default): an engine of our own over the game's, made from your car's real revs, throttle and load. 4 cylinders, boxer, 6, V8, V10 or V12, or chosen by the car. The exhaust crackles when you lift, and it is duller from inside the car. Made live, no sound files. The game's own engine stays: it has no volume of its own.
- **Radio off** (same place): your car's radio is switched off and stays off.
- **Racing hands** (on with the **Racing ready** profile, or View > Cabin > Racing hands): the driver's hands never let go of the wheel, as in a race car with short steering, and every gear is a pull at a paddle. As far as 100 degrees the wheel in the car turns exactly as yours, beyond that less and less, up to about 135. Only the picture.
- **Phone cameras** for replays and for driving (TV cameras, or **C** in a replay): your drive as somebody would film it with a phone.
  - **Phone by the road:** hands that shake, follow the car a little late and zoom in steps. **Phone in the car:** the passenger films the road, your hands, the dashboard and you.
  - **Phone: shaky hands** sets how much. **Phone held upright** films a replay in 9:16 with black sides, for Shorts, Reels and TikTok.
- **Inside the car in a replay:** press **N** (or the steering wheel in the row of tools) for the eight recording views: passenger seat, over the shoulder, wheel and hands, the driver's face, gear stick, pedals, rear seat and dashboard. **K** keeps one from that moment on, as with the other cameras. The steering wheel, hands and pedals move as they did in the drive, if it was driven with a wheel.
- **cnf works** (confirmed with `ee424ca0e9`). The game there listens to another controller, as in Larp More Better, so the car's own pedals are pressed. It loads no mods by itself, so there is a small loader of our own for it in `extras/cnf`, and a zip for cnf with everything in its place.
- **Replays have the weather of then.** After a storm the game goes on naming the rain for minutes while the sky has long been clear, and a replay of a dry drive was shown in the rain. Now both weathers and how far the change had got are kept, and the replay follows them. Replays saved before this keep the old guess. Version 0.9.7 and older can't open replays saved from now on.
- **Cars that weren't there then fade out** of a replay in half a second. Before, they were gone from one picture to the next, which looked like a flicker.
- **Car radar redone:** the other cars glide without stutter, turn smoothly as they really are, and trucks and buses have their real length. Cars and the orange glow come and go softly instead of blinking, and the car beside you is drawn in orange. A car the game can't be asked about for a moment stays on it, and the overlay has much less to paint again.
- **The wheel in the car fights like yours** (View > Cabin > Wheel shakes with the forces). It already turned 1:1, but your hands hold the real rim, so the forces were hardly seen. Now it kicks over kerbs and trembles on rough road, in a lock-up and with the front tyres at their limit, and the driver's hands go with it. Only the picture: your steering and force feedback stay the same. 100% by default, 0 = calm.
- **Telemetry background** (View > HUD): how dark the box behind each telemetry block is. 0 = no box at all, only the lines and numbers over the game. The 5-second graph draws joined lines now, not loose dots.
- **R and D on the paddles** (#12, off by default): in an automatic car the brake pedal no longer has to double as reverse. Standing still, the left paddle picks reverse and the right one drive, and the brake only brakes. Turn on **Paddles pick R and D** under **Gearbox & clutch**.
- **Getting in a car with a PlayStation controller** (#13): on some PCs Triangle did nothing on foot, seen with a DualShock 4 on Bluetooth with Steam. The controller is now copied into the virtual one only once it has really been read. If a button still does nothing while you walk, **Controller on foot** (Steering) can turn the copying off or put the virtual controller away until you drive.
- **USB pedals beside any wheel** (#13): a set we know, such as Simjack Pro, Heusinkveld or Thrustmaster T-LCM, is found by itself, also with a MOZA, Logitech or Fanatec wheel. Calibrate it once with **Calibrate pedals**. `FindKnown=0` under `[Pedals]` turns this off.
- **Mirror checks** (View > Camera > Mirror checks): in Wheel Bridge's first person, hold Look left, Look right or both together to look at what is behind you, and let go to be back. **Rear cameras** on: a camera at that side looks back, over the whole screen. Off: your view turns to the car's own mirror glass. Ctrl+Shift+Left, Up and Right do it from the keyboard. **Mirror buttons** is off by default, as your look buttons then no longer turn the head.
- **The shift light is right from the first moment in every car.** Until Wheel Bridge has learned a car's engine, the light uses the speeds at which the game's own automatic shifts, read for each gear.
- **Force timing in the log:** once a minute of driving `WheelBridge.log` says how often the game gives new values, how old they are when a force goes out (middle, 95% and 99%), and how often the force is at its limit. Only counting happens in the force loop.

## 0.9.7-beta (2027-01-01)

- **Car setup** (Driving > Car setup, new, test): change how your own car really drives. Brake strength and balance, handbrake strength, tyre grip, wheelspin at low speed, and the length of all gears or of each one.
  - Each car model keeps its own setup, and the other cars on the road stay as they are. **This car back to stock** sets it all to zero.
  - Off by default. Switch it off, or get into another car, and the car is stock again. Gears change when the car stands still.
  - **Replays remember it:** the gallery says whether a drive was with a changed car, and **Compare with another** tells you when only one of the two was.
  - Always off in multiplayer (VI:MP). Needs ViceHook 0.30 or newer. What a car doesn't let us change is named in `WheelBridge.log`.
- **Cars without fixed gears (CVT) drive as automatics by themselves.** Choose Manual under **This car gearbox** if you want to shift one anyway.
- **Force feedback no longer goes missing until a restart** (#12). Holding the wheel at full lock for 3 seconds, as when you turn out of a tight spot, switched the centering off for good and left only vibration and damping. Now it eases while you hold the lock and comes back as you turn out of it. Only a wheel that keeps falling back into the same lock still switches it off, and then just until you get into a car again.
- **Direct input stays on** (#12). After a hard crash the front wheels don't follow your wheel exactly, and that was taken for a fault. Once it has worked in a session, it stays on. If it has to stop in one car, the next car gets a new try.
- **Logitech G923 (PlayStation/PC) rev lights** (#12, test): the command went to the wheel's second USB interface, which refuses it. It goes to the right one now. We have no G923 here, so please tell us if they light up.
- **Futo: the car no longer comes apart** when you drive with a wheel. Where the gear stick has no name in the game, Wheel Bridge took the car's own root for it, so each gear change tilted the whole car's parts. The root is never taken now, and the stick is looked for beside the steering wheel.
- **A damaged car no longer turns your wheel while it stands.** With a burst front tyre or a bent corner the pull to that side went on when parked, and with nothing to hold the rim it turned itself to full lock. The pull comes with the rolling now. (In every version since 0.9.2.)
- **Hands on the wheel in the Futo:** the steering wheel's place had been saved while the car was being tilted, so both hands held air 5 cm beside it. A saved place that doesn't fit is measured again.
- **First person from the driver's seat in every car:** in some cars (the Futo) the eyes were learned from another camera and the view sat between the seats. Eyes that aren't behind the steering wheel are forgotten now and worked out again.
- **No false "throttle doesn't respond" warning** in the moments when the game's own pedals can't be read.
- **A second wheel mod** (new): Wheel Bridge notices when another mod with force feedback is loaded and says so in two short messages when you start driving. Two of them on one wheel work against each other. It goes by what a mod can do, not by a list of names. Switch it off with **Warn about a second wheel mod**.
- **The on/off switch** sits at the top of the menu now and looks like one on a phone. Switched off, everything else in the menu is greyed.
- **Replays work while Wheel Bridge is off:** your last minutes are still kept, and the replay gallery opens from the menu, the keyboard and the controller. The wheel stays let go meanwhile.
- **Button names follow you:** the menu, its descriptions, the setup guide and the replay screens name the buttons of whatever you pressed last: keyboard, PlayStation or Xbox controller.
- **Tequila** and **Suspect** are known by name, with their own help text for SDL3.

## 0.9.6-beta (2026-12-30)

- **Replay gallery** (new): your last drive and every saved replay on one full screen, while the game stands still behind it, as in a pause menu. Open it with **R1 + D-pad down** on a DualSense (Xbox: View + D-pad down), **Shift + the menu key**, a button of your choice (Button mapping > Camera buttons), or from the first page of the menu. You don't have to stop first.
  - Every replay has a picture: a photo from the first time you watched it, or a map of the way you drove, with its drifts and hits.
  - **All, Favourites, Drift, Recent,** and sort by date, length, drift angle or speed. Give a replay a name, make it a favourite, see how much space they take. Works with the D-pad, the left stick, the keyboard and the mouse.
  - **Best moments:** best and longest drift, biggest save, reverse entry, cleanest switch, fastest launch and clutch kick, found in the drive itself. Choose one to watch just that part.
  - **Compare with another:** two drives along the same road, metre by metre: the time between them, speed, steering, gas, brake, angle, revs and gear, and where they first differ.
  - **Drives aren't lost any more** when the car is teleported, changed or respawns: the last four are kept as **Earlier drive** until the game closes. A pause at speed or a long hitch no longer cuts a drive in two.
- **Replay** (View > Replay, new): your last minutes of driving once more, with your own car on the real road, filmed by the TV cameras. Stop, choose **Watch the replay**, and the car goes back to the start and drives the same line again by itself.
  - **A new replay screen:** one thin line across the bottom shows the drive, its drifts, hits and jumps, the clip and your cameras. **Up** opens a row of tools. It goes away by itself, so a screen recording stays clean; H hides it for good.
  - Pause, 5 seconds back or on, slow motion (1/2 and 1/4), twice as fast, the next camera, and jumps to the next or the last mark. From the keyboard, the controller or the wheel.
  - **Your controls are off while it plays,** as in the pause menu: no revs and no steering from your controller, wheel or keyboard. While it is paused, slower or black there is no sound, and the radio is off all the way.
  - **Your own cuts:** set which camera films from which moment on. **Free camera:** stop the replay, fly around the car, and keep that place as a camera that follows it. Between two of those the camera can **glide** (M).
  - **Clip and loop:** choose a start and an end and let it play again and again.
  - **Save replays** and watch them another day, in the same kind of car. They are files in `mods\WheelBridge\replays`. Dents are not in a saved one.
  - **Ghost car:** race a see-through copy of your car on your last drive or on a clip, with the time between you on the screen. A faster run is the new ghost, or the one you chose stays (**Keep this ghost**).
  - The other cars are there too: up to 24 at a time (12 unless you change it) that were around you drive the same way at the same moment, in their own colours, with a driver. **Other cars** sets how many; none gives you an empty road. They are made before the replay starts, fade in and out instead of popping up, follow their recorded way exactly, and the game's own cars that weren't there then are out of sight until the replay is over. None of them is deleted.
  - **Damage when it came:** the car starts in the shape it had then and gets each dent at the same moment again. Smoke and tyre marks come from the wheels, which get the same steering, gas, brake, handbrake and gears as in the drive.
  - The light and the weather are the ones of then. At the end you get your car, its nitro and fuel, the time, the weather and everything else back as they were.
  - If the game ever stops during a replay, the other cars and the damage are off at the next start; switch them on again under View > Replay.
  - The last 3 minutes are kept (1 to 10, as you set it), in memory only. **Replay on / off** can be a wheel button, a key or two controller buttons.
- **TV cameras** (View > Camera, new): your car filmed from outside while you drive, cut like a race broadcast.
  - **Director** mixes everything and cuts by itself. **Trackside** puts cameras beside the road, some low, some up high, that follow the car, zoom with it and hand over when it has gone by. **Drone** flies behind or beside. **On the car** shows the wheels, nose, roof and tail, and **Wheels** stays on the wheels.
  - They find their own places on any road: on the ground, beside the lanes, with the car in sight. In a tunnel or a tight street the drone or a car mount takes over.
  - **Next TV camera mode** (Button mapping > Camera buttons) can be a wheel button, a key or two controller buttons. **Longest TV shot** and **TV zoom** set the style, and **Hide the HUD while recording** works here too.
- **Switch Wheel Bridge off without removing it** (first page of the menu, or **Ctrl + the menu key**): the game plays as if it weren't installed. The wheel, the virtual controller, the gearbox, the camera, the driver and the screen all go back to the game. Your settings stay, and it stays off after a restart until you switch it on again.
- **Larp More Better: steering and pedals work with a controller plugged in.** That runtime lets the game listen to one controller only, so a DualSense could leave the wheel recognised but without effect in the game. **Direct input** now comes on by itself there, and wherever the game ignores the virtual controller. It carries steering, gas, brake, reverse, handbrake and the horn (gas and brake press the car's own pedals, with ViceHook 0.29.2 or newer), and no longer switches itself off when it is the only way in. Thanks to imitenotbecrazy for the report.
- **Look where you slide stays with a big drift:** when the car came round to almost fully sideways the view jumped straight ahead in the middle of the drift. Now it keeps looking where you slide, even a little past sideways, and turns back as the drift ends.
- **Less work each frame, most of all on Larp More Better:** a safety check made several times a frame could take milliseconds there. It is replaced by a quick one.
- **Playing with a controller:** while a controller drives, the driver, the steering wheel in the cabin and the gear stick are the game's own again. Before, the cabin wheel stayed frozen at the angle of your real wheel, and **Driver sits still** kept holding the driver, on motorbikes too.
- **Less work each frame with a controller:** Wheel Bridge's camera and driver code rests after three seconds of controller driving in the game's own views. In one player log it took about 12 ms of every frame in one vehicle.
- **Car radar in busy streets:** it could miss the cars right beside you when the game had more than 64 vehicles about. Now it finds all of them, with less work each frame. The same goes for the distance to the other car in a tandem drift.

## 0.9.5-beta (2026-12-28)

- **Profiles** (new, first page of the menu): switch how everything drives and feels in one go.
  - **Easy drive:** for the city. Automatic gears, light and calm steering, ABS and traction control, with kerbs, bumps, tyres and wet roads still felt.
  - **Drift ready:** a wheel that spins freely into opposite lock, manual gears, no assists.
  - **Racing ready:** a direct steering ratio worked out from your wheel's rotation, True tyres, manual gears with auto-blip.
  - **Your own:** save as many as you like, name, change and delete them. Each is a small file in `mods\WheelBridge\profiles` you can share.
  - **Next profile** (Button mapping > Car buttons) can be a wheel button, a key or two controller buttons. It works while the car stands still.
  - Wheel strength, rotation, directions, pedals and buttons are never part of a profile. What you had before a switch is kept as **My last settings**.
  - Manual gears wait until there is something to shift with, so a profile never leaves you stuck in neutral.
- **Setup guide:** picks a profile for you to start from, and has three pages to map your buttons (shifting, car functions, view and game). All of it can be skipped, and run again from Setup & tools.
- **DualSense effects** (Wheel & force feedback > DualSense, new, off by default): for driving with the controller, with or without a wheel connected.
  - The brake trigger gets heavier the further you press and shakes as the tyres lock. The gas trigger shakes while they spin, buzzes on the rev limiter and kicks on a gear change.
  - The light bar and the five small lights are a shift light, set by each car's own shift point.
  - The game's own rumble is left alone. Works over a USB cable in every runtime; Bluetooth is a separate test switch.
- **Manual gears with the DualSense** (Wheel & force feedback > DualSense, new, off by default): shift with Touchpad + R1 and Touchpad + L1, or pick single buttons. The clutch works by itself, a downshift that would over-rev is refused, and reverse stays as in the game: stop, then hold the brake. Works without a wheel and when the controller takes over from one.
- **Smoother head swing:** the head no longer copies every small twitch of the car, which looked choppy. New **Swing sensitivity** and **Swing smoothness** (Camera), and **Head turn limit** goes down to 2 degrees. In a drift the head now turns toward where the car is going, like other head cameras: drifting left you see more to the right. Before, it looked into the corner; **Look where you slide** below 0 brings that back. The old **Head swing** percentage is now called **Loose neck**.
- **Driver sits still** (View > Cabin, off by default, new): none of the game's own driver animation is left: no arm on the window, no leaning, no crash moves, in every view. With **Hands turn the wheel** on, only the hands move.
- **Quick shifts** (Gearbox & clutch, on by default, new): the game waits 0.08 to 0.35 seconds inside every gear change, depending on the car, and the old gear keeps pulling until then. Manual gears skip that wait now, for the H-pattern, paddles, sequential and the DualSense. The automatic is unchanged.
- **Rev-matched shifts** (Gearbox & clutch, new): with **Clutch to shift** on and an H-pattern shifter, a gear also goes in without the clutch when the revs fit it. Going up, lift and let them fall; going down, blip the throttle in neutral. Wrong revs still grind. A matched gear goes in with a softer kick. Paddles and sequential shifts still need the clutch. The idea is from [ikt's Manual Transmission](https://github.com/ikt32/GTAVManualTransmission) for GTA V; the code is our own.
- **Gyro steering with the DualSense** (Wheel & force feedback > DualSense, new, off by default): tilt the controller like a steering wheel. Level is straight ahead and it doesn't drift. The left stick still works. Use a USB cable.
- **Looking around is quick now:** the view goes there in about a tenth of a second and is back just as fast when you let go, also with Head swing on. Before, it waited for the head's slow swing to finish first.
- **Look at the corners:** on the wheel's D-pad, up + left looks to 10-11 o'clock and up + right to 1-2 o'clock. First person now switches when you tap up and let go, so rolling over up doesn't change the view.
- **First person with a controller:** the right stick turns the view and R3 looks back, with Head swing on or off. The camera and look keys you mapped to keys or button pairs work with a controller too.
- **Make your own speedometer:** a skin no longer needs pictures.
  - **New step-by-step guide:** [Make your own speedometer](docs/MAKE-A-SPEEDOMETER.md), for people who don't code. Two new skins, **starter** and **starter-digital**, are there to copy.
  - **Shapes:** needles, arcs, bars, rows of lights, dial marks, boxes, lines and circles, all from a few lines of text. A picture can also fill up with a value.
  - **Many more values:** power, torque, boost, steering, handbrake, g-forces, drift angle, trip, range, clock, profile and more.
  - **Rules and sums** such as `speed_kmh > 200` or `engine_temp * 1.8 + 32`, several values in one text, and your own font files.
  - **Changes show at once** while the Speedometer page is open. Mistakes are listed on the screen in plain words.
  - Skins made before this look exactly the same.
- **Minimal** (new speedometer skin): gear, speed and one thin rev line that turns red at the shift point, with nothing behind them. Asked for by Sphainktaire.
- **Smoother menu:** its letters were loaded from the disk again on every redraw. They are kept ready now. The mouse pointer moves at your monitor's rate instead of the game's script rate.
- **Throttle, brake and steering on the speedometer** follow the controller too, not only the wheel.
- **No more false "No throttle response" messages** in a slide, after a crash or while the game loads. Wheel Bridge now looks at the throttle the game itself has, and only warns when yours really doesn't arrive.
- **Picking up a controller turns the wheel off at once:** any button, the D-pad or a stick pushed more than half way. Before, it was ignored for a second after you last used the wheel, and sticks never counted. The wheel also no longer comes straight back while the rim or a pedal settles. New **Wheel waits for a button** (off by default): the wheel stays off until you press a button on it.
- **Simagic bases: the centering really works now.** Their firmware ignores the centre point of a spring ([found by the simagic-ff project](https://github.com/JacKeTUs/simagic-ff)), and that is how Wheel Bridge sent its force. The wheel felt floaty, and strength, style and Center weight changed almost nothing. These bases now get a direct force.
  - The first time you sit in a parked car, the wheel nudges itself to find which way it turns. Take your hands off for three seconds.
  - Overall strength then starts at 35% at most, because you'll really feel it. Raise it step by step.
  - Other wheels work as before. **Centering sent as** (Force feedback) lets you try the direct force on any wheel.
  - Reported with drive recordings and tested on a Simagic Alpha EVO by Sphainktaire.
- **Center weight and Full force at angle say "slides only" with True tyres,** which has no spring for them to shape. The log now names the centering style and each force setting you change.
- **True tyres works by itself:** with **Tyre force feedback** off it silently became the Realistic style. It now reads the tyres either way.

## 0.9.4.1-beta (2026-12-26)

0.9.4.1 puts a driver behind the wheel: hands, feet and a look around in first
person. More wheels and pedals work by themselves.

- **Use the game's own camera** (View > Camera, new, off by default): over Wheel Bridge's first-person camera the game makes the picture brighter the faster you go. With this on, first person uses the game's own camera, where the light stays right. The way to ask for it comes from VODKA, and its field of view is VODKA's setting. Seat, field of view and head swing are for Wheel Bridge's camera only. Where the game's camera can't be had, Wheel Bridge's is used by itself.

- **PXN VD4:** recognised without any setting, and starts at 20% strength like the other direct-drive bases.
- **More wheels recognised:** Logitech G Pro (PlayStation/PC), G923 and G29 in console mode, MOMO Racing, VRS R295 and PXN V900.
- **Wheels that aren't listed:** when no listed wheel is connected, a force feedback device that says it is a racing wheel is used, starting at 20% strength. The log asks you to report it.
- **Pedals that need calibrating:** a message says so when the gas or brake pedal can't be found, instead of the pedal silently doing nothing.
- **USB handbrakes that report only when they move** (an Arduino, for example): the handbrake no longer stays on until the first pull. Reported with a diagnosis by BuckFitty (#11).
- **Look around from the wheel:** set **Wheel D-pad** (Button mapping > Camera buttons) to Look around, then hold left, right or down to look there. Up switches first person. Look left, Look right and Look back can also be wheel buttons, keys or controller combos. Works in first person and in the game's own views; **Look angle** sets how far.
- **ABS and traction control** (Gearbox > Assists, off by default): Sport or Street, from the game's own wheel speeds. They let a tyre slip more in a straight line and less while you steer. In this game a locked or spinning tyre still has the most force, so they are there to keep the car steering, not to stop sooner. The ABS pulse in the rim follows it, and skins can show `abs` and `tc` lights.
- **Driver animation** (View > Cabin, off by default, new): in first person the driver's hands hold the wheel and turn with yours, and none of the game's own driver animation is left (arm on the window, leaning, looking about). On a big turn they let go one at a time and take hold again, and open when the wheel spins by itself. A hand goes to the gear stick for a shift, and the feet work the gas, brake and clutch.
- **Undo the game's steering help** (Steering, off by default, new): the game turns the front wheels 20 to 40% less than you steer, and toward where the car slides. This adds back what it takes away, measured live from the front wheels; the game itself isn't changed. The hidden help was found by Martin (MT6).
- **Hide the driver's head** now leaves out the head itself, so no hair or face shows in first person. Before, it only cut away what was closest to the camera.
- **Every car its own seat:** first person waits until the driver sits still before it takes the height of their eyes, and remembers it for that car. Before, it could be taken while they were still sitting down, so the view was too low. **Seat** and **Hands** positions you set are kept for each car too.
- **Hide when paused** takes the speedometer away 0.6 s after the pause menu opens (was 1.5 s).
- **Hands in any first person:** the driver animation and the hidden head also work in the game's own first person and in other mods' (Kerosene).
- **Calmer hands:** they stay on the wheel in small and medium turns, roll round the rim instead of folding at the wrist, and move half open. A watch or bracelet stays on the driver's wrist.
- **Shift paddles:** in a car with no gear stick, the driver's fingers pull a paddle when you shift: right hand up, left hand down (**Hands shift gears**).
- **The 1:1 steering wheel** remembers each car model, so it works right away the next time you drive one. It can no longer learn to turn the wrong way, and other cars of the same model nearby don't turn their wheels with yours.
- **True tyres in a slide:** with the tail out it now uses the Realistic style's force and its **Counter-steer pull**, and goes back to the tyres' own force when they grip. Before, the wheel was almost dead in a drift.
- **Center weight** (Force feedback > Pull back to center): for steering that feels floaty around center, the pull builds from the first degrees. Off (0) by default. Reported with a drive recording by a Simagic Alpha EVO owner.
- **Pedals on a Simagic base:** gas, brake and clutch use the right axes without calibrating. Before, the brake could act as the gas.
- **Simsonn Pro X Ultra pedals** are found by themselves next to a Simagic or other direct-drive base (#10).

## 0.9.3-beta (2026-12-24)

0.9.3 reads your car's real engine from the game: torque, boost, fuel and nitro,
on the dash, in the sound and through the rim, with a wheel or a controller.
Needs ViceHook 0.29.2 or newer for all of it.

- **True tyres** (Force feedback > Centering style, optional): the steering pull comes from the force on the two front tyres as the game has it, instead of a centring spring. It builds in a corner, goes light just before the front slides and turns into a slide by itself. New with it: **Torque steer and brake pull** and **Parking twist** (Simulation).
- **Recording views** (View > Camera): eight fixed cameras inside the car for filming, over any view you drive in. **Next recording view** (Camera buttons) switches while you drive; each view can be moved, turned and zoomed and keeps its place; **Cut to the next view every** changes them by itself, and the HUD can be hidden in them.
- **Damage feel** (Force feedback, 60%): a hard hit bends the corner it lands on. A bent front corner pulls the steering toward its side, more with speed, and the wheel wobbles once per turn; a burst front tyre pulls hard. Until the car is repaired or you change car.
- **Kerbs and speed bumps hit harder:** a strike now also jolts the rim (Bumps & landings), the rear wheels too; the kerb pull and front thump last longer.
- **The Multi-Shift's handbrake axis** is ignored once its buttons are used (H or sequential), so switching it out of handbrake mode can't hold the car. Detect handbrake needs a pull and a release.
- **First person:** no motion blur by default (Camera > Motion blur).
- The small gear box at the bottom right is gone; the gear shows in the speedometer.
- **The DualSense always reaches the game.** VODKA reads one SDL pad at a time and could pick Wheel Bridge's virtual pad after a reload, leaving the controller dead. While the wheel isn't driving (controller in use, or on foot) the PlayStation pad is now copied into the virtual pad, also with no wheel connected, where it opens and drives the menu too. Without a PlayStation pad the virtual pad is removed after 3 s with no wheel, and an Xbox pad still drives the menu.
- **No wheel connected** (a controller alone): the manual gearbox steps aside after 3 s and the game's own gearbox drives, instead of holding the car in neutral with no pedals or shifter to put it in gear.
- **SimHub output** (HUD > Telemetry > SimHub, off by default): your car as Forza Horizon packets to SimHub on this PC (127.0.0.1 only), about 60 a second, for SimHub dashboards, phone and tablet dashes (Dash Studio > Open in phone or tablet), shift lights and bass shakers. Pick Forza Horizon 5 in SimHub with the same UDP port (5300 by default). Revs, idle, redline, gear, engine torque and power, a turbo's boost, the driven wheels, pedals and steering are the game's own values, with a wheel or a controller; suspension compression per wheel too. What can't be read is sent as 0, and nothing is estimated.
- **Engine data** (HUD > Telemetry, off by default): power, torque, temperature, fuel left, the boost gauge of a turbo car and the nitro left, all read from the game (ViceHook 0.28.1 or newer).
- **Fuel:** GTA VI cars have a real tank that empties with the engine's work. SimHub's fuel gauge and Engine data show it.
- **Fuel gauge** on every speedometer skin, with the pump in red below 12% of the tank, and an overheat light (115 C by default).
- **Engine vibration follows the engine's real torque** instead of the throttle: light when you cruise, strong when it pulls, stronger as a turbo comes on boost, slow and lumpy when it labours from low revs. Still off by default.
- **Shift light for each car:** the shift light and beep use the car's own best shift point, from its torque curve (learned while you drive at full throttle) and gear ratios. Shift light at is used until then.
- **Dyno sheet** (HUD > Telemetry, off by default): the learned power and torque curves with their peaks, kept for each car.
- **Trip computer** (HUD > Telemetry, off by default): distance, driving time, average speed, fuel use and range; Reset trip sets it to zero.
- **Turbo sounds** (Cabin, off by default): a spool whistle and blow-off made from the game's real boost, only in cars with a turbo. A turbo seen once is remembered for that car.
- **Cabin sounds** keep playing when you pick up a controller.
- **Full throttle at** (Gearbox & clutch, 90%): the pedal travel that counts as full throttle. The game's turbo builds boost only at exactly 100% throttle, so a pedal held at 99% lost it, and about half the torque with it.
- **Turbo whistle at the rev limit:** it stays while your foot is down, instead of fading as the limiter cuts the engine.
- **Lights with a controller:** headlights, indicators, hazards, doors and windows work by key or controller combo while a controller drives, with or without a wheel connected.
- **Gear display:** with a controller or the automatic, the new gear shows when the shift starts, not when it is over. Taking the wheel again after a controller carries on in the car's gear.
- **Nitro, exactly:** the speedometer's nitro bar shows the game's own nitro, how much is left and when it fires, instead of a guess from the car's push, with any input device. A **Nitro kick** (Force feedback, 30%) goes through the rim as it fires.
- **Real steering ratio** (Steering, off by default): the front wheels turn by your rim's angle divided by a ratio you set (12 : 1 by default), the same at any speed and in every car, like a real rack. Replaces the gain and the high-speed boost.
- **Direct input (test)** (Steering, off by default): steering, throttle and brake go to the game through its own control function instead of only the virtual controller's stick: full precision and no dead zone. It checks that the car follows and stops by itself if it doesn't.
- **After parking,** the game can carry on with your car in another object. The old one was still read, so tyre feel and engine data froze while you drove until you got out. A copy that stands still while the car moves is now left for the live one.
- **With a controller,** the speedometer's rev needle and gear, the pedal block and recordings are live. They used to freeze at the wheel's last values.
- **SimHub:** the dash gets a "race off" when the output is turned off or its port changes, and an analog handbrake shows its travel instead of on and off.
- **Direct input** stops and says so when the game refuses a control, and is judged afresh in every car.

## 0.9.2-beta (2026-12-23)

0.9.2 is about the cockpit and the controls: a first-person camera that no
longer flickers, a simpler menu, every button mappable from a wheel, a key or
a controller, and a drive recorder that explains what the car did.

### First person
- **No more roadside flicker:** head swing glides between two cameras, so the camera on screen is never moved by script. **Head swing glide** (ms) sets the glide; 0 is the old direct way. Head tracking (opentrack) glides too.
- **Works in any car:** the eyes come from the driver's head bone when a car has no first-person calibration (no F7 needed).
- **Head swing:** a little by default; **Head turn limit** (20°), **Head return speed** (200%: back to the road faster than it turns away, eased with no hitch). **Field of view** always applies.

### Menu
- **Six folders** on the first page (Wheel & force feedback, Driving, View, HUD, Button mapping, Setup & tools) plus Save / Undo / close; Esc goes back one level.
- **All button mapping in one folder:** Gear buttons (sequential, Reverse, H-pattern with the wizard), Car buttons, Camera buttons, Controller buttons, Button test.
- **A description for every setting.** A page's state now shows in the description ("Now: ...") instead of on the right.
- **Button test** shows every device like a sim's controller page: eight axes with the travel reached, what each drives, and a numbered button grid that lights on press and tints buttons that have a job.
- Device panels, the HUD editor, mouse buttons and telemetry follow the menu theme. DualSense opens the menu with **R1 + D-pad right**.

### Controls
- **Keyboard and controller bindings** for every gear, car, camera, cruise and limiter function, apart from the wheel button. A key is taken from the game only while driving (with a warning if the game uses it); a controller binding is two buttons held together, so each button alone keeps its game job.
- **A second device button** per function: wheel paddles and a shifter's sequential lever can both shift.
- **One shifter, H and sequential:** when a shifter reports the same buttons in both modes (VelocityOne Multi-Shift), a tap shifts sequentially and a hold is the H gear.
- **Gate to gate without neutral:** the last H gear is kept 350 ms after its button lets go.
- **Reverse button** for sequential shifting (R when stopped, again for N).
- **Keys are only real keys:** a controller's Windows gamepad codes can no longer be bound as a key (one made the handbrake shift up).
- **Analog handbrake:** the lever's pull pulses the game's handbrake. **Detect handbrake** finds its device and axis.

### Clutch and gearbox (with Engine can stall on)
- **Clutch to shift** covers every shift (H, paddles, sequential): without the clutch it grinds and stays in gear.
- **Rough clutch shock:** a fast release after a shift or from N into 1st lurches the car, judders the engine and kicks the wheel.

### Cabin
- **1:1 steering wheel:** the rest is learned once and kept, so the game's idle nudge no longer turns it; the pose is set every frame.
- **Gear stick follows the gear:** found by its name or by its place beside the seat (the log lists what it found).
- The tyres block no longer says "no tyre data" when parked.
- **Driving tips** pop-ups (clutch in to start, stalled ...) are off by default.

### HUD and telemetry
- **Every telemetry block moves on its own** in the HUD editor; JOIN puts them back in one strip.
- **Car radar:** cars within 20 m from above, orange on the side where one is alongside.
- Telemetry is on by default with the drift meter and the radar. The radar and G-meter glide between readings instead of stepping.


### Drive analysis (first build)
- **Record drive** is in every build now (menu > Setup & tools, shown with Show advanced settings on). One drive, one clock, versioned CSV (schema 2 adds sideslip, rpm, stall, slide outcome, force before limits, dropped-row count). Written off the force loop; recording changes nothing about driving.
- **tools/drive-report.html**: four analyses from one recording (differential behaviour, tyre recovery, steering response, self-alignment) plus every slide with its lead-up, labelled observed / estimated / modeled. See docs/drive-analysis.md.
- **Slide meter (scoring 2)**: outcomes (controlled, recovered, stopped, spin, impact, interrupted); a bad sample or pause no longer erases the best; spins and low-speed spins never bank; a short airborne moment no longer kills the run; impacts need 20 ms or more of data; entry/exit speed, held angle range. Personal records per car, input, assist and scoring version.
- **Drift meter style: Analysis** shows signed angle, speed, time held and steering during a slide, and how it ended afterwards.

From trevorkinzer's Linux port (github.com/trevorkinzer/wheel-bridge), the
parts that help on Windows too:

- **Softer around center (Steering, off):** less steering per degree near the
  middle, without a dead zone; full lock stays where it is. The counter-steer
  pull follows the same curve. Each driving preset has its own **Softer
  center** too: City and SUV start at 30%, like modern road cars with
  variable-ratio steering. The higher of the preset's and yours is used.
- **More hardware recognised:** Simucube 1 and 2 bases (pedals looked for on
  USB by themselves, a gentle 20% first start, starting settings from a
  Simucube 2 Pro owner), Asetek, Cammus, VRS, Simagic, PXN, AccuForce,
  FFBeast, OpenFFBoard and MMOS bases; VNM, Simagic, Heusinkveld, Fanatec,
  Asetek, Cammus, Leo Bodnar and other USB pedals, shifters and handbrakes by
  their USB ids; and Conspit rims on their own USB cable ([Shifter] AlsoNames).
- **Wheel type** knows the new direct-drive bases.
- **Multiplayer mods:** Wheel Bridge notes VI:MP in the log, and lists the
  features an older ViceHook turns off. Many multiplayer mods bring their own,
  often older ViceHook (VI:MP does), so some features are off there. The
  README says how VI:MP server owners let Wheel Bridge in (vimp_allowed_files).

## 0.9.1-beta (2026-12-23)

0.9.1 is about hill starts, stalls and an easier setup. Codex (OpenAI)
built the stall and creep model, per-model gearbox, HUD editor and setup
codes; Claude built the hill physics, force tuner, wheel types and shifter
wizard, and merged both.

### Stalls & hill starts (new menu page, manual gearbox)
- **New page:** Engine can stall, Hill load, Roll back on hills, and idle
  creep (moved from Gearbox & clutch and Driving assists). The ini keys are
  unchanged, so your settings carry over.
- **Roll back on hills (on):** with the clutch in or in neutral and off the
  brake and handbrake, the car rolls back down a slope. Gentle slopes stay
  put, and a car stalled in gear with the clutch up holds.
- **Hill load (100%):** uphill, the engine labours more in taller gears.
  On a 10% slope 1st pulls away, 2nd needs revs and a slipping clutch,
  3rd stalls.
- **Stalling follows the car:** the slope, the car's weight and the gear
  ratio set how much the engine has to pull. With the clutch fully up the
  engine turns with the wheels, so revving can't save a stopped or crawling
  car in gear.
- **Clutch interlock:** in gear, the Engine button only starts the car with
  the clutch down ("CLUTCH IN TO START / Or shift to neutral"). Letting the
  clutch out before the engine catches stops the start. The short start
  grace no longer covers a clutch release.
- **Pedal restart:** after a stall, pressing the gas before the clutch now
  shows why it won't start and starts once the clutch goes down, instead of
  needing the gas lifted first.
- **Fixed:** braking while rolling backward revved the engine. The brake is
  now sent against the car's real direction of travel.

### Force feedback setup (Force feedback)
- **Auto-tune force (drive 45 s):** drive normally and it sets Force level
  so the strongest forces stay below clipping, then adjusts Overall strength
  so the wheel feels as strong as before.
- **Wheel type:** Auto detects gear, belt or direct drive from the wheel's
  name and maker. **Use settings for this wheel type** sets Minimum force,
  Damper, Spring stiffness and Soft clipping to suit it. Undo changes brings
  your own back.
- **Force level (100%)** and **Minimum force (0%)**: the level before
  clipping, and a lift for small forces past the dead band of gear-driven
  bases.

### Shifter, gearbox and steering
- **Map gears with the shifter (Shifter):** a wizard asks for Reverse, then
  1st, 2nd and so on. Esc stops.
- **This car gearbox (Gearbox & clutch):** remembers Manual or Automatic
  for each car model. Park first.
- **Drift catch on road cars:** when the rim spins back fast in a slide, the
  pull eases just before the wheels line up so the rim doesn't overshoot.
  Rear slip on road cars builds in smoothly, with no snap as grip returns.
- **Drift mode is now Steering assist:** Custom, Off, Street or Training.
  The retired Light Drift setting becomes Off.
- The car's heading is now read in the right unit (VODKA gives radians).

### Other runtimes
- **Runtime detection:** the log names the runtime (VODKA, larp and its forks
  such as larp-more-better, Project ReVIve, Kelvaroq or a VIctory fork), and
  the "no SDL3" message says where that runtime expects SDL3.dll. Each one
  loads SDL3.dll and lists pads with SDL_GetGamepads, as VODKA does, so the
  virtual controller should reach the game. Untested outside VODKA so far.

### HUD and menu
- **Research recorders left out of the release:** the Record gearbox,
  driving session, suspension and road test actions, and the [Debug]
  WheelResearch and NitroScan switches, are only in developer builds
  (-DWB_RESEARCH=1). Create local report ZIP stays for bug reports.
- **Smoother HUD editor:** the dragged panel is moved before the HUD is
  drawn, so the speedometer and its outline move together. Auto brightness
  no longer reads the game's picture while the menu or editor is open,
  which could make the mouse stutter.
- **Edit HUD:** park, open the menu and press H (or click EDIT HUD) to move
  the speedometer and telemetry with the mouse. Enter saves, Esc cancels.
  Needs ViceHook's mouse support.
- **Live preview (Speedometer):** sample speed, gear and revs while parked
  on the page.
- **Auto brightness (Speedometer, off):** dims the HUD from the light in the
  game window, down to Dark level.
- **Setup codes (main menu):** Copy setup code puts your steering, feedback,
  simulation and HUD tuning on the clipboard as a WB1 code, with no
  bindings, strength or calibration. Read setup code and Apply setup code
  use someone else's; Undo changes restores yours.

## 0.9.0-beta (2026-12-21)

0.9 brings the road into the rim. Wheel Bridge now reads each wheel's
suspension, the surface under it and the rain, and turns what each one does
into its own feel. 0.8.1 was never released on its own; its changes are here.

### The road through the wheel (menu > Simulation, ini [Simulation])
- **Suspension feel, per wheel.** Wheel Bridge reads how far each of the four
  wheels' suspension is compressed and keeps the physical effects apart:
  - **Kerb kicks (50%):** a kerb or pothole under one front wheel turns the
    rim toward that side for a moment. Front-left goes left, front-right goes right.
  - **Front thump (50%):** both fronts hitting at once (a dip, a speed bump)
    is a short thump with no pull either way.
  - **Rear vibration (40%):** bumps under the rear wheels come through as a
    softer shake, never a pull on the rim.
  - **Light over crests (50%):** the fronts extending fast makes the steering
    go light for a moment.
  - **Suspension texture (40%):** many small movements as fine road texture.
  - **Bottoming out:** a wheel slamming into the end of its travel gives a
    hard thump, toward that side for a front wheel.
  - **Landings per wheel:** for 0.4 s after a jump, the first wheels down hit
    harder and from their side.
  - Normal body roll and pitch are filtered out. The thresholds come from
    recorded drives, so ordinary driving sets nothing off.
- **Surface feel (50%):** each surface the game reports is learned in about
  2 s of driving on it and gets its own feel: chatter on cobbles and broken
  tarmac, a soft wobble and slightly lighter steering on grass and sand,
  crunch on gravel and dirt. The log names each one as it is learned.
- **Wet roads (50%):** in rain the road wets over about 20 s and dries over
  about 2 minutes. Wet steering is lighter, and at 70-130 km/h in heavy rain
  the front can float now and then (aquaplaning).
- **Crash jolt (60%, Force feedback > Slides and crashes):** any hard hit,
  head-on and from behind too, shakes the rim hard for a moment, stronger the
  more speed it took off. A side hit still adds the impact kick's pull.
- **Steering and drivetrain, off by default:** steering rack friction and
  weight, braking weight (weight transfer), tyre scrub at full lock, engine
  braking and clutch inertia. Try rack friction 30% and rack weight 20%.
- **Tyre load detail (ContactDetail) is now 50%.**
- **Soft clipping and a steering-lock endstop (Force feedback > Limits):**
  strong forces bend toward the limit instead of hitting a flat wall, leaving
  room for the shakes on top; past full steering lock the rim pushes back
  like a rack at its end.

### In the car
- **1:1 steering wheel (Cabin, on):** the steering wheel in the car turns
  exactly as far as yours. Hold it straight a moment, then turn past a
  quarter lock once so it learns the wheel's axis.
- **First person (Camera):** a still cockpit camera at the driver's eyes,
  the one view with no roadside flicker. Seat, height, side, field of view and
  look-down sliders. **Head swing (experimental, off)** looks into slides and
  corners and sways with the g-forces; the roadside flickers while it moves.
  **Head tracking with opentrack** (UDP to 127.0.0.1:4242). Hide the driver's
  head or the whole driver. Wheel Bridge no longer takes over VODKA's F7
  first person.
- **Cabin sounds** (volume starts muted): indicator ticks and gear grind.
  The shift beep is now off by default.

### Controls and devices
- **Stick drift can't take the car:** by default only a
  controller's buttons and D-pad pause the wheel. Steering > Only controller
  buttons switches sticks back on.
- **Smooth centre:** deadzone compensation ramps through zero, so small turns
  no longer step past the game's stick dead zone.
- **Pauses and the map (#6):** the wheel and virtual pad stay connected
  through pauses and the map, so steering comes back at once.
- **ODDOR-GEAR shifter (478A:7353) and SIMAKER handbrake (102A:1888)** are
  found as extra devices (#8).
- **Missing SDL3 (#7):** without VODKA's SDL3 runtime the wheel can't reach
  the game. Wheel Bridge now says so on screen and in the log.
- **Input check:** if throttle or brake is sent but nothing responds, it says
  so once and names the usual causes (another controller has the triggers).
- **Logitech rev lights (test, off):** G27, G29 and G923 for PlayStation/PC.

### Assists
- **Auto-blip and launch control are now off by default.** Both rev the
  engine for you; turn them on under Driving assists. Auto-blip no longer
  fires when stopped.

### Menu
- **Simpler menu:** the everyday settings show first; **Show advanced
  settings** at the bottom brings back the rest. New Simulation and Menu
  pages, new page icons and instant selection.
- **Recorders:** Record driving session, Record suspension test and Record
  road test write CSV files to mods for tuning and bug reports.
  `tools/Session-review.html` opens a session in the browser.
- **Create local report ZIP** collects the logs and INI for an issue. Nothing
  is uploaded. Review it before sharing.

### ViceHook
- **ViceHook 0.27.1 or newer**, which fixes the 0.25.0/0.26.0 startup crash
  (ViceHook #87). With a newer ViceHook the pad's D-pad, A and B stay out of
  the game while the menu is open.
- `WheelBridge.manifest.ini` lets ViceHook's opt-in update check tell you when
  a newer Wheel Bridge is out. Nothing is downloaded.

### For developers
- New: `src/SuspFeel.h` (suspension and surface feel), `src/SuspensionResearch.h`
  (per-wheel reader), `src/SimFeel.h` (rack, scrub, transfer, engine braking,
  clutch lag, wet roads), `src/CabinWheel.h` and `src/PoseProbe.h` (1:1 cabin
  wheel), with tests. Research notes in `docs/SUSPENSION.md`.
- Thanks to Codex (OpenAI) for the 0.9 audit (a high-resolution clock for the
  simulation, the wet-road onset fix) and the suspension research reader.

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
