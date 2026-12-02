#!/usr/bin/env python3
"""Dimensioned drawings of the Hafakoci enclosure v3 (enclosure/img/*.svg).

All numbers are copied from hafakoci_case.scad; update both together.
Usage: python3 enclosure/drawings.py   (writes enclosure/img/dimensions.svg and button_board.svg)
"""
import math, os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "img")

# ---- values from hafakoci_case.scad (outer coordinates, mm) ----
W, H, D = 60.0, 95.0, 26.5          # outer size
R_PLAN = 8.0                        # corner radius in plan
WALL, LID_T = 2.0, 2.0
SEAM_Z = LID_T                      # front part / lid seam above the lid's outer face
WIN_IN = 28.855 + 0.6               # window at the inner face of the front
WIN_OUT = WIN_IN + 2 * WALL         # window at the outer face (45 deg chamfer)
WIN_CY = 68.32                      # window centre from the bottom edge
CAP_HOLE = 12.2
P = 2.54
BTN = [(-6 * P, 16.5), (0.0, 16.5 + 3 * P), (6 * P, 16.5 + 6 * P)]
USB_X, USB_Z, USB_W, USB_H = -12.75, 8.7, 11.0, 4.2   # z from the lid's outer face
SW_X, SW_Z, SW_SLOT_W, SW_SLOT_H, SW_HOLES = 11.5, 8.0, 7.0, 3.8, 15.0
HOLE_M2, HEAD_M2 = 2.4, 4.4
SIDE_SCR_Y, SIDE_SCR_Z = 12.0, 5.0
TOP_SCR_X, TOP_SCR_Y = 24.0, 89.0
BUZ_X, BUZ_Y, BUZ_R = 16.5, 24.5, 3.2

S = 4.0          # px per mm
FONT = "font-family='DejaVu Sans, Arial, sans-serif'"
INK, DIM, THIN = "#111", "#c0392b", "#888"


class Svg:
    def __init__(self, w, h):
        self.w, self.h, self.items = w, h, []

    def add(self, s):
        self.items.append(s)

    def line(self, x1, y1, x2, y2, col=INK, w=1.4, dash=None):
        d = f" stroke-dasharray='{dash}'" if dash else ""
        self.add(f"<line x1='{x1:.1f}' y1='{y1:.1f}' x2='{x2:.1f}' y2='{y2:.1f}' stroke='{col}' stroke-width='{w}'{d}/>")

    def rect(self, x, y, w, h, rx=0, col=INK, wd=1.4, dash=None, fill="none"):
        d = f" stroke-dasharray='{dash}'" if dash else ""
        self.add(f"<rect x='{x:.1f}' y='{y:.1f}' width='{w:.1f}' height='{h:.1f}' rx='{rx:.1f}' fill='{fill}' stroke='{col}' stroke-width='{wd}'{d}/>")

    def circle(self, x, y, r, col=INK, wd=1.4, dash=None):
        d = f" stroke-dasharray='{dash}'" if dash else ""
        self.add(f"<circle cx='{x:.1f}' cy='{y:.1f}' r='{r:.1f}' fill='none' stroke='{col}' stroke-width='{wd}'{d}/>")

    def text(self, x, y, t, size=12, col=INK, anchor="middle", bold=False, rot=0):
        b = " font-weight='bold'" if bold else ""
        r = f" transform='rotate({rot} {x:.1f} {y:.1f})'" if rot else ""
        self.add(f"<text x='{x:.1f}' y='{y:.1f}' font-size='{size}' {FONT} fill='{col}' text-anchor='{anchor}'{b}{r}>{t}</text>")

    def arrow(self, x, y, ang):
        a, l, w = math.radians(ang), 7, 2.6
        p = [(x, y), (x - l * math.cos(a) + w * math.sin(a), y - l * math.sin(a) - w * math.cos(a)),
             (x - l * math.cos(a) - w * math.sin(a), y - l * math.sin(a) + w * math.cos(a))]
        self.add("<polygon points='" + " ".join(f"{px:.1f},{py:.1f}" for px, py in p) + f"' fill='{DIM}'/>")

    def hdim(self, x1, x2, y, label, ext_from=None):
        """Horizontal dimension at height y; extension lines from ext_from (y) if given."""
        if ext_from is not None:
            for x in (x1, x2):
                self.line(x, ext_from, x, y + (4 if y > ext_from else -4), DIM, 0.8)
        self.line(x1, y, x2, y, DIM, 0.9)
        self.arrow(x1, y, 180)
        self.arrow(x2, y, 0)
        self.text((x1 + x2) / 2, y - 4, label, 11, DIM)

    def vdim(self, y1, y2, x, label, ext_from=None):
        if ext_from is not None:
            for y in (y1, y2):
                self.line(ext_from, y, x + (4 if x > ext_from else -4), y, DIM, 0.8)
        self.line(x, y1, x, y2, DIM, 0.9)
        self.arrow(x, y1, -90)
        self.arrow(x, y2, 90)
        self.text(x - 5, (y1 + y2) / 2, label, 11, DIM, rot=-90)

    def save(self, path):
        with open(path, "w") as f:
            f.write(f"<svg xmlns='http://www.w3.org/2000/svg' width='{self.w}' height='{self.h}' viewBox='0 0 {self.w} {self.h}'>\n")
            f.write(f"<rect width='{self.w}' height='{self.h}' fill='white'/>\n")
            f.write("\n".join(self.items))
            f.write("\n</svg>\n")


def dimensions():
    svg = Svg(1240, 560)
    svg.text(16, 26, "Hafakoci enclosure v3 - outer dimensions (mm)", 16, anchor="start", bold=True)

    # ---- front view: origin = bottom-left corner of the outline ----
    ox, oy = 90, 500
    X = lambda x: ox + (x + W / 2) * S
    Y = lambda y: oy - y * S
    svg.text(X(0), 56, "Front", 13, bold=True)
    svg.rect(X(-W / 2), Y(H), W * S, H * S, R_PLAN * S)
    svg.rect(X(-WIN_OUT / 2), Y(WIN_CY + WIN_OUT / 2), WIN_OUT * S, WIN_OUT * S)
    svg.rect(X(-WIN_IN / 2), Y(WIN_CY + WIN_IN / 2), WIN_IN * S, WIN_IN * S, col=THIN, wd=1, dash="4 3")
    for bx, by in BTN:
        svg.circle(X(bx), Y(by), CAP_HOLE / 2 * S)
        svg.line(X(bx) - 5, Y(by), X(bx) + 5, Y(by), THIN, 0.8)
        svg.line(X(bx), Y(by) - 5, X(bx), Y(by) + 5, THIN, 0.8)
    svg.hdim(X(-W / 2), X(W / 2), Y(H) - 16, f"{W:g}", ext_from=Y(H))
    svg.vdim(Y(0), Y(H), X(-W / 2) - 24, f"{H:g}", ext_from=X(-W / 2))
    svg.vdim(Y(0), Y(WIN_CY), X(W / 2) + 18, f"{WIN_CY:.1f}", ext_from=X(WIN_OUT / 2))
    svg.text(X(0), Y(WIN_CY) - 4, f"window {WIN_IN:.1f} (inner)", 10, THIN)
    svg.text(X(0), Y(WIN_CY) + 10, f"{WIN_OUT:.1f} (outer)", 10, THIN)
    for i, (bx, by) in enumerate(BTN):
        svg.text(X(bx), Y(by) + CAP_HOLE / 2 * S + 14, f"{i + 1}", 12, bold=True)
    svg.vdim(Y(0), Y(BTN[0][1]), X(W / 2) + 40, f"{BTN[0][1]:g}", ext_from=X(BTN[2][0]) + CAP_HOLE * 2)
    svg.text(X(0), Y(0) + 22, f"buttons: holes {CAP_HOLE:g}, pitch {6 * P:.2f} x {3 * P:.2f}", 11, DIM)
    svg.text(X(0), Y(0) + 38, "(6 x 3 holes of the 2.54 mm grid)", 11, DIM)

    # ---- bottom wall, x as in the front view, front face at the top ----
    bx0, by0 = 470, 180                     # top-left = front face, left edge
    BX = lambda x: bx0 + (x + W / 2) * S
    BZ = lambda z: by0 + (D - z) * S        # z from the lid's outer face
    svg.text(BX(0), 56, "Bottom wall", 13, bold=True)
    svg.text(BX(0), 72, "(seen from below, front face up)", 10, THIN)
    svg.rect(BX(-W / 2), BZ(D), W * S, D * S, 3 * S)
    svg.line(BX(-W / 2), BZ(SEAM_Z), BX(W / 2), BZ(SEAM_Z), THIN, 1, "5 3")
    svg.text(BX(W / 2) - 6, BZ(SEAM_Z) - 4, "lid seam", 9, THIN, anchor="end")
    svg.rect(BX(USB_X - USB_W / 2), BZ(USB_Z + USB_H / 2), USB_W * S, USB_H * S, USB_H / 2 * S)
    svg.text(BX(USB_X), BZ(USB_Z) + USB_H * S + 4, "USB-C", 10)
    svg.rect(BX(SW_X - SW_SLOT_W / 2), BZ(SW_Z + SW_SLOT_H / 2), SW_SLOT_W * S, SW_SLOT_H * S)
    for sx in (-1, 1):
        svg.circle(BX(SW_X + sx * SW_HOLES / 2), BZ(SW_Z), HOLE_M2 / 2 * S)
    svg.text(BX(SW_X), BZ(SW_Z) + SW_SLOT_H * S + 4, "switch", 10)
    svg.hdim(BX(-W / 2), BX(USB_X), BZ(D) - 14, f"{USB_X + W / 2:.2f}", ext_from=BZ(D))
    svg.hdim(BX(-W / 2), BX(SW_X), BZ(D) - 34, f"{SW_X + W / 2:.1f}", ext_from=BZ(D))
    svg.vdim(BZ(0), BZ(USB_Z), BX(-W / 2) - 16, f"{USB_Z:g}", ext_from=BX(-W / 2))
    svg.vdim(BZ(0), BZ(D), BX(-W / 2) - 36, f"{D:g}", ext_from=BX(-W / 2))
    svg.vdim(BZ(0), BZ(SW_Z), BX(W / 2) + 18, f"{SW_Z:g}", ext_from=BX(W / 2))
    svg.text(BX(0), BZ(0) + 26, f"USB slot {USB_W:g} x {USB_H:g}, outer pocket 13.8 x 7.4 x 1.2", 10, DIM)
    svg.text(BX(0), BZ(0) + 42, f"switch slot {SW_SLOT_W:g} x {SW_SLOT_H:g}, holes {HOLE_M2:g} at {SW_HOLES:g}", 10, DIM)

    # ---- side (both sides are the same) ----
    sx0, sy0 = 770, 470
    SZ = lambda z: sx0 + (D - z) * S         # front face on the left
    SY = lambda y: sy0 - y * S
    svg.text(SZ(D / 2), SY(48) - 30, "Side", 13, bold=True)
    svg.rect(SZ(D), SY(48), D * S, 48 * S, 3 * S, col=INK)
    svg.line(SZ(D) - 2, SY(48) - 2, SZ(0) + 2, SY(48) - 2, "white", 4)
    svg.line(SZ(SEAM_Z), SY(48), SZ(SEAM_Z), SY(0), THIN, 1, "5 3")
    svg.circle(SZ(SIDE_SCR_Z), SY(SIDE_SCR_Y), HOLE_M2 / 2 * S)
    svg.circle(SZ(SIDE_SCR_Z), SY(SIDE_SCR_Y), HEAD_M2 / 2 * S, THIN, 1)
    svg.text(SZ(D / 2), SY(48) - 6, "(lower half)", 10, THIN)
    svg.vdim(SY(0), SY(SIDE_SCR_Y), SZ(D) - 16, f"{SIDE_SCR_Y:g}", ext_from=SZ(D))
    svg.hdim(SZ(SIDE_SCR_Z), SZ(0), SY(0) + 18, f"{SIDE_SCR_Z:g}", ext_from=SY(0))
    svg.text(SZ(D / 2), SY(0) + 40, f"M2: {HOLE_M2:g} / {HEAD_M2:g} x 1 deep", 10, DIM)
    svg.text(SZ(D / 2), SY(0) + 54, "same on both sides", 10, THIN)

    # ---- lid, seen from the back (mirrored) ----
    lx0, ly0 = 960, 500
    LX = lambda x: lx0 + (-x + W / 2) * S    # mirrored: seen from the back
    LY = lambda y: ly0 - y * S
    svg.text(LX(0), 56, "Lid", 13, bold=True)
    svg.text(LX(0), 72, "(seen from the back)", 10, THIN)
    svg.rect(LX(W / 2), LY(H), W * S, H * S, R_PLAN * S)
    for sx in (-1, 1):
        svg.circle(LX(sx * TOP_SCR_X), LY(TOP_SCR_Y), HOLE_M2 / 2 * S)
        svg.circle(LX(sx * TOP_SCR_X), LY(TOP_SCR_Y), HEAD_M2 / 2 * S, THIN, 1)
    for a in range(0, 360, 60):
        svg.circle(LX(BUZ_X + BUZ_R * math.cos(math.radians(a))), LY(BUZ_Y + BUZ_R * math.sin(math.radians(a))), 0.8 * S, wd=1)
    svg.circle(LX(BUZ_X), LY(BUZ_Y), 0.8 * S, wd=1)
    svg.text(LX(BUZ_X), LY(BUZ_Y) + 30, "buzzer holes", 10)
    svg.hdim(LX(TOP_SCR_X), LX(-TOP_SCR_X), LY(H) - 16, f"{2 * TOP_SCR_X:g}", ext_from=LY(TOP_SCR_Y))
    svg.vdim(LY(TOP_SCR_Y), LY(H), LX(-W / 2) + 20, f"{H - TOP_SCR_Y:g}", ext_from=LX(-TOP_SCR_X))
    svg.vdim(LY(0), LY(BUZ_Y), LX(-W / 2) + 20, f"{BUZ_Y:g}", ext_from=LX(BUZ_X))
    svg.hdim(LX(BUZ_X), LX(-W / 2), LY(BUZ_Y) - 30, f"{W / 2 - BUZ_X:g}", ext_from=LY(BUZ_Y))
    svg.text(LX(0), LY(TOP_SCR_Y) + 30, f"M2: {HOLE_M2:g} / {HEAD_M2:g} x 1.2 deep", 10, DIM)
    svg.text(LX(0), LY(0) + 22, "7 holes 1.6 on r 3.2", 10, DIM)
    svg.save(os.path.join(OUT, "dimensions.svg"))


def button_board():
    """Drilling map of the button perfboard, seen from the button side, 1 unit = one 2.54 mm grid step."""
    g = 22                                   # px per grid step
    cols, rows = range(-9, 10), range(-9, 7)
    ox, oy = 330, 70 + 6.5 * g               # grid origin = centre of button 2
    X = lambda k: ox + k * g
    Y = lambda m: oy - m * g
    svg = Svg(660, 520)
    svg.text(16, 26, "Button board - drilling map (button side, 2.54 mm grid)", 16, anchor="start", bold=True)
    # max outline of the board: x +-23, y from -21.62 to +15.17 mm around button 2
    svg.rect(X(-23 / P), Y(15.17 / P), 46 / P * g, (15.17 + 21.62) / P * g, 4, THIN, 1.2, "5 3")
    for k in cols:
        for i in rows:
            m = i + 0.5
            if -21.62 / P < m < 15.17 / P and abs(k) <= 23 / P:
                svg.add(f"<circle cx='{X(k):.1f}' cy='{Y(m):.1f}' r='2' fill='#bbb'/>")
    for n, (bk, bm) in enumerate([(-6, -3), (0, 0), (6, 3)], 1):
        svg.rect(X(bk) - 12 / P * g / 2, Y(bm) - 12 / P * g / 2, 12 / P * g, 12 / P * g, 3, INK, 1.2, fill="#eee")
        svg.text(X(bk), Y(bm) + 6, f"{n}", 16, bold=True)
        for dk in (-1, 1):
            for dm in (-2.5, 2.5):
                svg.add(f"<circle cx='{X(bk + dk):.1f}' cy='{Y(bm + dm):.1f}' r='5' fill='#f0a030' stroke='#111' stroke-width='0.8'/>")
    for k, m in [(-8, -7.5), (8, -7.5), (8, -1.5), (-8, 3.5)]:
        svg.circle(X(k), Y(m), 8, INK, 2.2)
        svg.add(f"<circle cx='{X(k):.1f}' cy='{Y(m):.1f}' r='2.5' fill='{INK}'/>")
    ly = 470
    svg.add(f"<circle cx='40' cy='{ly}' r='5' fill='#f0a030' stroke='#111' stroke-width='0.8'/>")
    svg.text(52, ly + 4, "switch leads (12.7 pitch vertical)", 11, anchor="start")
    svg.circle(300, ly, 8, INK, 2.2)
    svg.text(314, ly + 4, "drill out to 2.2 (M2 post)", 11, anchor="start")
    svg.line(480, ly, 504, ly, THIN, 1.2, "5 3")
    svg.text(510, ly + 4, "max. board outline", 11, anchor="start")
    svg.text(40, ly + 26, "Post holes: 1 column outside the leads of buttons 1 / 3; bottom pair 2 rows below the lower leads", 10, THIN, anchor="start")
    svg.text(40, ly + 40, "of button 1, right one 2 rows below the lower leads of button 3, top left 1 row above button 2.", 10, THIN, anchor="start")
    svg.save(os.path.join(OUT, "button_board.svg"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    dimensions()
    button_board()
