#!/usr/bin/env python3
"""Unifies the head in the frames of a clip: pastes the head from a model frame (the top HR rows of the silhouette) into other frames,
aligned to the top edge and the tip of the snout (the leftmost pixel in the top HR rows). The original head is erased first.
usage: head_paste.py <frames_dir> <src_frame> <frames a-b|i,j> [HR=12] [HW=14]   (works on frames_processed in place)"""
import sys
from PIL import Image
d, src, sel = sys.argv[1], int(sys.argv[2]), sys.argv[3]
HR = int(sys.argv[4]) if len(sys.argv) > 4 else 12
HW = int(sys.argv[5]) if len(sys.argv) > 5 else 14
idx = []
for t in sel.split(','):
    if '-' in t: a, b = t.split('-'); idx += range(int(a), int(b) + 1)
    else: idx.append(int(t))
def head_box(im):
    bb = im.getbbox(); y0 = bb[1]; p = im.load()
    xs = [x for y in range(y0, y0 + HR) for x in range(im.width) if p[x, y][3] > 127]
    return min(xs), y0
S = Image.open(f'{d}/w{src}.png').convert('RGBA')
sx, sy = head_box(S)
head = S.crop((sx, sy, sx + HW, sy + HR))
for i in idx:
    im = Image.open(f'{d}/w{i}.png').convert('RGBA')
    tx, ty = head_box(im)
    p = im.load()
    for y in range(ty, ty + HR):
        for x in range(tx, tx + HW):
            p[x, y] = (0, 0, 0, 0)
    im.alpha_composite(head, (tx, ty))
    im.save(f'{d}/w{i}.png')
print('ok', len(idx))
