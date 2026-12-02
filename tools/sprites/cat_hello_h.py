#!/usr/bin/env python3
"""Kocicka for the minigame intro: body in side view (the game cat's rest frame), only the HEAD turned to the player (front
head of the Pixellab front-view clip, assets/animations/cat_intro_wave_front) which nods once as a greeting.
Writes src/sprites/cat/cat_hello.h (CATHELLO_W/_H/_FRAMES/_CX/_bits) and assets/animations/cat_hello_game/{frames_processed,sheet_1bit.png}.
usage: python3 tools/sprites/cat_hello_h.py"""
import os
from PIL import Image

REST = 'assets/animations/cat_reach/frames_processed/w0.png'          # game cat at rest (side view facing right)
FRONT = 'assets/animations/cat_intro_wave_front/frames_raw/w0.png'    # front view: head rows 15..27, x 28..43
FRAMES, OUT_H, OUT_DIR = 12, 'src/sprites/cat/cat_hello.h', 'assets/animations/cat_hello_game'
HEAD_SRC = (28, 15, 44, 28)               # front head box (x0, y0, x1, y1 exclusive)
HEAD_DX, HEAD_DY = -10, -14               # puts the chin on the rest frame's head bottom row, neck centred
OLD_HEAD_ROWS = 14                        # rows 0..13 of REST = the SE head
lit = lambda c: c[3] > 127 and sum(c[:3]) / 3 >= 140


NOD = [0, 0, 0, 1, 2, 2, 1, 0, 0, 0, 0, 0]       # head dips once (px down)


def make(k):
    rest = Image.open(REST).convert('RGBA')
    p = rest.load()
    for y in range(OLD_HEAD_ROWS):
        for x in range(rest.width): p[x, y] = (0, 0, 0, 0)
    fr = Image.open(FRONT).convert('RGBA'); f = fr.load()
    for y in range(HEAD_SRC[1], HEAD_SRC[3]):
        for x in range(HEAD_SRC[0], HEAD_SRC[2]):
            X, Y = x + HEAD_DX, y + HEAD_DY + NOD[k]
            if f[x, y][3] > 127 and p[X, Y][3] < 128: p[X, Y] = f[x, y]
    return rest


frames = [make(k) for k in range(FRAMES)]
allpts = [(x, y) for f in frames for y in range(f.height) for x in range(f.width) if lit(f.getpixel((x, y)))]
bx0, by0 = min(x for x, _ in allpts) - 1, min(y for _, y in allpts) - 1
bx1, by1 = max(x for x, _ in allpts) + 2, max(y for _, y in allpts) + 2
w, h = bx1 - bx0, by1 - by0
rb = (w + 7) // 8
legs = [x for x, y in allpts if y > by1 - 20]
body_cx = sum(legs) // len(legs)
os.makedirs(f'{OUT_DIR}/frames_processed', exist_ok=True)
o = '#pragma once\n// CATHELLO: Kocicka side view (facing right), head to the player, distant arm waving - tools/cat_wave_h.py (see assets/README.md)\n#include <Arduino.h>\n\n'
o += f'constexpr int CATHELLO_W = {w};\nconstexpr int CATHELLO_H = {h};\nconstexpr int CATHELLO_FRAMES = {FRAMES};\nconstexpr int CATHELLO_CX = {body_cx - bx0};\n'
o += 'const unsigned char CATHELLO_bits[] PROGMEM = {\n'
sheet = Image.new('L', (FRAMES * (w * 6 + 6), h * 6), 128)
for n, f in enumerate(frames):
    c = f.crop((bx0, by0, bx1, by1)); c.save(f'{OUT_DIR}/frames_processed/w{n}.png'); q = c.load()
    o += ' ' + ','.join('0x%02x' % sum(1 << k for k in range(8) if bx * 8 + k < w and lit(q[bx * 8 + k, y])) for y in range(h) for bx in range(rb)) + ',\n'
    t = Image.new('L', (w, h)); t.putdata([255 if lit(q[x, y]) else 0 for y in range(h) for x in range(w)])
    sheet.paste(t.resize((w * 6, h * 6), Image.NEAREST), (n * (w * 6 + 6), 0))
open(OUT_H, 'w').write(o + '};\n')
sheet.save(f'{OUT_DIR}/sheet_1bit.png')
print(w, h, FRAMES, 'cx', body_cx - bx0)
