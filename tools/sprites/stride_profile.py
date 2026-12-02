#!/usr/bin/env python3
"""Stride width per frame of a side-view walk (sprites face left): the two feet = lowest 4 silhouette rows split at the largest x gap,
width = x(back foot) - x(front foot), 0 = legs together / passing. A real two-step cycle shows TWO equal stride peaks per cycle,
a half cycle (one stride, then standing) only one.   usage: stride_profile.py <frames_dir> <n_frames>"""
import sys
from PIL import Image
d, n = sys.argv[1], int(sys.argv[2]); out = []
for i in range(n):
    im = Image.open(f'{d}/w{i}.png').convert('RGBA'); p = im.load()
    pts = [(x, y) for y in range(im.height) for x in range(im.width) if p[x, y][3] > 127]
    ym = max(y for x, y in pts); feet = sorted(x for x, y in pts if y >= ym - 3)
    gaps = sorted(((feet[k + 1] - feet[k], k) for k in range(len(feet) - 1)), reverse=True)
    if gaps and gaps[0][0] >= 3:
        k = gaps[0][1]; out.append(min(feet[k + 1:]) - min(feet[:k + 1]))
    else:
        out.append(0)
print(*out)
