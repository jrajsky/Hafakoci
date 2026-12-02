#!/usr/bin/env python3
"""Appends to an XBM header (from pixellab_to_xbm.py) the array PREFIX_pad[]: the number of empty rows under the lowest lit pixel of each frame.
The game uses it to keep the dog's feet on the ground even when the sprite "drifts" between frames (the whole clip shares one canvas, but the feet drift).
usage: xbm_pads.py <header.h>   (edits the file in place, running it again replaces the array)"""
import re
import sys
fn = sys.argv[1]
s = open(fn).read()
s = re.sub(r"\nconst uint8_t \w+_pad\[\].*?;\n", "\n", s, flags=re.S)
pre = re.search(r"constexpr int (\w+)_W = (\d+);", s).group(1)
W = int(re.search(r"_W = (\d+)", s).group(1)); H = int(re.search(r"_H = (\d+)", s).group(1)); N = int(re.search(r"_FRAMES = (\d+)", s).group(1))
body = s[s.index("_bits[]"):]
b = [int(v, 16) for v in re.findall(r"0x([0-9a-f]{2})", body)]
rb = (W + 7) // 8
pads = []
for f in range(N):
    low = -1
    for y in range(H):
        if any(b[f * H * rb + y * rb + i] for i in range(rb)):
            low = y
    pads.append(H - 1 - low)
s = s.rstrip("\n") + "\nconst uint8_t %s_pad[] PROGMEM = {%s};   // empty rows under the lowest pixel of the frame\n" % (pre, ", ".join(map(str, pads)))
open(fn, "w").write(s)
print(pre, pads)
