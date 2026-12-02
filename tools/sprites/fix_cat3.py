#!/usr/bin/env python3
"""Kocicka (front view): a uniform symmetric lower body and one drawn tail in all frames.
1) base frames: the right half (from MIRROR_TOP down) = mirror of the left half
2) airborne frames: standing waist + legs, then the lower body mirrored from the left half (closed side outline)
3) the same tail (a curve with an outline) in all frames, attached to the right side, shifted by the leg height
usage: fix_cat3.py <raw_dir> <out_dir> <stand_idx> <air e.g. 3-9> <grounded e.g. 0,1,2,10,11>"""
import os, sys
from PIL import Image, ImageDraw, ImageFilter

raw, out, stand, air, grounded = sys.argv[1:6]
stand = int(stand)
a, b = air.split('-'); air = set(range(int(a), int(b) + 1))
grounded = set(int(v) for v in grounded.split(','))
AXIS = 67; MID = AXIS // 2                       # mirror x' = 67 - x, left half x <= 33
MIRROR_TOP = 30
LEG_TOP, LEG_X0, LEG_X1 = 55, 23, 44
WAIST_TOP, WAIST_X0, WAIST_X1 = 42, 26, 39
TAIL_PTS = [(42, 59), (47, 61), (50, 58), (51, 53), (49, 49)]
TAIL_DX = {0: 3, 1: 3, 2: 4, 10: 2, 11: 2}                     # in the crouch the legs spread - tail a bit farther from the body   # tail axis in the standing frame
os.makedirs(out, exist_ok=True)

def load(i): return Image.open(os.path.join(raw, f'w{i}.png')).convert('RGBA')
def lowest(im):
    p = im.load(); W, H = im.size
    return max(y for y in range(H) for x in range(W) if p[x, y][3])
def crotch(im):
    p = im.load()
    for y in range(50, 72):
        if any(p[x, y][3] and p[x, y][0] < 110 for x in (33, 34, 35)): return y
    return 57
def mirror_lower(im, top):
    """right half from row top down = mirror of the left"""
    W, H = im.size; p = im.load()
    left = im.crop((0, top, MID + 1, H)).transpose(Image.FLIP_LEFT_RIGHT)
    for y in range(top, H):
        for x in range(MID + 1, W): p[x, y] = (0, 0, 0, 0)
    im.alpha_composite(left, (AXIS - MID, top))
def make_tail(size):
    m = Image.new('L', size, 0)
    ImageDraw.Draw(m).line(TAIL_PTS, fill=255, width=2)
    ring = m.filter(ImageFilter.MaxFilter(3))
    t = Image.new('RGBA', size, (0, 0, 0, 0)); tp = t.load(); mp = m.load(); rp = ring.load()
    for y in range(size[1]):
        for x in range(size[0]):
            if mp[x, y]: tp[x, y] = (254, 254, 254, 255)
            elif rp[x, y]: tp[x, y] = (3, 3, 4, 255)
    return t

S = load(stand); bottom = lowest(S)
legs = S.crop((LEG_X0, LEG_TOP, LEG_X1 + 1, bottom + 1))
waist = S.crop((WAIST_X0, WAIST_TOP, WAIST_X1 + 1, LEG_TOP))
c_stand = crotch(S)
N = len([f for f in os.listdir(raw) if f.startswith('w') and f.endswith('.png')])
for i in range(N):
    im = load(i); W, H = im.size
    shift = None
    if i in grounded:
        mirror_lower(im, MIRROR_TOP)
        shift = crotch(im) - c_stand
    elif i in air:
        p = im.load()
        f = lowest(im); t = f - (bottom - LEG_TOP); shift = t - LEG_TOP
        top = t + WAIST_TOP - LEG_TOP
        for y in range(top, H):
            for x in range(W): p[x, y] = (0, 0, 0, 0)
        im.alpha_composite(waist, (WAIST_X0, top))
        im.alpha_composite(legs, (LEG_X0, t))
        mirror_lower(im, top)
    if shift is not None:
        tail = make_tail((W, H))
        im.alpha_composite(tail, (TAIL_DX.get(i, 0), shift))
    # remove isolated pixels at the sides of the waist (leftovers of the original outline under the arms)
    p = im.load()
    op = lambda x, y: 0 <= x < W and 0 <= y < H and p[x, y][3] > 0
    for y in range(28, 57):
        for x in range(22, 47):
            if op(x, y) and not any(op(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))) \
                    and sum(op(x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1) if dx or dy) <= 1:
                p[x, y] = (0, 0, 0, 0)
    im.save(os.path.join(out, f'w{i}.png'))
print('ok')
