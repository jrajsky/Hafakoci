#!/usr/bin/env python3
"""Cut a figure out of a black-on-white line drawing (book illustration) and make a white-fill / black-outline RGBA
sprite like the Pixellab ones. The figure = the largest connected ink stroke (its outline) + everything it encloses;
other ink strokes are kept only if they lie entirely inside it (eyes, toes, freckles), the rest (scenery) is dropped.
usage: lineart_cutout.py <drawing> <out.png> <width_px> [bottom_crop_y]
bottom_crop_y: ignore ink below this row of the drawing (grass touching the feet)."""
import sys
from PIL import Image

src, out, width = sys.argv[1], sys.argv[2], int(sys.argv[3])
im = Image.open(src).convert('L')
if len(sys.argv) > 4: im = im.crop((0, 0, im.width, int(sys.argv[4])))
W, H = im.size; p = im.load()
ink = [[p[x, y] < 128 for x in range(W)] for y in range(H)]
N8 = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)]
lab = [[0] * W for _ in range(H)]; comps = {}
for y in range(H):
    for x in range(W):
        if ink[y][x] and not lab[y][x]:
            k = len(comps) + 1; st = [(x, y)]; pts = []
            while st:
                a, b = st.pop()
                if not (0 <= a < W and 0 <= b < H) or not ink[b][a] or lab[b][a]: continue
                lab[b][a] = k; pts.append((a, b)); st += [(a + i, b + j) for i, j in N8]
            comps[k] = pts
main = max(comps, key=lambda k: len(comps[k]))
# outside = background reachable from the border without crossing the main outline
outside = [[False] * W for _ in range(H)]
st = [(x, y) for x in range(W) for y in (0, H - 1)] + [(x, y) for y in range(H) for x in (0, W - 1)]
while st:
    a, b = st.pop()
    if not (0 <= a < W and 0 <= b < H) or outside[b][a] or lab[b][a] == main: continue
    outside[b][a] = True; st += [(a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)]
keep = {main} | {k for k, pts in comps.items() if all(not outside[b][a] for a, b in pts)}
res = Image.new('RGBA', (W, H), (0, 0, 0, 0)); q = res.load()
for y in range(H):
    for x in range(W):
        if lab[y][x] in keep: q[x, y] = (0, 0, 0, 255)
        elif not outside[y][x] and not ink[y][x]: q[x, y] = (255, 255, 255, 255)
res = res.crop(res.getbbox())
h = round(res.height * width / res.width)
res.resize((width, h), Image.BOX).save(out)
res.save(out[:-4] + '_full.png')
print('kept strokes', len(keep), 'of', len(comps), '->', width, 'x', h)
