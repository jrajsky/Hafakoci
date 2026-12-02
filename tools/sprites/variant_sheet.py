#!/usr/bin/env python3
"""Preview of Pixellab image variants side by side (outline lit on black): variant_sheet.py <out.png> <scale> <group:name,name,...> ...
names = assets/graphics_compare/pixellab/<name>.png; one row per group."""
import os, sys
from PIL import Image, ImageDraw
D = os.path.join(os.path.dirname(__file__), '..', '..', 'assets', 'graphics_compare', 'pixellab')
def one(n):
    s = Image.open(os.path.join(D, n + '.png')).convert('RGBA'); o = Image.new('RGB', s.size, (0, 0, 0)); sp, op = s.load(), o.load()
    for y in range(s.height):
        for x in range(s.width):
            r, g, b, a = sp[x, y]
            if a > 127 and (r + g + b) / 3 < 128: op[x, y] = (255, 255, 255)
    return o
out, sc = sys.argv[1], int(sys.argv[2])
rows = []
for g in sys.argv[3:]:
    label, names = g.split(':'); rows.append((label, [(n, one(n)) for n in names.split(',') if os.path.exists(os.path.join(D, n + '.png'))]))
W = max(sum(i.width * sc + 8 for _, i in r) for _, r in rows) + 8
H = sum(max(i.height for _, i in r) * sc + 20 for _, r in rows) + 8
sh = Image.new('RGB', (W, H), (30, 30, 50)); d = ImageDraw.Draw(sh); y = 4
for label, r in rows:
    x = 4
    for n, im in r:
        d.text((x, y), n, fill=(255, 220, 120)); sh.paste(im.resize((im.width * sc, im.height * sc), Image.NEAREST), (x, y + 12)); x += im.width * sc + 8
    y += max(i.height for _, i in r) * sc + 20
sh.save(out); print(out, sh.size)
