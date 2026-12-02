#!/usr/bin/env python3
"""Removes detached bits (drool, little clouds) outside the body from a header: components lying entirely left of the body or above it.
usage: strip_specks.py <header_name_without_.h> <frames: a-b|i,j> [--dots] [--all]  (--all: every detached bit, not only left of / above the body; --dots: instead of erasing keep every 3rd pixel as a dot)
Writes directly to the existing src/**/<name>.h (hdr_io.save); run after pixellab_to_xbm.py.
"""
import sys
sys.path.insert(0, 'tools/sprites')
from hdr_io import load, save

def comps(f):
    h = len(f); w = len(f[0]); seen = set(); out = []
    for y in range(h):
        for x in range(w):
            if f[y][x] and (x, y) not in seen:
                st = [(x, y)]; seen.add((x, y)); c = []
                while st:
                    a, b = st.pop(); c.append((a, b))
                    for dx in (-1, 0, 1):
                        for dy in (-1, 0, 1):
                            p = (a + dx, b + dy)
                            if 0 <= p[0] < w and 0 <= p[1] < h and f[p[1]][p[0]] and p not in seen:
                                seen.add(p); st.append(p)
                out.append(c)
    return sorted(out, key=len, reverse=True)

def frames(sel):
    out = []
    for part in sel.split(','):
        a, _, b = part.partition('-')
        out += list(range(int(a), int(b or a) + 1))
    return out

name, sel = sys.argv[1], sys.argv[2]
dots = '--dots' in sys.argv
all_ = '--all' in sys.argv
pre, w, h, fr, t = load(name)
for i in frames(sel):
    cs = comps(fr[i]); body = cs[0]
    bx = min(x for x, _ in body); by = min(y for _, y in body)
    for c in cs[1:]:
        if all_ or max(x for x, _ in c) < bx or max(y for _, y in c) < by:
            for k, (x, y) in enumerate(sorted(c)):
                fr[i][y][x] = 1 if dots and k % 4 == 0 else 0
save(name, pre, fr, f'specks stripped ({sel}) by tools/sprites/strip_specks.py')
