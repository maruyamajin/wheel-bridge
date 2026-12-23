# Tyre data research (shared notes: Claude and Codex)

Goal: read real per-wheel data from GTA VI's memory (wheel spin, steering
angle, suspension compression, slip, grip, load), the way sim racing games
publish telemetry, and use it for force feedback, rumble and telemetry.
GTA VI build 1.0.2.1 has no natives for this (only tyre burst and "on all
wheels"), so it is found in memory, like the car link.

## What we already know (verified in game, 2026-12-19)

- The gearbox update's caller keeps the car's own object in `r14` (the car
  link, `[Learned] GearboxLink`): `r14+0x2A8` holds the car's gearbox
  pointer, `r14+0x290` holds the car's position (x, y, z floats).
- The gearbox update's 5th argument (stack) is the engine speed in rad/s:
  about 105 idling, 0 with the engine off.

## Step 1: recording (done in code, `wheelResearch()` in src/WheelBridge.cpp)

`[Debug] WheelResearch=1` records once per game session, as soon as the car
moves: 45 s at 10 Hz into `mods\WheelBridge\research\wheels-*.bin`. It changes
nothing in the game.

Format (little endian):

    header : "WBWR" u32 version(1) i32 blockFrom(-0x1000) u32 blockLen(0x8000) u32 ptrLen(0x600)
    sample : "SMPL" u32 tMs f32 speed f32 steer(-1..1) f32 throttle f32 brake
             f32 engineRadS i32 gear(0 R, -1 N, 1.. forward)
             u64 object(r14) u64 gearbox f32 pos[3]
             u8 block[blockLen]            ; object + blockFrom ..
             u32 n, n x { i32 slot, u64 pointer, u8 bytes[ptrLen] }
                                            ; pointers held at object+slot (slots fixed per file)

Unreadable bytes are zeros.

## Step 2: analysis (offline, `tools/wheel_research.py`, next)

Per float (4-byte aligned) in the block and behind each pointer, look for:

- **wheel spin (rad/s)**: tracks speed / radius (radius 0.25 to 0.5 m) when
  rolling; jumps above it in a burnout, drops to 0 in a lockup. Expect 4 with
  a common stride (a wheel array) or 4 objects behind 4 pointers.
- **steering angle**: follows `steer` on 2 wheels only (the fronts), 0 on the rears.
- **suspension compression**: varies with bumps; shifts left/right in turns
  and front/rear under braking and throttle.
- **slip / grip**: near 0 when rolling straight, large in drifts and lockups.

Then confirm candidates on a second recording (another car), as the car link
was confirmed on other cars.

## Step 3: use (after it is confirmed)

Force feedback from the front tyres' real grip (light steering in
understeer), counter-steer from real rear slip, rumble from real wheelspin,
lockup and kerbs, and telemetry and HUD values.

## Working together

- Branch: `multi-device`. Pull before you start, push small commits.
- Claude owns `wheelResearch()` and the car link; Codex is welcome on the
  analysis script and on step 3. Write findings in this file (date, what,
  which recording) so the other can pick it up.
- Do not install builds into the game folder without the owner asking.

## Findings (Claude, 2026-12-20, recording wheels-20261220-010350.bin, Elegy, 45 s, 0-115 km/h)

`O` = the car's object (`r14`). Speed up to 31.9 m/s, steering -0.52..0.73,
full throttle and brake, engine 105..790 rad/s, one gearbox, no swap.

Confirmed:
- **Wheel spin, 4 wheels**: float at `O+0x6DC + i*0x70` (i = 0..3, so
  0x6DC, 0x74C, 0x7BC, 0x82C). rad/s, 2.80..2.91 x speed (m/s) when rolling:
  tyre radius about 0.35 m. Correlation with speed 0.91..0.96 (lower = more
  wheelspin). `+4`, `+8`, `+C` after it follow it too (filtered or previous values).
- **Steering input** (the game's, -1..1): `O+0x1BC` (corr -0.98 with ours).
- **Front wheel angle**: `O+0x1B8` / `O+0x1C4`, -0.72..0.58 (about 41 deg; this
  car's lock is 40 deg), corr 0.95 with steering (smoothed).

Likely (same 0x70 wheel blocks, offsets from the spin float):
- `+0x2C`: tied to braking (corr -0.84..-0.91), larger on wheels 0-1 than 2-3:
  brake torque, wheels 0-1 probably the fronts.
- `+0x30`: zero on wheels 0-1, active on 2-3: drive torque; wheels 2-3 driven
  (rear on the Elegy).

Promising, not decoded yet:
- Behind the pointers at `O+0x350/0x378/0x3A0/0x3C8` is one array (the
  pointers are 0x20 apart into it), not 4 wheel objects. It holds per-contact
  values of +-5000 with corr ~0.6 to lateral load (steer x speed^2) and ~0.55 to
  acceleration (e.g. +0x410/+0x414 and following 0x20 entries): possibly tyre
  forces in newtons. Needs a targeted recording (steady circle left and right,
  straight-line braking, a long drift) and a second car.
- Not found yet: suspension compression, slip angle. Longitudinal slip can be
  computed now from wheel spin x 0.35 m vs speed (wheelspin, lockup).

## Findings 2 (Claude, 2026-12-20): per-tyre forces and loads, confirmed on two cars

Recordings: Cheetah (RWD) `wheels-20261220-042346.bin` (steady circle left at
~40 km/h, then right), `-042545.bin` (full throttle to 120 km/h, hard brake to
a stop), `-042301.bin`, `-042213.bin`; Elegy (AWD) `-024115.bin`. Ground truth:
lateral and longitudinal acceleration from the car's positions (speed from
positions matches the game's speed, r = 0.996-1.000).

All offsets from the car object O (the car link's owner register). Newtons.

| What | Where | Check |
|---|---|---|
| Tyre lateral force, wheel w | O+0x30 + 0x10*w | r = -0.97..-0.98 with lateral g on all four wheels |
| Tyre longitudinal force | O+0x34 + 0x10*w | full throttle (Cheetah): rears +3,624 each, fronts -140 (rolling); hard brake: fronts -8,385, rears -4,900 |
| Tyre vertical load | O+0x368 + 0x28*w | sum 16,150 N = 1,650 kg (Cheetah), 14,270 N = 1,455 kg (Elegy, real car 1,450 kg); fronts +56% under braking, outer wheels up in corners |
| Road speed at the wheel (rad/s) | O+0x6DC + 0x70*w | v / 0.32 m |
| Wheel rotation (rad/s) | O+0x6E0 + 0x70*w | hard brake: fronts 28 vs road 55 (50% lock-up); full throttle: driven rears 3% faster (wheelspin) |

Wheel order 0 front left, 1 front right, 2 rear left, 3 rear right (rears and
loads certain from the circles; the two fronts' order is the likely one).

Mass from the forces agrees with mass from the loads (Cheetah: 1,620-1,680 kg
vs 1,650 kg). Peak |F| / Fz seen: Cheetah 1.57 locked under braking, Elegy
1.25 in drifts. In a drift the forces are in the car's frame, not the travel
direction's.

Caveat: when the car stands still the owner register can hold other objects
(seen as the object jumping between unrelated addresses); the plugin must check
the object (its position through the car link, plausible loads) before
reading.

Next (step 3, 0.9): read these at the game's rate; steering weight from the
front lateral forces (with the self-aligning drop past the grip peak:
|F| / (mu Fz) near 1), lightness when the fronts lock (slip ratio from the
wheel speeds), wheelspin and lock-up effects, load transfer felt through the
rim.

## Step 3 built (Claude, 2026-12-20, 0.9.0-beta)

`src/TyreFeel.h` (model, tests in `tests/test_tyres.cpp`), `tyreTick()` in
`src/WheelBridge.cpp` (reads each tick, checks the object holds the player's
gearbox on every read, falls back to the estimates after 1 s of implausible
values, waits out jumps), `tools/tyre_replay.cpp` (replays a recording
through the model: all 1,506 on-the-road samples of both cars accepted).
Grip learned per car model in `[Learned] TyreGrip.<model>`. Needs in-game
tuning: TyreLimitLight, the 80% full-weight point, the lock-up lightness (60%).

### Codex review of 63d57b3 (2026-12-20), all five points fixed
1. Stale effects: tyre values are live only on a fresh sample this tick; lock-up
   and wheelspin cues clear at once; weight and grip cross over to the
   estimates in ~0.15 s (`tyre::Blend`, tested: no step over 12% a frame).
2. Locked braking inflating mu: a separate learning filter fed only with
   eligible samples (rolling, fronts |slip| < 0.1, no gap), reset otherwise,
   0.3 s before it may raise mu. Tested at 30, 60 and 120 Hz. Recordings learn
   the same grip as before (Cheetah 1.19 / 1.60 / 1.15, Elegy 1.19).
3. Same address, another car: the car identity is cleared on leaving and a
   new car model resets the model even at the same object address.
4. Automatic gearbox with HUD, LEDs and engine vibration off: tyre force
   feedback now asks for the (read-only) gearbox hook itself.
5. tools/tyre_replay.cpp includes <cstdlib> and builds with CMake.

### Grip grows with speed (2026-12-20, Elegy recording -050648)
Front sideways force / front load at the limit: ~1.19 below 60 km/h, ~1.39
at 60-110, ~1.56 above 110 (likely downforce not counted in the load). A
launch turning out of a junction read 1.86 while the launch had taken weight
off the fronts; an AWD launch 1.9 forward. Learning now: settled cornering
only (sideways force > 2x forward/back, front load within 20% of rest, 0.5 s),
per speed band, saved as three values.

## Front tyres and stability (57 recordings, build 1.0.2.1)

Slip is the front wheels' angle against where the front of the car travels.

- Sideways force per load rises by 0.09 to 0.15 per degree at the front, 0.19 to
  0.33 at the rear, so the cars understeer: 2 to 3.5 degrees per g.
- It levels off at 6 to 9 degrees. Elegy: 1.15 of the load up to 110 km/h, near
  1.95 above. The highest force ever read (2.0, `TyreSideGrip`) comes from
  landings and bumps and is no use as a limit.
- `src/TrueSteer.h` uses this. Hands off, with the readings 36 times a second and
  up to 50 ms late, the least stable of these cars settles in 216 of 216 cases
  (30 to 260 km/h); without steering damping 129 don't, without following the rim
  between readings 19 don't.
