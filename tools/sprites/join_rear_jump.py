#!/usr/bin/env python3
"""Joins two jump clips (take-off + landing, Pixellab "Pejsek 4legs v3", north) into one: w0..w11.
Each clip has a different canvas offset, so the landing is shifted along the vertical axis so that its 1st frame (air) fits
the last frame of the take-off and its last frame (standing) sits on the ground of the 1st take-off frame; linear in between.
usage: join_rear_jump.py <up_dir> <down_dir> <out_dir>   (directories with w0..w5.png)"""
import os
import sys
from PIL import Image

up, down, out = sys.argv[1:4]
os.makedirs(out, exist_ok=True)
bot = lambda im: im.getchannel('A').getbbox()
U = [Image.open(f'{up}/w{i}.png').convert('RGBA') for i in range(6)]
D = [Image.open(f'{down}/w{i}.png').convert('RGBA') for i in range(6)]
for i, im in enumerate(U): im.save(f'{out}/w{i}.png')
top_air_up, top_air_down = bot(U[5])[1], bot(D[0])[1]          # air: top edge
s_air = top_air_up - top_air_down                              # landing shift so that the air frames coincide
ground = bot(U[0])[3]; s_end = ground - bot(D[5])[3]           # shift of the last frame onto the start ground
print('shift air', s_air, 'shift end', s_end)
for k in range(6):
    s = round(s_air + (s_end - s_air) * k / 5)
    sh = Image.new('RGBA', D[k].size, (0, 0, 0, 0))
    sh.paste(D[k], (0, s))
    sh.save(f'{out}/w{6 + k}.png')
