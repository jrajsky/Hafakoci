#!/usr/bin/env python3
"""Clean raw Pixellab frames before 1-bit conversion (pure Pillow, no numpy).

usage: clean.py <raw_dir> <out_dir> [--freeze BASE x0,y0,x1,y1]

  1. pink/red tint (ears, mouth) -> desaturated to the same gray level
  2. dark shading blobs (far legs drawn nearly black) -> light gray 190, keeping the 1 px outline
     against the background; otherwise they become solid black blobs on the OLED
  3. optional --freeze: every frame = frame BASE, except the rectangle x0..x1 / y0..y1 (inclusive)
     which is taken from that frame (e.g. idle: still body, only the tail moves)
"""
import glob
import os
import sys
from PIL import Image, ImageChops, ImageFilter

LIGHT = 190


def clean(im):
    im = im.convert('RGBA')
    W, H = im.size
    px = im.load()
    pink = 0
    dark = Image.new('L', (W, H), 0)
    trans = Image.new('L', (W, H), 0)
    dp, tp = dark.load(), trans.load()
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]
            if a == 0:
                tp[x, y] = 255
                continue
            if r - g > 6 and r - b > 4:
                l = int(round(0.3 * r + 0.59 * g + 0.11 * b))
                px[x, y] = (l, l, l, a)
                r = g = b = l
                pink += 1
            if 0.3 * r + 0.59 * g + 0.11 * b < 110:
                dp[x, y] = 255
    core = dark.filter(ImageFilter.MinFilter(3))                       # dark areas thicker than an outline
    near_bg = trans.filter(ImageFilter.MaxFilter(3))                   # pixels touching transparency
    grow = ImageChops.multiply(core.filter(ImageFilter.MaxFilter(3)), dark)
    grow = ImageChops.multiply(grow, ImageChops.invert(near_bg))
    mask = ImageChops.lighter(core, grow)
    mp = mask.load()
    lit = 0
    for y in range(H):
        for x in range(W):
            if mp[x, y]:
                a = px[x, y][3]
                px[x, y] = (LIGHT, LIGHT, LIGHT, a)
                lit += 1
    return im, pink, lit


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    src, dst = sys.argv[1], sys.argv[2]
    freeze = None
    if '--freeze' in sys.argv:
        k = sys.argv.index('--freeze')
        base = int(sys.argv[k + 1])
        box = tuple(int(v) for v in sys.argv[k + 2].split(','))
        freeze = (base, box)
    os.makedirs(dst, exist_ok=True)
    n = len(glob.glob(os.path.join(src, 'w*.png')))
    frames = [Image.open(os.path.join(src, f'w{i}.png')).convert('RGBA') for i in range(n)]
    if freeze:
        base, (x0, y0, x1, y1) = freeze
        out = []
        for f in frames:
            im = frames[base].copy()
            region = (x0, y0, x1 + 1, y1 + 1)
            im.paste(f.crop(region), region[:2])
            out.append(im)
        frames = out
    tp = tl = 0
    for i, f in enumerate(frames):
        im, p, l = clean(f)
        tp += p
        tl += l
        im.save(os.path.join(dst, f'w{i}.png'))
    print(f'{n} frames -> {dst}  (pink px desaturated: {tp}, dark px lightened: {tl}{", frozen" if freeze else ""})')


if __name__ == '__main__':
    main()
