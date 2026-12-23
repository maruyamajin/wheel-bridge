"""Fuel gauge and overheat light for the Wheel Bridge speedometers (original
artwork, GPL-3.0-or-later). Drawn as its own small pictures over a skin, so any
skin can use them: fuel_back (pump and empty bar), fuel_000..020 (the bar, one
per 5%, faded into each other), fuel_low (the pump in red) and hot (a thermometer).

Called from the skin generators; returns the skin.ini layers.
"""
import math
import os

import cairocffi as cairo

COUNT = 21
LOW = 0.12          # as kFuelLow in src/EngineDash.inl
HOT = (1.0, 0.36, 0.12)


def pump(c, x, y, s, rgb):
    """A fuel pump, about 20 s wide and 22 s high, centred on x, y."""
    c.save()
    c.translate(x, y)
    c.scale(s, s)
    c.set_source_rgba(*rgb, 1)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_fill_rule(cairo.FILL_RULE_EVEN_ODD)
    c.rectangle(-9, -10, 11, 19)
    c.rectangle(-6.5, -7.5, 6, 6)          # its window
    c.fill()
    c.rectangle(-10.5, 8, 14, 3)
    c.fill()
    c.set_line_width(2)                    # the hose
    c.move_to(2, 1)
    c.line_to(4.5, 1)
    c.curve_to(6, 1, 6, 2, 6, 3)
    c.line_to(6, 5)
    c.curve_to(6, 8, 9.5, 8, 9.5, 5)
    c.line_to(9.5, -4)
    c.line_to(6, -8)
    c.stroke()
    c.restore()


def thermometer(c, x, y, s, rgb):
    c.save()
    c.translate(x, y)
    c.scale(s, s)
    c.set_source_rgba(*rgb, 1)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_width(4.5)
    c.move_to(0, -8.5)
    c.line_to(0, 3)
    c.stroke()
    c.arc(0, 5, 5, 0, 2 * math.pi)
    c.fill()
    c.set_line_width(2)
    for k in (-8, -4, 0):
        c.move_to(4.5, k)
        c.line_to(8, k)
    c.stroke()
    c.restore()


def fuel_gauge(out, box, pump_at, hot_at, colour, low, icon=(1, 1, 1), size=0.85, bar=None, arc=None, outline=True):
    """`box`: x, y, w, h of the pictures on the skin's canvas; everything else in
    canvas pixels too. bar: x0, x1, y, h. arc: cx, cy, r, width, empty and full
    angle in degrees."""
    bx, by, bw, bh = box

    def picture(name, draw):
        s = cairo.ImageSurface(cairo.FORMAT_ARGB32, bw, bh)
        c = cairo.Context(s)
        c.set_antialias(cairo.ANTIALIAS_BEST)
        c.translate(-bx, -by)
        draw(c)
        s.write_to_png(os.path.join(out, name))

    def level(c, f, rgba, grow=0.0):
        if f <= 0:
            return
        c.set_source_rgba(*rgba)
        if bar:
            x0, x1, y, h = bar
            c.rectangle(x0 - grow, y - grow, (x1 - x0) * f + 2 * grow, h + 2 * grow)
            c.fill()
        else:
            cx, cy, r, w, a0, a1 = arc
            a0, a1 = math.radians(a0), math.radians(a1)
            pad = grow / r
            c.set_line_width(w + 2 * grow)
            c.arc_negative(cx, cy, r, a0 + pad, a0 + (a1 - a0) * f - pad)
            c.stroke()

    def back(c):
        if outline:
            level(c, 1, (0, 0, 0, 0.6), 4.5)
            level(c, 1, (0.75, 0.77, 0.8, 0.8), 2.5)
        level(c, 1, (0.17, 0.175, 0.19, 1), 0.8 if outline else 0)
        pump(c, pump_at[0], pump_at[1], size, icon)

    picture("fuel_back.png", back)
    for i in range(COUNT):
        f = i / (COUNT - 1)
        picture("fuel_%03d.png" % i, lambda c: level(c, f, (*(low if f <= LOW else colour), 1)))
    picture("fuel_low.png", lambda c: pump(c, pump_at[0], pump_at[1], size, low))
    picture("hot.png", lambda c: thermometer(c, hot_at[0], hot_at[1], size, HOT))
    return fuel_layers(box)


def fuel_layers(box, folder=""):
    """The skin.ini text; `folder` for a skin that borrows another's pictures."""
    place = "X=%d\nY=%d\nW=%d\nH=%d" % box
    return [
        "; Fuel gauge: the car's own tank (needs ViceHook 0.29.2 or newer).\nImage=%sfuel_back.png\nVisible=fuel_on\n%s" % (folder, place),
        "Frames=%sfuel_%%03d.png\nCount=%d\nValue=fuel_level\nScale=%d\nVisible=fuel_on\n%s" % (folder, COUNT, COUNT - 1, place),
        "Image=%sfuel_low.png\nVisible=fuel_low\n%s" % (folder, place),
        "; Engine too hot (Overheat light at in the menu).\nImage=%shot.png\nVisible=overheat\n%s" % (folder, place),
    ]


# Where it sits in each layout (canvas pixels).
DASH_BOX = (226, 420, 330, 28)             # racing, default: under the nitro bar
CENTER_BOX = (296, 374, 144, 34)           # dash-center: beside the lights
ROUND_BOX = (400, 300, 125, 145)           # dash-round: the free corner of the dial
CLASSIC_BOX = (134, 362, 132, 24)


def dash_fuel(out, colour, low):
    return fuel_gauge(out, DASH_BOX, (264, 434), (539, 434), colour, low, bar=(300, 516, 430, 8))


def center_fuel(out, colour, low):
    return fuel_gauge(out, CENTER_BOX, (314, 391), (427, 391), colour, low, size=1.0, bar=(334, 412, 386, 10))


def round_fuel(out, colour, low):
    return fuel_gauge(out, ROUND_BOX, (427, 384), (454, 340), colour, low, size=1.15, arc=(300, 285, 207, 13, 40, 9))


def classic_fuel(out, colour, low):
    return fuel_gauge(out, CLASSIC_BOX, (146, 374), (254, 374), colour, low, size=0.75, bar=(161, 241, 371, 6), outline=False, icon=(0.72, 0.745, 0.78))
