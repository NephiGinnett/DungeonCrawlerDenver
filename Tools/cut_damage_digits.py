"""
Cut a damage-skin digit sheet (Grok, or any picture of 0-9 on a flat background) into ten game-ready digits.

    python Tools/cut_damage_digits.py <Theme> [sheet] [--rim R,G,B] [--cols 5] [--rows 2]
    python Tools/cut_damage_digits.py OreVein SourceArt/DamageSkins/OreVein/sheet_grok.jpg --rim 255,140,30

Reads SourceArt/DamageSkins/<Theme>/sheet*.{png,jpg} unless a sheet is given. Writes:
    SourceArt/DamageSkins/<Theme>/digit_<n>.png      the plain cut (for looking at)
    SourceArt/DamageSkins/<Theme>/ui/T_<Theme>_<n>.png  same height for all ten, with a soft glowing rim baked in,
                                                        so a dark digit still reads over a dark cave
    SourceArt/DamageSkins/ui_burst/T_Damage{Burst,Glow,Ring,Sparkle}.png  (once) white pictures the game tints: a crit's
                                                        star, and the skins' entrances (glow, stamp dust, sparkle)
Then import with Tools/import_damage_digits.py (editor closed).

How the cut works: the background colour is sampled from the four corners, alpha comes from each pixel's distance to
it (--key, 60 -> 140 fades in), the background is taken back out of the edge pixels, and the digits are found by
empty gaps between rows and columns of alpha. The layout must be the 5 x 2 grid the prompt asks for (0-4 over 5-9).
"""

import argparse
import math
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
OUT_HEIGHT = 256  # every digit is scaled to this many pixels tall (the game scales again by distance)
PAD = 18          # room for the rim


def corners_colour(im):
    w, h = im.size
    px = [im.getpixel((x, y)) for x, y in ((3, 3), (w - 4, 3), (3, h - 4), (w - 4, h - 4))]
    return tuple(sorted(p[c] for p in px)[1] for c in range(3))  # a median-ish of the four, per channel


def key_out(im, bg, lo=60, hi=140):
    """RGBA with the background made transparent and its tint pulled out of the edges."""
    src = im.convert("RGB")
    w, h = src.size
    out = Image.new("RGBA", (w, h))
    sp, op = src.load(), out.load()
    for y in range(h):
        for x in range(w):
            r, g, b = sp[x, y]
            d = math.sqrt((r - bg[0]) ** 2 + (g - bg[1]) ** 2 + (b - bg[2]) ** 2)
            a = 0 if d <= lo else 255 if d >= hi else int((d - lo) / (hi - lo) * 255)
            if a and a < 255:
                # An edge pixel is part digit, part background: take the background back out (any background colour),
                # or every digit wears a thin ring of it.
                k = a / 255.0
                r, g, b = (max(0, min(255, int((v - (1 - k) * c) / k))) for v, c in ((r, bg[0]), (g, bg[1]), (b, bg[2])))
            op[x, y] = (r, g, b, a)
    return out


def spans(profile, min_gap, min_len):
    runs, start = [], None
    for i, v in enumerate(profile + [0] * min_gap):
        if v and start is None:
            start, gap = i, 0
        elif start is not None:
            gap = gap + 1 if not v else 0
            if gap >= min_gap:
                end = i - gap + 1
                if end - start >= min_len:
                    runs.append((start, end))
                start = None
    return runs


def cut(sheet: Path, cols: int, rows: int, key=(60, 140), erode=0):
    im = Image.open(sheet)
    rgba = key_out(im, corners_colour(im.convert("RGB")), *key)
    if erode:
        # Shave the edge: for a sheet whose artist painted a glow of the background colour round each digit.
        rgba.putalpha(rgba.getchannel("A").filter(ImageFilter.MinFilter(erode * 2 + 1)))
    a = rgba.getchannel("A").point(lambda v: 255 if v > 40 else 0)
    w, h = a.size
    ap = a.load()
    row_profile = [sum(1 for x in range(w) if ap[x, y]) > 2 for y in range(h)]
    row_spans = spans(row_profile, max(4, h // 60), h // 12)
    if len(row_spans) != rows:
        sys.exit(f"Found {len(row_spans)} rows of digits, expected {rows}: {row_spans}. Is there a stray mark on the sheet?")
    digits = []
    for y0, y1 in row_spans:
        col_profile = [sum(1 for y in range(y0, y1) if ap[x, y]) > 1 for x in range(w)]
        col_spans = spans(col_profile, max(4, w // 80), w // 40)
        if len(col_spans) != cols:
            sys.exit(f"Found {len(col_spans)} digits in a row, expected {cols}: {col_spans}.")
        for x0, x1 in col_spans:
            cell = rgba.crop((x0, y0, x1, y1))
            bbox = cell.getchannel("A").point(lambda v: 255 if v > 40 else 0).getbbox()
            digits.append(cell.crop(bbox) if bbox else cell)
    return digits


def with_rim(digit, rim, height):
    scale = height / digit.size[1]
    d = digit.resize((max(1, round(digit.size[0] * scale)), height), Image.LANCZOS)
    w, h = d.size[0] + PAD * 2, d.size[1] + PAD * 2
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    alpha = Image.new("L", (w, h), 0)
    alpha.paste(d.getchannel("A"), (PAD, PAD))
    # A tight bright rim and a soft wide glow, both from the digit's own silhouette.
    tight = alpha.filter(ImageFilter.MaxFilter(7)).filter(ImageFilter.GaussianBlur(2))
    soft = alpha.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(9))
    glow_a = ImageChops.lighter(tight, soft.point(lambda v: int(v * 0.8)))
    glow = Image.new("RGBA", (w, h), rim + (0,))
    glow.putalpha(glow_a)
    canvas = Image.alpha_composite(canvas, glow)
    layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    layer.paste(d, (PAD, PAD))
    return Image.alpha_composite(canvas, layer)


def burst(path: Path, size=512, spikes=14):
    """A white starburst with a soft core. The game tints it per skin and spins it a little on a crit."""
    big = size * 2
    im = Image.new("L", (big, big), 0)
    dr = ImageDraw.Draw(im)
    c = big / 2
    pts = []
    for i in range(spikes * 2):
        ang = math.pi * i / spikes
        r = c * (0.96 if i % 2 == 0 else 0.52) * (0.9 + 0.1 * ((i * 7) % 3) / 2)
        pts.append((c + r * math.cos(ang), c + r * math.sin(ang)))
    dr.polygon(pts, fill=255)
    im = im.filter(ImageFilter.GaussianBlur(6)).resize((size, size), Image.LANCZOS)
    rgba = Image.new("RGBA", (size, size), (255, 255, 255, 0))
    rgba.putalpha(im)
    path.parent.mkdir(parents=True, exist_ok=True)
    rgba.save(path)


def white(alpha, path: Path):
    rgba = Image.new("RGBA", alpha.size, (255, 255, 255, 0))
    rgba.putalpha(alpha)
    path.parent.mkdir(parents=True, exist_ok=True)
    rgba.save(path)


def fx_textures(folder: Path):
    """The small white pictures the skins' entrances draw with, tinted in the game (ADCCFloatingText::DrawSprites)."""
    size = 256
    c = size / 2
    glow = Image.new("L", (size, size), 0)  # a soft round glow, bright in the middle
    gp = glow.load()
    for y in range(size):
        for x in range(size):
            d = math.hypot(x - c + 0.5, y - c + 0.5) / c
            gp[x, y] = int(255 * max(0.0, 1.0 - d) ** 1.6)
    white(glow, folder / "T_DamageGlow.png")
    ring = Image.new("L", (size, size), 0)  # a soft ring: the dust a stamp throws
    ImageDraw.Draw(ring).ellipse((24, 24, size - 24, size - 24), outline=255, width=22)
    white(ring.filter(ImageFilter.GaussianBlur(7)), folder / "T_DamageRing.png")
    big = size * 2  # a four-point sparkle
    spark = Image.new("L", (big, big), 0)
    dr = ImageDraw.Draw(spark)
    C = big / 2
    pts = []
    for i in range(8):
        ang = math.pi * i / 4 - math.pi / 2
        r = C * (0.98 if i % 2 == 0 else 0.13)
        pts.append((C + r * math.cos(ang), C + r * math.sin(ang)))
    dr.polygon(pts, fill=255)
    spark = spark.filter(ImageFilter.GaussianBlur(3)).resize((size, size), Image.LANCZOS)
    white(ImageChops.lighter(spark, glow.point(lambda v: int(v * 0.6))), folder / "T_DamageSparkle.png")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("theme")
    p.add_argument("sheet", nargs="?")
    p.add_argument("--rim", default="255,200,90", help="R,G,B of the glowing rim")
    p.add_argument("--cols", type=int, default=5)
    p.add_argument("--rows", type=int, default=2)
    p.add_argument("--erode", type=int, default=0, help="pixels shaved off every edge (Final Notice: 3, for the pink glow Grok painted)")
    p.add_argument("--key", default="60,140", help="colour distance from the background where a pixel starts to show, and where it is solid. Raise both if a ring of the background colour is left round the digits ")
    args = p.parse_args()
    folder = ROOT / "SourceArt" / "DamageSkins" / args.theme
    found = [p for ext in ("png", "webp", "jp*g") for p in sorted(folder.glob(f"sheet*.{ext}"))]
    sheet = Path(args.sheet) if args.sheet else (found[0] if found else None)
    if not sheet or not sheet.exists():
        sys.exit(f"No sheet found in {folder}")
    rim = tuple(int(v) for v in args.rim.split(","))
    digits = cut(sheet, args.cols, args.rows, tuple(int(v) for v in args.key.split(",")), args.erode)
    ui = folder / "ui"
    ui.mkdir(parents=True, exist_ok=True)
    for n, d in enumerate(digits):
        d.save(folder / f"digit_{n}.png")
        with_rim(d, rim, OUT_HEIGHT).save(ui / f"T_{args.theme}_{n}.png")
    b = ROOT / "SourceArt" / "DamageSkins" / "ui_burst" / "T_DamageBurst.png"
    if not b.exists():
        burst(b)
    if not (b.parent / "T_DamageSparkle.png").exists():
        fx_textures(b.parent)
    print(f"10 digits -> {ui}")


if __name__ == "__main__":
    main()
