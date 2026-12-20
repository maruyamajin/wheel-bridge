# Road feel (0.9): notes

Design notes from Codex's handoff (2026-12-20) and the work on branch `road-feel`.
This branch combines the sampler with the cabin and Drift Mode 2.0 tests.

## Step 1, done: vertical motion on its own clock

The car's vertical speed (bumps, road texture) was sampled only when the
heading changed or every 50 ms. On a straight, a one-frame kerb hit fell
between readings: Codex's reproduction (60 Hz, a one-frame 1.2 m/s pulse at
60 phases) caught 0/60 at a fixed heading and 60/60 while turning (re-run:
same numbers).

Now (`src/RoadFeel.h`, `VerticalSampler`): a sample whenever the physics has
a new vertical speed, timed with the high-resolution clock, independent of
the heading; duplicate frames wait (up to 50 ms); gaps over 0.1 s, lost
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

## Combined test

In Force feedback, enable Tyre force feedback and set Tyre load detail to 25%.
The default is zero. Road texture controls the periodic road channel. Bumps
and landings are separate. Start with low overall force on a direct drive base.

Vertical body velocity is sampled on each script tick. Short changes in the
four measured wheel loads are normalized against a rolling total. The sum
measures common vertical motion. The difference between axle imbalances
captures diagonal loading. Pure symmetric pitch and roll cancel. Real braking,
wheelspin and uneven load transfer can still excite the estimate. This is a
vibration model. Suspension travel, surface material and rack torque remain
unmeasured. No inferred steering direction is sent to the wheel.

Load detail drops out on invalid data, a light or lifted wheel or a gap over
90 ms, and warms up again after recontact. Body motion remains available
without the tyre feed. The larger of the two texture cues wins. A bump
temporarily reduces the periodic road channel. ABS and wheelspin cues take
priority over road texture. Existing game rumble can still win the channel.

## One-drive test

Select Record road test, close the settings and drive. The capture ends at
45 seconds, 12,000 script ticks, leaving the car, or selecting the action again.
A worker saves WheelBridge-road-*.csv in mods. Wait for the saved message
before closing the game. No automatic upload. No vehicle memory dumps,
identifiers or paths are written to this CSV. The report ZIP excludes it.

Each row has elapsed seconds, speed and vertical speed in m/s, normalized
driver inputs, four loads in newtons, normalized body motion, contact detail
after gain, texture before master volume, requested bump strength, last
vibration command, two raw rumble channels, flags and a jolt sequence number.
Flags are additive. 1 means tyre data available, 2 airborne, 4 blocked or
invalid velocity. Zero loads when bit 1 is clear mean unavailable. The jolt
sequence advances for accepted jolt requests of any kind. The bump column
can be nonzero even when a cooldown suppressed the request.

Compare the same kerb straight, turning and sliding. Repeat left, right and
both wheels at the same speed and label each run. Compare on smooth asphalt,
during braking, over a crest and after landing. Check 30, 60 and 120 FPS where
available. Validate front order and repeatability before any directional
effect. Older 125 ms captures are too sparse for kerb validation.
