"""Two more racing-dash layouts for Wheel Bridge (original artwork,
GPL-3.0-or-later), each with an optional portrait slot (portrait.png, added
by the user, not included):

  dash-center: portrait left, gear / speed / NOS / title in the middle,
               tachometer right (900 x 450).
  dash-round:  big tachometer left with gear / speed / NOS over its foot,
               a round portrait frame right, title strip below it (900 x 600).

Called from tools/make-skins.py.
"""
import math
import os

import cairocffi as cairo

from fuel_gauge import center_fuel, round_fuel
from racing_dash import CYAN, DARK, EDGE, PANEL, PINK, RED_FROM, poly, symbol, text

LIGHT_COLOURS = {
    "indicator_left": (0.20, 0.95, 0.35), "headlights": (0.20, 0.95, 0.35), "high_beam": (0.25, 0.55, 1.0),
    "engine_off": (1.0, 0.70, 0.10), "indicator_right": (0.20, 0.95, 0.35),
}
LIGHT_ORDER = ["indicator_left", "headlights", "high_beam", "engine_off", "indicator_right"]


class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h

    def surface(self):
        s = cairo.ImageSurface(cairo.FORMAT_ARGB32, self.w, self.h)
        c = cairo.Context(s)
        c.set_antialias(cairo.ANTIALIAS_BEST)
        return s, c


class Dial:
    def __init__(self, cx, cy, r, start_deg, sweep_deg, labels_r=None, num_size=34):
        self.cx, self.cy, self.r = cx, cy, r
        self.start, self.sweep = math.radians(start_deg), math.radians(sweep_deg)
        self.labels_r = labels_r or r - 66
        self.num_size = num_size

    def angle(self, f):
        return self.start + self.sweep * f

    def body(self, c, label_y):
        cx, cy, R = self.cx, self.cy, self.r
        bezel = R + 18
        c.arc(cx, cy, bezel + 6, 0, 2 * math.pi)
        c.set_source_rgba(0, 0, 0, 0.6)
        c.fill()
        g = cairo.LinearGradient(cx, cy - bezel, cx, cy + bezel)
        g.add_color_stop_rgb(0, 0.27, 0.28, 0.30)
        g.add_color_stop_rgb(1, 0.15, 0.155, 0.17)
        c.arc(cx, cy, bezel, 0, 2 * math.pi)
        c.set_source(g)
        c.fill()
        c.arc(cx, cy, R, 0, 2 * math.pi)
        c.set_source_rgba(*DARK, 1)
        c.fill()
        # Inner shading ring, as on real gauges.
        c.arc(cx, cy, R * 0.45, self.angle(0.05), self.angle(0.6))
        c.set_source_rgba(1, 1, 1, 0.06)
        c.set_line_width(R * 0.14)
        c.stroke()
        c.set_line_cap(cairo.LINE_CAP_ROUND)
        for i in range(41):
            f = i / 40
            a = self.angle(f)
            major, mid = i % 4 == 0, i % 2 == 0
            r1 = R - 8
            r0 = r1 - (R * 0.15 if major else R * 0.09 if mid else R * 0.05)
            c.move_to(cx + r0 * math.cos(a), cy + r0 * math.sin(a))
            c.line_to(cx + r1 * math.cos(a), cy + r1 * math.sin(a))
            c.set_source_rgba(*(PINK if f >= RED_FROM else (1, 1, 1)), 1 if major else 0.8)
            c.set_line_width(7 if major else 4 if mid else 2.5)
            c.stroke()
        c.arc(cx, cy, R - 5, self.angle(RED_FROM), self.angle(1))
        c.set_source_rgba(*PINK, 1)
        c.set_line_width(10)
        c.stroke()
        for i in range(11):
            a = self.angle(i / 10)
            text(c, str(i), cx + self.labels_r * math.cos(a), cy + self.labels_r * math.sin(a), self.num_size, (1, 1, 1))
        text(c, "RPM", cx, label_y, R * 0.13, (1, 1, 1))

    def needle(self, c, f):
        cx, cy = self.cx, self.cy
        a = self.angle(f)
        ca, sa = math.cos(a), math.sin(a)
        px, py = -sa, ca
        tip, tail, w = self.r - 22, -self.r * 0.1, self.r * 0.035
        pts = [(cx + tail * ca + px * w, cy + tail * sa + py * w), (cx + tip * ca + px * 1.5, cy + tip * sa + py * 1.5),
               (cx + tip * ca - px * 1.5, cy + tip * sa - py * 1.5), (cx + tail * ca - px * w, cy + tail * sa - py * w)]
        rgb = PINK if f >= RED_FROM else CYAN
        for width, alpha in ((10, 0.18), (0, 1.0)):
            poly(c, pts)
            c.set_source_rgba(*rgb, alpha)
            if width:
                c.set_line_width(width)
                c.stroke()
            else:
                c.fill()

    def hub(self, c):
        c.arc(self.cx, self.cy, self.r * 0.1, 0, 2 * math.pi)
        c.set_source_rgba(0.06, 0.06, 0.07, 1)
        c.fill_preserve()
        c.set_source_rgba(1, 1, 1, 1)
        c.set_line_width(5)
        c.stroke()

    def shift(self, c):
        for width, alpha in ((28, 0.25), (12, 0.6), (5, 1.0)):
            c.arc(self.cx, self.cy, self.r + 14, 0, 2 * math.pi)
            c.set_source_rgba(*PINK, alpha)
            c.set_line_width(width)
            c.stroke()


def box(c, pts, fill=(0.03, 0.03, 0.035, 0.97), edge=EDGE, width=3):
    poly(c, pts)
    c.set_source_rgba(*fill)
    c.fill_preserve()
    c.set_source_rgba(*edge, 1)
    c.set_line_width(width)
    c.stroke()


def lights_strip(c, x0, y, spacing=40, unlit=True):
    poly(c, [(x0 - 26, y - 21), (x0 + spacing * 4 + 30, y - 21), (x0 + spacing * 4 + 22, y + 21), (x0 - 34, y + 21)])
    c.set_source_rgba(0, 0, 0, 0.55)
    c.set_line_width(8)
    c.stroke_preserve()
    c.set_source_rgba(*DARK, 0.97)
    c.fill()
    if unlit:
        for k, name in enumerate(LIGHT_ORDER):
            c.set_source_rgba(0.32, 0.33, 0.36, 1)
            symbol(c, name, x0 + k * spacing, y)


def light_image(canvas, path, name, x, y):
    s, c = canvas.surface()
    rgb = LIGHT_COLOURS[name]
    c.save()
    c.set_source_rgba(*rgb, 0.35)
    symbol(c, name, x, y)
    c.set_line_width(9)
    c.stroke()
    c.restore()
    c.set_source_rgba(*rgb, 1)
    symbol(c, name, x, y)
    s.write_to_png(path)


def nos_frames(canvas, out, x0, x1, y, h):
    for i in range(101):
        s, c = canvas.surface()
        f = i / 100
        if f > 0:
            c.rectangle(x0, y, (x1 - x0) * f, h)
            c.set_source_rgba(*(CYAN if f > 0.2 else PINK), 1)
            c.fill()
        s.write_to_png(os.path.join(out, "nos_%03d.png" % i))
    s, c = canvas.surface()
    for width, alpha in ((14, 0.25), (5, 0.8)):
        c.rectangle(x0 - 6, y - 6, x1 - x0 + 12, h + 12)
        c.set_source_rgba(*CYAN, alpha)
        c.set_line_width(width)
        c.stroke()
    s.write_to_png(os.path.join(out, "nos_active.png"))


def nos_track(c, label_x, x0, x1, y, h, label_size=30):
    text(c, "NOS", label_x, y + h / 2, label_size, (1, 1, 1))
    c.rectangle(x0 - 4, y - 4, x1 - x0 + 8, h + 8)
    c.set_source_rgba(0.75, 0.77, 0.8, 0.8)
    c.set_line_width(2)
    c.stroke()
    c.rectangle(x0, y, x1 - x0, h)
    c.set_source_rgba(0.25, 0.26, 0.28, 1)
    c.fill()


def dial_frames(canvas, dial, out):
    for i in range(101):
        s, c = canvas.surface()
        dial.needle(c, i / 100)
        s.write_to_png(os.path.join(out, "needle_%03d.png" % i))
    s, c = canvas.surface()
    dial.hub(c)
    s.write_to_png(os.path.join(out, "hub.png"))
    s, c = canvas.surface()
    dial.shift(c)
    s.write_to_png(os.path.join(out, "shift.png"))


# --- portrait helpers ---------------------------------------------------------
# Your picture can sit in two places: beside the dial (portrait.png, solid,
# animated) and inside the dial face (portrait_dial.png, see-through). For the
# second, panel_top.png is the panel with the dial face cut out, drawn over
# the picture so the ticks, numbers and boxes stay on top.
MOTION = "Bob=3\nHop=12\nShake=7\nPulse=4"
REACTIONS = (("blink", "blink"), ("hit", "hit"), ("excited", "excited"))


def side_portrait_layers(x, y, w, h):
    """The side portrait plus optional reaction pictures, all moving together."""
    geo = "X=%d\nY=%d\nW=%d\nH=%d" % (x, y, w, h)
    out = ["Image=portrait.png\nOptional=1\n%s\n%s" % (geo, MOTION)]
    for name, value in REACTIONS:
        out.append("; Optional reaction picture, shown while '%s'.\nImage=portrait_%s.png\nOptional=1\nVisible=%s\n%s\n%s"
                   % (value, name, value, geo, MOTION))
    return out


def dial_portrait_layers(cx, cy, r):
    """portrait_dial.png inside the face (round picture), then the panel again on top."""
    return ["; Picture inside the dial face: a round (circle-cut) PNG. Portrait opacity in the menu.\n"
            "Image=portrait_dial.png\nOptional=1\nSeeThrough=1\nX=%d\nY=%d\nW=%d\nH=%d" % (cx - r, cy - r, 2 * r, 2 * r),
            "Image=panel_top.png"]


def panel_top(out, cx, cy, r, face=(0.08, 0.085, 0.095)):
    """Copy of panel.png with the plain dial face made transparent."""
    from PIL import Image
    import numpy as np
    im = np.array(Image.open(os.path.join(out, "panel.png")).convert("RGBA")).astype(np.float32)
    h, w = im.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w]
    inside = (xx - cx) ** 2 + (yy - cy) ** 2 <= (r - 1) ** 2
    d = np.sqrt(((im[:, :, :3] - np.array(face) * 255) ** 2).sum(axis=2))
    a = np.clip((d - 22) / 50, 0, 1)
    im[:, :, 3] = np.where(inside, im[:, :, 3] * a, im[:, :, 3])
    Image.fromarray(im.astype(np.uint8)).save(os.path.join(out, "panel_top.png"))


def common_layers(lights, rest):
    """skin.ini text for the lights, then the given layers; numbered later."""
    layers = []
    for name in LIGHT_ORDER:
        layers.append("Image=light_%s.png\nVisible=%s" % (name, name))
    return layers + rest


def write_ini(out, header, layers):
    with open(os.path.join(out, "skin.ini"), "w", newline="\r\n") as f:
        f.write(header)
        for i, body in enumerate(layers, 1):
            f.write("\n[Layer%d]\n%s\n" % (i, body))


PORTRAIT_NOTE = """;
; Portrait: put your own picture in this folder as portrait.png (transparent
; background looks best); it moves with the car (Animate portrait in the menu).
; Optional extras: portrait_dial.png (round picture inside the dial,
; see-through), portrait_blink.png (eyes closed: blinks), portrait_hit.png
; (after a crash), portrait_excited.png (shift light or nitro). None is included.
"""


# --- dash-center (900 x 450) ------------------------------------------------
def dash_center(out):
    os.makedirs(out, exist_ok=True)
    cv = Canvas(960, 450)
    dial = Dial(800, 225, 146, 135, 270, labels_r=146 - 50, num_size=26)
    s, c = cv.surface()
    # Middle panel: an angled slab with a cyan outline and a pink tab.
    slab = [(170, 160), (252, 92), (650, 92), (690, 60), (750, 60), (750, 410), (252, 410), (170, 330)]
    poly(c, slab)
    c.set_source_rgba(0, 0, 0, 0.6)
    c.set_line_width(14)
    c.stroke_preserve()
    c.set_source_rgba(0.04, 0.04, 0.05, 0.97)
    c.fill_preserve()
    c.set_source_rgba(*CYAN, 1)
    c.set_line_width(4)
    c.stroke()
    poly(c, [(650, 70), (700, 40), (750, 40), (750, 60), (690, 60), (662, 82)])
    c.set_source_rgba(*PINK, 1)
    c.fill()
    # Gear box, speed area, NOS row, title strip.
    box(c, [(332, 132), (422, 132), (400, 222), (310, 222)], fill=(0, 0, 0, 0.95), edge=CYAN, width=4)
    poly(c, [(430, 112), (640, 112), (625, 236), (416, 236)])
    c.set_source_rgba(0.09, 0.09, 0.1, 1)
    c.fill()
    poly(c, [(312, 254), (650, 254), (640, 304), (302, 304)])
    c.set_source_rgba(0.09, 0.09, 0.1, 1)
    c.fill()
    nos_track(c, 346, 386, 630, 266, 26, 28)
    poly(c, [(312, 322), (650, 322), (640, 370), (302, 370)])
    c.set_source_rgba(0.12, 0.12, 0.13, 1)
    c.fill()
    for x in (312, 328):
        poly(c, [(x, 360), (x + 10, 332), (x + 18, 332), (x + 8, 360)])
        c.set_source_rgba(*CYAN, 1)
        c.fill()
    for x in (616, 632):
        poly(c, [(x, 360), (x + 10, 332), (x + 18, 332), (x + 8, 360)])
        c.set_source_rgba(*PINK, 1)
        c.fill()
    lights_strip(c, 470, 392, spacing=38)
    dial.body(c, dial.cy + 95)
    s.write_to_png(os.path.join(out, "panel.png"))
    nos_frames(cv, out, 386, 630, 266, 26)
    dial_frames(cv, dial, out)
    for k, name in enumerate(LIGHT_ORDER):
        light_image(cv, os.path.join(out, "light_%s.png" % name), name, 470 + k * 38, 392)
    header = """; Wheel Bridge "Dash center" speedometer (original artwork, GPL-3.0-or-later).
; Made by tools/make-skins.py. Canvas 900 x 450; layers are drawn in order.
""" + PORTRAIT_NOTE + """[Skin]
Name=Dash center
Width=960
Height=450
"""
    layers = [
        "Image=panel.png",
    ] + dial_portrait_layers(dial.cx, dial.cy, dial.r) + side_portrait_layers(0, 0, 295, 450) + [
        "Frames=nos_%03d.png\nCount=101\nValue=nitro_level\nScale=100",
        "Image=nos_active.png\nVisible=nitro",
    ] + common_layers(True, [
        "Frames=needle_%03d.png\nCount=101\nValue=rpm_frac\nScale=100",
        "Image=hub.png",
        "Image=shift.png\nVisible=shift",
        "; Title: change the text to anything you like.\nText=WHEEL BRIDGE\nFont=..\\fonts\\fredoka-white\nX=476\nY=330\nSize=30\nColor=FFFFFFFF",
        "; Gear\nNames=R,N,1,2,3,4,5,6,7,8,9,10\nValue=gear\nFont=..\\fonts\\fredoka-white\nAltFont=..\\fonts\\fredoka-pink\nX=366\nY=131\nSize=86\nColor=FFFFFFFF\nAltColor=FF2E6BFF\nAltWhen=shift_on",
        "Names=AUTO,MANUAL\nValue=manual\nFont=..\\fonts\\fredoka-cyan\nX=800\nY=328\nSize=21\nColor=1AEBE6FF",
        "; Speed\nText=%.0f\nValue=speed\nFont=..\\fonts\\fredoka-white\nX=520\nY=99\nSize=130\nColor=FFFFFFFF",
        "Names=km/h,mph\nValue=mph\nFont=..\\fonts\\fredoka-white\nX=624\nY=203\nSize=34\nColor=FFFFFFFF\nAlign=right",
    ])
    layers += center_fuel(out, CYAN, PINK)
    write_ini(out, header, layers)
    panel_top(out, dial.cx, dial.cy, dial.r)


# --- dash-round (900 x 600) -------------------------------------------------
def dash_round(out):
    os.makedirs(out, exist_ok=True)
    cv = Canvas(900, 600)
    dial = Dial(300, 285, 250, 135, 225, num_size=40)
    # The frame sits under the dial: panel_back is drawn before the portrait.
    s, c = cv.surface()
    c.arc(680, 300, 214, 0, 2 * math.pi)
    c.set_source_rgba(0, 0, 0, 0.6)
    c.set_line_width(14)
    c.stroke_preserve()
    c.set_source_rgba(0.55, 0.92, 0.82, 1)
    c.fill()
    s.write_to_png(os.path.join(out, "frame.png"))
    s, c = cv.surface()
    c.arc(680, 300, 210, 0, 2 * math.pi)
    c.set_source_rgba(*PINK, 1)
    c.set_line_width(10)
    c.stroke()
    s.write_to_png(os.path.join(out, "frame_ring.png"))
    s, c = cv.surface()
    dial.body(c, dial.cy + 105)
    # Boxes over the foot of the dial, then the title strip and lights on the right.
    box(c, [(130, 450), (222, 450), (212, 540), (118, 540)], fill=(0.05, 0.05, 0.055, 0.98), edge=EDGE, width=5)
    box(c, [(232, 440), (600, 440), (586, 540), (222, 540)], fill=(0.05, 0.05, 0.055, 0.98), edge=EDGE, width=5)
    box(c, [(110, 550), (590, 550), (580, 596), (100, 596)], fill=(0.16, 0.165, 0.18, 0.98), edge=EDGE, width=4)
    nos_track(c, 150, 196, 566, 561, 24, 26)
    poly(c, [(560, 520), (885, 520), (868, 574), (543, 574)])
    c.set_source_rgba(*PINK, 1)
    c.set_line_width(8)
    c.stroke_preserve()
    c.set_source_rgba(0.06, 0.06, 0.065, 1)
    c.fill()
    lights_strip(c, 640, 492, spacing=40)
    s.write_to_png(os.path.join(out, "panel.png"))
    nos_frames(cv, out, 196, 566, 561, 24)
    dial_frames(cv, dial, out)
    for k, name in enumerate(LIGHT_ORDER):
        light_image(cv, os.path.join(out, "light_%s.png" % name), name, 640 + k * 40, 492)
    header = """; Wheel Bridge "Dash round" speedometer (original artwork, GPL-3.0-or-later).
; Made by tools/make-skins.py. Canvas 900 x 600; layers are drawn in order.
""" + PORTRAIT_NOTE + """; The portrait is drawn in the round frame on the right (square picture, round crop
; looks best).
[Skin]
Name=Dash round
Width=900
Height=600
"""
    layers = [
        "Image=frame.png",
    ] + side_portrait_layers(470, 90, 420, 420) + [
        "Image=frame_ring.png",
        "Image=panel.png",
    ] + dial_portrait_layers(dial.cx, dial.cy, dial.r) + [
        "Frames=nos_%03d.png\nCount=101\nValue=nitro_level\nScale=100",
        "Image=nos_active.png\nVisible=nitro",
    ] + common_layers(True, [
        "Frames=needle_%03d.png\nCount=101\nValue=rpm_frac\nScale=100",
        "Image=hub.png",
        "Image=shift.png\nVisible=shift",
        "; Title: change the text to anything you like.\nText=WHEEL BRIDGE\nFont=..\\fonts\\fredoka-white\nX=712\nY=530\nSize=30\nColor=FFFFFFFF",
        "; Gear\nNames=R,N,1,2,3,4,5,6,7,8,9,10\nValue=gear\nFont=..\\fonts\\fredoka-white\nAltFont=..\\fonts\\fredoka-pink\nX=170\nY=449\nSize=86\nColor=FFFFFFFF\nAltColor=FF2E6BFF\nAltWhen=shift_on",
        "Names=AUTO,MANUAL\nValue=manual\nFont=..\\fonts\\fredoka-cyan\nX=300\nY=323\nSize=26\nColor=1AEBE6FF",
        "; Speed\nText=%.0f\nValue=speed\nFont=..\\fonts\\fredoka-white\nX=392\nY=434\nSize=120\nColor=FFFFFFFF",
        "Names=km/h,mph\nValue=mph\nFont=..\\fonts\\fredoka-white\nX=560\nY=492\nSize=30\nColor=FFFFFFFF\nAlign=right",
    ])
    layers += round_fuel(out, CYAN, PINK)
    write_ini(out, header, layers)
    panel_top(out, dial.cx, dial.cy, dial.r)
