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

Seen: a full bottle lasts 3.3-4.6 s and refills in about 30 s. Only one game
script runs most of the time (5B5EEFFE, thread 7); others come and go.

Conclusion: the amount is most likely held by engine code outside these
places. Left open; SimHub's fuel gauge stays full.
