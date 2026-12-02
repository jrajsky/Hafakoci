#!/usr/bin/env python3
"""Fly: the dog follows the fly with its head also while walking. Composes
  - src/sprites/dog/dog_look.h  (DOGLOOK)  = standing, head from steeply down to steeply up (LOOKS poses)
  - src/sprites/dog/dog_walklook.h (DOGWALKLOOK) = walking (7 frames of dog_walk) with the head in each of the LOOKS poses,
    frame = look * 7 + step
Sources: dog_flydown.h (fly_look_down_pix: the head bows, the body stands) and dog_flylook.h (head up).
All frames are aligned to frame 0 of dog_flylook (body under the neck). Head = the area where any look differs
from the level look, plus the head of the level look (rows above the neck); in walking this area is taken from the look and the rest from the walk.
usage: python3 tools/sprites/walk_look.py [preview.png]"""
import sys
sys.path.insert(0, 'tools/sprites')
from hdr_io import load, save
from PIL import Image

DOWN = [8, 6, 4, 2]            # frames of dog_flydown from steepest down (0 = level, that is flylook 0)
UP = [1, 2, 3, 4, 5]           # frames of dog_flylook upward
PAD_T, PAD_L, PAD_R = 4, 4, 2  # extra canvas margin (head up / forward)
NECK = 16                      # rows from the top of the head (level look) = head

def bbox(f):
    ys = [y for y, r in enumerate(f) if any(r)]; xs = [x for r in f for x, v in enumerate(r) if v]
    return min(xs), min(ys), max(xs), max(ys)

def shifted(f, dx, dy, W, H):
    out = [[0] * W for _ in range(H)]
    for y, r in enumerate(f):
        for x, v in enumerate(r):
            if v and 0 <= x + dx < W and 0 <= y + dy < H: out[y + dy][x + dx] = 1
    return out

def overlap(a, b, rows):
    return sum(1 for y in rows for x in range(len(a[0])) if a[y][x] and b[y][x]) / max(1, sum(1 for y in rows for x in range(len(a[0])) if a[y][x] or b[y][x]))

def best_shift(ref, f, rows, W, H, rng=6):
    best = None
    for dy in range(-rng, rng + 1):
        for dx in range(-rng, rng + 1):
            s = overlap(ref, shifted(f, dx, dy, W, H), rows)
            if best is None or s > best[0]: best = (s, dx, dy)
    return best[1], best[2]

def main():
    _, lw, lh, look, _ = load('dog_flylook')
    _, dw, dh, down, _ = load('dog_flydown')
    _, ww, wh, walk, _ = load('dog_walk')
    W, H = max(lw, ww) + PAD_L + PAD_R, max(lh, wh) + PAD_T
    ref = shifted(look[0], PAD_L, H - lh, W, H)                       # level look, bottom = bottom of the canvas
    _, top, _, _ = bbox(ref)
    body = range(top + NECK + 4, H)                                   # body under the neck: used for alignment
    poses = []
    for i in DOWN:
        f = shifted(down[i], PAD_L, H - dh, W, H)
        dx, dy = best_shift(ref, f, body, W, H)
        poses.append(shifted(down[i], PAD_L + dx, H - dh + dy, W, H))
    poses.append(ref)
    for i in UP: poses.append(shifted(look[i], PAD_L, H - lh, W, H))
    # head area: where the looks differ from the level look (+1 px), plus the head of the level look
    zone = [[0] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            if y < top + NECK and ref[y][x]: zone[y][x] = 1
            if any(p[y][x] != ref[y][x] for p in poses): zone[y][x] = 1
    for _ in range(1):
        zone = [[1 if any(0 <= y + a < H and 0 <= x + b < W and zone[y + a][x + b] for a in (-1, 0, 1) for b in (-1, 0, 1)) else 0
                 for x in range(W)] for y in range(H)]
    for y in range(H):                                                # nothing below the neck-chest (the shoulders in walking)
        if y > top + NECK + 8: zone[y] = [0] * W
    frames = []
    for k, p in enumerate(poses):
        for i, wf in enumerate(walk):
            w0 = shifted(wf, PAD_L, H - wh, W, H)
            dx, dy = best_shift(ref, w0, range(top, top + NECK), W, H, 3)   # walk head onto the head of the level look
            w = shifted(wf, PAD_L + dx, H - wh + dy, W, H)
            out = [[(p[y][x] if zone[y][x] else w[y][x]) for x in range(W)] for y in range(H)]   # in the head-aligned space
            frames.append(shifted(out, -dx, -dy, W, H))               # back: the legs of the walk in their own place
    cx_look = 14 + PAD_L
    cx_walk = 12 + PAD_L
    save('dog_look', 'DOGLOOK', poses, f'standing and following the fly: {len(poses)} head poses (0 = steeply down, {len(DOWN)} = level, {len(poses) - 1} = steeply up); tools/sprites/walk_look.py, cx {cx_look}')
    save('dog_walklook', 'DOGWALKLOOK', frames, f'walking with the head following the fly: frame = head pose * {len(walk)} + step (poses as DOGLOOK); tools/sprites/walk_look.py, cx {cx_walk}')
    print('W H', W, H, 'poses', len(poses), 'frames', len(frames), 'cx look', cx_look, 'cx walk', cx_walk)
    if len(sys.argv) > 1:
        sc = 4
        cols = len(walk) + 2
        im = Image.new('L', (cols * (W + 2) * sc, len(poses) * (H + 2) * sc), 70)
        for k, p in enumerate(poses):
            row = [p, None] + frames[k * len(walk):(k + 1) * len(walk)]
            for c, f in enumerate(row):
                if f is None: continue
                for y in range(H):
                    for x in range(W):
                        v = 255 if f[y][x] else 0
                        im.paste(v, ((c * (W + 2) + x) * sc, (k * (H + 2) + y) * sc, (c * (W + 2) + x + 1) * sc, (k * (H + 2) + y + 1) * sc))
        im.save(sys.argv[1])

if __name__ == '__main__':
    main()
