#!/usr/bin/env python3
"""Display preview of Hafakoci over the serial line (without a photo): sends commands, collects the "FB <hex>" frames and saves them to a PNG.

  tools/board/screen.py -o /tmp/a.png -t 8 -c "S5" -c "D4"        # start scene 5, send a frame every 4th step, 8 s
  tools/board/screen.py -o /tmp/a.png -c "P"                      # one frame now

Commands: see debugCommand() in src/main.cpp. The frames go into one grid (contact sheet). Needs pyserial and Pillow
Run via ~/.platformio/penv/bin/python (it has pyserial); the PNG is written without Pillow."""
import argparse, struct, sys, time, zlib
import serial

def decode(hexs):
    """-> 128x128 array of 0/1 (rows)"""
    b = bytes.fromhex(hexs)
    img = [[0] * 128 for _ in range(128)]
    for page in range(16):
        for x in range(128):
            v = b[page * 128 + x]
            for bit in range(8):
                if v >> bit & 1:
                    img[page * 8 + bit][x] = 1
    return img

def write_png(path, w, h, rows):
    raw = b"".join(b"\x00" + bytes(r) for r in rows)
    def chunk(t, d):
        c = struct.pack(">I", len(d)) + t + d
        return c + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    open(path, "wb").write(png)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-p", "--port", default="/dev/ttyACM0")
    ap.add_argument("-o", "--out", default="/tmp/hafakoci.png")
    ap.add_argument("-c", "--cmd", action="append", default=[])
    ap.add_argument("-t", "--time", type=float, default=3.0, help="how long to collect after the last command")
    ap.add_argument("--cols", type=int, default=6)
    ap.add_argument("--scale", type=int, default=2)
    ap.add_argument("--max", type=int, default=60, help="most frames in the sheet")
    ap.add_argument("--delay", type=float, default=0.3, help="pause between commands")
    a = ap.parse_args()
    s = serial.Serial(a.port, 115200, timeout=0.05)
    frames, log = [], []
    def pump(sec):
        end = time.time() + sec
        buf = b""
        while time.time() < end:
            buf += s.read(4096)
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                line = line.decode("utf8", "replace").strip()
                if line.startswith("FB ") and len(line) == 3 + 4096:
                    frames.append(decode(line[3:]))
                elif line:
                    log.append(line)
    pump(0.3)
    for c in a.cmd:
        if c.startswith('wait:'):
            pump(float(c[5:])); continue
        s.write((c + "\n").encode())
        pump(a.delay)
    pump(a.time)
    s.write(b"D0\n")
    s.close()
    for l in log[-12:]:
        print("log:", l[:160])
    print(len(frames), "frames")
    if not frames:
        return 1
    if len(frames) > a.max:
        step = len(frames) / a.max
        frames = [frames[int(i * step)] for i in range(a.max)]
    cols = min(a.cols, len(frames)); rows = (len(frames) + cols - 1) // cols
    sc, W = a.scale, 128 * a.scale
    GAP = 4
    BG, ON, OFF = (40, 40, 90), (255, 255, 255), (0, 0, 0)
    SW, SH = cols * (W + GAP), rows * (W + GAP)
    out = [[BG] * SW for _ in range(SH)]
    for i, f in enumerate(frames):
        ox, oy = (i % cols) * (W + GAP), (i // cols) * (W + GAP)
        for y in range(128):
            for x in range(128):
                c = ON if f[y][x] else OFF
                for dy in range(sc):
                    row = out[oy + y * sc + dy]
                    for dx in range(sc):
                        row[ox + x * sc + dx] = c
    write_png(a.out, SW, SH, [[v for px in r for v in px] for r in out])
    print("saved", a.out)
sys.exit(main())
