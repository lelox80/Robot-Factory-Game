"""Bake the 2:1 factory signs. Run with Python -B, Pillow and NumPy on Windows."""
import argparse
from io import BytesIO
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "Weathered"))
from kit_oxide import corrosion, ramp

NAMES = ("Gate", "Roof", "Dispatch", "Transfer", "Release", "HighBay", "Note", "Line")
INK, IVORY, RED, YELLOW = "#251e1a", "#ebdcb9", "#832e1c", "#ffc449"
RIM = "#482f21"
BOLTS = ((9, 9), (246, 9), (9, 118), (246, 118))


def letter(img, text, box, fill, *, font="bahnschrift.ttf", tracking=0):
    """Fit the visible type area. Keep the cap line independent of glyph bearings."""
    f = ImageFont.truetype(font, 210)
    if font == "bahnschrift.ttf":
        f.set_variation_by_name("Bold Condensed")
    row = Image.new("L", (int(f.getlength(text)) + 300 + tracking*len(text), 390))
    d = ImageDraw.Draw(row)
    x = 70
    for ch in text:
        d.text((round(x), 240), ch, font=f, fill=255, anchor="ls")
        x += f.getlength(ch) + tracking
    x, y, w, h = box
    mask = row.crop(row.getbbox()).resize((w, h), Image.Resampling.LANCZOS)
    img.paste(fill, (x, y, x + w, y + h), mask)


def release(img, d):
    d.rounded_rectangle((2, 2, 253, 125), 6, YELLOW)
    for y in (11, 100):
        for x in range(22, 166, 18):
            d.polygon([(x, y+16), (x+8, y+16), (x+16, y), (x+8, y)], INK)
    d.rounded_rectangle((171, 10, 235, 117), 3, INK)
    d.polygon([(193, 24), (213, 24), (213, 68), (229, 68),
               (203, 102), (177, 68), (193, 68)], YELLOW)
    letter(img, "RELEASE", (14, 40, 146, 48), INK)


def enamel(name):
    img = Image.new("RGB", (256, 128), RIM)
    d = ImageDraw.Draw(img)
    if name == "Release":
        release(img, d)
    else:
        destination(img, d, name)
    rng = np.random.default_rng(814 + NAMES.index(name))
    y, x = np.indices((128, 256))
    edge = np.minimum.reduce([x, y, 255-x, 127-y])
    stain, pits, deep, _, grain = corrosion(edge.shape, 9720 + 157*NAMES.index(name), -.42)
    # Runoff starts at the lip and individual fasteners, never at world coordinates.
    grit = rng.normal(size=edge.shape)
    damp = np.exp(-edge/5.) * .84
    length = rng.uniform(12, 38, size=256)
    damp += np.exp(-y/length)*.16
    for a, b in BOLTS:
        r = np.hypot(x-a, y-b)
        damp += .7 * np.exp(-r/6)
        damp += .42 * np.exp(-np.abs(x-a+grain*.58)/2.8) * np.exp(-np.abs(y-b)/29) * (y>b)
    paint = np.asarray(img, dtype=float)
    loss = ramp(damp + .63*stain + .17*grain + .07*grit, .60, 1.10)
    damage = np.maximum(loss, pits * (.13 + .63*ramp(damp, .02, .38)))
    paint *= (1 - .16*stain - .21*damp + .065*grain + .019*grit)[..., None]
    rust = np.array([146., 71., 33.]) - (deep + damp*.53)[..., None]*[75., 37., 14.]
    paint += (rust-paint)*damage[..., None]
    # The pressed rim and slotted screws are part of the replaceable flat face.
    paint[edge == 1] *= 1.22
    paint[edge == 0] *= .57
    for a, b in BOLTS:
        r = np.hypot(x-a, y-b)
        angle = rng.uniform(-np.pi, np.pi)
        cut = np.abs((x-a)*np.cos(angle) + (y-b)*np.sin(angle))
        paint[r <= 3.2] *= .32
        head = 1. + (a-x + b-y)*.106 + .085*grit
        paint[r <= 2.45] = (head[..., None]*[151, 124, 92])[r <= 2.45]
        paint[(r <= 2.1) & (cut < .57)] = [57, 39, 27]
    return Image.fromarray(np.uint8(np.clip(paint, 0, 255)))


def q84(img):
    data = BytesIO()
    img.save(data, format="JPEG", quality=84, subsampling=0)
    data.seek(0)
    with Image.open(data) as decoded:
        return decoded.convert("RGB")

def bars(d, x, y, colour):
    for off in (0, 9, 18):
        a = x + off
        d.polygon([(a, y+12), (a+5, y+12), (a+10, y), (a+5, y)], colour)


def destination(img, d, name):
    if name == "Gate":
        d.rounded_rectangle((2, 2, 253, 125), 6, INK)
        d.rounded_rectangle((6, 6, 249, 121), 5, outline=IVORY, width=2)
        bars(d, 24, 21, IVORY)
        letter(img, "THALOS ONE", (61, 18, 131, 18), IVORY, tracking=27)
        d.rectangle((201, 22, 231, 32), RED)
        d.rectangle((23, 43, 232, 44), IVORY)
        letter(img, "GATE 03", (23, 53, 210, 54), IVORY)
    elif name == "Roof":
        d.rounded_rectangle((2, 2, 253, 125), 6, INK)
        d.rounded_rectangle((6, 6, 249, 121), 5, outline=IVORY, width=2)
        letter(img, "ROOF", (22, 21, 96, 38), IVORY)
        letter(img, "ACCESS", (22, 68, 127, 38), IVORY)
        d.polygon([(161, 52), (199, 52), (199, 31), (234, 63),
                   (199, 96), (199, 74), (161, 74)], IVORY)
    elif name == "HighBay":
        d.rounded_rectangle((2, 2, 253, 125), 6, INK)
        d.rounded_rectangle((6, 6, 249, 121), 5, outline=IVORY, width=2)
        letter(img, "LS8", (54, 16, 148, 60), IVORY, tracking=9)
        for x in (21, 211):
            d.rectangle((x, 21, x+22, 71), RED)
        d.rectangle((16, 84, 239, 113), IVORY)
        letter(img, "HIGH BAY", (48, 88, 160, 21), INK, tracking=38)
    else:
        area, code, height = {"Dispatch": ("DISPATCH", "04", 39),
                              "Transfer": ("TRANSFER", "S4", 39),
                              "Line": ("STAFF", "S4", 51)}[name]
        d.rounded_rectangle((2, 2, 253, 125), 6, IVORY)
        d.rounded_rectangle((6, 6, 249, 121), 5, outline=INK, width=2)
        d.rectangle((163, 8, 247, 119), RED)
        bars(d, 18, 19, RED)
        d.rectangle((52, 23, 151, 26), INK)
        letter(img, area, (17, (128-height)//2, 135, height), INK)
        d.rectangle((18, 101, 151, 104), INK)
        letter(img, code, (172, 29, 65, 70), IVORY)


def note():
    rng = np.random.default_rng(413)
    img = Image.new("RGB", (512, 256), "#e8d7af")
    d = ImageDraw.Draw(img)
    for y in (58, 114, 170, 226):
        d.line((15, y, 496, y), "#9c9983", 2)
    d.line((44, 0, 44, 255), "#bb7658", 2)
    bars(d, 58, 24, RED)
    letter(img, "THALOS ONE", (95, 22, 126, 16), RIM, tracking=25)
    letter(img, "SHIFT LOG", (336, 22, 148, 16), RIM, tracking=40)
    d.line((15, 50, 496, 50), RIM, 3)
    # Ballpoint ink, a loose baseline, a short return stroke under the route.
    pen = "#222636"
    for text, baseline, width in [("S4 called for you.", 108, 341), ("Go through Dispatch.", 166, 409)]:
        row = Image.new("L", (1300, 178))
        f = ImageFont.truetype("Inkfree.ttf", 99)
        draw = ImageDraw.Draw(row)
        x = 20.
        for ch in text:
            shift = rng.uniform(-3, 3) - .013*x + 2.2*np.sin(.028*x)
            draw.text((int(x), 122 + round(shift)), ch, font=f, anchor="ls",
                      fill=int(rng.integers(210, 256)), stroke_width=2)
            x += f.getlength(ch) + rng.uniform(-2, 3)
        mask = row.crop((0, 0, round(x)+4, 178)).resize((width, 82), Image.Resampling.LANCZOS)
        img.paste(pen, (50, baseline-56, 50+width, baseline+26), mask)
    d.line([(278, 178), (338, 172), (401, 170), (460, 167), (414, 173), (385, 177)], pen, 3)
    # Staple and an old partial ring. Do not obscure either line of handwriting.
    d.line((10, 25, 34, 20), "#5b4836", 6)
    d.line((10, 23, 34, 18), "#afa287", 3)
    y, x = np.indices((256, 512))
    stain, _, _, _, grain = corrosion(x.shape, 1277, -.52)
    dist = np.minimum.reduce([x, y, 511-x, 255-y])
    rim = np.exp(-dist/12.)*(.13 + .36*stain)
    ring = np.exp(-((np.hypot(x-471, y-265)-72 + grain*.8)/4.3)**2)*(.14 + .27*stain)
    fold = x - 247 - .03*y + .38*grain
    crease = .076*np.exp(-abs(fold)/5) - .082*np.exp(-abs(fold-5)/4)
    paper = np.asarray(img, dtype=float)
    paper *= (1 - crease - .14*stain + .037*grain + .015*rng.normal(size=x.shape))[..., None]
    paper += (np.array([104., 49., 23.])-paper)*(rim+ring)[..., None]
    return Image.fromarray(np.uint8(np.clip(paper, 0, 255)))


def bake(name):
    return q84(note() if name == "Note" else enamel(name))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Compare new pixels without writing.")
    parser.add_argument("--proof", type=Path, help="Optional review sheet outside the repository.")
    args = parser.parse_args()
    if args.proof:
        assert not args.proof.resolve().is_relative_to(HERE.parents[1])
        sheet = Image.new("RGB", (1072, 1104), "#171515")
    for i, key in enumerate(NAMES):
        result = bake(key)
        path = HERE / ("T_" + key + ".png")
        if args.check:
            with Image.open(path) as old:
                assert old.mode == "RGB" and old.size == result.size and old.tobytes() == result.tobytes(), key
        else:
            result.save(path)
        if args.proof:
            preview = result.resize((512, 256), Image.Resampling.NEAREST)
            sheet.paste(preview, (16 + 528*(i%2), 16 + 272*(i//2)))
    if args.proof:
        sheet.save(args.proof)
    print("WAYFINDING BAKE PASSED", len(NAMES))
