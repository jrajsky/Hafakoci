#!/usr/bin/env python3
"""Title logo: the house on the right (only the outline of the roof and wall) gets roofing and a brick wall, optionally a lit window.
It draws only into the black area of the house (right of the wall x = WALL_X, under the roof), with a 1 px gap around the fence,
so the fence in front of the house stays readable.
usage: logo_house.py <in.png 128x128> <out.png> [bricks|hatch] [window] [--header]
  --header writes the top 114 rows into src/sprites/ui/logo_haf.h (LOGO_HAF) via tools/hdr_io.save"""
import sys
from PIL import Image

WALL_X = 109           # vertical edge of the wall (x), the house is right of it
BOTTOM = 113           # last row of the logo (the (c) line is below it)
ROOF_BAND = 5          # width of the roofing band under the roof line

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    src, out = args[0], args[1]
    style = args[2] if len(args) > 2 else 'bricks'
    window = 'window' in args[3:]
    im = Image.open(src).convert('L')
    W, H = im.size
    lit = [[im.getpixel((x, y)) > 128 for x in range(W)] for y in range(H)]
    orig = [row[:] for row in lit]

    def free(x, y):    # black area of the house, not next to anything lit (fence, roof, wall)
        if not (WALL_X < x < W and 0 <= y <= BOTTOM): return False
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                xx, yy = x + dx, y + dy
                if 0 <= xx < W and 0 <= yy < H and orig[yy][xx]: return False
        return True

    def roof_bottom(x):  # lowest lit pixel of the roof line in this column
        return max(y for y in range(50, 84) if orig[y][x])

    for x in range(WALL_X + 1, W):
        rb = roof_bottom(x)
        for y in range(rb + 1, BOTTOM + 1):
            d = y - rb                      # distance under the roof line
            if d <= ROOF_BAND:              # roofing: lower edge parallel to the roof + short ticks perpendicular to it
                on = d == ROOF_BAND or (d >= 2 and (x - y) % 4 == 0)
            elif style == 'bricks':         # bricks 7x3 (a joint every 4th row), every second course shifted by half a brick
                course = y // 4
                on = y % 4 == 3 or (x + (course % 2) * 4) % 8 == 0
            else:                           # hatching: diagonal lines every 3 px
                on = (x + y) % 3 == 0
            if on and free(x, y): lit[y][x] = True
    if window:                              # lit window (night) with a cross
        wx, wy, ww, wh = 112, 83, 6, 7
        for y in range(wy - 1, wy + wh + 1):
            for x in range(wx - 1, wx + ww + 1):
                lit[y][x] = False
        for y in range(wy, wy + wh):
            for x in range(wx, wx + ww):
                lit[y][x] = not (x == wx + ww // 2 or y == wy + wh // 2)
    o = Image.new('L', (W, H))
    for y in range(H):
        for x in range(W):
            o.putpixel((x, y), 255 if lit[y][x] else 0)
    o.save(out)
    if '--header' in sys.argv:
        sys.path.insert(0, 'tools/sprites')
        from hdr_io import save
        fr = [[[1 if lit[y][x] else 0 for x in range(W)] for y in range(BOTTOM + 1)]]
        save('logo_haf', 'LOGO_HAF', fr, f'title logo 128x114 ({out} = tools/sprites/logo_house.py assets/logo2/composed/a5_2.png {out} {style}{" window" if window else ""}), 14 px at the bottom for (c)')

if __name__ == '__main__':
    main()
