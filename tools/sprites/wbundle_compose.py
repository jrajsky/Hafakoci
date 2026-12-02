#!/usr/bin/env python3
"""cat_wbundle_v5: 8 frames of cat_walk_bundle_v3 + 1 in-between per transition (pinned pixminimax clips wb_tI_J, 4 frames each).
Run from the repo root: python3 tools/sprites/wbundle_compose.py  -> assets/animations/cat_walk_bundle_v5/frames_raw (16 frames) + sequence.txt + report.
Registration: floor line (lowest silhouette pixel) = dy, dx = best silhouette overlap (+-24 px) on a 128x88 work canvas."""
import os, shutil, sys
from PIL import Image
A = 'assets/animations/'
CW, CH, OX = 128, 88, 20            # work canvas, original frames pasted at x = OX

def load(p):
    return Image.open(p).convert('RGBA')

def sil(im):
    p = im.load()
    return {(x, y) for y in range(im.height) for x in range(im.width) if p[x, y][3] > 127}

def brown(im):                       # stick / sack pixels (coloured, not white / black)
    p = im.load(); n = 0
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = p[x, y]
            if a > 127 and max(r, g, b) - min(r, g, b) > 45: n += 1
    return n

def put(im, dx, dy):
    can = Image.new('RGBA', (CW, CH), (0, 0, 0, 0)); can.paste(im, (dx, dy)); return can

def iou(a, b): return len(a & b) / max(1, len(a | b))

orig = [put(load(A + f'cat_walk_bundle_v3/frames_raw/w{i}.png'), OX, 0) for i in range(8)]
osil = [sil(o) for o in orig]
seq, labels = [], []
info = []
for i in range(8):
    j = (i + 1) % 8
    seq.append(orig[i]); labels.append(f'orig{i}')
    best = None
    for k in range(4):
        im = load(A + f'wb_t{i}_{j}/frames_raw/w{k}.png')
        s0 = sil(im); b = max(y for x, y in s0); dy0 = max(y for x, y in osil[i]) - b
        for dx in range(OX - 24, OX + 25):
            m = {(x + dx, y + dy0) for x, y in s0}
            sc = min(iou(m, osil[i]), iou(m, osil[j]))
            if best is None or sc > best[0]: best = (sc, k, dx, dy0)
    sc, k, dx, dy0 = best
    im = put(load(A + f'wb_t{i}_{j}/frames_raw/w{k}.png'), dx, dy0)
    seq.append(im); labels.append(f'wb_t{i}_{j}.{k}')
    info.append((i, j, round(sc, 2), k, dx - OX, dy0, brown(im)))
d = A + 'cat_walk_bundle_v5/frames_raw'
shutil.rmtree(A + 'cat_walk_bundle_v5', ignore_errors=True); os.makedirs(d)
for n, im in enumerate(seq): im.save(f'{d}/w{n}.png')
open(A + 'cat_walk_bundle_v5/sequence.txt', 'w').write('\n'.join(f'w{n} = {l}' for n, l in enumerate(labels)) + '\n')
S = [sil(im) for im in seq]
before = [round(iou(osil[i], osil[(i + 1) % 8]), 2) for i in range(8)]
after = [round(iou(S[i], S[(i + 1) % len(S)]), 2) for i in range(len(S))]
print('picked (i,j,minIoU,k,dx,dy,brownpx):', info)
print('IoU before (8 fr, last = loop 7->0):', before, 'min', min(before))
print('IoU after  (%d fr, last = loop):' % len(S), after, 'min', min(after))
print('stick/sack colour px: orig', [brown(o) for o in orig], 'new', [brown(im) for im in seq])
