#!/usr/bin/env python3
"""Generates src/games/letters/road_sprites.h - prescaled roadside sprites and letters for game_road.
Local vector drawing (PIL) + optional Pixellab PNGs (assets/road_sprites/<name>.png; if missing, a simple
fallback is used). For every size of the ladder: 'fill' (white shape) and 'mask' (silhouette + 1 px black outline, erases what is below).
XBM row by row, LSB first. Anchor: middle of the bottom edge.
Usage: python3 tools/sprites/road_sprites.py > src/games/letters/road_sprites.h
       python3 tools/sprites/road_sprites.py --sheet out.png     (contact sheet of all kinds and sizes, the header is not written)
"""
from PIL import Image, ImageDraw, ImageFilter, ImageFont
import os
import sys

LIT_THR = 140          # Pixellab PNG: light pixel = shape
HEIGHTS = [5, 8, 12, 18, 27, 40, 60, 90]      # heights of the ladder (px, without the outline)
HERE = os.path.dirname(os.path.abspath(__file__))
PNG_DIR = os.environ.get('ROAD_PNG_DIR') or os.path.join(HERE, '..', '..', 'assets', 'road_sprites')
S = 4  # supersampling


def canvas(h, w):
    im = Image.new("L", (w * S, h * S), 0)
    return im, ImageDraw.Draw(im), w * S, h * S


def finish(im, h, w):
    return im.resize((w, h), Image.LANCZOS).point(lambda v: 255 if v >= 128 else 0)


def lw(h, frac, mn=1.0):
    """line thickness in supersampled px: at least mn final px"""
    return max(int(round(mn * S)), int(round(h * S * frac)))


# --- local drawing (white shape, black details) --------------------------------------------------------
def draw_tree(h, w):
    im, d, W, H = canvas(h, w)
    tw = max(S, int(W * 0.18))
    d.rectangle([W // 2 - tw // 2, int(H * 0.68), W // 2 + tw // 2, H], fill=255)
    d.ellipse([0, 0, W - 1, int(H * 0.74)], fill=255)
    if h >= 18:
        n = 2 if h < 40 else 3
        for i in range(n):
            y = int(H * (0.18 + 0.17 * i))
            d.line([int(W * (0.22 + 0.06 * i)), y, int(W * (0.78 - 0.06 * i)), y], fill=0, width=lw(h, 0.025))
    return finish(im, h, w)


def draw_conifer(h, w):
    im, d, W, H = canvas(h, w)
    tw = max(S * 2, int(W * 0.14))
    d.rectangle([W // 2 - tw // 2, int(H * 0.88), W // 2 + tw // 2, H], fill=255)
    tiers = [(0.45, 1.00, 0.93), (0.25, 0.80, 0.70), (0.0, 0.55, 0.47)]   # (apex y, width, base y)
    for top, wd, base in tiers:
        d.polygon([(W // 2, int(H * top)), (int(W * (0.5 + wd / 2)), int(H * base)), (int(W * (0.5 - wd / 2)), int(H * base))], fill=255)
        if h >= 18:
            d.line([int(W * (0.5 - wd / 2)), int(H * base), int(W * (0.5 + wd / 2)), int(H * base)], fill=0, width=lw(h, 0.02))
    return finish(im, h, w)


def draw_bush(h, w):
    im, d, W, H = canvas(h, w)
    d.ellipse([0, 0, W - 1, int(H * 1.9)], fill=255)
    d.rectangle([0, H, W, H * 2], fill=0)
    if h >= 12:
        d.arc([int(W * 0.12), int(H * 0.25), int(W * 0.55), int(H * 1.2)], 200, 330, fill=0, width=lw(h, 0.04))
        d.arc([int(W * 0.45), int(H * 0.15), int(W * 0.9), int(H * 1.2)], 200, 330, fill=0, width=lw(h, 0.04))
    return finish(im, h, w)


def draw_sunflower(h, w):
    im, d, W, H = canvas(h, w)
    sw = max(S, int(W * 0.12))
    d.rectangle([W // 2 - sw // 2, int(H * 0.40), W // 2 + sw // 2, H], fill=255)
    d.ellipse([int(W * 0.05), int(H * 0.62), int(W * 0.5), int(H * 0.78)], fill=255)    # leaves
    d.ellipse([int(W * 0.5), int(H * 0.72), int(W * 0.95), int(H * 0.88)], fill=255)
    d.ellipse([0, 0, W - 1, int(W)], fill=255)                                           # flower
    if h >= 8:
        r = int(W * 0.2)
        d.ellipse([W // 2 - r, W // 2 - r, W // 2 + r, W // 2 + r], fill=0)
    return finish(im, h, w)


def draw_bale(h, w):
    im, d, W, H = canvas(h, w)
    d.ellipse([0, 0, W - 1, H - 1], fill=255)
    if h >= 12:
        for r in (0.68, 0.38):
            rr = int(W * r / 2)
            d.arc([W // 2 - rr, H // 2 - rr, W // 2 + rr, H // 2 + rr], 20, 300, fill=0, width=lw(h, 0.05))
    return finish(im, h, w)


def draw_signpost(h, w):
    im, d, W, H = canvas(h, w)
    pw = max(S, int(W * 0.14))
    d.rectangle([int(W * 0.32) - pw // 2, int(H * 0.25), int(W * 0.32) + pw // 2, H], fill=255)
    d.polygon([(0, int(H * 0.05)), (int(W * 0.72), int(H * 0.05)), (W - 1, int(H * 0.21)), (int(W * 0.72), int(H * 0.37)), (0, int(H * 0.37))], fill=255)
    if h >= 12:
        d.line([int(W * 0.1), int(H * 0.21), int(W * 0.62), int(H * 0.21)], fill=0, width=lw(h, 0.03))
    return finish(im, h, w)


def draw_well(h, w):
    im, d, W, H = canvas(h, w)
    d.rectangle([int(W * 0.12), int(H * 0.52), int(W * 0.88), H], fill=255)                  # wall
    for x in (0.18, 0.80):
        d.rectangle([int(W * x), int(H * 0.15), int(W * x) + max(S, int(W * 0.06)), int(H * 0.55)], fill=255)   # posts
    d.polygon([(int(W * 0.02), int(H * 0.2)), (W // 2, 0), (int(W * 0.98), int(H * 0.2))], fill=255)           # roof
    if h >= 18:
        d.line([int(W * 0.12), int(H * 0.72), int(W * 0.88), int(H * 0.72)], fill=0, width=lw(h, 0.02))
        d.line([int(W * 0.35), int(H * 0.52), int(W * 0.35), int(H * 0.72)], fill=0, width=lw(h, 0.02))
        d.line([int(W * 0.6), int(H * 0.72), int(W * 0.6), int(H * 0.99)], fill=0, width=lw(h, 0.02))
    return finish(im, h, w)


# fallbacks for Pixellab objects while the PNG is missing
def draw_cottage_fallback(h, w):
    im, d, W, H = canvas(h, w)
    d.rectangle([int(W * 0.08), int(H * 0.45), int(W * 0.92), H], fill=255)
    d.polygon([(0, int(H * 0.5)), (W // 2, 0), (W - 1, int(H * 0.5))], fill=255)
    if h >= 12:
        d.rectangle([int(W * 0.42), int(H * 0.65), int(W * 0.58), H], fill=0)
    return finish(im, h, w)


def draw_windmill_fallback(h, w):
    im, d, W, H = canvas(h, w)
    d.polygon([(int(W * 0.3), H), (int(W * 0.7), H), (int(W * 0.58), int(H * 0.35)), (int(W * 0.42), int(H * 0.35))], fill=255)
    d.line([0, int(H * 0.1), W, int(H * 0.7)], fill=255, width=lw(h, 0.08))
    d.line([W, int(H * 0.1), 0, int(H * 0.7)], fill=255, width=lw(h, 0.08))
    return finish(im, h, w)


def draw_scarecrow_fallback(h, w):
    im, d, W, H = canvas(h, w)
    d.rectangle([int(W * 0.46), int(H * 0.2), int(W * 0.54), H], fill=255)
    d.rectangle([0, int(H * 0.3), W, int(H * 0.4)], fill=255)
    d.ellipse([int(W * 0.34), 0, int(W * 0.66), int(H * 0.25)], fill=255)
    return finish(im, h, w)


# (name, width/height ratio, world height, drawing function, Pixellab PNG)
SPECS = [
    ("TREE",      0.62, 950,  draw_tree,      "tree.png"),
    ("CONIFER",   0.55, 1300, draw_conifer,   None),
    ("BUSH",      1.40, 320,  draw_bush,      "bush.png"),
    ("SUNFLOWER", 0.55, 480,  draw_sunflower, "sunflower.png"),
    ("BALE",      1.00, 300,  draw_bale,      "bale.png"),
    ("SIGNPOST",  0.75, 600,  draw_signpost,  None),
    ("WELL",      0.90, 520,  draw_well,      None),
    ("COTTAGE",   1.30, 900,  draw_cottage_fallback,   "cottage.png"),
    ("WINDMILL",  0.85, 2000, draw_windmill_fallback,  "windmill.png"),
    ("SCARECROW", 0.80, 900,  draw_scarecrow_fallback, "scarecrow.png"),
]

# Pixellab PNG conversion settings: thr = brightness from which a pixel is shape; holes = transparent holes inside the silhouette are shape
# (cottage: black outline + roof, the walls are transparent); outline = white outline around the dark parts of the silhouette
PNG_OPTS = {
    "cottage.png":   {"thr": LIT_THR, "holes": True,  "outline": True, "dark_fill": True},
    "windmill.png":  {"thr": LIT_THR, "holes": False, "outline": True, "dark_fill": True},
    "tree.png":      {"thr": LIT_THR, "holes": False, "outline": False},
    "bush.png":      {"thr": LIT_THR, "holes": False, "outline": False},
    "sunflower.png": {"thr": LIT_THR, "holes": True,  "outline": False},   # line art only (transparent insides) -> the insides are white
    "bale.png":      {"thr": LIT_THR, "holes": True,  "outline": False},
    "scarecrow.png": {"thr": 60,      "holes": False, "outline": True, "dark_fill": True},
}

# kinds drawn for the right side of the road and mirrored on the left (a slanted fence running to the horizon)
MIRROR_LEFT = set()

LETTERS = "PEJSKTARHFODLIs*"   # letters of the words PEJSEK (id 0..4), START (3 5 6 7 5) and other words of the game (HAF, KOST, DORT, ELIsKA);
                               # "s" = Š (in C strings without diacritics), "*" = a bone to collect (not a badge)
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"


def draw_bone(h, w):
    """A bone to collect: white, horizontal, two knobs at each end."""
    SS = 6
    W, H = w * SS, h * SS
    im = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(im)
    r = H * 0.27
    d.rectangle([r * 1.3, H * 0.5 - r * 0.55, W - r * 1.3, H * 0.5 + r * 0.55], fill=255)
    for cx in (r * 1.1, W - r * 1.1):
        for cy in (H * 0.5 - r * 0.8, H * 0.5 + r * 0.8):
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=255)
    return im.resize((w, h), Image.LANCZOS).point(lambda v: 255 if v >= 128 else 0)


def draw_letter(ch, h, w):
    """White badge with a black letter punched into it (readable even when small)."""
    if ch == "*":
        return draw_bone(h, w)
    if ch == "s":
        ch = "Š"
    SS = 6
    im = Image.new("L", (w * SS, h * SS), 0)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, w * SS - 1, h * SS - 1], radius=int(min(w, h) * SS * 0.28), fill=255)
    if h >= 8:
        f = ImageFont.truetype(FONT, int(h * SS * 0.78))
        bb = d.textbbox((0, 0), ch, font=f)
        x = (w * SS - (bb[2] - bb[0])) // 2 - bb[0]
        y = (h * SS - (bb[3] - bb[1])) // 2 - bb[1]
        d.text((x, y), ch, font=f, fill=0)
    return im.resize((w, h), Image.LANCZOS).point(lambda v: 255 if v >= 128 else 0)


def fill_holes(a):
    """silhouette with filled holes (flood fill of the background from the border)"""
    w, h = a.size
    pad = Image.new("L", (w + 2, h + 2), 0)
    pad.paste(a, (1, 1))
    from PIL import ImageDraw as _D
    inv = pad.point(lambda v: 255 - v)
    _D.floodfill(inv, (0, 0), 128)                 # outer background -> 128
    out = inv.point(lambda v: 0 if v == 128 else 255)
    return out.crop((1, 1, w + 1, h + 1))


def png_ratio_and_loader(fn):
    """Returns (width/height ratio, function(h, w)) for a PNG cropped to the alpha bbox (see PNG_OPTS)."""
    opt = PNG_OPTS.get(fn, {"thr": LIT_THR, "holes": False, "outline": False})
    src = Image.open(os.path.join(PNG_DIR, fn)).convert("RGBA")
    src = src.crop(src.getchannel("A").getbbox())
    bg = Image.new("RGBA", src.size, (0, 0, 0, 255))
    bg.alpha_composite(src)
    gray = bg.convert("L")
    alpha = src.getchannel("A").point(lambda v: 255 if v > 127 else 0)
    sil = fill_holes(alpha) if opt["holes"] else alpha

    def fn_draw(h, w):
        g = gray.resize((w, h), Image.BOX)
        a = alpha.resize((w, h), Image.BOX)
        s = sil.resize((w, h), Image.BOX)
        out = Image.new("L", (w, h), 0)
        gp, ap, sp, op = g.load(), a.load(), s.load(), out.load()
        for y in range(h):
            for x in range(w):
                if sp[x, y] < 128:
                    continue
                if ap[x, y] >= 128:
                    if gp[x, y] >= opt["thr"]:
                        op[x, y] = 255
                elif opt["holes"]:
                    op[x, y] = 255               # transparent hole inside the silhouette = wall
        if opt.get("dark_fill") and h >= 12:
            # large dark areas (roof, hat) would be transparent (black on black) -> checkerboard = "grey" fill;
            # thin black lines (window frames, wing lattice) stay black
            dark = Image.new("L", (w, h), 0)
            dp = dark.load()
            for y in range(h):
                for x in range(w):
                    if sp[x, y] >= 128 and ap[x, y] >= 128 and gp[x, y] < opt["thr"] and not op[x, y]:
                        dp[x, y] = 255
            for y in range(1, h - 1):
                for x in range(1, w - 1):
                    if dp[x, y] and (x + y) % 2 == 0:
                        n = sum(1 for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dp[x + dx, y + dy])
                        if n >= 8:
                            op[x, y] = 255
        if opt["outline"] and h >= 12:
            sm = s.point(lambda v: 255 if v >= 128 else 0)
            er = sm.filter(ImageFilter.MinFilter(3))
            bp, ep = sm.load(), er.load()
            for y in range(h):
                for x in range(w):
                    if bp[x, y] and not ep[x, y]:
                        op[x, y] = 255
        return out
    return src.width / src.height, fn_draw


def to_xbm(im):
    w, h = im.size
    bpr = (w + 7) // 8
    out = []
    px = im.load()
    for y in range(h):
        for bx in range(bpr):
            b = 0
            for k in range(8):
                x = bx * 8 + k
                if x < w and px[x, y]:
                    b |= 1 << k
            out.append(b)
    return out


def make_bitmaps(fn, ratio, h):
    w = max(3, int(round(h * ratio)))
    im = fn(h, w)
    border = 1 if h >= 10 else 0
    pad = Image.new("L", (w + 2 * border, h + 2 * border), 0)
    pad.paste(im, (border, border))
    mask = pad.filter(ImageFilter.MaxFilter(3)) if border else pad.copy()
    return pad, mask


def resolve_specs():
    out = []
    for name, ratio, wh, fn, png in SPECS:
        if png and os.path.exists(os.path.join(PNG_DIR, png)):
            ratio, fn = png_ratio_and_loader(png)
            src = "png"
        else:
            src = "local" if not png else "fallback"
        out.append((name, ratio, wh, fn, src))
    return out


def sheet(path):
    specs = resolve_specs()
    cell_h = 100
    widths = [sum(max(3, int(round(h * ratio))) + 8 for h in HEIGHTS) for name, ratio, wh, fn, src in specs]
    img = Image.new("RGB", (max(widths) + 10, cell_h * len(specs)), (40, 0, 0))
    for r, (name, ratio, wh, fn, src) in enumerate(specs):
        x = 4
        for h in HEIGHTS:
            pad, mask = make_bitmaps(fn, ratio, h)
            tile = Image.new("L", (mask.width + 2, mask.height + 2), 0)
            tile.paste(pad, (1, 1))
            img.paste(tile.convert("RGB"), (x, r * cell_h + cell_h - tile.height - 2))
            x += mask.width + 8
    img = img.resize((img.width * 2, img.height * 2), Image.NEAREST)
    img.save(path)


def main():
    out = sys.stdout
    specs = resolve_specs()
    out.write("// Generated by tools/sprites/road_sprites.py - DO NOT EDIT BY HAND.\n")
    out.write("// Prescaled roadside sprites. fill = white shape, mask = silhouette + 1 px outline (erases what is below).\n")
    out.write("// Anchor: middle of the bottom edge. XBM row by row, LSB first.\n#pragma once\n#include <stdint.h>\n#ifndef PROGMEM\n#define PROGMEM\n#endif\n\n")
    out.write("struct RoadSprBmp { uint8_t w, h; const uint8_t* fill; const uint8_t* mask; };\n")
    out.write("struct RoadSprKind { const RoadSprBmp* tbl; uint16_t worldH; uint8_t mirrorLeft; };\n\n")
    out.write("constexpr int ROAD_SPR_SIZES = %d;\n" % len(HEIGHTS))
    out.write("constexpr uint8_t ROAD_SPR_H[ROAD_SPR_SIZES] = {%s};   // shape height without the outline\n\n" % ", ".join(map(str, HEIGHTS)))
    for name, ratio, wh, fn, src in specs:
        names = []
        for h in HEIGHTS:
            pad, mask = make_bitmaps(fn, ratio, h)
            nm = "%s_%d" % (name.lower(), h)
            out.write("const uint8_t %s_fill[] PROGMEM = {%s};\n" % (nm, ",".join("0x%02x" % b for b in to_xbm(pad))))
            out.write("const uint8_t %s_mask[] PROGMEM = {%s};\n" % (nm, ",".join("0x%02x" % b for b in to_xbm(mask))))
            names.append((nm, pad.size))
        out.write("const RoadSprBmp ROAD_%s[ROAD_SPR_SIZES] = {   // %s\n" % (name, src))
        for nm, (pw, ph) in names:
            out.write("  { %d, %d, %s_fill, %s_mask },\n" % (pw, ph, nm, nm))
        out.write("};\n\n")
    out.write("// sprite kinds: id in Seg = enum value (0 = nothing)\nenum RoadKind : uint8_t { RK_NONE = 0, %s, RK_COUNT };\n" % ", ".join("RK_" + s[0] for s in specs))
    out.write("const RoadSprKind ROAD_KINDS[RK_COUNT - 1] = {\n")
    for name, ratio, wh, fn, src in specs:
        out.write("  { ROAD_%s, %d, %d },\n" % (name, wh, 1 if name in MIRROR_LEFT else 0))
    out.write("};\n\n")
    rows = []
    for ci, ch in enumerate(LETTERS):
        names = []
        for h in HEIGHTS:
            pad, mask = make_bitmaps(lambda hh, ww, c=ch: draw_letter(c, hh, ww), 2.0 if ch == "*" else 0.8, h)
            nm = "letter%s_%d" % ("Bone" if ch == "*" else "Sc" if ch == "s" else ch, h)
            out.write("const uint8_t %s_fill[] PROGMEM = {%s};\n" % (nm, ",".join("0x%02x" % b for b in to_xbm(pad))))
            out.write("const uint8_t %s_mask[] PROGMEM = {%s};\n" % (nm, ",".join("0x%02x" % b for b in to_xbm(mask))))
            names.append((nm, pad.size))
        rows.append(names)
    out.write("constexpr int ROAD_LETTER_COUNT = %d;\nconst char ROAD_LETTER_CHARS[] = \"%s\";\n" % (len(LETTERS), LETTERS))
    out.write("const RoadSprBmp ROAD_LETTER[ROAD_LETTER_COUNT][ROAD_SPR_SIZES] = {\n")
    for names in rows:
        out.write("  {\n")
        for nm, (pw, ph) in names:
            out.write("    { %d, %d, %s_fill, %s_mask },\n" % (pw, ph, nm, nm))
        out.write("  },\n")
    out.write("};\n")


if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--sheet":
        sheet(sys.argv[2])
    else:
        main()
