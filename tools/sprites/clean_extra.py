#!/usr/bin/env python3
"""Extra cleanup of Pixellab frames for clips with coloured props (box, bundle, ball) and detached specks.
Runs on frames_processed (after `.claude/skills/dog-animation/scripts/clean.py`), in place.

usage: clean_extra.py <dir> [--whiten] [--keep-largest] [--lum-max N]

  --whiten        coloured (non-gray) mid-tone pixels (e.g. brown cardboard) -> white, so the prop becomes a lit
                  shape with the dark outline kept (otherwise the 1-bit conversion turns it into a black blob)
  --keep-largest  per frame keep only the biggest 8-connected opaque component (removes floating bubbles / sparks)
  --lum-max N     with --whiten: pixels darker than N (default 95) are outlines and stay dark
"""
import glob
import os
import sys
from PIL import Image


def whiten(im, lum_max):
    px = im.load()
    W, H = im.size
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]
            if a < 128:
                continue
            sat = max(r, g, b) - min(r, g, b)
            lum = 0.3 * r + 0.59 * g + 0.11 * b
            if sat > 22 and lum >= lum_max:
                px[x, y] = (255, 255, 255, a)


def keep_largest(im):
    px = im.load()
    W, H = im.size
    seen = [[False] * W for _ in range(H)]
    comps = []
    for sy in range(H):
        for sx in range(W):
            if seen[sy][sx] or px[sx, sy][3] < 128:
                continue
            stack = [(sx, sy)]
            seen[sy][sx] = True
            comp = []
            while stack:
                x, y = stack.pop()
                comp.append((x, y))
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        nx, ny = x + dx, y + dy
                        if 0 <= nx < W and 0 <= ny < H and not seen[ny][nx] and px[nx, ny][3] >= 128:
                            seen[ny][nx] = True
                            stack.append((nx, ny))
            comps.append(comp)
    if len(comps) < 2:
        return 0
    comps.sort(key=len, reverse=True)
    removed = 0
    for comp in comps[1:]:
        for x, y in comp:
            px[x, y] = (0, 0, 0, 0)
            removed += 1
    return removed


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    d = sys.argv[1]
    do_w = '--whiten' in sys.argv
    do_k = '--keep-largest' in sys.argv
    lum_max = 95
    if '--lum-max' in sys.argv:
        lum_max = float(sys.argv[sys.argv.index('--lum-max') + 1])
    n = len(glob.glob(os.path.join(d, 'w*.png')))
    rem = 0
    for i in range(n):
        fn = os.path.join(d, f'w{i}.png')
        im = Image.open(fn).convert('RGBA')
        if do_w:
            whiten(im, lum_max)
        if do_k:
            rem += keep_largest(im)
        im.save(fn)
    print(f'{n} frames in {d}' + (f', removed {rem} detached px' if do_k else ''))


if __name__ == '__main__':
    main()
