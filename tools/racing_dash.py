"""Wheel Bridge's default speedometer skin, "Racing dash" (original artwork,
GPL-3.0-or-later): a tachometer with a needle, gear and speed boxes, a title
strip, a NOS bar, and a slot on the left for a portrait image you add
yourself (portrait.png, optional; not included).

Canvas 900 x 450. Called from tools/make-skins.py.
"""
import math
import os

import cairocffi as cairo

W, H = 900, 450
CX, CY = 655, 222                  # tachometer centre
R_BEZEL, R_FACE = 214, 196
START = math.radians(135)          # 0 at bottom left ...
SWEEP = math.radians(225)          # ... to the redline at the right, leaving room for the boxes
RED_FROM = 0.85
CYAN = (0.10, 0.92, 0.90)
PINK = (1.0, 0.18, 0.42)
DARK = (0.08, 0.085, 0.095)
PANEL = (0.13, 0.135, 0.15)
EDGE = (0.30, 0.31, 0.33)

NOS_X0, NOS_X1, NOS_Y, NOS_H = 300, 520, 377, 26


def surface():
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    c = cairo.Context(s)
    c.set_antialias(cairo.ANTIALIAS_BEST)
    return s, c


def angle(f):
    return START + SWEEP * f


def poly(c, pts):
    c.move_to(*pts[0])
    for p in pts[1:]:
        c.line_to(*p)
    c.close_path()


FONT = "Fredoka"                    # tools/fonts, registered with fontconfig


def text(c, t, x, y, size, rgb, align="center", italic=False, alpha=1.0):
    c.select_font_face(FONT, cairo.FONT_SLANT_ITALIC if italic else cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(size)
    xb, yb, w, h, _, _ = c.text_extents(t)
    dx = {"left": 0, "center": -w / 2, "right": -w}[align]
    c.move_to(x + dx - xb, y - yb - h / 2)
    c.set_source_rgba(*rgb, alpha)
    c.show_text(t)


# Dashboard warning lights: a strip above the panel. Generic symbols.
LIGHTS_Y = 249
LIGHTS = [  # (name, x, lit colour)
    ("indicator_left", 236, (0.20, 0.95, 0.35)),
    ("headlights", 276, (0.20, 0.95, 0.35)),
    ("high_beam", 316, (0.25, 0.55, 1.0)),
    ("engine_off", 357, (1.0, 0.70, 0.10)),
    ("indicator_right", 396, (0.20, 0.95, 0.35)),
]


def symbol(c, name, x, y):
    """Draws a light's symbol centred on x, y (about 30 px), filled or stroked."""
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    if name.startswith("indicator"):
        d = -1 if name.endswith("left") else 1
        poly(c, [(x + d * 14, y), (x + d * 1, y - 12), (x + d * 1, y - 5), (x - d * 13, y - 5),
                 (x - d * 13, y + 5), (x + d * 1, y + 5), (x + d * 1, y + 12)])
        c.fill()
    elif name in ("headlights", "high_beam"):
        # Lamp: a "D" facing left, rays to the left (dipped for headlights).
        c.set_line_width(3)
        c.move_to(x + 2, y - 11)
        c.curve_to(x + 18, y - 11, x + 18, y + 11, x + 2, y + 11)
        c.close_path()
        c.fill()
        drop = 5 if name == "headlights" else 0
        for k in (-8, 0, 8):
            c.move_to(x - 2, y + k)
            c.line_to(x - 15, y + k + drop)
        c.stroke()
    elif name == "engine_off":
        # Engine block outline.
        c.set_line_width(3)
        poly(c, [(x - 12, y - 5), (x - 6, y - 5), (x - 4, y - 9), (x + 6, y - 9), (x + 8, y - 5),
                 (x + 12, y - 5), (x + 12, y + 2), (x + 15, y + 2), (x + 15, y - 3), (x + 15, y + 9),
                 (x + 12, y + 9), (x + 12, y + 9), (x + 8, y + 9), (x + 6, y + 11), (x - 12, y + 11)])
        c.stroke()
        c.move_to(x - 16, y - 1)
        c.line_to(x - 16, y + 7)
        c.move_to(x - 16, y + 3)
        c.line_to(x - 12, y + 3)
        c.stroke()


def light(path, name, x, rgb):
    s, c = surface()
    for blur, alpha in ((6, 0.35), (0, 1.0)):
        c.save()
        c.set_source_rgba(*rgb, alpha)
        if blur:
            c.set_line_width(blur)
            symbol(c, name, x, LIGHTS_Y)
            c.set_line_width(3 + blur)
            c.stroke()
        else:
            symbol(c, name, x, LIGHTS_Y)
        c.restore()
    s.write_to_png(path)


def panel(path):
    """Left panel, the dial body, the gear and speed boxes."""
    s, c = surface()
    # Shadowed outline, then the panel body (an angled bar under the dial).
    body = [(24, 352), (104, 268), (470, 268), (500, 238), (560, 238), (560, 446), (96, 446)]
    poly(c, body)
    c.set_source_rgba(0, 0, 0, 0.55)
    c.set_line_width(12)
    c.stroke_preserve()
    c.set_source_rgba(*PANEL, 0.96)
    c.fill()
    # Warning light strip with the lights unlit.
    poly(c, [(222, 228), (424, 228), (414, 270), (212, 270)])
    c.set_source_rgba(0, 0, 0, 0.55)
    c.set_line_width(10)
    c.stroke_preserve()
    c.set_source_rgba(*DARK, 0.97)
    c.fill()
    for name, x, _ in LIGHTS:
        c.set_source_rgba(0.32, 0.33, 0.36, 1)
        symbol(c, name, x, LIGHTS_Y)
    # Cyan accent where the portrait sits (seen when there is none).
    poly(c, [(40, 352), (104, 288), (104, 352), (60, 396)])
    c.set_source_rgba(*CYAN, 0.9)
    c.fill()
    # Title strip and the NOS row.
    poly(c, [(250, 282), (540, 282), (520, 350), (230, 350)])
    c.set_source_rgba(*DARK, 1)
    c.fill()
    c.rectangle(250, 338, 190, 6)
    c.set_source_rgba(*CYAN, 1)
    c.fill()
    poly(c, [(230, 362), (540, 362), (525, 420), (215, 420)])
    c.set_source_rgba(*DARK, 1)
    c.fill()
    text(c, "NOS", 258, 391, 30, (1, 1, 1))
    # NOS bar track.
    c.rectangle(NOS_X0 - 4, NOS_Y - 4, NOS_X1 - NOS_X0 + 8, NOS_H + 8)
    c.set_source_rgba(0.75, 0.77, 0.8, 0.8)
    c.set_line_width(2)
    c.stroke()
    c.rectangle(NOS_X0, NOS_Y, NOS_X1 - NOS_X0, NOS_H)
    c.set_source_rgba(0.25, 0.26, 0.28, 1)
    c.fill()

    # Dial: bezel, face, ticks and numbers.
    c.arc(CX, CY, R_BEZEL + 6, 0, 2 * math.pi)
    c.set_source_rgba(0, 0, 0, 0.6)
    c.fill()
    g = cairo.LinearGradient(CX, CY - R_BEZEL, CX, CY + R_BEZEL)
    g.add_color_stop_rgb(0, 0.27, 0.28, 0.30)
    g.add_color_stop_rgb(1, 0.15, 0.155, 0.17)
    c.arc(CX, CY, R_BEZEL, 0, 2 * math.pi)
    c.set_source(g)
    c.fill()
    c.arc(CX, CY, R_FACE, 0, 2 * math.pi)
    c.set_source_rgba(*DARK, 1)
    c.fill()
    for i in range(41):
        f = i / 40
        a = angle(f)
        major, mid = i % 4 == 0, i % 2 == 0
        r1 = R_FACE - 8
        r0 = r1 - (30 if major else 18 if mid else 10)
        c.move_to(CX + r0 * math.cos(a), CY + r0 * math.sin(a))
        c.line_to(CX + r1 * math.cos(a), CY + r1 * math.sin(a))
        c.set_source_rgba(*(PINK if f >= RED_FROM else CYAN), 1 if major else 0.85)
        c.set_line_width(8 if major else 5 if mid else 3)
        c.set_line_cap(cairo.LINE_CAP_ROUND)
        c.stroke()
    # Red zone arc.
    c.arc(CX, CY, R_FACE - 6, angle(RED_FROM), angle(1))
    c.set_source_rgba(*PINK, 1)
    c.set_line_width(6)
    c.stroke()
    for i in range(11):
        a = angle(i / 10)
        r = R_FACE - 62
        text(c, str(i), CX + r * math.cos(a), CY + r * math.sin(a), 34, (1, 1, 1))
    text(c, "RPM", CX, CY - 72, 26, (1, 1, 1))
    text(c, "x  REDLINE / 10", CX, CY - 46, 11, (0.6, 0.62, 0.66), italic=False)

    # Gear box (inside the dial, lower right).
    poly(c, [(765, 262), (868, 262), (860, 328), (752, 328)])
    c.set_source_rgba(0, 0, 0, 0.9)
    c.fill_preserve()
    c.set_source_rgba(*EDGE, 1)
    c.set_line_width(3)
    c.stroke()
    # Speed box (bottom right, over the dial's edge).
    poly(c, [(600, 342), (884, 342), (884, 444), (568, 444)])
    c.set_source_rgba(0.03, 0.03, 0.035, 0.97)
    c.fill_preserve()
    c.set_source_rgba(*EDGE, 1)
    c.set_line_width(3)
    c.stroke()
    s.write_to_png(path)


def needle(path, f):
    s, c = surface()
    a = angle(f)
    ca, sa = math.cos(a), math.sin(a)
    px, py = -sa, ca                   # perpendicular
    tip, tail, w = R_FACE - 30, -22, 7
    pts = [(CX + tail * ca + px * w, CY + tail * sa + py * w),
           (CX + tip * ca + px * 1.5, CY + tip * sa + py * 1.5),
           (CX + tip * ca - px * 1.5, CY + tip * sa - py * 1.5),
           (CX + tail * ca - px * w, CY + tail * sa - py * w)]
    rgb = PINK if f >= RED_FROM else CYAN
    for width, alpha in ((10, 0.18), (0, 1.0)):
        poly(c, pts)
        c.set_source_rgba(*rgb, alpha)
        if width:
            c.set_line_width(width)
            c.stroke()
        else:
            c.fill()
    s.write_to_png(path)


def hub(path):
    s, c = surface()
    c.arc(CX, CY, 30, 0, 2 * math.pi)
    c.set_source_rgba(0.2, 0.21, 0.23, 1)
    c.fill_preserve()
    c.set_source_rgba(0, 0, 0, 1)
    c.set_line_width(4)
    c.stroke()
    s.write_to_png(path)


def nos(path, f):
    s, c = surface()
    if f > 0:
        w = (NOS_X1 - NOS_X0) * f
        c.rectangle(NOS_X0, NOS_Y, w, NOS_H)
        c.set_source_rgba(*(CYAN if f > 0.2 else PINK), 1)
        c.fill()
    s.write_to_png(path)


def nos_active(path):
    s, c = surface()
    for width, alpha in ((14, 0.25), (5, 0.8)):
        c.rectangle(NOS_X0 - 6, NOS_Y - 6, NOS_X1 - NOS_X0 + 12, NOS_H + 12)
        c.set_source_rgba(*CYAN, alpha)
        c.set_line_width(width)
        c.stroke()
    s.write_to_png(path)


def shift(path):
    s, c = surface()
    for width, alpha in ((28, 0.25), (12, 0.6), (5, 1.0)):
        c.arc(CX, CY, R_BEZEL - 2, 0, 2 * math.pi)
        c.set_source_rgba(*PINK, alpha)
        c.set_line_width(width)
        c.stroke()
    s.write_to_png(path)


SKIN_INI = """; Wheel Bridge "Racing dash" speedometer (original artwork, GPL-3.0-or-later).
; Made by tools/make-skins.py. Canvas 900 x 450; layers are drawn in order.
;
; Portrait: put your own picture in this folder as portrait.png (a PNG with a
; transparent background looks best). It is drawn on the left, over the panel,
; and moves with the car (Animate portrait in the menu). Optional extras:
;   portrait_dial.png     round picture inside the dial, see-through (Portrait opacity)
;   portrait_blink.png    same picture with eyes closed: blinks every few seconds
;   portrait_hit.png      shown for a moment after a crash
;   portrait_excited.png  shown at the shift light or with nitro
; None is included.
[Skin]
Name=Racing dash
Width=900
Height=450

[Layer1]
Image=panel.png

[Layer2]
; Nitro bar: the game's own nitro, how much is left.
Frames=nos_%03d.png
Count=101
Value=nitro_level
Scale=100

[Layer3]
Image=nos_active.png
Visible=nitro

[Layer4]
Image=portrait.png
Optional=1
X=0
Y=132
W=220
H=314

[Layer5]
; Title: change the text to anything you like.
Text=WHEEL BRIDGE
Font=..\\fonts\\fredoka-white
X=342
Y=300
Size=32
Color=FFFFFFFF

[Layer6]
Frames=needle_%03d.png
Count=101
Value=rpm_frac
Scale=100

[Layer7]
Image=hub.png

[Layer8]
Image=shift.png
Visible=shift

[Layer13]
Image=light_indicator_left.png
Visible=indicator_left

[Layer14]
Image=light_indicator_right.png
Visible=indicator_right

[Layer15]
Image=light_headlights.png
Visible=headlights

[Layer16]
Image=light_high_beam.png
Visible=high_beam

[Layer17]
Image=light_engine_off.png
Visible=engine_off

[Layer9]
; Gear: R, N, 1 ...
Names=R,N,1,2,3,4,5,6,7,8,9,10
Value=gear
Font=..\\fonts\\fredoka-white
AltFont=..\\fonts\\fredoka-pink
X=810
Y=259
Size=73
Color=FFFFFFFF
AltColor=FF2E6BFF
AltWhen=shift_on

[Layer10]
Names=AUTO,MANUAL
Value=manual
Font=..\\fonts\\fredoka-cyan
X=655
Y=284
Size=23
Color=1AEBE6FF

[Layer11]
; Speed
Text=%.0f
Value=speed
Font=..\\fonts\\fredoka-white
X=720
Y=335
Size=109
Color=FFFFFFFF

[Layer12]
Names=km/h,mph
Value=mph
Font=..\\fonts\\fredoka-white
X=862
Y=399
Size=34
Color=FFFFFFFF
Align=right
"""


def racing_dash(out, ini=SKIN_INI, after_panel=None):
    os.makedirs(out, exist_ok=True)
    panel(os.path.join(out, "panel.png"))
    if after_panel:
        after_panel(os.path.join(out, "panel.png"))
    hub(os.path.join(out, "hub.png"))
    shift(os.path.join(out, "shift.png"))
    nos_active(os.path.join(out, "nos_active.png"))
    for name, x, rgb in LIGHTS:
        light(os.path.join(out, "light_%s.png" % name), name, x, rgb)
    for i in range(101):
        needle(os.path.join(out, "needle_%03d.png" % i), i / 100)
        nos(os.path.join(out, "nos_%03d.png" % i), i / 100)
    # Re-number the layers with the portrait slots added: one inside the dial
    # (see-through, under the ticks) and the animated one on the left.
    from racing_layouts import dial_portrait_layers, panel_top, side_portrait_layers, write_ini
    import re
    header, rest = ini.split("\n[Layer1]\n", 1)
    parts = re.split(r"\n\[Layer(\d+)\]\n", "\n[Layer1]\n" + rest)
    layers = dict((int(parts[i]), parts[i + 1].strip("\n")) for i in range(1, len(parts), 2))
    ordered = []
    for n in sorted(layers):
        body = layers[n]
        if body.startswith("Image=portrait.png"):
            ordered += side_portrait_layers(0, 132, 220, 314)
        else:
            ordered.append(body)
        if n == 1:
            ordered += dial_portrait_layers(CX, CY, R_FACE)
    from fuel_gauge import dash_fuel
    ordered += dash_fuel(out, CYAN, PINK)
    write_ini(out, header.rstrip("\n") + "\n", ordered)
    panel_top(out, CX, CY, R_FACE)


# ---- "Racing": the same dash in the Wheel Bridge brand colours ------------
# Black, white and red, Montserrat, and the // Wheel Bridge logo in the title
# strip (matching the menu's Racing theme). The default skin from 0.6 on.

BRAND = dict(CYAN=(0.93, 0.94, 0.96), PINK=(0.91, 0.13, 0.18), PANEL=(0.075, 0.08, 0.095),
             DARK=(0.035, 0.038, 0.05), EDGE=(0.24, 0.25, 0.28), FONT="Montserrat")
BRAND_RED = (0.91, 0.13, 0.18)


def brand_panel(path):
    """The logo, a red-then-grey line and a red accent on the panel."""
    s = cairo.ImageSurface.create_from_png(path)
    c = cairo.Context(s)
    c.set_antialias(cairo.ANTIALIAS_BEST)
    # Clear the title strip's text area and the old accent bar.
    poly(c, [(250, 282), (540, 282), (520, 350), (230, 350)])
    c.set_source_rgba(*BRAND["DARK"], 1)
    c.fill()
    # // Wheel Bridge
    c.set_source_rgb(1, 1, 1)
    for x0 in (252, 272):
        poly(c, [(x0, 330), (x0 + 16, 300), (x0 + 26, 300), (x0 + 10, 330)])
        c.fill()
    c.select_font_face("Montserrat", cairo.FONT_SLANT_ITALIC, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(31)
    c.move_to(306, 328)
    c.show_text("Wheel Bridge")
    c.rectangle(250, 338, 70, 5)
    c.set_source_rgb(*BRAND_RED)
    c.fill()
    g = cairo.LinearGradient(320, 0, 520, 0)
    g.add_color_stop_rgba(0, 1, 1, 1, 0.3)
    g.add_color_stop_rgba(1, 1, 1, 1, 0.0)
    c.rectangle(320, 339, 200, 2)
    c.set_source(g)
    c.fill()
    # Red accent where the portrait sits.
    poly(c, [(40, 352), (104, 288), (104, 352), (60, 396)])
    c.set_source_rgb(*BRAND_RED)
    c.fill()
    s.write_to_png(path)


def brand_ini():
    import re
    ini = SKIN_INI.replace('"Racing dash" speedometer', '"Racing" speedometer').replace("Name=Racing dash", "Name=Racing")
    # The logo is in the panel: no title text layer.
    ini = re.sub(r"\n\[Layer5\]\n; Title:.*?(?=\n\[Layer)", "", ini, flags=re.S)
    ini = ini.replace("fredoka-white", "montserrat-white").replace("fredoka-pink", "montserrat-red")
    ini = ini.replace("fredoka-cyan", "montserrat-grey").replace("1AEBE6FF", "8A90A0FF").replace("FF2E6BFF", "E8202EFF")
    return ini


def racing_brand(out):
    g = globals()
    saved = {k: g[k] for k in BRAND}
    g.update(BRAND)
    try:
        racing_dash(out, ini=brand_ini(), after_panel=brand_panel)
    finally:
        g.update(saved)
