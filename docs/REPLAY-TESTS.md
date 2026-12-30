# Replay and gallery: test list

"Offline" means the real plugin code against a stand-in for the game (`tests/`). "In the game" stays **Untested** until somebody has done it; write the build from the first line of `WheelBridge.log` ("Build ...") beside the result.

| Test | What has to be true | Offline | In the game |
|---|---|---|---|
| Fresh load and Insert | The new build is in the log. Settings and saved replays are as before | Pass (test_replay_game: unload in the middle) | Untested |
| 60 s in traffic, watched twice | Nobody pops up, nobody twice, nobody through a parked car; the game's own cars are back afterwards | Pass (test_replay_cars) | Untested |
| Hands off, then all controls | Same drive both times, no force in the wheel | Pass (inputs, test_replay_game); the wheel's force: Untested | Untested |
| Pause, Alt+Tab, unplug, leave while loading, Insert during a replay | Control comes back; no sound, black, camera or force stuck | Pass but for Alt+Tab and unplugging: Untested | Untested |
| Park, menus, teleport twice, another car | The drive before is there as "Earlier drive", once | Pass (test_replay, test_replay_tools) | Untested |
| Quick seeking, a clip ten times round | Camera, cars and sound together; no more cars than before | Partly: a clip four times round, and ten replays with random keys, no car left over (test_replay_tools, test_replay_cars); ten loops and sound: Untested | Untested |
| Gallery with the controller, then mouse, then keyboard | One step a press; Back goes where it should | Pass for keys and controller (test_replay_tools, test_padmenu); mouse: Untested | Untested |
| Wrong car, broken file, failed save | Says why; the others still work; nothing is written over | Pass for the car and the file; a full disk: Untested | Untested |
| All speeds, recorded with OBS | Clean picture, right length, "no sound" is said | Pass for speeds and hiding (test_replay_game); OBS: Untested | Untested |
| Reverse entry, reversing, spin, hit | Only the caught one is marked | Pass (test_moments) | Untested |

Not there, on purpose: **near misses** (a recording knows only the middle of each car, not how close the bodies were), and **tyre slip and clutch pedal** in the comparison (they are not recorded; the drift angle, revs and gear are).
