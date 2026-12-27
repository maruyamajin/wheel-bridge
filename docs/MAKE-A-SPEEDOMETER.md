# Make your own speedometer

You don't need to know how to code. A speedometer (a **skin**) is a folder with one text file in it. You can add pictures if you like, but you don't have to.

![The two example speedometers](speedometer/examples.png)

Both of these come with Wheel Bridge 0.9.5 and are made only of text and shapes: **starter** and **starter-digital**. They're there for you to copy. **minimal** is a third one: only gear, speed and a thin rev line.

**You need:** Wheel Bridge 0.9.5 or newer, a current ViceHook, and Notepad.

- [Start in five minutes](#start-in-five-minutes)
- [Build one from nothing](#build-one-from-nothing)
- [Use your own pictures](#use-your-own-pictures)
- [Use your own font](#use-your-own-font)
- [Rules for when things show or change colour](#rules-for-when-things-show-or-change-colour)
- [Share it](#share-it)
- [If something is wrong](#if-something-is-wrong)
- [All layer types and settings](#all-layer-types-and-settings)
- [All values](#all-values)

## Start in five minutes

1. Open the folder `mods\WheelBridge\skins` in your game folder.
2. Copy the folder `starter` and call the copy `my-dial`.
3. In the game, sit in a parked car. Open the Wheel Bridge menu, go to **Speedometer** and pick **my-dial** under **Skin**. Keep **Live preview** on. The speedometer now moves by itself, so you can see it work without driving.
4. Leave that page open. Open `my-dial\skin.ini` in Notepad.
5. Find this line under `[Layer3]`:

   ```ini
   Color=35D0FFFF
   ```

   Change it to `Color=FF4FA3FF` and save the file.

The arc turns pink in the game within a second. That's how you work: change, save, look. There's no restart and no reload, as long as the **Speedometer** page is open.

> **Colours** are written `RRGGBB`: red, green and blue, from 00 to FF. Search the web for "color picker" and copy the code it gives you. Two more digits set how solid it is: `FF` is solid, `80` is half see-through, `00` is invisible.

## Build one from nothing

Here we build the round example step by step. Make a new folder `skins\my-first` with an empty text file `skin.ini` in it. Check that Windows didn't name it `skin.ini.txt`: turn on **View > Show > File name extensions** in Explorer.

### Step 1: the canvas and a plate

```ini
[Skin]
Name=My first
Width=400
Height=400

[Layer1]
Type=circle
X=200
Y=200
Radius=190
Color=0B0E14E0
```

`[Skin]` sets the size of your drawing area. `X` counts from the left and `Y` from the top, so 200, 200 is the middle. It doesn't matter how big it is on the screen: people set that in the menu.

Everything you see is a **layer**. Layers are drawn in order: `[Layer1]` first, `[Layer2]` over it, and so on.

For a thin ring around the plate, add a second circle with a `Thickness`:

```ini
[Layer2]
Type=circle
X=200
Y=200
Radius=190
Thickness=3
Color=FFFFFF30
```

![Step 1](speedometer/step1.png)

### Step 2: the revs

```ini
[Layer3]
Type=arc
X=200
Y=200
Radius=172
Thickness=12
StartAngle=-135
EndAngle=135
Value=rpm_frac
AltFrom=85
Color=35D0FFFF
AltColor=FF3B4AFF
BackColor=FFFFFF18
```

`Value` says what the arc follows. `rpm_frac` is the revs from 0 to 1. The arc fills from `StartAngle` to `EndAngle`, and the part after `AltFrom` (85%) is drawn in `AltColor`.

**Angles** work like a clock: 0 is up, 90 is right, -90 is left and 180 is down. From -135 to 135 is the usual dial with the gap at the bottom.

Now the marks with their numbers:

```ini
[Layer4]
Type=ticks
X=200
Y=200
Radius=154
Length=12
Width=3
Count=11
StartAngle=-135
EndAngle=135
AltFrom=85
Names=0,1,2,3,4,5,6,7,8,9,10
Size=20
Color=FFFFFFD0
AltColor=FF3B4AFF
```

![Step 2](speedometer/step2.png)

### Step 3: a needle

```ini
[Layer5]
Type=needle
X=200
Y=200
Length=150
Tail=20
Width=7
TipWidth=2
StartAngle=-135
EndAngle=135
Value=rpm_frac
Color=FF7A2FFF

[Layer6]
Type=circle
X=200
Y=200
Radius=44
Color=161B25FF
```

Use the same angles as the arc, so the two match. The circle after it is a cap: it covers the middle of the needle because it comes later.

![Step 3](speedometer/step3.png)

### Step 4: gear and speed

```ini
[Layer7]
Text={gear}
X=200
Y=166
Size=58
Color=FFFFFFFF
AltColor=FF3B4AFF
AltWhen=shift

[Layer8]
Text={speed}
X=200
Y=258
Size=60

[Layer9]
Text={unit}
X=200
Y=316
Size=20
Color=FFFFFF90
```

What stands in `{ }` is filled in by the game. `Y` is the top of the text and `X` its middle (or its left or right end with `Align=left` or `Align=right`). `AltWhen=shift` makes the gear blink red at the shift point.

You can mix words and values, and ask for decimals: `Text=Trip {trip_km:1} km` shows *Trip 12.4 km*.

![Step 4](speedometer/step4.png)

### Step 5: a fuel bar

```ini
[Layer10]
Type=bar
Visible=fuel_on
X=150
Y=350
W=100
H=8
Corner=4
Value=fuel_level
Color=7BE38BFF
AltColor=FF3B4AFF
AltWhen=fuel_low
BackColor=FFFFFF20
```

`Visible` says when the layer shows at all. That's the whole example.

**Try next:** a second needle for `boost`, a row of shift lights (`Type=lights`), a warning that only shows with `Visible=overheat`. The [starter-digital](../skins/starter-digital/skin.ini) skin has all kinds of layers to copy from.

## Use your own pictures

Save pictures as PNG with a transparent background and put them in your skin's folder.

**A background you drew:**

```ini
[Layer1]
Image=background.png
```

It fills the canvas. Give it `X`, `Y`, `W` and `H` to put it somewhere smaller.

**A picture that shows only sometimes:**

```ini
[Layer2]
Image=warning.png
Visible=engine_off
X=40
Y=40
W=32
H=32
```

**A bar you drew yourself.** Draw it full. `Direction` uncovers it as the value grows:

```ini
[Layer3]
Image=nitro_full.png
Value=nitro_level
Direction=right
X=100
Y=300
W=200
H=24
```

**A needle you drew yourself.** Pictures can't be turned, so save one picture for each position, `needle_000.png` to `needle_100.png`:

```ini
[Layer4]
Frames=needle_%03d.png
Count=101
Value=rpm_frac
Scale=100
```

**One picture for each gear:** `gear_R.png`, `gear_N.png`, `gear_1.png` and so on:

```ini
[Layer5]
Frames=gear_%s.png
Names=R,N,1,2,3,4,5,6,7,8,9,10
Value=gear
```

If you change a picture and save it, the game shows the new one as well. Keep the number of different pictures under about 40 at a time, and prefer shapes for things that move: they're smoother and take less work to draw.

**A character that reacts:** `Bob`, `Hop`, `Shake` and `Pulse` make a picture move with the revs, gear changes, crashes and nitro. `Visible=blink`, `Visible=hit` and `Visible=excited` swap faces. See the `racing` skin.

## Use your own font

Put the font file in your skin's folder and name it in the text layer:

```ini
[Layer8]
Text={speed}
Font=MyFont.ttf
X=200
Y=258
Size=60
```

For a font that is installed in Windows, write `FontName=Arial Black` instead. People who don't have it see another one, so a font file is safer if you share the skin. `Bold=1` and `Italic=1` work with both. Check that the font's licence lets you pass it on.

## Rules for when things show or change colour

`Visible`, `AltWhen` and `Value` can be more than one word:

| You write | It means |
| --- | --- |
| `Visible=manual` | with manual gears |
| `Visible=!manual` | without manual gears |
| `Visible=speed_kmh > 200` | above 200 km/h |
| `Visible=fuel_level < 0.2 & !engine_off` | low on fuel **and** the engine runs |
| `AltWhen=overheat \| stalled` | too hot **or** stalled |
| `Value=engine_temp * 1.8 + 32` | the temperature in Fahrenheit |
| `Text={abs(drift_angle)} deg` | the drift angle without its sign |

You can use `+ - * / ( )`, `< > <= >= = !=`, `&` (and), `|` (or), `!` (not), `min(a, b)`, `max(a, b)`, `abs(a)` and `round(a)`.

For a value that doesn't run from 0 to 1, give the shape its ends:

```ini
Value=speed_kmh
Min=0
Max=300
```

`Smooth=100` calms a value that jumps about. The number is in milliseconds; 50 to 200 looks good.

## Share it

1. Fill in the name and yours at the top of `skin.ini`. A line that starts with `;` is a note:

   ```ini
   ; Night Drive, by YourName
   ```
2. Zip the **folder**, not only the file, so people get `my-dial\skin.ini`.
3. Tell them to put the folder in `mods\WheelBridge\skins` and pick it under **Speedometer > Skin**.

Use your own art, or art you may use. A skin holds no program code, only text and pictures, so it's safe to try one from someone else.

## If something is wrong

With the **Speedometer** page open, mistakes are listed at the top left of the screen with the layer they're in. For example: `Layer5: "lenght" isn't a setting`. All of them are in `mods\WheelBridge.log` too.

| What you see | Why |
| --- | --- |
| The skin isn't in the list | The file isn't called `skin.ini` (often it's `skin.ini.txt`), or it's one folder too deep |
| Nothing moves | **Live preview** is off, or the car isn't parked |
| Changes don't show | The **Speedometer** page isn't open. Open it, or pick another skin and come back |
| A layer is missing | A later layer covers it, its `Visible` rule isn't met, or its colour ends in `00` |
| It says ViceHook is too old | Update ViceHook. Shapes need 0.11, font files 0.15, and `Direction` on a picture 0.24 |

## All layer types and settings

Leave `Type` out for pictures and text: `Image=`, `Frames=` and `Text=` say it already. All sizes are in canvas pixels.

| Type | What it is | Settings of its own |
| --- | --- | --- |
| `image` | One picture | `Image`, `X`, `Y`, `W`, `H`, `Optional=1` (no message if it's missing). With `Value` and `Direction`: shows only as much as the value |
| `frames` | One picture for each step of a value | `Frames`, `Count` or `Names`, `Value`, `Scale`, `Offset`, `Blend=0` (no fade between two steps) |
| `text` | Words and numbers | `Text`, `X`, `Y`, `Size`, `Align`, `Font`, `FontName`, `Bold`, `Italic`. Or `Names=A,B,C` with `Value`: picks a word by its number, from 0 |
| `needle` | A pointer | `X`, `Y` (where it turns), `Length`, `Tail`, `Width`, `TipWidth`, `StartAngle`, `EndAngle` |
| `arc` | A curved bar | `X`, `Y`, `Radius` (outside), `Thickness`, `StartAngle`, `EndAngle`, `Round=1` (round ends). Without a `Value` it's always full |
| `bar` | A straight bar | `X`, `Y`, `W`, `H`, `Direction`, `Corner`, `Slant` |
| `lights` | A row of lights | `X`, `Y`, `W`, `H` (of the whole row), `Count`, `Gap`, `Direction`, `Corner`, `Slant` |
| `ticks` | Marks around a dial | `X`, `Y`, `Radius`, `Length`, `Width`, `Count`, `StartAngle`, `EndAngle`, `Names` (the numbers), `Size`, `NumberRadius` and the text layer's fonts |
| `box` | A rectangle | `X`, `Y`, `W`, `H`, `Corner`, `Slant` |
| `line` | A line | `X`, `Y`, `X2`, `Y2`, `Width` |
| `circle` | A disc, or a ring with `Thickness` | `X`, `Y`, `Radius`, `Thickness` |

These work on more than one type:

| Setting | What it does |
| --- | --- |
| `Value` | What the layer follows |
| `Min`, `Max` | The value at the empty and the full end, for shapes (0 and 1) |
| `Smooth` | Calms the value, in milliseconds |
| `Visible` | The layer shows only while this is true |
| `Color`, `AltColor`, `AltWhen` | `AltColor` is used while `AltWhen` is true |
| `AltFrom` | From this percentage on, the rest is in `AltColor` (arc, bar, lights, ticks) |
| `BackColor` | The empty part (arc, bar, lights) |
| `Direction` | `right`, `left`, `up` or `down` |
| `Opacity` | How solid the layer is, 0 to 100 |
| `SeeThrough=1` | Follows **Portrait opacity** in the menu (pictures) |
| `Bob`, `Hop`, `Shake`, `Pulse` | Movement with revs, gear changes, crashes and nitro (pictures) |

In `[Skin]`: `Name`, `Width`, `Height`, and `Hidden=1` to keep a skin out of the menu. A skin can have up to 300 layers. The numbers don't have to follow each other, so `[Layer10]`, `[Layer20]`, `[Layer30]` leaves you room to add some later.

Older skins with `Text=%.0f` and `Value=speed` still work the same.

## All values

"On" means 1 and "off" means 0. Use any of these in `Value`, `Visible`, `AltWhen` or `Text={ }`.


**Speed and engine**

| Value | What it is |
| --- | --- |
| `speed` | Speed as a whole number, in the unit picked in the menu |
| `speed_kmh` | Speed in km/h |
| `speed_mph` | Speed in mph |
| `rpm` | Engine revs per minute |
| `rpm_frac` | Revs from 0 to 1, 1 is the redline |
| `redline` | The car's redline in revs per minute |
| `shift_at` | Where the shift light comes on, 0 to 1 of the redline |
| `power_kw` | Engine power in kW |
| `power_hp` | Engine power in hp |
| `torque` | Engine torque in N m |
| `boost` | Turbo boost, -1 to 1. 0 in a car without a turbo |
| `turbo` | On in a car with a turbo |
| `engine_temp` | Engine temperature in C |

**Gears**

| Value | What it is |
| --- | --- |
| `gear` | For Names: 0 is R, 1 is N, 2 is 1st, 3 is 2nd... |
| `gear_number` | -1 in reverse, 0 in neutral, 1 in 1st... |
| `manual` | On with manual gears |
| `shift_on` | On past the shift point |
| `shift` | Blinks past the shift point |

**Pedals and steering**

| Value | What it is |
| --- | --- |
| `throttle` | Throttle, 0 to 1 |
| `brake` | Brake, 0 to 1 |
| `clutch` | Clutch pedal, 0 to 1 |
| `steer` | Steering, -1 left to 1 right |
| `handbrake` | On with the handbrake pulled |

**Fuel and nitro**

| Value | What it is |
| --- | --- |
| `fuel_level` | Fuel left, 0 to 1 |
| `fuel_litres` | Fuel left in litres |
| `fuel_on` | On when the fuel can be read and Fuel gauge is on in the menu |
| `fuel_low` | On when the tank is nearly empty |
| `nitro_level` | Nitro left, 0 to 1 |
| `nitro` | On while nitro fires or is ready and held |
| `nitro_firing` | On only while nitro fires |
| `nitro_empty` | On when the nitro is used up |

**Movement**

| Value | What it is |
| --- | --- |
| `g_side` | Cornering force in g, right is + |
| `g_front` | Braking force in g, braking is + |
| `drift_angle` | How far the car slides sideways, in degrees, right is + |
| `drifting` | On during a slide of more than 10 degrees |

**Trip**

| Value | What it is |
| --- | --- |
| `trip_km` | Distance since the trip was reset, in km |
| `trip_minutes` | Driving time since then, in minutes |
| `average_kmh` | Average speed over the trip, in km/h |
| `range_km` | How far the fuel lasts, in km. -1 until it's known |

**Lights**

| Value | What it is |
| --- | --- |
| `indicator_left` | Blinks with the left indicator |
| `indicator_right` | Blinks with the right indicator |
| `hazards` | On with the hazard lights |
| `headlights` | On with the headlights |
| `high_beam` | On with the high beam |
| `engine_off` | On when the engine is off or stalled |
| `stalled` | On when the engine has stalled |
| `overheat` | Blinks when the engine is too hot |
| `abs` | On while ABS works |
| `tc` | On while traction control works |
| `launch` | On with launch control |
| `cruise` | On with cruise control |
| `limiter` | On with the speed limiter |

**Units, weather, clock**

| Value | What it is |
| --- | --- |
| `mph` | On when the menu is set to mph |
| `kmh` | On when the menu is set to km/h |
| `rain` | How hard it rains, 0 to 1 |
| `seconds` | Counts up all the time, for your own animations |

**Portrait pictures**

| Value | What it is |
| --- | --- |
| `blink` | On for a moment every few seconds (closed eyes) |
| `hit` | On right after a crash |
| `excited` | On at the shift point or with nitro |
| `idle` | On when standing still |
| `calm` | On when nothing special happens |

These are words, for `Text` only:

| Word | Shows |
| --- | --- |
| `{gear}` | R, N, 1, 2, 3... |
| `{unit}` | km/h or mph, as set in the menu |
| `{clock}` | The time on your PC, like 18:05 |
| `{clock12}` | The same as 6:05 |
| `{trip_time}` | Driving time since the trip was reset, like 1:24 |
| `{profile}` | The Wheel Bridge profile in use |
