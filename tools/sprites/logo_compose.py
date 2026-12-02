#!/usr/bin/env python3
"""Title logo 128x128: the lettering HAF-A-KOCI at the top (assets/logo2/title_text.png, 120x39, from the original bold_7 with merged
repeated rows), the illustration 128x84 below it (assets/logo2/raw/<name>.png, 1 bit), a free 14 px strip at the bottom for the (c) line.
usage: logo_compose.py <raw.png> <out.png> [pic_y]"""
import sys
from PIL import Image

def bw(im):
    im = im.convert('RGBA')
    out = Image.new('L', im.size, 0)
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            if a > 127 and (r + g + b) / 3 >= 128:
                out.putpixel((x, y), 255)
    return out

def compose(raw, pic_y=30):
    canvas = Image.new('L', (128, 128), 0)
    pic = bw(Image.open(raw))
    canvas.paste(pic.crop((0, 0, 128, min(pic.height, 114 - pic_y))), (0, pic_y))
    t = Image.open('assets/logo2/title_text.png').convert('L')
    tx, ty = (128 - t.width) // 2, 1
    for y in range(-1, t.height + 1):                 # black margin around the lettering (overlaps the illustration)
        for x in range(-1, t.width + 1):
            if any(0 <= x + dx < t.width and 0 <= y + dy < t.height and t.getpixel((x + dx, y + dy)) > 128
                   for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
                canvas.putpixel((tx + x, ty + y), 0)
    for y in range(t.height):
        for x in range(t.width):
            if t.getpixel((x, y)) > 128:
                canvas.putpixel((tx + x, ty + y), 255)
    return canvas

if __name__ == '__main__':
    compose(sys.argv[1], int(sys.argv[3]) if len(sys.argv) > 3 else 30).save(sys.argv[2])
