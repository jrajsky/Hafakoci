#!/usr/bin/env python3
"""Converts frames from tools/road_host (2048 B, SH1107 page layout) into a PNG contact sheet. Usage: road_view.py in.bin out.png [zoom] [columns]"""
import sys
from PIL import Image
data = open(sys.argv[1], 'rb').read()
zoom = int(sys.argv[3]) if len(sys.argv) > 3 else 3
cols = int(sys.argv[4]) if len(sys.argv) > 4 else 3
n = len(data) // 2048
rows = (n + cols - 1) // cols
sheet = Image.new('RGB', (cols * (128 * zoom + 6), rows * (128 * zoom + 6)), (60, 20, 20))
for i in range(n):
    fr = data[i*2048:(i+1)*2048]
    im = Image.new('L', (128, 128), 0)
    px = im.load()
    for y in range(128):
        for x in range(128):
            if fr[(y >> 3) * 128 + x] >> (y & 7) & 1:
                px[x, y] = 255
    im = im.resize((128*zoom, 128*zoom), Image.NEAREST).convert('RGB')
    sheet.paste(im, ((i % cols) * (128*zoom+6) + 3, (i // cols) * (128*zoom+6) + 3))
sheet.save(sys.argv[2])
