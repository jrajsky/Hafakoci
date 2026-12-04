#!/usr/bin/env python3
"""Pixellab frames of Kocicka v2 (character 0493e70e..., 92x92 RGBA) -> 1-bit XBM header in one step:
clean (pink -> gray, dark shading -> light gray), optional whiten of coloured props / removal of detached specks,
1-bit threshold, common crop, body centre `PREFIX_CX`.

usage: cat_convert.py [--whiten] [--keep-largest] [--lum-max N] [--thr T] [--pad N] [--ms N] [--asset DIR]
                      <frames_dir> <PREFIX> <out.h> <i,j,k|a-b|...>
  --pad    blank rows below the lowest lit pixel (default 1: feet 1 px above the bottom of the bitmap)
  --asset  copy the selected raw frames to DIR/frames_raw and write preview_1bit.gif + sheet_1bit.png there
  --mirror    flip left-right (clip faces right); --cx-abs is then given in the ORIGINAL canvas x
  --cx-abs N  force the body centre to canvas x = N (default: feet centre of the first frame); --cx-bbox: bbox centre of frame 0
CX = x of the feet centre of the FIRST selected frame (mean x of lit pixels in its lowest 5 rows) minus the crop
left edge, so clips that start from the same standing pose line up exactly (every clip uses the same 92x92 canvas).
"""
import importlib.util
import os
import shutil
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


clean_mod = load(os.path.join(HERE, '..', '..', '.claude', 'skills', 'dog-animation', 'scripts', 'clean.py'), 'clean_mod')
extra_mod = load(os.path.join(HERE, 'clean_extra.py'), 'extra_mod')


def main():
    args = sys.argv[1:]
    opt = {'--thr': 140.0, '--pad': 1, '--ms': 100, '--lum-max': 95.0}
    flags = set()
    cx_abs = None
    asset = None
    while args and args[0].startswith('--'):
        if args[0] in ('--whiten', '--keep-largest', '--cx-bbox', '--mirror'):
            flags.add(args[0]); args = args[1:]
        elif args[0] == '--cx-abs':
            cx_abs = int(args[1]); args = args[2:]
        elif args[0] == '--asset':
            asset = args[1]; args = args[2:]
        elif args[0] in opt:
            opt[args[0]] = float(args[1]); args = args[2:]
        else:
            sys.exit('unknown option ' + args[0])
    if len(args) != 4:
        sys.exit(__doc__)
    d, pre, out, sel = args
    idx = []
    for t in sel.split(','):
        if '-' in t:
            a, b = t.split('-')
            idx += range(int(a), int(b) + 1) if int(a) <= int(b) else range(int(a), int(b) - 1, -1)
        else:
            idx.append(int(t))
    bits = []
    for i in idx:
        im = Image.open(f'{d}/w{i}.png').convert('RGBA')
        im, _, _ = clean_mod.clean(im)
        if '--whiten' in flags:
            extra_mod.whiten(im, opt['--lum-max'])
        if '--keep-largest' in flags:
            extra_mod.keep_largest(im)
        W, H = im.size
        p = im.load()
        fb = [[1 if p[x, y][3] > 127 and sum(p[x, y][:3]) / 3 >= opt['--thr'] else 0 for x in range(W)] for y in range(H)]
        if '--mirror' in flags:
            fb = [r[::-1] for r in fb]
        bits.append(fb)
    pts = [(x, y) for f in bits for y in range(H) for x in range(W) if f[y][x]]
    x0 = max(min(p[0] for p in pts) - 1, 0)
    x1 = min(max(p[0] for p in pts) + 2, W)
    y0 = max(min(p[1] for p in pts) - 1, 0)
    ymax = max(p[1] for p in pts)
    y1 = min(ymax + 1 + int(opt['--pad']), H)
    # feet centre of the first frame (lowest 5 lit rows of that frame)
    f0 = bits[0]
    rows = [y for y in range(H) if any(f0[y])]
    yb = max(rows)
    fx = [x for y in range(max(rows[0], yb - 4), yb + 1) for x in range(W) if f0[y][x]]
    fxc = round(sum(fx) / len(fx))
    if '--cx-bbox' in flags:                      # centre of the silhouette bbox of the first frame (sitting clips pinned to one pose)
        xs0 = [x for y in range(H) for x in range(W) if f0[y][x]]
        fxc = round((min(xs0) + max(xs0)) / 2)
    if cx_abs is not None:
        fxc = (W - 1 - cx_abs) if '--mirror' in flags else cx_abs
    cx = fxc - x0
    w, h, n = x1 - x0, y1 - y0, len(bits)
    crop = [[r[x0:x1] for r in f[y0:y1]] for f in bits]
    rb = (w + 7) // 8
    o = f'#pragma once\n// {pre}: {n} frames, 1-bit XBM (lit = body), {'Kocicka v2' if pre.startswith('CAT') else 'Pixellab'} from {(os.path.relpath(d) if not os.path.relpath(d).startswith("..") else "Pixellab clip " + os.path.basename(os.path.normpath(d)))} frames {sel} (see assets/README.md)\n#include <Arduino.h>\n\n'
    o += f'constexpr int {pre}_W = {w};\nconstexpr int {pre}_H = {h};\nconstexpr int {pre}_FRAMES = {n};\nconstexpr int {pre}_CX = {cx};\n'
    o += f'const unsigned char {pre}_bits[] PROGMEM = {{\n'
    for f in crop:
        b = [sum(1 << k for k in range(8) if bx * 8 + k < w and f[y][bx * 8 + k]) for y in range(h) for bx in range(rb)]
        o += ' ' + ','.join(f'0x{v:02x}' for v in b) + ',\n'
    open(out, 'w').write(o + '};\n')
    print(f'{pre}: {w}x{h}, {n} frames, cx {cx} (feet x on canvas {cx + x0}, lowest row {ymax})')
    ims = []
    for f in crop:
        im = Image.new('L', (w, h))
        im.putdata([255 * v for r in f for v in r])
        ims.append(im.resize((w * 4, h * 4), Image.NEAREST))
    sheet = Image.new('L', (n * (w * 4 + 4), h * 4), 128)
    for i, im in enumerate(ims):
        sheet.paste(im, (i * (w * 4 + 4), 0))
    if asset:
        os.makedirs(os.path.join(asset, 'frames_raw'), exist_ok=True)
        for k, i in enumerate(idx):
            shutil.copy(f'{d}/w{i}.png', os.path.join(asset, 'frames_raw', f'w{k}.png'))
        ims[0].save(os.path.join(asset, 'preview_1bit.gif'), save_all=True, append_images=ims[1:], duration=int(opt['--ms']), loop=0)
        sheet.save(os.path.join(asset, 'sheet_1bit.png'))


if __name__ == '__main__':
    main()
