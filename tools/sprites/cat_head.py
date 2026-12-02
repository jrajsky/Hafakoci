#!/usr/bin/env python3
"""Replaces the head of Kocicka in the front-view (south) Pixellab frames with a hand-drawn head: Pixellab draws big eyes
with eyebrows, fangs and a different head in every frame; the dog has a simple face (eye = one dot, snout, mouth), so the
cat gets an equally simple one. The head is found by eroding the silhouette (arms and tail vanish, head + torso remain),
HEADS[variant] is pasted in and the old head is erased.
usage: cat_head.py <frames_in> <frames_out> <variant A|B|C|D> [--shift dx,dy] [--sheet out.png]
frames w0.png .. wN.png (RGBA, 88x88); the output has the same names."""
import os
import re
import sys
from PIL import Image

W = 16
# '#' = black outline / marks, '.' = white fill, ' ' = transparent; row 2 = crown of the head (the ears are above it)
BASE = [
    "##            ##",
    "#.##        ##.#",
    "#...########...#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    " #............# ",
    " ##..........## ",
    "  ##........##  ",
    "    #......#    ",
]
BASE[2] = "#...########...#"
BASE = [r if len(r) == W else r.ljust(W) for r in BASE]


def variant(rows):
    """rows = {row: 16-character string}; the other rows come from BASE"""
    out = list(BASE)
    for k, v in rows.items():
        assert len(v) == W, (k, len(v))
        out[k] = v
    return out


HEADS = {
    # A: eye = one dot like the dog, 2 px snout, a smile (bowl shape) under it
    'A': variant({4: "#...#......#...#", 6: "#......##......#", 7: "#....#....#....#", 8: "##....####....##"}),
    # B: eyes = two dots one above the other (round), snout, smile
    'B': variant({4: "#...#......#...#", 5: "#...#......#...#", 7: "#......##......#", 8: "##...#....#...##", 9: " #.....##.....# "}),
    # C: happy closed eyes ^ ^ and an open smile
    'C': variant({4: "#....#....#....#", 5: "#...#.#..#.#...#", 7: "#......##......#", 8: "##...######...##", 9: " #....####....# "}),
    # D: eyes like A but a smaller snout (1 px) and a wide smile, cheeks (dots)
    'D': variant({4: "#...#......#...#", 6: "#.......#......#", 7: "#...#......#...#", 8: "##...######...##"}),
}
for k, h in HEADS.items():
    assert all(len(r) == W for r in h), k


def silhouette(im):
    p = im.load()
    return [[p[x, y][3] > 127 for x in range(im.width)] for y in range(im.height)]


def erode(m, r):
    h, w = len(m), len(m[0])
    out = [[False] * w for _ in range(h)]
    for y in range(r, h - r):
        for x in range(r, w - r):
            if all(m[y + dy][x + dx] for dy in range(-r, r + 1) for dx in range(-r, r + 1)):
                out[y][x] = True
    return out


def find_head(im, r=3):
    """(cx, blob_top): centre and crown of the head (without the ears)"""
    e = erode(silhouette(im), r)
    for y, row in enumerate(e):
        xs = [x for x, v in enumerate(row) if v]
        if xs:
            xs2 = [x for yy in range(y, y + 3) for x, v in enumerate(e[yy]) if v]
            return round(sum(xs2) / len(xs2)), y - r
    return None


def paste(im, head, shift=(0, 0)):
    loc = find_head(im)
    if not loc:
        return im
    cx, top = loc
    cx += shift[0]
    top += shift[1]
    x0, y0 = cx - W // 2, top - 2
    p = im.load()
    for y in range(y0 - 1, y0 + len(head) - 1):          # old head away (down to the neck)
        for x in range(cx - 9, cx + 9):
            if 0 <= x < im.width and 0 <= y < im.height:
                p[x, y] = (0, 0, 0, 0)
    for j, row in enumerate(head):
        for i, ch in enumerate(row):
            if ch == ' ':
                continue
            x, y = x0 + i, y0 + j
            if 0 <= x < im.width and 0 <= y < im.height:
                p[x, y] = (0, 0, 0, 255) if ch == '#' else (255, 255, 255, 255)
    return im


def main():
    args = [a for a in sys.argv[1:]]
    shift = (0, 0)
    sheet = None
    if '--shift' in args:
        i = args.index('--shift'); shift = tuple(int(v) for v in args[i + 1].split(',')); del args[i:i + 2]
    if '--sheet' in args:
        i = args.index('--sheet'); sheet = args[i + 1]; del args[i:i + 2]
    if len(args) != 3:
        sys.exit(__doc__)
    src, dst, var = args
    os.makedirs(dst, exist_ok=True)
    names = sorted((f for f in os.listdir(src) if re.fullmatch(r'w\d+\.png', f)), key=lambda f: int(f[1:-4]))
    outs = []
    for f in names:
        im = Image.open(os.path.join(src, f)).convert('RGBA')
        paste(im, HEADS[var], shift)
        im.save(os.path.join(dst, f))
        outs.append(im)
    if sheet:
        cols = 6
        w, h = outs[0].size
        rows = (len(outs) + cols - 1) // cols
        sh = Image.new('RGB', (cols * w, rows * h), (200, 200, 200))
        for i, im in enumerate(outs):
            bg = Image.new('RGBA', im.size, (255, 255, 255, 255)); bg.alpha_composite(im)
            sh.paste(bg.convert('RGB'), ((i % cols) * w, (i // cols) * h))
        sh = sh.resize((sh.width * 2, sh.height * 2), Image.NEAREST)
        sh.save(sheet)
    print(len(outs), 'frames ->', dst)


if __name__ == '__main__':
    main()
