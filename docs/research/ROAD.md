# Road feel (0.9): notes

Design notes from Codex's handoff (2026-12-20) and the work on branch `road-feel`.
0.8 stays on `multi-device`; nothing here is installed or released yet.

## Step 1, done: vertical motion on its own clock

The car's vertical speed (bumps, road texture) was sampled only when the
heading changed or every 50 ms. On a straight, a one-frame kerb hit fell
between readings: Codex's reproduction (60 Hz, a one-frame 1.2 m/s pulse at
60 phases) caught 0/60 at a fixed heading and 60/60 while turning (re-run:
same numbers).

Now (`src/RoadFeel.h`, `VerticalSampler`): a sample whenever the physics has
a new vertical speed, timed with the high-resolution clock, independent of
the heading; duplicate frames wait (up to 50 ms); gaps over 0.5 s, lost
readings and car changes start over without a spike. A change seen across a
long frame counts as one 60 Hz step's worth (as the road texture already
did), so the bump threshold does not depend on the frame rate.

Simulated (`tests/test_road.cpp`, not in game): 60/60 caught at 60 FPS, 60/60
at 144 FPS (duplicate frames), every seen pulse caught at 30 FPS and with
+-30% frame jitter (a frame can step over a one-frame pulse entirely), no
bump from a 0.5 m/s pulse or a slow change, no spike after a pause or a lost
reading.

Risk to check in game: straights now catch bumps as corners always did, so
there may be more bump kicks on rough straights than before.

## Next (from the handoff, not started)
2. Record at physics cadence (timestamps, inputs, vertical speed, four wheel
   loads, contact, airborne, rumble, the chosen effect), buffered off the
   wheel thread. The current recordings (10 Hz, median 125 ms gaps) cannot
   resolve brief kerb strikes.
3. Per-wheel bumps from short changes in each front load against its own
   slower baseline; axle vs left/right; reject weight transfer, lift,
   recontact spikes, dropouts. No steering torque from load alone. Validate
   left/right with labelled passes first.
4. Hand over from body texture gradually; no doubling with rumble / bump /
   tyre cues; ABS stays readable; opt-in first.

Driving checks: the same seam straight and turning, left / right / both
wheels over a kerb, smooth asphalt, dirt, braking, a long drift, a jump, a
stop; at 30, 60 and 120 FPS; MOZA and Logitech.
