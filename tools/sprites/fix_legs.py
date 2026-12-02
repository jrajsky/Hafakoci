#!/usr/bin/env python3
"""Replaces straddled legs in the air with straight legs from the standing frame (the body and arms of the generated frame stay).
usage: fix_legs.py <raw_dir> <out_dir> <stand_idx> <src_top> <x0> <x1> <frames e.g. 3-9> [lift]
  src_top: first row of the legs in the standing frame (under the arms), x0..x1: leg columns (inclusive), lift: how many px higher the legs go (default 0)"""
import os, sys
from PIL import Image

raw, out, stand, top, x0, x1, sel = sys.argv[1:8]
lift = int(sys.argv[8]) if len(sys.argv) > 8 else 0
stand, top, x0, x1 = int(stand), int(top), int(x0), int(x1)
a, b = sel.split('-'); fix = set(range(int(a), int(b) + 1))
os.makedirs(out, exist_ok=True)
S = Image.open(os.path.join(raw, f'w{stand}.png')).convert('RGBA')
sp = S.load(); W, H = S.size
bottom = max(y for y in range(H) for x in range(W) if sp[x, y][3])
legs = S.crop((x0, top, x1 + 1, bottom + 1))
N = len([f for f in os.listdir(raw) if f.startswith("w") and f.endswith(".png")])
for i in range(N):
    im = Image.open(os.path.join(raw, f'w{i}.png')).convert('RGBA')
    if i in fix:
        p = im.load(); W, H = im.size
        f = max(y for y in range(H) for x in range(W) if p[x, y][3]) - lift   # lowest point of the generated legs
        t = f - (bottom - top)
        for y in range(t, H):
            for x in range(W): p[x, y] = (0, 0, 0, 0)
        im.alpha_composite(legs, (x0, t))
    im.save(os.path.join(out, f'w{i}.png'))
print('ok', sorted(fix))
