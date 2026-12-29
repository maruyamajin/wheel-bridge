# The car's own object and its engine (build 1.0.2.1, 2026-12-23)

What the game keeps for the car you drive, found offline in 57 recordings of
45 s (`[Debug] WheelResearch=1`, format in TYRES.md): about 20,000 moments in
seven cars, with a wheel and with a DualSense. Read only. The decoder is
`src/GameCar.h`; `tests/test_game_car.cpp` runs it on bytes from the recordings.

## Car object (the tyres' object, `r14` at the gearbox update)

| Offset | Value | How it was confirmed |
| --- | --- | --- |
| +0x1A8 | throttle -1..1, negative while reversing | follows the pedal: r 0.990, 26 recordings |
| +0x1AC | brake 0..1 | r 0.982, 10 recordings |
| +0x1B4 | handbrake: a fixed value per car when pulled (0.315, 0.45, 0.54), else 0 | the wheels fall to about 0.6 of road speed; the game also holds a stopped car with it |
| +0x1B8, +0x1C4 | front wheel angle, rad, + left; the second is the same negated | the car turns as that angle says (low-speed geometry) |
| +0x1BC | steering input -1..1, + left | r 0.99 with the rim |
| +0x260, +0x270, +0x280 | right, forward, up (unit vectors) | at right angles in every sample |
| +0x290 | position | the car's coordinates |
| +0x2A0 | the engine object | |
| +0x2A8 | the gearbox | the gearbox hook's own |

While the car moves the object checked out in 15,016 of 15,016 samples. Parked,
the address can belong to something else for a moment that still holds the
gearbox pointer, so every read is checked: the gearbox, the three directions
and the two copies of the angle.

## Engine object (0x430 bytes)

| Offset | Value | How it was confirmed |
| --- | --- | --- |
| +0x30 | throttle 0..1 | |
| +0x34 | speed, rad/s | r 0.999 with the gearbox hook's engine speed; ViceHook's `vehicle.engine.speed` |
| +0x3C | torque, N m, negative for engine braking | power at the wheels / (torque x speed) steady at 0.85 to 0.86 |
| +0x44 | boost gauge -1..1, spools in 0.25 to 0.5 s | in every car, but see Turbo |
| +0x68 | temperature, deg C | 23 to 29 cold, 90 to 104 warm |
| +0x70, +0x74 | redline, idle, rad/s | ViceHook's `redline_speed`, `idle_speed` |
| +0x78, +0x7C, +0x80 | rated torque, a second torque, revs at the torque peak (rad/s) | full throttle peaks at 1.000 of +0x78 near +0x80 |
| +0xBC | nitro's extra power: 0, or 0.45 (Elegy) / 0.30 (98616824B640027A) while it fires | torque x 1.45 and x 1.30 in those moments, no others |
| +0xD0 | rev limit factor, 1.0, 1.10 with nitro | |
| +0xE8 | running time, hours | |

**Turbo.** At full throttle and the same revs, an Elegy makes 0.55 of its rated
torque on an empty gauge and 1.39 on a full one, in a straight line between.
Five other cars make the same torque whatever the gauge says and never more than
1.000 of the rating. So a car that passes 1.05 of its rating without nitro has a
turbo, and only then is the gauge shown.

**Nitro** fires for 3.0 s in all, in one go or in parts (0.11 s and 2.94 s once).
How much is left is in the drive part, below.

The gearbox object holds an odometer at +0x98 and +0x9C (miles). It counts the
wheels' turns: 2% over the distance driven, up to 23% with wheelspin.

## Drive part (the engine object is its +0xF8)

| Offset | Value | How it was confirmed (one 145 s run, three nitro uses) |
| --- | --- | --- |
| +0xA4 | nitro left, 0..1 | of about 20,000 changing words, the only one that falls through every use and at no other time: -0.336/s firing (3.0 s), +0.033/s after (30 s); a crash cut a use short at 0.76 and it refilled from there |
| +0xD0 | fuel tank, litres (50 in an Elegy) | neighbouring vehicles in older recordings: 15 to 500 |
| +0xD4 | fuel left, litres | 37.48 to 32.95, never rises, follows the engine's work (r 0.998, 0.15 litres per MJ) |
| +0xF0 | the engine object | |

## How far the front wheels turn

    angle = input x min(1, 1 / (0.4814 + 0.1009 v)) rad, v = speed along the nose, m/s

57.3 degrees below 5 m/s, 25 at 65 km/h, 8 at 230 km/h. In steady steering short
of full lock (586 moments, up to 240 km/h) the real angle has a median of 0.98 to
1.00 of that in each of seven cars from 1,000 to 2,100 kg, and 98.6% are within
5%. It is the speed along the nose that counts: with the whole speed the formula
gives 4% too little at 20 degrees of slide and 18% at 40; with the nose's, within
1%. With the input held at exactly full lock the angle stays where it was as the
speed changes, until the input moves.

So the "steering lock" is the same in every car measured. **Real steering
ratio** divides this law out.

## Parts of a vehicle

The game keeps a vehicle's parts in pools: a u16 table (rows = vehicles, columns
= kinds of part) gives the slot, `part = pool.base + slot * pool.stride`. The
getter's code (ViceHook's `veh_trans` pattern) leads to all three. Known kinds:
0x0C driver inputs, 0x10 transmission (gearbox at +0x10), 0x12 drive (engine
object at +0xF0), 0x17 handling. `src/VehicleParts.h` reads them (checked in
game: 51 kinds, 29 of them in an Elegy). Rows of vehicles that are gone keep old
numbers, so a gearbox can be named by two rows.

The game's controls by name while driving: INPUT_VEH_MOVE_LR, _ACCELERATE,
_BRAKE, _HANDBRAKE; nitro is INPUT_VEH_HORN. Body and engine health run 0..1.

## Next: one guided drive (research build)

Setup & tools > **Car research run** (`src/CarResearch.inl`) says on screen what
to do and records every part, the four wheel objects and what the parts point
at, for: tyre temperature and wear, damage per wheel.
At the end, hands off, it asks the game to steer and to pull the handbrake, by
name (result below): with SET_CONTROL_VALUE_NEXT_FRAME (0x045C4FA1175DA798, controls named as
INPUT_VEH_MOVE_LR) and with the driver-input function behind ViceHook's
`vehiclePedal` (0xEA0151DC is joaat `throttle`, 0x0E83633C is joaat `brake`).
Either would let Wheel Bridge steer without a virtual controller.

## Second run: direct input

- SET_CONTROL_VALUE_NEXT_FRAME(0, INPUT_VEH_MOVE_LR, 0.6) steered a parked car,
  hands off: steering input 0.542 at once and held, front wheels moving at about
  90 degrees a second. INPUT_VEH_HANDBRAKE pulls the handbrake.
- The function behind `vehiclePedal` pulls the handbrake as joaat `handbrake`
  (the control stayed 0 while the car's own handbrake was on). No name tried
  steers with it.
- Control to car: steering = control^1.2, some moments at speed nearer ^1.45;
  pedals = (control - 0.03) / 0.97.
- Nothing that was recorded warms up in a 34 s burnout but the engine, so no tyre
  temperature in the car's parts. The four wheel objects weren't among them; how
  the game finds them is next.

## Automatic or manual (open)

Not known yet. Ruled out: the number at +0x60 of the transmission part (gearbox
+0x50). It is 1 on the Elegy and 3 on the Furia when parked, but it changes
between 1 and 3 on the Elegy while driving, so it is a state, not a type.
The research build saves each car model seen in traffic to
`research\traffic.txt` to look for a value that never changes within a model.

30 December: 20 models compared (18 from traffic) in the transmission, the drive and
what they point at. Nothing splits them in two groups that fit manual and automatic
cars, and no name or label in the game is known to check a guess against. The cabin
doesn't tell either: a Futo's gear stick was found in 2 of 11 looks.
