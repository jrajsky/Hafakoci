#!/usr/bin/env python3
"""Compose a clip from pinned short clips: aligns every frame to a reference frame (floor line = lowest silhouette pixel, dx = best overlap of the lower body)
usage: pin_compose.py <out_folder_name> <ref_png> <size WxH> <clip:frames,clip:frames,...>   e.g. bark_v4 ref.png 92x92 bark4_open:0-3,bark4_close:0-3,bark4_open:0-3,bark4_close:0-3
frames are written to assets/animations/<out>/frames_raw/w<n>.png (the reference frame is added first and last), sequence.txt lists the sources."""
import sys, os, shutil
from PIL import Image
A = 'assets/animations/'
out, ref, size, spec = sys.argv[1:5]
W, H = map(int, size.split('x'))
rim = Image.open(ref).convert('RGBA')
def sil(im):
    p = im.load(); return {(x, y) for y in range(im.height) for x in range(im.width) if p[x, y][3] > 127}
rs = sil(rim); rb = max(y for x, y in rs)
low = {(x, y) for x, y in rs if y > rb - 24}
frames = [(rim, 'ref')]
for part in spec.split(','):
    clip, rng = part.split(':'); a, b = (rng.split('-') + [rng])[:2] if '-' in rng else (rng, rng)
    for i in range(int(a), int(b) + 1):
        im = Image.open(A + f'{clip}/frames_raw/w{i}.png').convert('RGBA'); s = sil(im)
        dy = rb - max(y for x, y in s)
        best = (-1, 0)
        for dx in range(-14, 15):
            m = {(x + dx, y + dy) for x, y in s if y > max(yy for xx, yy in s) - 24}
            sc = len(m & low) / max(1, len(m | low))
            if sc > best[0]: best = (sc, dx)
        can = Image.new('RGBA', (W, H), (0, 0, 0, 0)); can.paste(im, (best[1], dy)); frames.append((can, f'{clip}.{i}'))
frames.append((rim, 'ref'))
d = A + out + '/frames_raw'; shutil.rmtree(A + out, ignore_errors=True); os.makedirs(d)
for n, (im, lab) in enumerate(frames):
    c = Image.new('RGBA', (W, H), (0, 0, 0, 0)); c.paste(im, (0, 0)); c.save(f'{d}/w{n}.png')
open(A + out + '/sequence.txt', 'w').write('\n'.join(f'w{n} = {l}' for n, (_, l) in enumerate(frames)) + '\n')
print(out, len(frames), 'frames')
