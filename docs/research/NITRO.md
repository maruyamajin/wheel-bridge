# Nitro amount: where it is not (build 1.0.2.1, 2026-12-23)

Goal: the game's own nitro amount for SimHub's fuel gauge (no estimates).
All searches read only; research builds (`WB_RESEARCH=1`, `[Debug] NitroScan=1`).

| Searched | Drives | Result |
| --- | --- | --- |
| Floats within 64 KiB either side of the player's gearbox | 14 uses (Elegy, Infernus), then 6 + 6 | Nothing fell in every use and refilled (best: 4 of 13) |
| Floats within 64 KiB either side of the car object (tyres, suspension) | same | Nothing (best: 3 of 6) |
| Any 4 bytes (int, timestamp, float) changing in every use and never in plain driving, both windows | 6 uses after 74 s of plain driving | 0 places |
| Unnamed VEHICLE getters (car -> number): 44C7D18B3358FD04, 67DBA2EBEC606795, C5FDA9F7CD48D9FF | 6 uses | 44C7: steering input (-1..1). C5FD: a constant id. 67DB: never moved while firing |
| Statics of the running game scripts (ViceHook scriptList / scriptStatics), main script 5B5EEFFE, 4 MiB | 3 uses (a window-size switch reset uses 4-5) | No amount; the few "event" values were scratch data |

Only one game script runs most of the time (5B5EEFFE, thread 7); others come
and go.

## Found since: whether it fires, exactly

The engine object's +0xBC is nitro's extra power: 0, or 0.45 / 0.30 (by car)
while it fires (CAR-OBJECT.md). It starts and ends with the torque, in every use
recorded. From it, a full one fires for 3.0 s in all, in one go or in parts; the
3.3-4.6 s noted before came from judging the car's push. It is ready again about
30 s later. The speedometer's nitro light and the nitro kick use it.

## Still open: how much is left

Not in the places above, nor in the engine object or the first 0x600 bytes
behind the car object's pointers. Most likely in another of the vehicle's parts:
the Car research run records them all. Until then SimHub's fuel gauge stays full.
