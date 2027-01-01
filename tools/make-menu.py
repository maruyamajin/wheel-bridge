#!/usr/bin/env python3
"""Draws the settings menu's artwork (original, GPL-3.0-or-later).

    pip install cairocffi
    python tools/make-menu.py menu

Writes one folder per theme (menu/racing, the main look: black, white and
red; menu/neon: pink, purple and cyan) with the panel pieces, selection bar,
switches, slider knob, dots, page icons and theme.ini (fonts and colours).
The in-game menu (\\ key) draws from mods/WheelBridge/menu/<theme>; without
it the plain menu shows.
"""
import math
import os
import sys

import cairocffi as cairo

PINK = (1.00, 0.24, 0.55)
CYAN = (0.22, 0.90, 0.96)
PURPLE = (0.48, 0.30, 1.00)
BODY = (0.050, 0.058, 0.095, 0.94)
W = 800                      # panel width in pixels (drawn at the menu's width)


def canvas(w, h):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    c = cairo.Context(s)
    c.set_antialias(cairo.ANTIALIAS_BEST)
    return s, c


def rounded(c, x, y, w, h, r, tl=True, tr=True, br=True, bl=True):
    c.new_sub_path()
    if tr: c.arc(x + w - r, y + r, r, -math.pi / 2, 0)
    else: c.move_to(x + w, y)
    if br: c.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
    else: c.line_to(x + w, y + h)
    if bl: c.arc(x + r, y + h - r, r, math.pi / 2, math.pi)
    else: c.line_to(x, y + h)
    if tl: c.arc(x + r, y + r, r, math.pi, 3 * math.pi / 2)
    else: c.line_to(x, y)
    c.close_path()


def save(s, out, name):
    s.write_to_png(os.path.join(out, name))


def header(out):
    """Top of the panel: a pink-to-purple band with speed stripes."""
    h = 104
    s, c = canvas(W, h)
    rounded(c, 0, 0, W, h, 26, br=False, bl=False)
    c.save()
    c.clip_preserve()
    g = cairo.LinearGradient(0, 0, W, h)
    g.add_color_stop_rgb(0.0, *PINK)
    g.add_color_stop_rgb(0.62, 0.78, 0.22, 0.85)
    g.add_color_stop_rgb(1.0, *PURPLE)
    c.set_source(g)
    c.fill()
    # Speed stripes, fading to the right.
    for k in range(9):
        x0 = 380 + k * 52
        c.move_to(x0, h)
        c.line_to(x0 + 46, 0)
        c.line_to(x0 + 64, 0)
        c.line_to(x0 + 18, h)
        c.close_path()
        c.set_source_rgba(1, 1, 1, 0.10 - k * 0.009)
        c.fill()
    # Gloss on the upper half.
    g = cairo.LinearGradient(0, 0, 0, h)
    g.add_color_stop_rgba(0.0, 1, 1, 1, 0.22)
    g.add_color_stop_rgba(0.5, 1, 1, 1, 0.0)
    c.rectangle(0, 0, W, h)
    c.set_source(g)
    c.fill()
    c.restore()
    # Cyan line under the band.
    g = cairo.LinearGradient(0, 0, W, 0)
    g.add_color_stop_rgba(0.0, *CYAN, 1.0)
    g.add_color_stop_rgba(1.0, *CYAN, 0.15)
    c.rectangle(0, h - 5, W, 5)
    c.set_source(g)
    c.fill()
    save(s, out, "header.png")


def body(out):
    """Panel middle (stretched down) and bottom (rounded corners)."""
    s, c = canvas(W, 16)
    c.rectangle(0, 0, W, 16)
    c.set_source_rgba(*BODY)
    c.fill()
    for x in (0, W - 2):
        c.rectangle(x, 0, 2, 16)
        c.set_source_rgba(1, 1, 1, 0.07)
        c.fill()
    save(s, out, "body.png")
    s, c = canvas(W, 40)
    rounded(c, 0, -20, W, 60, 26, tl=False, tr=False)
    c.set_source_rgba(*BODY)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.07)
    c.set_line_width(2)
    c.stroke()
    save(s, out, "bottom.png")
    # Help box top (rounded, a touch lighter).
    s, c = canvas(W, 40)
    rounded(c, 0, 0, W, 60, 26, bl=False, br=False)
    c.set_source_rgba(*BODY)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.07)
    c.set_line_width(2)
    c.stroke()
    g = cairo.LinearGradient(0, 0, W, 0)
    g.add_color_stop_rgba(0.0, *PINK, 0.9)
    g.add_color_stop_rgba(0.5, *PINK, 0.0)
    c.rectangle(26, 0, W - 52, 3)
    c.set_source(g)
    c.fill()
    save(s, out, "helptop.png")


def selection(out):
    """The selected row: a soft pink glow with a cyan edge."""
    w, h = W, 64
    s, c = canvas(w, h)
    rounded(c, 10, 4, w - 20, h - 8, 16)
    g = cairo.LinearGradient(0, 0, w, 0)
    g.add_color_stop_rgba(0.0, *PINK, 0.55)
    g.add_color_stop_rgba(0.55, *PINK, 0.20)
    g.add_color_stop_rgba(1.0, *PURPLE, 0.12)
    c.set_source(g)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.12)
    c.set_line_width(1.5)
    c.stroke()
    rounded(c, 10, 12, 7, h - 24, 3.5)
    c.set_source_rgb(*CYAN)
    c.fill()
    save(s, out, "select.png")


def divider(out):
    s, c = canvas(W, 6)
    g = cairo.LinearGradient(0, 0, W, 0)
    g.add_color_stop_rgba(0.0, *PINK, 0.85)
    g.add_color_stop_rgba(0.6, *PURPLE, 0.25)
    g.add_color_stop_rgba(1.0, *PURPLE, 0.0)
    c.rectangle(0, 2, W, 2)
    c.set_source(g)
    c.fill()
    save(s, out, "divider.png")


def switch(out, on):
    w, h = 112, 56
    s, c = canvas(w, h)
    rounded(c, 3, 3, w - 6, h - 6, (h - 6) / 2)
    if on:
        g = cairo.LinearGradient(0, 0, w, 0)
        g.add_color_stop_rgb(0.0, *PINK)
        g.add_color_stop_rgb(1.0, *PURPLE)
        c.set_source(g)
    else:
        c.set_source_rgba(1, 1, 1, 0.14)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.25 if on else 0.18)
    c.set_line_width(2)
    c.stroke()
    kx = w - h / 2 if on else h / 2
    c.arc(kx, h / 2, h / 2 - 9, 0, 2 * math.pi)
    c.set_source_rgb(1, 1, 1) if on else c.set_source_rgba(0.75, 0.78, 0.85, 1)
    c.fill()
    save(s, out, "switch_on.png" if on else "switch_off.png")


def dot(out, name, rgb, glow=True):
    n = 48
    s, c = canvas(n, n)
    if glow:
        g = cairo.RadialGradient(n / 2, n / 2, 4, n / 2, n / 2, n / 2)
        g.add_color_stop_rgba(0.0, *rgb, 0.7)
        g.add_color_stop_rgba(1.0, *rgb, 0.0)
        c.arc(n / 2, n / 2, n / 2, 0, 2 * math.pi)
        c.set_source(g)
        c.fill()
    c.arc(n / 2, n / 2, n * 0.22, 0, 2 * math.pi)
    c.set_source_rgb(*rgb)
    c.fill()
    c.arc(n / 2, n / 2, n * 0.22, 0, 2 * math.pi)
    c.set_source_rgba(1, 1, 1, 0.8)
    c.set_line_width(2)
    c.stroke()
    save(s, out, name)


def chevron(out):
    n = 48
    s, c = canvas(n, n)
    c.move_to(18, 12)
    c.line_to(32, 24)
    c.line_to(18, 36)
    c.set_line_width(5)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.set_source_rgb(*PINK)
    c.stroke()
    save(s, out, "chevron.png")


def toast(out):
    w, h = 900, 80
    s, c = canvas(w, h)
    rounded(c, 4, 4, w - 8, h - 8, (h - 8) / 2)
    g = cairo.LinearGradient(0, 0, w, 0)
    g.add_color_stop_rgba(0.0, *PINK, 0.96)
    g.add_color_stop_rgba(1.0, *PURPLE, 0.96)
    c.set_source(g)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.35)
    c.set_line_width(2)
    c.stroke()
    save(s, out, "toast.png")


# ---- icons: white line drawings on 64 x 64 -------------------------------

def icon(out, name, draw):
    n = 64
    s, c = canvas(n, n)
    c.set_source_rgb(1, 1, 1)
    c.set_line_width(4.5)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    draw(c)
    save(s, out, "icon_" + name + ".png")


def i_steering(c):
    c.arc(32, 32, 24, 0, 2 * math.pi); c.stroke()
    c.arc(32, 32, 6, 0, 2 * math.pi); c.stroke()
    c.move_to(9, 30); c.line_to(26, 32); c.stroke()
    c.move_to(55, 30); c.line_to(38, 32); c.stroke()
    c.move_to(32, 38); c.line_to(32, 55); c.stroke()


def i_force(c):
    for k, r in enumerate((10, 18, 26)):
        c.arc(14, 32, r, -0.7, 0.7)
        c.stroke()
    c.arc(14, 32, 4, 0, 2 * math.pi); c.fill()


def i_preset(c):
    c.move_to(8, 40); c.line_to(14, 28); c.line_to(26, 22); c.line_to(42, 22); c.line_to(52, 30)
    c.line_to(57, 32); c.line_to(57, 40); c.close_path(); c.stroke()
    for x in (19, 46):
        c.arc(x, 41, 6, 0, 2 * math.pi); c.stroke()
    c.move_to(46, 8); c.line_to(48, 13); c.line_to(53, 15); c.line_to(48, 17); c.line_to(46, 22)
    c.line_to(44, 17); c.line_to(39, 15); c.line_to(44, 13); c.close_path(); c.fill()


def i_shifter(c):
    for x in (16, 32, 48):
        c.move_to(x, 12); c.line_to(x, 52); c.stroke()
    c.move_to(16, 32); c.line_to(48, 32); c.stroke()
    c.arc(48, 12, 6, 0, 2 * math.pi); c.fill()


def i_gearbox(c):
    teeth = 8
    for k in range(teeth):
        a = k * 2 * math.pi / teeth
        c.save(); c.translate(32, 32); c.rotate(a)
        c.rectangle(-4.5, -26, 9, 9); c.fill()
        c.restore()
    c.arc(32, 32, 18, 0, 2 * math.pi); c.stroke()
    c.arc(32, 32, 7, 0, 2 * math.pi); c.stroke()


def i_speedo(c):
    c.arc(32, 38, 24, math.pi, 2 * math.pi); c.stroke()
    for k in range(5):
        a = math.pi + k * math.pi / 4
        c.move_to(32 + 18 * math.cos(a), 38 + 18 * math.sin(a))
        c.line_to(32 + 23 * math.cos(a), 38 + 23 * math.sin(a))
        c.stroke()
    c.move_to(32, 38); c.line_to(46, 24); c.stroke()
    c.arc(32, 38, 4, 0, 2 * math.pi); c.fill()


def i_leds(c):
    for k, x in enumerate((10, 22, 34, 46)):
        c.arc(x + 4, 32, 5, 0, 2 * math.pi)
        c.fill() if k < 3 else c.stroke()
    c.move_to(6, 46); c.line_to(58, 46); c.stroke()


def i_tele(c):
    c.move_to(8, 10); c.line_to(8, 54); c.line_to(56, 54); c.stroke()
    c.move_to(14, 44); c.line_to(24, 30); c.line_to(34, 38); c.line_to(44, 18); c.line_to(54, 26); c.stroke()


def i_buttons(c):
    c.arc(32, 32, 24, 0, 2 * math.pi); c.stroke()
    for dx, dy in ((0, -10), (10, 0), (0, 10), (-10, 0)):
        c.arc(32 + dx, 32 + dy, 4.5, 0, 2 * math.pi); c.fill()


def i_carfn(c):
    c.arc(22, 32, 13, math.pi / 2, 3 * math.pi / 2); c.close_path(); c.stroke()
    for k, y in enumerate((20, 28, 36, 44)):
        c.move_to(34, y); c.line_to(56, y - 3 + k * 2); c.stroke()


def i_test(c):
    c.arc(32, 32, 24, 0, 2 * math.pi); c.stroke()
    c.move_to(20, 33); c.line_to(29, 42); c.line_to(45, 23); c.stroke()


def i_save(c):
    c.move_to(14, 34); c.line_to(27, 46); c.line_to(50, 18); c.stroke()


# ---- Racing theme: black, white and red (the main look) ------------------

RED = (0.91, 0.13, 0.18)
INK = (0.040, 0.045, 0.060, 0.96)
GREY = (0.55, 0.57, 0.63)
LOGO_FONT = "Montserrat"


def r_line(c, y, w, h=4):
    """Red segment then a grey line fading out (as in the banner)."""
    c.rectangle(0, y, 130, h)
    c.set_source_rgb(*RED)
    c.fill()
    g = cairo.LinearGradient(130, 0, w, 0)
    g.add_color_stop_rgba(0.0, 1, 1, 1, 0.22)
    g.add_color_stop_rgba(1.0, 1, 1, 1, 0.0)
    c.rectangle(130, y + h / 2 - 1, w - 130, 2)
    c.set_source(g)
    c.fill()


def r_header(out):
    h = 104
    s, c = canvas(W, h)
    rounded(c, 0, 0, W, h, 18, br=False, bl=False)
    c.save()
    c.clip_preserve()
    c.set_source_rgba(*INK)
    c.fill()
    # A sweeping curve with a red streak on the right.
    c.move_to(560, h + 10)
    c.curve_to(680, 80, 760, 30, 830, -20)
    c.line_to(860, -20)
    c.curve_to(790, 40, 710, 90, 600, h + 10)
    c.close_path()
    g = cairo.LinearGradient(560, h, 860, 0)
    g.add_color_stop_rgba(0, 1, 1, 1, 0.0)
    g.add_color_stop_rgba(1, 1, 1, 1, 0.10)
    c.set_source(g)
    c.fill()
    c.move_to(600, h + 10)
    c.curve_to(700, 84, 770, 44, 840, 0)
    c.set_line_width(3)
    g = cairo.LinearGradient(600, h, 840, 0)
    g.add_color_stop_rgba(0, *RED, 0.0)
    g.add_color_stop_rgba(1, *RED, 0.9)
    c.set_source(g)
    c.stroke()
    c.restore()
    # Logo: two slashes and the name in bold italic.
    c.set_source_rgb(1, 1, 1)
    for x0 in (30, 50):
        c.move_to(x0, 50)
        c.line_to(x0 + 16, 24)
        c.line_to(x0 + 26, 24)
        c.line_to(x0 + 10, 50)
        c.close_path()
        c.fill()
    c.select_font_face(LOGO_FONT, cairo.FONT_SLANT_ITALIC, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(30)
    c.move_to(84, 49)
    c.show_text("Wheel Bridge")
    r_line(c, h - 6, W - 30)
    save(s, out, "header.png")


def r_body(out):
    s, c = canvas(W, 16)
    c.rectangle(0, 0, W, 16)
    c.set_source_rgba(*INK)
    c.fill()
    for x in (0, W - 2):
        c.rectangle(x, 0, 2, 16)
        c.set_source_rgba(1, 1, 1, 0.06)
        c.fill()
    save(s, out, "body.png")
    s, c = canvas(W, 40)
    rounded(c, 0, -20, W, 60, 18, tl=False, tr=False)
    c.set_source_rgba(*INK)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.06)
    c.set_line_width(2)
    c.stroke()
    save(s, out, "bottom.png")
    s, c = canvas(W, 40)
    rounded(c, 0, 0, W, 60, 18, bl=False, br=False)
    c.set_source_rgba(*INK)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.06)
    c.set_line_width(2)
    c.stroke()
    c.save()
    c.translate(18, 0)
    r_line(c, 0, W - 36, 3)
    c.restore()
    save(s, out, "helptop.png")


def r_select(out):
    w, h = W, 64
    s, c = canvas(w, h)
    rounded(c, 10, 5, w - 20, h - 10, 8)
    g = cairo.LinearGradient(0, 0, w, 0)
    g.add_color_stop_rgba(0.0, *RED, 0.30)
    g.add_color_stop_rgba(0.45, 1, 1, 1, 0.06)
    g.add_color_stop_rgba(1.0, 1, 1, 1, 0.04)
    c.set_source(g)
    c.fill()
    c.rectangle(10, 5, 6, h - 10)
    c.set_source_rgb(*RED)
    c.fill()
    save(s, out, "select.png")


def r_divider(out):
    s, c = canvas(W, 6)
    g = cairo.LinearGradient(0, 0, W, 0)
    g.add_color_stop_rgba(0.0, 1, 1, 1, 0.22)
    g.add_color_stop_rgba(1.0, 1, 1, 1, 0.0)
    c.rectangle(0, 2, W, 2)
    c.set_source(g)
    c.fill()
    save(s, out, "divider.png")


def r_switch(out, on):
    w, h = 112, 56
    s, c = canvas(w, h)
    rounded(c, 4, 6, w - 8, h - 12, (h - 12) / 2)
    if on:
        c.set_source_rgb(*RED)
    else:
        c.set_source_rgba(1, 1, 1, 0.12)
    c.fill()
    kx = w - h / 2 - 2 if on else h / 2 + 2
    c.arc(kx, h / 2, h / 2 - 12, 0, 2 * math.pi)
    c.set_source_rgb(1, 1, 1) if on else c.set_source_rgba(*GREY, 1)
    c.fill()
    save(s, out, "switch_on.png" if on else "switch_off.png")


def r_knob(out):
    n = 48
    s, c = canvas(n, n)
    c.arc(n / 2, n / 2, n * 0.26, 0, 2 * math.pi)
    c.set_source_rgb(1, 1, 1)
    c.fill_preserve()
    c.set_source_rgb(*RED)
    c.set_line_width(4)
    c.stroke()
    save(s, out, "knob.png")


def r_chevron(out):
    n = 48
    s, c = canvas(n, n)
    c.move_to(19, 13)
    c.line_to(31, 24)
    c.line_to(19, 35)
    c.set_line_width(4)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.set_source_rgba(*GREY, 1)
    c.stroke()
    save(s, out, "chevron.png")


def r_toast(out):
    w, h = 900, 80
    s, c = canvas(w, h)
    rounded(c, 4, 4, w - 8, h - 8, 12)
    c.set_source_rgba(*INK)
    c.fill_preserve()
    c.set_source_rgba(1, 1, 1, 0.12)
    c.set_line_width(2)
    c.stroke()
    rounded(c, 4, 4, 14, h - 8, 6, tr=False, br=False)
    c.set_source_rgb(*RED)
    c.fill()
    save(s, out, "toast.png")


THEME_INI = {
    "racing": """; Menu theme: Racing (black, white and red). Made by tools/make-menu.py.
[Theme]
Name=Racing
; Glyph fonts under WheelBridge\\skins\\fonts
Text=montserrat-white
Value=montserrat-white
Accent=montserrat-red
Dim=montserrat-grey
Heading=montserrat-caps
; The header image carries the logo, so only the page name is drawn.
Title=0
PageUpper=1
; Slider colours, RRGGBBAA
Track=FFFFFF1F
Fill=E8202EFF
FillDim=C81E2AC0
""",
    "neon": """; Menu theme: Neon (pink, purple and cyan). Made by tools/make-menu.py.
[Theme]
Name=Neon
Text=fredoka-white
Value=fredoka-cyan
Accent=fredoka-pink
Dim=fredoka-cyan
Heading=fredoka-pink
Title=1
PageUpper=0
Track=FFFFFF26
Fill=FF3D8BFF
FillDim=C2408AE0
""",
}


def i_drift(c):
    # a car seen from above, sliding at an angle, with two arcs of smoke behind
    c.save(); c.translate(38, 24); c.rotate(-0.55)
    rounded(c, -16, -9, 32, 18, 6); c.stroke()
    for x in (-10, 10):
        for y in (-12, 12):
            rounded(c, x - 4, y - 2, 8, 4, 1.5); c.fill()
    c.restore()
    c.move_to(6, 46); c.curve_to(14, 44, 18, 40, 24, 36); c.stroke()
    c.move_to(14, 56); c.curve_to(22, 54, 28, 48, 34, 42); c.stroke()


def i_assist(c):
    # a shield with a tick
    c.move_to(32, 8); c.line_to(52, 16); c.line_to(50, 34); c.curve_to(48, 46, 40, 52, 32, 56)
    c.curve_to(24, 52, 16, 46, 14, 34); c.line_to(12, 16); c.close_path(); c.stroke()
    c.move_to(23, 32); c.line_to(30, 39); c.line_to(42, 25); c.stroke()


def i_cabin(c):
    # a speaker with sound waves
    c.move_to(10, 26); c.line_to(20, 26); c.line_to(32, 14); c.line_to(32, 50); c.line_to(20, 38); c.line_to(10, 38)
    c.close_path(); c.stroke()
    c.arc(32, 32, 10, -0.8, 0.8); c.stroke()
    c.arc(32, 32, 19, -0.8, 0.8); c.stroke()


def i_camera(c):
    rounded(c, 8, 18, 48, 34, 6); c.stroke()
    c.arc(32, 35, 10, 0, 2 * math.pi); c.stroke()
    c.move_to(22, 18); c.line_to(26, 11); c.line_to(38, 11); c.line_to(42, 18); c.stroke()


def i_menu(c):
    # three sliders
    for y, k in ((18, 40), (32, 22), (46, 34)):
        c.move_to(10, y); c.line_to(54, y); c.stroke()
        c.arc(k, y, 5, 0, 2 * math.pi); c.fill()


def i_sim(c):
    # a suspension spring over a wheel
    c.move_to(32, 6); c.line_to(32, 10); c.stroke()
    y = 10
    for i in range(5):
        c.move_to(22, y); c.line_to(42, y + 3); c.line_to(22, y + 6); y += 6
        c.stroke()
    c.move_to(32, y); c.line_to(32, y + 4); c.stroke()
    c.arc(32, 50, 10, 0, 2 * math.pi); c.stroke()


def i_hill(c):
    # a hill, a car parked on it, and an arrow rolling back down the slope
    c.move_to(5, 54); c.line_to(59, 54); c.line_to(59, 27); c.close_path(); c.stroke()
    a = math.atan2(-27, 54)
    c.save(); c.translate(42, 32); c.rotate(a)
    # local frame: x up the slope, negative y away from it; the car sits clear of the line
    c.move_to(-15, -5); c.line_to(-15, -12); c.line_to(-8, -13); c.line_to(-4, -20); c.line_to(8, -20)
    c.line_to(12, -13); c.line_to(16, -12); c.line_to(16, -5); c.close_path(); c.fill()
    c.restore()
    c.save(); c.translate(14, 31); c.rotate(a)
    c.move_to(9, 0); c.line_to(-8, 0); c.stroke()
    c.move_to(-2, -6); c.line_to(-8, 0); c.line_to(-2, 6); c.stroke()
    c.restore()


def icons(out):
    for name, f in (("steering", i_steering), ("force", i_force), ("preset", i_preset), ("shifter", i_shifter),
                    ("gearbox", i_gearbox), ("speedo", i_speedo), ("leds", i_leds), ("tele", i_tele),
                    ("buttons", i_buttons), ("carfn", i_carfn), ("test", i_test), ("save", i_save),
                    ("drift", i_drift), ("assist", i_assist), ("cabin", i_cabin), ("camera", i_camera),
                    ("menu", i_menu), ("sim", i_sim), ("hill", i_hill)):
        icon(out, name, f)


def write_ini(out, name):
    with open(os.path.join(out, "theme.ini"), "w", newline="\r\n") as fh:
        fh.write(THEME_INI[name])


def replay_icons(root):
    """White icons for the row of tools in a replay, and the shadow behind its line."""
    out = os.path.join(root, "replay")
    os.makedirs(out, exist_ok=True)

    def icon(name, draw):
        s, c = canvas(96, 96)
        c.scale(1.5, 1.5)
        c.set_source_rgba(1, 1, 1, 1)
        c.set_line_width(4.6)
        c.set_line_cap(cairo.LINE_CAP_ROUND)
        c.set_line_join(cairo.LINE_JOIN_ROUND)
        draw(c)
        save(s, out, name + ".png")

    def line(c, *pts, close=False, fill=False):
        c.move_to(*pts[0])
        for p in pts[1:]:
            c.line_to(*p)
        if close:
            c.close_path()
        c.fill_preserve() if fill else None
        c.stroke()

    def flag(c, x, d):
        line(c, (x, 12), (x, 52))
        line(c, (x, 14), (x + 15 * d, 21), (x, 28), close=True, fill=True)

    def circle(c, x, y, r, fill=False):
        c.new_sub_path()
        c.arc(x, y, r, 0, 2 * math.pi)
        c.fill() if fill else c.stroke()

    def camera(c, dx=0, k=1.0):
        c.save()
        c.translate(dx, 0)
        c.scale(k, k)
        rounded(c, 7, 19, 34, 27, 5)
        c.stroke()
        line(c, (45, 29), (57, 21), (57, 44), (45, 36), close=True, fill=True)
        c.restore()

    icon("prev", lambda c: (flag(c, 46, -1), line(c, (22, 24), (12, 34), (22, 44))))
    icon("next", lambda c: (flag(c, 18, 1), line(c, (42, 24), (52, 34), (42, 44))))
    icon("play", lambda c: line(c, (20, 14), (50, 32), (20, 50), close=True, fill=True))
    icon("pause", lambda c: (c.set_line_width(9), line(c, (22, 16), (22, 48)), line(c, (42, 16), (42, 48))))

    def slow(c):
        c.arc(32, 36, 21, math.pi * 0.92, math.pi * 2.08)
        c.stroke()
        line(c, (32, 36), (20, 26))
        circle(c, 32, 36, 4, True)
    icon("slow", slow)
    icon("camera", camera)

    def keep(c):
        camera(c, 2, 0.72)
        line(c, (49, 38), (49, 56))
        line(c, (40, 47), (58, 47))
    icon("keep", keep)

    def drop(c):
        camera(c, 2, 0.72)
        line(c, (42, 41), (56, 55))
        line(c, (56, 41), (42, 55))
    icon("drop", drop)

    def free(c):
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            tip = (32 + 24 * dx, 32 + 24 * dy)
            line(c, (32 + 9 * dx, 32 + 9 * dy), tip)
            line(c, (tip[0] - 7 * dx - 6 * dy, tip[1] - 7 * dy - 6 * dx), tip, (tip[0] - 7 * dx + 6 * dy, tip[1] - 7 * dy + 6 * dx))
    icon("free", free)
    icon("in", lambda c: (line(c, (30, 12), (18, 12), (18, 52), (30, 52)), line(c, (32, 32), (50, 32)), line(c, (43, 25), (50, 32), (43, 39))))
    icon("out", lambda c: (line(c, (34, 12), (46, 12), (46, 52), (34, 52)), line(c, (32, 32), (14, 32)), line(c, (21, 25), (14, 32), (21, 39))))

    def loop(c):
        c.arc(32, 32, 19, math.pi * 1.25, math.pi * 1.95)
        c.stroke()
        c.arc(32, 32, 19, math.pi * 0.25, math.pi * 0.95)
        c.stroke()
        line(c, (54, 18), (50.5, 29), (40, 25), close=True, fill=True)
        line(c, (10, 46), (13.5, 35), (24, 39), close=True, fill=True)
    icon("loop", loop)

    def ghost(c):
        c.move_to(14, 52)
        c.line_to(14, 30)
        c.arc(32, 30, 18, math.pi, 2 * math.pi)
        c.line_to(50, 52)
        for x, y in ((44, 46), (38, 52), (32, 46), (26, 52), (20, 46), (14, 52)):
            c.line_to(x, y)
        c.close_path()
        c.stroke()
        circle(c, 25, 30, 3.4, True)
        circle(c, 39, 30, 3.4, True)
    icon("ghost", ghost)

    def disk(c):
        line(c, (32, 10), (32, 36))
        line(c, (21, 26), (32, 37), (43, 26))
        line(c, (12, 40), (12, 52), (52, 52), (52, 40))
    icon("save", disk)
    def eye(c):
        c.move_to(8, 32); c.curve_to(18, 16, 46, 16, 56, 32); c.curve_to(46, 48, 18, 48, 8, 32)
        c.stroke()
        circle(c, 32, 32, 6)
        line(c, (14, 52), (50, 12))
    icon("hide", eye)

    def glide(c):
        circle(c, 13, 46, 5, True)
        c.move_to(20, 42); c.curve_to(34, 40, 26, 20, 46, 19)
        c.stroke()
        line(c, (39, 11), (49, 18.5), (41, 28))
    icon("glide", glide)
    def inside(c):                                  # a steering wheel
        circle(c, 32, 32, 21)
        circle(c, 32, 32, 5, True)
        line(c, (12, 30), (27, 31)); line(c, (52, 30), (37, 31)); line(c, (32, 37), (32, 52))
    icon("inside", inside)
    icon("leave", lambda c: (line(c, (17, 17), (47, 47)), line(c, (47, 17), (17, 47))))

    s, c = canvas(16, 256)
    g = cairo.LinearGradient(0, 0, 0, 256)
    for k in range(17):
        x = k / 16
        g.add_color_stop_rgba(x, 0.01, 0.012, 0.02, 0.86 * (x * x * (3 - 2 * x)))
    c.set_source(g)
    c.paint()
    save(s, out, "shade.png")

    # Behind the chosen one, in each theme.
    for theme, stops in (("neon", (PINK, (0.78, 0.22, 0.85), PURPLE)), ("racing", (RED, RED, (0.70, 0.08, 0.12)))):
        s, c = canvas(96, 96)
        rounded(c, 3, 3, 90, 90, 22)
        g = cairo.LinearGradient(0, 0, 96, 96)
        for k, col in enumerate(stops):
            g.add_color_stop_rgb(k / 2, *col)
        c.set_source(g)
        c.fill()
        save(s, os.path.join(root, theme), "pick.png")


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else "menu"
    out = os.path.join(root, "racing")
    os.makedirs(out, exist_ok=True)
    r_header(out)
    r_body(out)
    r_select(out)
    r_divider(out)
    r_switch(out, True)
    r_switch(out, False)
    r_knob(out)
    dot(out, "changed.png", RED, glow=False)
    r_chevron(out)
    r_toast(out)
    icons(out)
    write_ini(out, "racing")

    out = os.path.join(root, "neon")
    os.makedirs(out, exist_ok=True)
    header(out)
    body(out)
    selection(out)
    divider(out)
    switch(out, True)
    switch(out, False)
    dot(out, "knob.png", CYAN)
    dot(out, "changed.png", (1.0, 0.72, 0.25), glow=False)
    chevron(out)
    toast(out)
    icons(out)
    write_ini(out, "neon")
    replay_icons(root)
    print("menu artwork written to", root)


if __name__ == "__main__":
    main()
