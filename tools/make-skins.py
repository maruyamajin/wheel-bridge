#!/usr/bin/env python3
"""Draws Wheel Bridge's speedometer skins (original artwork, GPL-3.0-or-later).

    pip install cairocffi
    python tools/make-skins.py skins

Writes skins/default (racing dash: tachometer with needle, gear, speed,
NOS bar and an optional portrait slot) and skins/classic (round dial with a
rev arc). ViceHook scales each canvas to the size set in the menu.
"""
import math
import os
import sys

import cairocffi as cairo

SIZE = 400
CX = CY = SIZE / 2
START = math.radians(135)          # rev arc: bottom left ...
SWEEP = math.radians(270)          # ... clockwise to bottom right
R_ARC = 172                        # rev arc radius
ARC_W = 16
ACCENT = (1.0, 0.42, 0.10)         # orange
RED = (0.95, 0.16, 0.12)
RED_FROM = 0.85                    # red zone on the dial


def surface():
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, SIZE, SIZE)
    c = cairo.Context(s)
    c.set_antialias(cairo.ANTIALIAS_BEST)
    return s, c


def extents(c, text):
    """(x_bearing, y_bearing, width, height) of text."""
    xb, yb, w, h, _, _ = c.text_extents(text)
    return xb, yb, w, h


def angle(frac):
    return START + SWEEP * frac


def dial(path):
    s, c = surface()
    # Body: dark disc with a soft edge.
    g = cairo.RadialGradient(CX, CY, 40, CX, CY, 196)
    g.add_color_stop_rgba(0.0, 0.10, 0.11, 0.13, 0.88)
    g.add_color_stop_rgba(0.85, 0.05, 0.06, 0.07, 0.86)
    g.add_color_stop_rgba(1.0, 0.03, 0.03, 0.04, 0.0)
    c.arc(CX, CY, 196, 0, 2 * math.pi)
    c.set_source(g)
    c.fill()
    # Outer rim.
    c.arc(CX, CY, 188, 0, 2 * math.pi)
    c.set_source_rgba(1, 1, 1, 0.10)
    c.set_line_width(2)
    c.stroke()
    # Rev arc track.
    c.set_line_cap(cairo.LINE_CAP_BUTT)
    c.arc(CX, CY, R_ARC, angle(0), angle(1))
    c.set_source_rgba(1, 1, 1, 0.08)
    c.set_line_width(ARC_W)
    c.stroke()
    c.arc(CX, CY, R_ARC, angle(RED_FROM), angle(1))
    c.set_source_rgba(*RED, 0.35)
    c.stroke()
    # Ticks: every 5 %, long every 10 %, red past the red zone.
    for i in range(21):
        f = i / 20
        a = angle(f)
        major = i % 2 == 0
        r0, r1 = (R_ARC - 30, R_ARC - 14) if major else (R_ARC - 22, R_ARC - 14)
        c.move_to(CX + r0 * math.cos(a), CY + r0 * math.sin(a))
        c.line_to(CX + r1 * math.cos(a), CY + r1 * math.sin(a))
        if f >= RED_FROM:
            c.set_source_rgba(*RED, 0.95)
        else:
            c.set_source_rgba(1, 1, 1, 0.85 if major else 0.45)
        c.set_line_width(3 if major else 2)
        c.stroke()
    # Tick numbers 0 ... 10 (tenths of the redline).
    c.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(15)
    for i in range(11):
        a = angle(i / 10)
        r = R_ARC - 44
        t = str(i)
        xb, yb, w, h = extents(c, t)
        c.move_to(CX + r * math.cos(a) - w / 2 - xb, CY + r * math.sin(a) + h / 2)
        c.set_source_rgba(*(RED if i / 10 >= RED_FROM else (1, 1, 1)), 0.75)
        c.show_text(t)
    # Gear box.
    x, y, w, h, r = 166, 270, 68, 66, 10
    c.new_sub_path()
    c.arc(x + w - r, y + r, r, -math.pi / 2, 0)
    c.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
    c.arc(x + r, y + h - r, r, math.pi / 2, math.pi)
    c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi)
    c.close_path()
    c.set_source_rgba(0, 0, 0, 0.55)
    c.fill_preserve()
    c.set_source_rgba(*ACCENT, 0.9)
    c.set_line_width(2)
    c.stroke()
    s.write_to_png(path)


def rev_frame(path, frac):
    s, c = surface()
    if frac > 0:
        c.set_line_cap(cairo.LINE_CAP_BUTT)
        end = angle(frac)
        # Glow, then the bar; past the red zone the bar turns red.
        for width, alpha in ((ARC_W + 10, 0.18), (ARC_W, 1.0)):
            c.set_line_width(width)
            c.arc(CX, CY, R_ARC, angle(0), angle(min(frac, RED_FROM)))
            c.set_source_rgba(*ACCENT, alpha)
            c.stroke()
            if frac > RED_FROM:
                c.arc(CX, CY, R_ARC, angle(RED_FROM), end)
                c.set_source_rgba(*RED, alpha)
                c.stroke()
        # Bright tip.
        c.set_line_width(ARC_W + 4)
        c.arc(CX, CY, R_ARC, end - 0.025, end)
        c.set_source_rgba(1, 1, 1, 0.95)
        c.stroke()
    s.write_to_png(path)


def shift(path):
    s, c = surface()
    for width, alpha in ((26, 0.25), (12, 0.6), (4, 1.0)):
        c.arc(CX, CY, 190, 0, 2 * math.pi)
        c.set_source_rgba(*RED, alpha)
        c.set_line_width(width)
        c.stroke()
    s.write_to_png(path)


def nitro(path):
    s, c = surface()
    blue = (0.25, 0.65, 1.0)
    x, y, w, h = 155, 94, 90, 26
    c.rectangle(x, y, w, h)
    c.set_source_rgba(*blue, 0.85)
    c.fill()
    c.select_font_face("Sans", cairo.FONT_SLANT_ITALIC, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(19)
    t = "NITRO"
    xb, yb, tw, th = extents(c, t)
    c.move_to(CX - tw / 2 - xb, y + h / 2 + th / 2)
    c.set_source_rgba(1, 1, 1, 1)
    c.show_text(t)
    s.write_to_png(path)


SKIN_INI = """; Wheel Bridge default speedometer (original artwork, GPL-3.0-or-later).
; Made by tools/make-default-skin.py. Layers are drawn in order; positions
; are in pixels of the 400 x 400 canvas.
[Skin]
Name=Classic
Width=400
Height=400

[Layer1]
Image=dial.png

[Layer2]
; The rev arc: one frame per percent of the redline.
Frames=rev_%03d.png
Count=101
Value=rpm_frac
Scale=100

[Layer3]
Image=shift.png
Visible=shift

[Layer4]
Image=nitro.png
Visible=nitro

[Layer5]
; Speed
Text=%.0f
Value=speed
X=200
Y=126
Size=96
Color=FFFFFFFF

[Layer6]
Names=KM/H,MPH
Value=mph
X=200
Y=228
Size=22
Color=B8BEC8FF

[Layer7]
; Gear: R, N, 1 ...
Names=R,N,1,2,3,4,5,6,7,8,9,10
Value=gear
X=200
Y=276
Size=52
Color=FFFFFFFF
AltColor=FF3A28FF
AltWhen=shift_on

[Layer8]
Names=AUTO,MANUAL
Value=manual
X=200
Y=344
Size=16
Color=FF6A1AFF
"""


def classic(out):
    os.makedirs(out, exist_ok=True)
    dial(os.path.join(out, "dial.png"))
    for i in range(101):
        rev_frame(os.path.join(out, "rev_%03d.png" % i), i / 100)
    shift(os.path.join(out, "shift.png"))
    nitro(os.path.join(out, "nitro.png"))
    with open(os.path.join(out, "skin.ini"), "w", newline="\r\n") as f:
        f.write(SKIN_INI)
        for i, body in enumerate(classic_fuel(out, (1.0, 0.42, 0.10), (1.0, 0.20, 0.16)), 9):
            f.write("\n[Layer%d]\n%s\n" % (i, body))


from racing_dash import racing_brand, racing_dash  # noqa: E402  (racing_brand: the default skin)
from racing_layouts import dash_center, dash_round  # noqa: E402
from make_fonts import make_fonts  # noqa: E402
from fuel_gauge import classic_fuel  # noqa: E402


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else "skins"
    make_fonts(os.path.join(root, "fonts"))
    classic(os.path.join(root, "classic"))
    racing_dash(os.path.join(root, "default"))
    racing_brand(os.path.join(root, "racing"))
    dash_center(os.path.join(root, "dash-center"))
    dash_round(os.path.join(root, "dash-round"))
    print("skins written to", root)


if __name__ == "__main__":
    main()
