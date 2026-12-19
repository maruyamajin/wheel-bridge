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
