#!/usr/bin/env python3
"""Breathing of the four-legged dog: from the base 'south' rotation of the Pejsek 4legs v3 character (92x92) makes 8 frames where the torso (back + chest)
stretches up by 0,0,1,2,2,2,1,0 px, the belly and legs stay. usage: idle_breathe_quad.py <base.png> <out_dir>
Then: clean.py -> pixellab_to_xbm.py <processed> DOGIDLEQ src/sprites/dog/dog_idleq.h 0-7 160 (see assets/README.md)."""
import os, sys
from PIL import Image
base = Image.open(sys.argv[1]).convert('RGBA'); out = sys.argv[2]
X0, X1, Y0, Y1 = 38, 60, 47, 63          # torso without the neck and tail; Y1 = belly (stays)
os.makedirs(out, exist_ok=True)
for i, l in enumerate([0, 0, 1, 2, 2, 2, 1, 0]):
    im = base.copy()
    if l:
        reg = base.crop((X0, Y0, X1, Y1 + 1))
        big = reg.resize((reg.width, reg.height + l), Image.NEAREST)
        im.paste(Image.new('RGBA', big.size, (0, 0, 0, 0)), (X0, Y0 - l))
        im.alpha_composite(big, (X0, Y0 - l))
    im.save(f'{out}/w{i}.png')
