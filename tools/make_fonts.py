"""Glyph-image fonts for the speedometer: ViceHook draws text only in its own
font, so a skin's text can use a folder of character images instead.

Each folder gets font.ini ([Widths] hex code = advance / line height) and one
PNG per character named by its hex code (0041.png), all one line high.
Fredoka (tools/fonts, SIL Open Font License 1.1, see Fredoka-OFL.txt) and
Montserrat (tools/fonts, SIL Open Font License 1.1, see Montserrat-OFL.txt).
Called from tools/make-skins.py.
"""
import math
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FREDOKA = os.path.join(HERE, "fonts", "Fredoka-Bold.woff")
MONTSERRAT = os.path.join(HERE, "fonts", "Montserrat-wght.ttf")
LINE = 96                           # glyph image height in pixels

ALL = [chr(c) for c in range(32, 127)]
GEAR = list("0123456789RN")
UPPER = list("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /-.")

# folder, font file, weight (variable fonts), colour, characters, tracking (em)
SETS = [
    ("fredoka-white", FREDOKA, None, (255, 255, 255), ALL, 0.0),
    ("fredoka-pink", FREDOKA, None, (255, 46, 107), ALL, 0.0),
    ("fredoka-cyan", FREDOKA, None, (26, 235, 230), ALL, 0.0),
    # Racing menu theme: Montserrat, white / grey / red, and spaced capitals.
    ("montserrat-white", MONTSERRAT, 600, (245, 246, 248), ALL, 0.0),
    ("montserrat-grey", MONTSERRAT, 500, (138, 144, 160), ALL, 0.0),
    ("montserrat-red", MONTSERRAT, 600, (232, 32, 46), ALL, 0.0),
    ("montserrat-caps", MONTSERRAT, 600, (150, 156, 172), ALL, 0.16),
]


def load(path, size, weight):
    f = ImageFont.truetype(path, size)
    if weight is not None:
        f.set_variation_by_axes([weight])
    return f


def make_font(out, path, rgb, chars, weight=None, tracking=0.0):
    os.makedirs(out, exist_ok=True)
    # Pick the size whose ascent + descent fill the line.
    size = LINE
    for _ in range(4):
        f = load(path, size, weight)
        a, d = f.getmetrics()
        size = max(8, int(round(size * LINE / (a + d))))
    f = load(path, size, weight)
    name = os.path.basename(path).split("-")[0]
    widths = {}
    for ch in chars:
        adv = f.getlength(ch) + tracking * LINE
        widths[ch] = adv / LINE
        if ch == " ":
            continue
        w = max(1, int(math.ceil(adv)))
        im = Image.new("RGBA", (w, LINE), (0, 0, 0, 0))
        ImageDraw.Draw(im).text((0, 0), ch, font=f, fill=rgb + (255,), anchor="la")
        im.save(os.path.join(out, "%04X.png" % ord(ch)))
    with open(os.path.join(out, "font.ini"), "w", newline="\r\n") as fh:
        fh.write("; Glyph font (%s, SIL Open Font License 1.1). Made by tools/make_fonts.py.\n" % name)
        fh.write("[Font]\nLineHeight=%d\n[Widths]\n" % LINE)
        for ch in chars:
            fh.write("%04X=%.4f\n" % (ord(ch), widths[ch]))


def make_fonts(root):
    for name, path, weight, rgb, chars, tracking in SETS:
        make_font(os.path.join(root, name), path, rgb, chars, weight, tracking)


if __name__ == "__main__":
    import sys
    make_fonts(sys.argv[1] if len(sys.argv) > 1 else os.path.join("skins", "fonts"))
