#!/usr/bin/env python3
"""Comparison images "my drawn graphics (display dump) x Pixellab" -> assets/graphics_compare/compare_*.png

Inputs: assets/graphics_compare/mine/*.png (display dump: `tools/board/screen.py -c I|J|K<stage>`, see docs) and
assets/graphics_compare/pixellab/<name>.png (generated, RGBA). The Pixellab version is converted for the OLED the same way as the laundry icons:
dark lines (outline) light up, the fill stays dark. Each item = 3 rows: mine, Pixellab 1-bit, Pixellab original.
Run: python3 tools/sprites/compare_graphics.py
"""
import os
from PIL import Image, ImageDraw

D = os.path.join(os.path.dirname(__file__), '..', '..', 'assets', 'graphics_compare')
BG = (0, 0, 0)
GAP = 6
SCALE = 4


def mine(name, box):
    im = Image.open(os.path.join(D, 'mine', name)).convert('RGB')
    off = 2 if im.size[0] == 132 else 0          # screen.py draws a 2 px frame around it
    x0, y0, x1, y1 = box
    return im.crop((x0 + off, y0 + off, x1 + off, y1 + off))


def tight(im, pad=1):
    """crop to the lit content"""
    g = im.convert('L').point(lambda v: 255 if v > 100 else 0)
    bb = g.getbbox()
    if not bb:
        return im
    x0, y0, x1, y1 = bb
    return im.crop((max(x0 - pad, 0), max(y0 - pad, 0), min(x1 + pad, im.width), min(y1 + pad, im.height)))


def pl_1bit(name):
    src = Image.open(os.path.join(D, 'pixellab', name + '.png')).convert('RGBA')
    out = Image.new('RGB', src.size, BG)
    sp, op = src.load(), out.load()
    for y in range(src.height):
        for x in range(src.width):
            r, g, b, a = sp[x, y]
            if a > 127 and (r + g + b) / 3 < 128:
                op[x, y] = (255, 255, 255)
    return out


def pl_raw(name):
    src = Image.open(os.path.join(D, 'pixellab', name + '.png')).convert('RGBA')
    bg = Image.new('RGBA', src.size, (110, 110, 140, 255))
    bg.alpha_composite(src)
    return bg.convert('RGB')


def sheet(items, out, label_h=12):
    """items: [(label, mine|None, pixellab_name|None)]; columns = items, rows = mine / 1-bit / original"""
    cols = []
    for label, m, pl in items:
        ims = [m, pl_1bit(pl) if pl and os.path.exists(os.path.join(D, 'pixellab', pl + '.png')) else None,
               pl_raw(pl) if pl and os.path.exists(os.path.join(D, 'pixellab', pl + '.png')) else None]
        cols.append((label, ims))
    colw = max((im.width for _, ims in cols for im in ims if im), default=32) * SCALE + GAP
    rowh = [max((ims[r].height for _, ims in cols if ims[r]), default=8) * SCALE + GAP for r in range(3)]
    W, H = colw * len(cols) + GAP, sum(rowh) + label_h + GAP
    sh = Image.new('RGB', (W, H), (30, 30, 50))
    d = ImageDraw.Draw(sh)
    for c, (label, ims) in enumerate(cols):
        x = GAP + c * colw
        d.text((x, 1), label, fill=(255, 220, 120))
        y = label_h
        for r, im in enumerate(ims):
            if im:
                big = im.resize((im.width * SCALE, im.height * SCALE), Image.NEAREST)
                sh.paste(big, (x, y))
            y += rowh[r]
    sh.save(os.path.join(D, out))
    print(out, sh.size)


def main():
    # --- icons: 12 cells of 42x32 px in I ---
    names = [('bowl', 'bowl'), ('bone', 'bone'), ('ball', 'ball'), ('shovel', 'shovel'), ('medicine', 'medicine'), ('moon', 'moon'),
             ('heart', 'heart'), ('sickness', 'sick'), ('sit', 'sit'), ('lie', 'lie'), ('fetch', 'fetch'), ('speaker', 'speaker')]
    items = []
    for i, (cz, pl) in enumerate(names):
        c, r = i % 3, i // 3
        items.append((cz, tight(mine('icons.png', (c * 42, r * 32, c * 42 + 42, r * 32 + 32))), pl))
    sheet(items[:6], 'compare_icons_1.png')
    sheet(items[6:], 'compare_icons_2.png')

    # --- small things (J) ---
    P = [('heart', (8, 2, 26, 18), 'heart'), ('poop', (100, 8, 128, 34), 'poop'), ('bowl', (0, 44, 34, 64), 'bowl'),
         ('bone', (36, 44, 68, 64), 'bone'), ('ball', (68, 34, 94, 62), 'ball'), ('Zzz', (94, 28, 110, 44), 'zzz'),
         ('spark', (4, 70, 30, 92), 'sparkle'), ('cloud', (32, 68, 68, 96), 'cloud'), ('bundle', (64, 68, 84, 90), 'bundle'),
         ('smell', (100, 70, 126, 94), 'smell'), ('box', (4, 96, 28, 118), 'box')]
    items = [(cz, tight(mine('props.png', box)), pl) for cz, box, pl in P]
    sheet(items[:6], 'compare_props_1.png')
    sheet(items[6:], 'compare_props_2.png')

    # --- furniture: crops from the room ---
    F = [('door', 'room_1.png', (2, 59, 30, 122), 'door'), ('window day', 'room_1.png', (84, 24, 124, 74), 'window'),
         ('window night', 'room_13.png', (84, 24, 124, 74), 'window_night'), ('stove', 'room_2.png', (26, 60, 54, 124), 'stove'),
         ('table', 'room_2.png', (71, 98, 98, 124), 'table'), ('bed', 'room_2.png', (96, 88, 128, 124), 'bed'),
         ('shelf', 'room_3.png', (27, 45, 53, 60), 'shelf'), ('picture', 'room_3.png', (52, 30, 80, 56), 'picture'),
         ('chair', 'room_3.png', (54, 84, 71, 124), 'chair')]
    items = [(cz, tight(mine(f, box)), pl) for cz, f, box, pl in F]
    sheet(items[:5], 'compare_furniture_1.png')
    sheet(items[5:], 'compare_furniture_2.png')

    # --- whole rooms: mine x Pixellab 1-bit x original ---
    R = [('stage 1', 'room_1.png', 'room1'), ('stage 2', 'room_2.png', 'room2'), ('stage 3', 'room_3.png', 'room3')]
    items = []
    for cz, f, pl in R:
        m = mine(f, (0, 0, 128, 128))
        items.append((cz, m, pl))
    global SCALE
    SCALE = 2
    sheet(items, 'compare_rooms.png')


if __name__ == '__main__':
    main()
