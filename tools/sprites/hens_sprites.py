#!/usr/bin/env python3
"""Isometric animals for Hens (hen / fox / chick) -> src/games/hens/hens_<animal>_<direction>.h
Source = Pixellab character files (zip /mcp/characters/<id>/download unpacked into <source>/Idle/animations/<anim>/<direction>/frame_NNN.png).
usage: hens_sprites.py <source_hen> <source_fox> <source_chick> <source_fox2> <source_hen2>
Each item = (animal, direction, source, animation, first frame, last frame); directions: se, ne, s, n (left = mirrored).
Creates assets/animations/hens_<animal>_<direction>/frames_raw/w0..w7.png, a preview and a sheet, src/games/hens/hens_<animal>_<direction>.h (PREFIX HENS<ANIMAL><DIRECTION>) and prints cx."""
import os, re, shutil, subprocess, sys
from PIL import Image

P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
src_hen, src_fox, src_chick, src_fox2, src_hen2 = sys.argv[1:6]
SRC = {"hen": src_hen, "fox": src_fox, "chick": src_chick, "fox2": src_fox2, "hen2": src_hen2}
# (animal, direction, source, animation, from, to, name)
ITEMS = [
 ("hen", "se", "hen", "walk_pmm", 2, 6, "walk"), ("hen", "ne", "hen", "walk_v3", 2, 6, "walk"),
 ("hen", "s", "hen", "walk_v3", 2, 5, "walk"), ("hen", "n", "hen", "walk_v3", 2, 5, "walk"),
 ("hen", "se", "hen2", "peck_pmm", 0, 7, "peck"),
 ("fox", "se", "fox", "walk_v3", 1, 6, "walk"), ("fox", "ne", "fox", "walk_pmm", 0, 6, "walk"),
 ("fox", "s", "fox", "walk_pmm", 2, 5, "walk"), ("fox", "n", "fox2", "walk_N_tail_pmm", 0, 7, "walk"),
 ("chick", "se", "chick", "walk_pmm", 0, 3, "walk"), ("chick", "ne", "chick", "walk_v3", 0, 3, "walk"),
 ("chick", "s", "chick", "walk_pmm", 3, 6, "walk"), ("chick", "n", "chick", "walk_pmm", 0, 3, "walk"),
]
DIRS = {"se": "south-east", "ne": "north-east", "s": "south", "n": "north"}
for animal, d, srck, anim, a, b, name in ITEMS:
    folder = f"{SRC[srck]}/Idle/animations/{anim}/{DIRS[d]}"
    stem = f"hens_{animal}_{d}" + ("" if name == "walk" else f"_{name}")
    asset = f"{P}/assets/animations/{stem}"
    raw = f"{asset}/frames_raw"
    os.makedirs(raw, exist_ok=True)
    files = sorted(os.listdir(folder))
    for i, f in enumerate(files): shutil.copy(f"{folder}/{f}", f"{raw}/w{i}.png")
    pre = "HENS" + animal.upper() + d.upper() + ("" if name == "walk" else name.upper())
    hdr = f"{P}/src/games/hens/{stem}.h"
    opt = ["--scale", "0.5", "--thr", "100"] if animal == "chick" else []   # the chick was made from a 2x enlarged original (v3 wants at least 32 px)
    subprocess.run([sys.executable, f"{P}/tools/sprites/pixellab_to_xbm.py", *opt, raw, pre, hdr, f"{a}-{b}", "110"], check=True, stdout=subprocess.DEVNULL)
    for suf, dst in (("", "preview_1bit.gif"), ("_sheet", "sheet_1bit.png")):
        shutil.move(hdr[:-2] + suf + (".gif" if not suf else ".png"), f"{asset}/{dst}")
    t = open(hdr).read()
    W = int(re.search(rf"{pre}_W = (\d+)", t).group(1)); H = int(re.search(rf"{pre}_H = (\d+)", t).group(1)); N = int(re.search(rf"{pre}_FRAMES = (\d+)", t).group(1))
    by = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{2})", t[t.index("{", t.index("_bits[]")):]))
    rb = (W + 7) // 8; cs = []
    for f in range(N):
        xs = [x for y in range(H) for x in range(W) if (by[f * rb * H + y * rb + (x >> 3)] >> (x & 7)) & 1]
        cs.append((min(xs) + max(xs)) / 2)
    print(f"{pre}: {W}x{H}, {N} fr., cx {round(sum(cs) / len(cs))}")
