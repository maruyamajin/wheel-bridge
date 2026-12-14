"""Glyph-image fonts for the speedometer: ViceHook draws text only in its own
font, so a skin's text can use a folder of character images instead.

Each folder gets font.ini ([Widths] hex code = advance / line height) and one
PNG per character named by its hex code (0041.png), all one line high.
Fredoka (tools/fonts, SIL Open Font License 1.1, see Fredoka-OFL.txt).
Called from tools/make-skins.py.
"""
import math
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FREDOKA = os.path.join(HERE, "fonts", "Fredoka-Bold.woff")
LINE = 96                           # glyph image height in pixels

ALL = [chr(c) for c in range(32, 127)]
GEAR = list("0123456789RN")
UPPER = list("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /-.")

SETS = [  # folder, colour, characters
    ("fredoka-white", (255, 255, 255), ALL),
    ("fredoka-pink", (255, 46, 107), GEAR),
    ("fredoka-cyan", (26, 235, 230), UPPER),
]


def make_font(out, path, rgb, chars):
    os.makedirs(out, exist_ok=True)
    # Pick the size whose ascent + descent fill the line.
    size = LINE
    for _ in range(4):
        f = ImageFont.truetype(path, size)
        a, d = f.getmetrics()
        size = max(8, int(round(size * LINE / (a + d))))
    f = ImageFont.truetype(path, size)
    widths = {}
    for ch in chars:
        adv = f.getlength(ch)
        widths[ch] = adv / LINE
        if ch == " ":
            continue
        w = max(1, int(math.ceil(adv)))
        im = Image.new("RGBA", (w, LINE), (0, 0, 0, 0))
        ImageDraw.Draw(im).text((0, 0), ch, font=f, fill=rgb + (255,), anchor="la")
        im.save(os.path.join(out, "%04X.png" % ord(ch)))
    with open(os.path.join(out, "font.ini"), "w", newline="\r\n") as fh:
        fh.write("; Glyph font (Fredoka, SIL Open Font License 1.1). Made by tools/make-skins.py.\n")
        fh.write("[Font]\nLineHeight=%d\n[Widths]\n" % LINE)
        for ch in chars:
            fh.write("%04X=%.4f\n" % (ord(ch), widths[ch]))


def make_fonts(root):
    for name, rgb, chars in SETS:
        make_font(os.path.join(root, name), FREDOKA, rgb, chars)
