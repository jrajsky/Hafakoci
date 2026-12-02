#!/usr/bin/env python3
"""Find the clean loop / duplicate frames in a Pixellab frame sequence (or in a firmware header).

usage: loop_check.py <frames_dir | header.h> [min_loop_len]

Compares the dark (outline) masks of the frames pixel by pixel and prints
  - steps between consecutive frames, incl. the wrap last->first
  - near-duplicate pairs (a frame that repeats an earlier one = stutter if both are played)
  - best loop ranges i..j-1 where frame j is closest to frame i (i.e. j repeats i)
A smooth loop has the wrap step in the same range as the other steps.
"""
import glob
import os
import re
import sys
from PIL import Image


def frames_from_dir(d):
    n = len(glob.glob(os.path.join(d, 'w*.png')))
    out = []
    for i in range(n):
        im = Image.open(os.path.join(d, f'w{i}.png')).convert('RGBA')
        bg = Image.new('RGBA', im.size, 'white')
        bg.alpha_composite(im)
        g = bg.convert('L')
        W, H = g.size
        p = g.load()
        out.append([[1 if p[x, y] < 140 else 0 for x in range(W)] for y in range(H)])
    return out


def frames_from_header(fn):
    s = open(fn).read()
    W = int(re.search(r'_W = (\d+)', s).group(1))
    H = int(re.search(r'_H = (\d+)', s).group(1))
    N = int(re.search(r'_FRAMES = (\d+)', s).group(1))
    body = s[s.index('{', s.index('PROGMEM')):]
    bs = [int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]{2})', body)]
    rb = (W + 7) // 8
    return [[[(bs[(f * H + y) * rb + (x >> 3)] >> (x & 7)) & 1 for x in range(W)] for y in range(H)] for f in range(N)]


def diff(a, b):
    return sum(ra[x] != rb[x] for ra, rb in zip(a, b) for x in range(len(ra)))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    src = sys.argv[1]
    minlen = int(sys.argv[2]) if len(sys.argv) > 2 else 4
    fr = frames_from_header(src) if src.endswith('.h') else frames_from_dir(src)
    n = len(fr)
    steps = [diff(fr[i], fr[(i + 1) % n]) for i in range(n)]
    print(f'{n} frames')
    print('steps (i->i+1, last = wrap):', steps)
    inner = sorted(steps[:-1])
    print(f'inner step range {inner[0]}..{inner[-1]}, median {inner[len(inner) // 2]}; wrap {steps[-1]}')
    pairs = sorted((diff(fr[i], fr[j]), i, j) for i in range(n) for j in range(i + 2, n))
    lo = inner[0]
    dups = [(dd, i, j) for dd, i, j in pairs if dd < max(lo * 0.5, 4)]
    if dups:
        print('near-duplicate pairs (diff, i, j):', dups[:8])
    loops = sorted((diff(fr[i], fr[j]), i, j) for i in range(n) for j in range(i + minlen, n))
    print('best loops (diff, first, j) -> play first..j-1:', loops[:6])


if __name__ == '__main__':
    main()
