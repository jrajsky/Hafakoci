#!/usr/bin/env python3
"""Kocicka for the horizontal minigame, facing RIGHT (towards the dog); the front paw reaches to the shelves
with a bent elbow. Body frames come from three Pixellab clips on Relaxed idle 2, direction west (88x88 canvas),
mirrored here: frame 0 = rest (paw down), then cat_place_low 1..2, cat_place_mid 1..4, cat_place_high 1..6
(each from rest to the reach pose; the firmware plays a clip forward to reach and backward to lower the paw).
The Pixellab face is erased (front half of the head painted white inside the outline), hand-drawn ears (EARS) are
added on top of the head, and the firmware draws one of the hand-drawn profile faces (FACES) at the head position of each frame, so moods do not multiply the frames.

Writes src/sprites/cat/cat_h.h: CATH_W/_H/_FRAMES/_bits[], CATH_REACH_OFS/LEN[3] (frames of the clip for shelf
0 bottom / 1 middle / 2 top), CATH_CX (body center x), CATH_FACE_W/_H,
CATH_FACE_XY[frame][2] (top-left of the face grid), CATH_FACES[] (1 = black; 0 neutral, 1 happy, 2 sneaky),
CATH_PAW[frame][2] (paw tip), and assets/animations/cat_reach/ (frames_processed + sheet_1bit.png).
usage: python3 tools/sprites/cat_game_h.py"""
import os
from PIL import Image, ImageOps

# Current source: side view (west, mirrored) with bent-elbow reaches on Relaxed idle 2, the head replaced by the
# three-quarter (south-east) head of Relaxed idle 1 (HEAD_FROM) - ears and cat face from Pixellab.
SRC = [('assets/animations/cat_place_low/frames_raw', range(0, 1)),          # rest
       ('assets/animations/cat_place_low/frames_raw', range(1, 3)),          # shelf 0 (bottom)
       ('assets/animations/cat_place_mid/frames_raw', range(1, 5)),          # shelf 1 (middle)
       ('assets/animations/cat_place_high/frames_raw', range(1, 7))]         # shelf 2 (top)
MIRROR = True                                # west clips -> facing right
HEAD_FROM = 'assets/characters/cat_v1_relaxed1_rotations/south-east.png'   # None = keep the clip's head
HEAD_ROWS = (1, 15)                          # rows of HEAD_FROM to paste (ears .. chin outline)
HEAD_NECK_ROW, HEAD_NECK_CX = 14, 32         # chin/neck-top row and neck center column in HEAD_FROM
HAND_FACE = False                            # erase the Pixellab face (firmware draws FACES instead)
import sys
MODE = sys.argv[1] if len(sys.argv) > 1 else ''   # '' game cat, 'eat' / 'walk' ending / intro clips
EAT = MODE in ('eat', 'walk')                # ending clips: head may lean/move, follow the topmost pixels
if MODE == 'eat':
    SRC = [('assets/animations/cat_eat/frames_processed', range(0, 13))]   # detached cake bits removed
if MODE == 'walk':
    SRC = [('assets/animations/cat_intro_walk/frames_raw', range(2, 12))]     # intro walk-in: raw 2..11 = one exact leg cycle
PRE = {'eat': 'CATEAT', 'walk': 'CATWALK'}.get(MODE, 'CATH')
OUT_H = {'eat': 'src/games/cake/cat_eat.h', 'walk': 'src/sprites/cat/cat_walk.h'}.get(MODE, 'src/sprites/cat/cat_h.h')
OUT_DIR = {'eat': 'assets/animations/cat_eat_game', 'walk': 'assets/animations/cat_walk_game'}.get(MODE, 'assets/animations/cat_reach')
ADD_EARS = False                             # draw EARS on the head (side view had none)
HEAD_COLS = (39, 47)                         # columns through the head (after mirroring) for finding its top
FACE_W, FACE_H = 8, 8
FACE_DX, FACE_DY = 3, 3                      # face grid from (head back edge, head top)
FACES = {                                    # profile facing right; '#' = white, 'o' = black
    'neutral': ["########", "##oo####", "##oo####", "########",
                "#######o", "########", "#####oo#", "########"],
    'happy':   ["###o####", "##o#o###", "########", "########",
                "#######o", "##o#####", "###oooo#", "########"],
    'sneaky':  ["#ooo####", "#oooo###", "###oo###", "########",
                "#######o", "#####o##", "#oooo###", "########"],
}
EARS = ["#......#..",                       # hand-drawn ears (the Pixellab side view has none); last row sits on
        "##.....##.",                       # the first lit row of the head, x from the back of the head + 1
        "###...###.",
        "####.####.",
        "#########."]
lit = lambda c: c[3] > 127 and sum(c[:3]) / 3 >= 140

def head_geom(im, cx_hint):
    """(top, neck row, neck center x) of the head of a body frame. Follows the horizontal run of opaque pixels
    through the middle of the head row by row (the head may lean); the neck = first of 3 rows below the head where
    that run is <= 8 px wide."""
    p = im.load(); W, H = im.size
    opq = lambda x, y: 0 <= x < W and 0 <= y < H and p[x, y][3] >= 128
    top = next(y for y in range(H) if any(opq(x, y) for x in range(cx_hint - 3, cx_hint + 4)))
    gtop = next(y for y in range(H) if any(opq(x, y) for x in range(W)))      # head = highest part of the cat
    if EAT and top - gtop > 3:                # (eat clip) head leans away from the hint column: follow the top
        xs = [x for y in range(gtop, gtop + 4) for x in range(W) if opq(x, y)]
        top, cx_hint = gtop, round(sum(xs) / len(xs))
    def run(y, c):                            # opaque run in row y containing (or nearest to) column c
        xs = [x for x in range(c - 12, c + 13) if opq(x, y)]
        if not xs: return c, c
        x0 = min(xs, key=lambda x: abs(x - c)); a = b = x0
        while opq(a - 1, y): a -= 1
        while opq(b + 1, y): b += 1
        return a, b
    c, widths = cx_hint, {}
    for y in range(top, min(H, top + 40)):
        a, b = run(y, c); widths[y] = (a, b); c = (a + b) // 2
    narrow = lambda y: y in widths and widths[y][1] - widths[y][0] + 1 <= 8
    neck = next((y for y in range(top + 7, top + 37) if narrow(y) and narrow(y + 1) and narrow(y + 2)), None)
    if neck is None: return top, None, None   # arm in front of the face/neck - caller falls back
    a, b = widths[neck + 1]
    return top, neck, (a + b + 1) // 2

_rest = None                                  # (head height, neck cx, old-head mask relative to the neck, back offset)
def back_edge(im, y, cx):                     # first opaque pixel from the left in row y near the head
    p = im.load()
    return next((x for x in range(cx - 14, cx + 20) if p[x, y][3] >= 128), cx - 7)
def swap_head(im):
    """replace the clip's head by the HEAD_FROM head, aligned on the neck. Old head = opaque pixels connected to the
    head top above the neck AND inside the rest-frame head shape (moved with the head), so an arm crossing the face
    survives; the new head is pasted only into empty pixels, so such an arm stays in front of it."""
    global _rest
    p = im.load(); W, H = im.size
    top, neck, cx = head_geom(im, _rest[1] if _rest else 45)
    grow = 1
    if neck is None or (_rest and abs(neck - top - _rest[0]) > 4):   # arm in front of the face: head top + back edge
        neck = top + _rest[0]
        cx = back_edge(im, top + 6, _rest[1]) + _rest[3]
        grow = 3
    opq = lambda x, y: 0 <= x < W and 0 <= y < neck and p[x, y][3] >= 128
    seed = next((x, y) for y in range(top, neck) for x in range(cx - 3, cx + 4) if opq(x, y))
    old, st = set(), [seed]
    while st:
        x, y = st.pop()
        if (x, y) in old or not opq(x, y): continue
        old.add((x, y)); st += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    if _rest is None:                         # first frame = rest: remember the head shape
        rel = {(x - cx, y - neck) for x, y in old}
        _rest = (neck - top, cx, rel, cx - back_edge(im, top + 6, cx))
    mask = {(x + a, y + b) for x, y in _rest[2] for a in range(-grow, grow + 1) for b in range(-grow, grow + 1)}
    for x, y in old:
        if (x - cx, y - neck) in mask: p[x, y] = (0, 0, 0, 0)
    hd = Image.open(HEAD_FROM).convert('RGBA'); h = hd.load()
    for y in range(*HEAD_ROWS):
        for x in range(hd.width):
            X, Y = x - HEAD_NECK_CX + cx, y - HEAD_NECK_ROW + neck
            if h[x, y][3] >= 128 and p[X, Y][3] < 128: p[X, Y] = h[x, y]

frames, faces_xy, paws = [], [], []
for d, rng in SRC:
    for i in rng:
        im = Image.open(f'{d}/w{i}.png').convert('RGBA')
        if MIRROR: im = ImageOps.mirror(im)
        p = im.load(); W, H = im.size
        opq = lambda x, y: 0 <= x < W and 0 <= y < H and p[x, y][3] >= 128
        if HEAD_FROM: swap_head(im)
        top = next(y for y in range(H) if any(opq(x, y) for x in range(*HEAD_COLS)))
        back = next(x for x in range(HEAD_COLS[0] - 10, W) if opq(x, top + 6))   # back of the head (left)
        fx, fy = back + FACE_DX, top + FACE_DY
        for j in range(FACE_H if HAND_FACE else 0):   # erase the Pixellab face (keep the head outline)
            for k in range(FACE_W):
                x, y = fx + k, fy + j
                if opq(x, y) and all(opq(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1)):
                    p[x, y] = (255, 255, 255, 255)
        lit_top = next(y for y in range(H) if any(lit(p[x, y]) for x in range(*HEAD_COLS)))
        for j, r in enumerate(EARS if ADD_EARS else []):   # ears on top of the head
            for k, ch in enumerate(r):
                if ch == '#': p[back + 1 + k, lit_top - len(EARS) + 1 + j] = (255, 255, 255, 255)
        if MODE == 'walk':          # drop stray specks (left over from the head swap)
            seen = set()
            for sx in range(W):
                for sy in range(H):
                    if (sx, sy) in seen or not lit(p[sx, sy]): continue
                    comp, st = [], [(sx, sy)]
                    seen.add((sx, sy))
                    while st:
                        x, y = st.pop(); comp.append((x, y))
                        for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1), (x + 1, y + 1), (x - 1, y - 1), (x + 1, y - 1), (x - 1, y + 1)):
                            if 0 <= q[0] < W and 0 <= q[1] < H and q not in seen and lit(p[q]): seen.add(q); st.append(q)
                    if len(comp) < 8:
                        for x, y in comp: p[x, y] = (0, 0, 0, 0)
        pts = [(x, y) for y in range(H) for x in range(W) if lit(p[x, y])]
        feet = max(y for _, y in pts)
        arm = [q for q in pts if q[1] < feet - 15 and q[0] > back + 16]          # in front of the head/body
        paw = max(arm, key=lambda q: q[0]) if arm else (back, feet)
        frames.append(im); faces_xy.append((fx, fy)); paws.append(paw)

allpts = [(x, y) for f in frames for y in range(f.height) for x in range(f.width) if lit(f.getpixel((x, y)))]
bx0, by0 = min(x for x, _ in allpts) - 1, min(y for _, y in allpts) - 1
bx1, by1 = max(x for x, _ in allpts) + 2, max(y for _, y in allpts) + 2
w, h = bx1 - bx0, by1 - by0
rb = (w + 7) // 8
body_cx = sum(x for x, y in allpts if y > by1 - 20) // max(1, sum(1 for x, y in allpts if y > by1 - 20))   # legs
out = OUT_DIR
os.makedirs(f'{out}/frames_processed', exist_ok=True)
for f in os.listdir(f'{out}/frames_processed'): os.remove(f'{out}/frames_processed/{f}')
o = f'#pragma once\n// {PRE}: Kocicka side view facing right, generated by tools/sprites/cat_game_h.py {MODE} (see assets/README.md)\n'
o += '// frame 0 rest, then per shelf the frames from rest to the reach pose; faces drawn separately\n#include <Arduino.h>\n\n'
o += f'constexpr int {PRE}_W = {w};\nconstexpr int {PRE}_H = {h};\nconstexpr int {PRE}_FRAMES = {len(frames)};\n'
if not EAT:
    lens = [len(r) for _, r in SRC[1:]]; ofs = [1 + sum(lens[:i]) for i in range(3)]
    o += f'constexpr int CATH_REACH_OFS[3] = {{{ofs[0]}, {ofs[1]}, {ofs[2]}}};\nconstexpr int CATH_REACH_LEN[3] = {{{lens[0]}, {lens[1]}, {lens[2]}}};\n'
o += f'constexpr int {PRE}_CX = {body_cx - bx0};\nconstexpr int {PRE}_FACE_W = {FACE_W}, {PRE}_FACE_H = {FACE_H};\n'
o += f'const unsigned char {PRE}_bits[] PROGMEM = {{\n'
sheet = Image.new('L', (len(frames) * (w * 6 + 6), h * 6), 128)
for n, f in enumerate(frames):
    c = f.crop((bx0, by0, bx1, by1)); c.save(f'{out}/frames_processed/w{n}.png'); q = c.load()
    b = [sum(1 << k for k in range(8) if bx * 8 + k < w and lit(q[bx * 8 + k, y])) for y in range(h) for bx in range(rb)]
    o += ' ' + ','.join(f'0x{v:02x}' for v in b) + ',\n'
    t = Image.new('L', (w, h)); t.putdata([255 if lit(q[x, y]) else 0 for y in range(h) for x in range(w)])
    fx, fy = faces_xy[n][0] - bx0, faces_xy[n][1] - by0          # preview with the happy face
    for j, r in enumerate(FACES['happy']):
        for k, ch in enumerate(r):
            if ch == 'o' and 0 <= fx + k < w and 0 <= fy + j < h: t.putpixel((fx + k, fy + j), 0)
    sheet.paste(t.resize((w * 6, h * 6), Image.NEAREST), (n * (w * 6 + 6), 0))
o += f'}};\n\nconst int8_t {PRE}_FACE_XY[][2] = {{'
o += ', '.join(f'{{{x - bx0}, {y - by0}}}' for x, y in faces_xy) + '};\n'
o += f'const int8_t {PRE}_PAW[][2] = {{' + ', '.join(f'{{{x - bx0}, {y - by0}}}' for x, y in paws) + '};\n'
frb = (FACE_W + 7) // 8
o += f'const unsigned char {PRE}_FACES[] PROGMEM = {{   // 1 = black pixel; neutral, happy, sneaky\n'
for name in ('neutral', 'happy', 'sneaky'):
    b = [sum(1 << k for k in range(8) if bx * 8 + k < FACE_W and FACES[name][y][bx * 8 + k] == 'o')
         for y in range(FACE_H) for bx in range(frb)]
    o += ' ' + ','.join(f'0x{v:02x}' for v in b) + f',   // {name}\n'
open(OUT_H, 'w').write(o + '};\n')
sheet.save(f'{out}/sheet_1bit.png')
print(w, h, len(frames), 'cx', body_cx - bx0, 'feet row', by1 - 2 - by0)
print('paws', [(n, x - bx0, y - by0) for n, (x, y) in enumerate(paws)])
