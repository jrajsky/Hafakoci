#!/usr/bin/env python3
"""Inspect a generated 1-bit header: size, per-frame lit extents, floor padding and body center.

usage: header_check.py <header.h> [more headers...]

- bottom pad = empty rows under the lowest lit pixel; all sprites should have ~1 so feet sit on the floor line
- center     = (min x + max x) / 2 of the lit pixels; use the typical value as the `cx` field in ANIMS
               (the firmware places the dog by body center, so sprites of different widths line up)
"""
import re
import sys


def load(fn):
    s = open(fn).read()
    pre = re.search(r'constexpr int (\w+)_W = ', s).group(1)
    W = int(re.search(r'_W = (\d+)', s).group(1))
    H = int(re.search(r'_H = (\d+)', s).group(1))
    N = int(re.search(r'_FRAMES = (\d+)', s).group(1))
    body = s[s.index('{', s.index('PROGMEM')):]
    bs = [int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]{2})', body)]
    rb = (W + 7) // 8
    assert len(bs) == rb * H * N, f'{fn}: byte count {len(bs)} != {rb * H * N}'
    fr = [[[(bs[(f * H + y) * rb + (x >> 3)] >> (x & 7)) & 1 for x in range(W)] for y in range(H)] for f in range(N)]
    return pre, W, H, N, fr


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for fn in sys.argv[1:]:
        pre, W, H, N, fr = load(fn)
        cs, pads = [], []
        print(f'{fn}: {pre} {W}x{H}, {N} frames')
        for i, rows in enumerate(fr):
            ys = [y for y in range(H) if any(rows[y])]
            xs = [x for x in range(W) if any(rows[y][x] for y in range(H))]
            c = (min(xs) + max(xs)) / 2
            cs.append(c)
            pads.append(H - 1 - max(ys))
            print(f'  f{i:2d} x {min(xs):2d}..{max(xs):2d} center {c:5.1f}   y {min(ys):2d}..{max(ys):2d} bottom pad {pads[-1]}')
        print(f'  -> suggested cx {round(sum(cs) / len(cs))}, bottom pad {min(pads)}..{max(pads)}')


if __name__ == '__main__':
    main()
