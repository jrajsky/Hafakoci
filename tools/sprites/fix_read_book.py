#!/usr/bin/env python3
"""dog_read2: instead of the brown cube (the Pixellab book) draws an open little book (white, black outline, spine, lines of text).
The head is unified beforehand: clean.py --freeze (frames 3..12 = frame 5 except the paws and book area), see assets/README.md.
usage: fix_read_book.py <raw_dir> <processed_dir>"""
import sys, glob
from PIL import Image, ImageDraw
raw, proc = sys.argv[1], sys.argv[2]
n = len(glob.glob(f'{raw}/w*.png'))
def brown(path):
    r = Image.open(path).convert('RGBA'); rp = r.load()
    return {(x, y) for y in range(70, r.height) for x in range(r.width) if rp[x, y][3] > 127 and max(rp[x, y][:3]) - min(rp[x, y][:3]) > 22}   # only below the head (not the pink tongue)
BASE_PTS = brown(f'{raw}/w5.png')
for i in range(n):
    r = Image.open(f'{raw}/w{i}.png').convert('RGBA'); rp = r.load()
    pts = sorted(brown(f'{raw}/w{i}.png'))
    if not pts: continue
    x0 = min(p[0] for p in pts); y0 = min(p[1] for p in pts); x1 = max(p[0] for p in pts); y1 = max(p[1] for p in pts)
    im = Image.open(f'{proc}/w{i}.png').convert('RGBA'); p = im.load()
    clear = set(pts) | (BASE_PTS if i >= 3 else set())   # frames 3+ are frozen from frame 5: erase its cube too
    for x, y in clear:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):                         # also the black outline around the cube
                if 0 <= x + dx < im.width and 0 <= y + dy < im.height: p[x + dx, y + dy] = (0, 0, 0, 0)
    if i >= 3:                                        # white pages above the cube of frame 5 (4 rows above it, left of the paws)
        bx0 = min(q[0] for q in BASE_PTS); by0 = min(q[1] for q in BASE_PTS); bx1 = max(q[0] for q in BASE_PTS)
        for y in range(by0 - 4, by0):
            for x in range(bx0, bx1 + 5): p[x, y] = (0, 0, 0, 0)
    cx = (x0 + x1) // 2; cy = (y0 + y1) // 2
    w, h = 12, 8                                  # open book 12x8 px, centred on the cube's place
    bx, by = cx - w // 2, cy - h // 2
    d = ImageDraw.Draw(im)
    d.rectangle([bx, by, bx + w - 1, by + h - 1], fill=(255, 255, 255, 255), outline=(0, 0, 0, 255))
    d.line([bx + w // 2, by, bx + w // 2, by + h - 1], fill=(0, 0, 0, 255))          # spine
    for yy in (by + 2, by + 4):                                                     # lines of text
        d.line([bx + 2, yy, bx + w // 2 - 2, yy], fill=(0, 0, 0, 255))
        d.line([bx + w // 2 + 2, yy, bx + w - 3, yy], fill=(0, 0, 0, 255))
    im.save(f'{proc}/w{i}.png')
