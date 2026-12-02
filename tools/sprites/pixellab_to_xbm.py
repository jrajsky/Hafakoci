#!/usr/bin/env python3
import os
"""Pixellab frames (PNG, RGBA) -> 1-bit XBM header, white fill / dark lines (lit = body).
usage: pixellab_to_xbm.py [--scale S] [--thr T] <frames_dir> <PREFIX> <out.h> <i,j,k...|a-b> [gif_ms]
--scale: downscale the colour frames first (box filter), e.g. 0.7 for a smaller dog; --thr: lit = brightness >= T (140)
Crops to the union bbox of the chosen frames, writes PREFIX_W/_H/_FRAMES/_bits[] and a 5x GIF + sheet next to out.h."""
import sys
from PIL import Image
args = sys.argv[1:]
opt = {'--scale': 1.0, '--thr': 140.0}
while args and args[0] in opt: opt[args[0]] = float(args[1]); args = args[2:]
d, pre, out, sel = args[:4]
ms = int(args[4]) if len(args) > 4 else 140
idx = []
for t in sel.split(','):
    if '-' in t: a, b = t.split('-'); idx += range(int(a), int(b) + 1)
    else: idx.append(int(t))
fr = []
for i in idx:
    im = Image.open(f'{d}/w{i}.png').convert('RGBA')
    if opt['--scale'] != 1.0: im = im.resize((round(im.width * opt['--scale']), round(im.height * opt['--scale'])), Image.BOX)
    W, H = im.size; p = im.load()
    fr.append([[1 if p[x, y][3] > 127 and sum(p[x, y][:3]) / 3 >= opt['--thr'] else 0 for x in range(W)] for y in range(H)])
pts = [(x, y) for f in fr for y in range(H) for x in range(W) if f[y][x]]
x0 = max(min(p[0] for p in pts) - 1, 0); x1 = min(max(p[0] for p in pts) + 2, W)
y0 = max(min(p[1] for p in pts) - 1, 0); y1 = min(max(p[1] for p in pts) + 2, H)
w, h = x1 - x0, y1 - y0; n = len(fr)
fr = [[r[x0:x1] for r in f[y0:y1]] for f in fr]
ims = []
for f in fr:
    im = Image.new('L', (w, h)); im.putdata([255 * v for r in f for v in r]); ims.append(im.resize((w * 5, h * 5), Image.NEAREST))
base = out[:-2]
ims[0].save(base + '.gif', save_all=True, append_images=ims[1:], duration=ms, loop=0)
s = Image.new('L', (n * (w * 5 + 5), h * 5), 128)
for i, im in enumerate(ims): s.paste(im, (i * (w * 5 + 5), 0))
s.save(base + '_sheet.png')
rb = (w + 7) // 8
o = f'#pragma once\n// {pre}: {n} frames, 1-bit XBM (lit = body), from {(os.path.relpath(d) if not os.path.relpath(d).startswith("..") else "Pixellab clip " + os.path.basename(os.path.normpath(d)))} frames {sel} (see assets/README.md)\n#include <Arduino.h>\n\n'
o += f'constexpr int {pre}_W = {w};\nconstexpr int {pre}_H = {h};\nconstexpr int {pre}_FRAMES = {n};\nconst unsigned char {pre}_bits[] PROGMEM = {{\n'
for f in fr:
    b = [sum(1 << k for k in range(8) if bx * 8 + k < w and f[y][bx * 8 + k]) for y in range(h) for bx in range(rb)]
    o += ' ' + ','.join(f'0x{v:02x}' for v in b) + ',\n'
open(out, 'w').write(o + '};\n')
print(w, h, n)
