#!/usr/bin/env python3
"""Draws the GitHub social preview banner (1280 x 640, original artwork).

    pip install cairocffi
    python tools/make-banner.py docs/banner.png
"""
import math
import sys

import cairocffi as cairo

PINK = (1.00, 0.24, 0.55)
CYAN = (0.22, 0.90, 0.96)
PURPLE = (0.48, 0.30, 1.00)
W, H = 1280, 640
FONT = "Fredoka"


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "banner.png"
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    c = cairo.Context(s)
    c.set_antialias(cairo.ANTIALIAS_BEST)
    # Night background with a pink-to-purple glow.
    g = cairo.LinearGradient(0, 0, W, H)
    g.add_color_stop_rgb(0, 0.06, 0.05, 0.12)
    g.add_color_stop_rgb(1, 0.03, 0.03, 0.07)
    c.set_source(g); c.paint()
    g = cairo.RadialGradient(1035, 330, 20, 1035, 330, 520)
    g.add_color_stop_rgba(0, *PINK, 0.45)
    g.add_color_stop_rgba(0.5, *PURPLE, 0.18)
    g.add_color_stop_rgba(1, *PURPLE, 0.0)
    c.set_source(g); c.paint()
    # Speed lines.
    for k in range(18):
        y = 60 + k * 31
        x0 = 40 + (k * 173) % 420
        g = cairo.LinearGradient(x0, 0, x0 + 520, 0)
        g.add_color_stop_rgba(0, *CYAN, 0.0)
        g.add_color_stop_rgba(1, *CYAN, 0.10 if k % 3 else 0.22)
        c.rectangle(x0, y, 520, 2)
        c.set_source(g); c.fill()

    # Steering wheel with a rev arc around it.
    cx, cy, r = 1035, 330, 165
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    start, sweep = math.radians(135), math.radians(270)
    c.set_line_width(14)
    c.arc(cx, cy, r + 46, start, start + sweep)
    c.set_source_rgba(1, 1, 1, 0.10); c.stroke()
    g = cairo.LinearGradient(cx - r, 0, cx + r, 0)
    g.add_color_stop_rgb(0, *CYAN)
    g.add_color_stop_rgb(0.6, *PINK)
    g.add_color_stop_rgb(1, *PURPLE)
    c.arc(cx, cy, r + 46, start, start + sweep * 0.82)
    c.set_source(g); c.stroke()
    for k in range(10):
        a = start + sweep * k / 9
        c.move_to(cx + (r + 62) * math.cos(a), cy + (r + 62) * math.sin(a))
        c.line_to(cx + (r + 74) * math.cos(a), cy + (r + 74) * math.sin(a))
        c.set_source_rgba(1, 1, 1, 0.55 if k < 8 else 0.9)
        c.set_line_width(4); c.stroke()
    c.set_line_width(30)
    c.arc(cx, cy, r, 0, 2 * math.pi)
    c.set_source_rgb(0.92, 0.93, 0.97); c.stroke()
    c.set_line_width(26)
    c.move_to(cx - r + 10, cy + 6); c.line_to(cx - 52, cy + 14); c.stroke()
    c.move_to(cx + r - 10, cy + 6); c.line_to(cx + 52, cy + 14); c.stroke()
    c.move_to(cx, cy + 60); c.line_to(cx, cy + r - 10); c.stroke()
    c.arc(cx, cy + 14, 58, 0, 2 * math.pi)
    c.set_source_rgb(0.92, 0.93, 0.97); c.fill()
    c.arc(cx, cy + 14, 30, 0, 2 * math.pi)
    g = cairo.LinearGradient(cx - 30, 0, cx + 30, 0)
    g.add_color_stop_rgb(0, *PINK); g.add_color_stop_rgb(1, *PURPLE)
    c.set_source(g); c.fill()
    c.rectangle(cx - 8, cy - r - 15, 16, 30)
    c.set_source_rgb(*CYAN); c.fill()

    # Title and tagline.
    c.select_font_face(FONT, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(104)
    c.move_to(80, 300)
    c.set_source_rgb(1, 1, 1)
    c.show_text("Wheel Bridge")
    c.set_font_size(36)
    c.move_to(84, 365)
    c.set_source_rgb(*CYAN)
    c.show_text("Racing wheels for GTA VI")
    c.set_font_size(26)
    lines = ["Force feedback  •  Manual gearbox & clutch", "H-shifter  •  In-game menu  •  Speedometer"]
    for k, t in enumerate(lines):
        c.move_to(86, 440 + k * 42)
        c.set_source_rgba(1, 1, 1, 0.78)
        c.show_text(t)
    # Accent bar.
    g = cairo.LinearGradient(80, 0, 560, 0)
    g.add_color_stop_rgb(0, *PINK); g.add_color_stop_rgb(1, *PURPLE)
    c.rectangle(84, 392, 420, 6)
    c.set_source(g); c.fill()
    s.write_to_png(out)
    print("banner written to", out)


if __name__ == "__main__":
    main()
