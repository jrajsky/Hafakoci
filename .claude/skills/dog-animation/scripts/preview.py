#!/usr/bin/env python3
"""Colour preview of raw/processed Pixellab frames: animated GIF + contact sheet (on white).

usage: preview.py <frames_dir> <out_prefix> [frames] [ms] [cols]
  frames : '0-11' or '0,1,2,5' (default: all w*.png)
  ms     : GIF frame time (default 100)
  cols   : contact sheet columns (default 6)
Writes <out_prefix>.gif (5x) and <out_prefix>_sheet.png (3x), cropped to the union bbox of the frames.
"""
import glob
import os
import sys
from PIL import Image


def parse_frames(sel, d):
    if sel in (None, '', 'all'):
        n = len(glob.glob(os.path.join(d, 'w*.png')))
        return list(range(n))
    out = []
    for t in sel.split(','):
        if '-' in t:
            a, b = t.split('-')
            out += range(int(a), int(b) + 1)
        else:
            out.append(int(t))
    return out


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    d, prefix = sys.argv[1], sys.argv[2]
    idx = parse_frames(sys.argv[3] if len(sys.argv) > 3 else None, d)
    ms = int(sys.argv[4]) if len(sys.argv) > 4 else 100
    cols = int(sys.argv[5]) if len(sys.argv) > 5 else 6
    ims = [Image.open(os.path.join(d, f'w{i}.png')).convert('RGBA') for i in idx]
    bb = None
    for im in ims:
        b = im.getbbox()
        if b:
            bb = b if bb is None else (min(bb[0], b[0]), min(bb[1], b[1]), max(bb[2], b[2]), max(bb[3], b[3]))
    W, H = ims[0].size
    box = (max(bb[0] - 3, 0), max(bb[1] - 3, 0), min(bb[2] + 3, W), min(bb[3] + 3, H))
    flat = []
    for im in ims:
        bg = Image.new('RGBA', im.size, 'white')
        bg.alpha_composite(im)
        flat.append(bg.convert('RGB').crop(box))
    cw, ch = flat[0].size
    big = [f.resize((cw * 5, ch * 5), Image.NEAREST) for f in flat]
    big[0].save(prefix + '.gif', save_all=True, append_images=big[1:], duration=ms, loop=0)
    rows = (len(flat) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * (cw * 3 + 6), rows * (ch * 3 + 6)), (200, 200, 200))
    for k, f in enumerate(flat):
        sheet.paste(f.resize((cw * 3, ch * 3), Image.NEAREST), ((k % cols) * (cw * 3 + 6), (k // cols) * (ch * 3 + 6)))
    sheet.save(prefix + '_sheet.png')
    print(f'{len(flat)} frames, crop {box} -> {prefix}.gif, {prefix}_sheet.png')


if __name__ == '__main__':
    main()
