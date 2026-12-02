#!/usr/bin/env python3
"""Animation of a 1-bit Pixellab character (ZIP unpacked into <raw>, <raw>/<state>/animations/<anim>/<dir>/frame_NNN.png) -> XBM header.
Lit = an opaque light pixel (white body with a black outline). Crop = bbox of all frames of the animation, anchor = bottom centre (feet).
usage: pl_char_to_xbm.py [--scale S] [--thr T] <raw_dir> <anim> <PREFIX> <out.h> [dir=west] [frames=all, e.g. 0-5 or 1,2,3]
The preview (5x) is saved as <raw_dir>/../<anim>_sheet.png."""
import sys, glob, os
from PIL import Image
args = sys.argv[1:]
opt = {'--scale': 1.0, '--thr': 0.5}
while args and args[0] in opt: opt[args[0]] = float(args[1]); args = args[2:]
sys.argv = [sys.argv[0]] + args
raw, anim, pre, out = sys.argv[1:5]
d = sys.argv[5] if len(sys.argv) > 5 else 'west'
files = sorted(glob.glob(f'{raw}/*/animations/{anim}/{d}/frame_*.png'))
if len(sys.argv) > 6:
    idx = []
    for t in sys.argv[6].split(','):
        if '-' in t: a, b = t.split('-'); idx += range(int(a), int(b) + 1)
        else: idx.append(int(t))
    files = [files[i] for i in idx]
fr = []
boxes = []
for f in files:
    im = Image.open(f).convert('RGBA'); W, H = im.size; p = im.load()
    lit = Image.new('L', (W, H)); lit.putdata([255 if p[x, y][3] > 127 and sum(p[x, y][:3]) >= 384 else 0 for y in range(H) for x in range(W)])
    opq = Image.new('L', (W, H)); opq.putdata([255 if p[x, y][3] > 127 else 0 for y in range(H) for x in range(W)])
    if opt['--scale'] != 1.0:                      # downscale: share of lit pixels in the cell >= thr (the outline thus brightens, the body holds)
        W, H = round(W * opt['--scale']), round(H * opt['--scale'])
        lit = lit.resize((W, H), Image.BOX); opq = opq.resize((W, H), Image.BOX)
    lp = lit.load()
    fr.append([[1 if lp[x, y] >= 255 * opt['--thr'] else 0 for x in range(W)] for y in range(H)])
    boxes.append(opq.point(lambda v: 255 if v > 64 else 0).getbbox())
H, W = len(fr[0]), len(fr[0][0])
opaque = boxes
x0 = min(b[0] for b in opaque); y0 = min(b[1] for b in opaque); x1 = max(b[2] for b in opaque); y1 = max(b[3] for b in opaque)
w, h = x1 - x0, y1 - y0
fr = [[r[x0:x1] for r in f[y0:y1]] for f in fr]
rb = (w + 7) // 8
o = f'#pragma once\n// {pre}: {len(fr)} frames, 1-bit XBM (lit = body), Pixellab {raw} animation {anim} ({d}), tools/sprites/pl_char_to_xbm.py --scale {opt['--scale']} --thr {opt['--thr']}; anchor = bottom centre\n#include <Arduino.h>\n\n'
o += f'constexpr int {pre}_W = {w};\nconstexpr int {pre}_H = {h};\nconstexpr int {pre}_FRAMES = {len(fr)};\nconst unsigned char {pre}_bits[] PROGMEM = {{\n'
for f in fr:
    b = [sum(1 << k for k in range(8) if bx * 8 + k < w and f[y][bx * 8 + k]) for y in range(h) for bx in range(rb)]
    o += ' ' + ','.join(f'0x{v:02x}' for v in b) + ',\n'
open(out, 'w').write(o + '};\n')
z = 5
sh = Image.new('L', (len(fr) * (w * z + z), h * z), 90)
for i, f in enumerate(fr):
    im = Image.new('L', (w, h)); im.putdata([255 * v for r in f for v in r]); sh.paste(im.resize((w * z, h * z), Image.NEAREST), (i * (w * z + z), 0))
sh.save(os.path.join(os.path.dirname(os.path.abspath(raw)), f'{anim}_sheet.png'))
print(pre, w, h, len(fr))
