// Letters (Pismenka) - game world (see road3d.h). Ground and road are real 3D (a path with heading and height, polygons projected by the camera), scenery, letters,
// walls and gates are 2D sprites (road_sprites.h), cottages and the mill are 3D models. Units: road 2x1020, segment 200.
#include "games/letters/road3d.h"
#include "games/letters/road_sprites.h"
#include <math.h>
#include <string.h>
#include <initializer_list>

using namespace r3d;

namespace {

constexpr int ROAD_SCR = 128;
constexpr int SEG = R3_SEG;
constexpr int ROAD_W = R3_ROAD_HALF;
constexpr int KERB = 128;                      // strip (rumble) beyond the road edge
constexpr int GR_W = 12000;                    // ground on the sides reaches this far from the centre
constexpr int CAM_H = 1000;                    // camera height above the road
constexpr int CAM_BACK = 692;                  // the dog (sprite, bottom screen edge = row 124) is this far in front of the camera
constexpr int FOCAL = 54, HZ = 46;             // focal length (px) and horizon row - as in 2D
constexpr int DRAW_N = 80;                     // how many segments in front of the camera are drawn
constexpr int FAR_PAIR = 30;                   // farther than this many segments the ground is drawn two at a time
constexpr int MAX_SEGS = 1100;
constexpr int TURN_K = 2;                      // curvature (Q4) -> heading change per segment (Ang units)
constexpr int LETTER_WORLD_H = 520;            // letters hover above the road
constexpr int LETTER_HOVER = 120;
constexpr int WALL_WORLD_H = 300;              // wall height; the dog jumps over it with a vertical jump
constexpr int LETTER_FIRST = 36;
constexpr int SPAWN_AHEAD = 76;
constexpr int HIT_DIST = ROAD_W * 38 / 100;    // max. deviation of the player from the lane centre for collecting
char WORD[R3_WORD_LEN + 1] = "PEJSEK";
uint8_t WORD_GLYPH[R3_WORD_LEN] = {0, 1, 2, 3, 1, 4};   // P E J S E K -> index in ROAD_LETTER_CHARS
int g_wordLen = 6;
constexpr int BONE_GLYPH = ROAD_LETTER_COUNT - 1;   // the last "letter" is the bone to collect
constexpr int BONE_WORLD_H = 230, BONE_HOVER = 90;

// --- track -------------------------------------------------------------------------------------------------

struct Seg {
  int16_t curve;     // curvature, Q4 (positive = right turn)
  int16_t y;         // height (cm) at the start of the segment
  uint8_t kind[4];   // slots: 0 left near, 1 left far, 2 right near, 3 right far
  uint8_t off[4];    // distance from the centre in 1/16 of the road half-width
  uint8_t letter;    // logic: 0 nothing; (word slot + 1) | (right lane ? 0x80 : 0), assigned only just before arrival (r3Spawn)
  uint8_t vis;       // drawn letter (stays even when the player missed it; disappears when collected)
  uint8_t row;       // 0 no row, 1 letter in the left lane, 2 in the right lane
  uint8_t obst;      // 0 nothing, 1 wall across the whole road, 2 short wall in the left lane, 3 in the right lane
  uint8_t fence;     // bit 0 = fence on the left, bit 1 = fence on the right (3D lines along the road)
  uint8_t bone;      // bone to collect: 0 nothing, 1 in the left lane, 2 in the right lane (bit 7 = collected = not drawn, bit 6 = missed = still drawn)
  uint8_t sinkK;     // finish straight: 0 normal; k+1 = the wall / letter / bone sinks into the road (k = segments ahead of the dog at the start = delay), no logic any more
};

Seg g_seg[MAX_SEGS];
int g_n = 0;
int32_t g_lastY = 0;
uint32_t g_rng = 12345;
uint32_t g_seed = 1;
int g_last = 0;
uint32_t g_sinkMs = 0;                         // start of the sinking wave (r3ClearAhead)
constexpr int SINK_DELAY_MS = 8;               // the wave starts at the dog and moves forward this many ms per segment
constexpr int SINK_MS = 160, SINK_MS_SEG = 6;  // sinking time of one object: near ones fast (the dog is about to reach them), far ones slower

uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }

int32_t smooth(int32_t a, int32_t b, int32_t t16) {
  int32_t t2 = (int32_t)(((int64_t)t16 * t16) >> 16);
  int32_t s = (int32_t)(((int64_t)t2 * ((3 << 16) - 2 * t16)) >> 16);
  return a + (int32_t)(((int64_t)(b - a) * s) >> 16);
}
int32_t easeIn(int32_t a, int32_t b, int32_t t16) {
  int32_t t2 = (int32_t)(((int64_t)t16 * t16) >> 16);
  return a + (int32_t)(((int64_t)(b - a) * t2) >> 16);
}

void addSection(int enter, int hold, int leave, int curveQ4, int dy) {
  int total = enter + hold + leave;
  int32_t y0 = g_lastY, y1 = g_lastY + dy;
  for (int i = 0; i < total && g_n < MAX_SEGS; i++) {
    int32_t c;
    if (i < enter)              c = easeIn(0, curveQ4, (i << 16) / enter);
    else if (i < enter + hold)  c = curveQ4;
    else                        c = smooth(curveQ4, 0, ((i - enter - hold) << 16) / leave);
    Seg& s = g_seg[g_n++];
    s.curve = (int16_t)c;
    s.y = (int16_t)smooth(y0, y1, (i << 16) / total);
    for (int k = 0; k < 4; k++) s.kind[k] = s.off[k] = 0;
    s.letter = s.vis = s.row = s.obst = s.fence = s.bone = s.sinkK = 0;
  }
  g_lastY = y1;
}

struct Sec { uint8_t enter, hold, leave; int8_t curve; int16_t dy; };
const Sec TRACK[] = {
  { 0, 40, 0,   0,    0 },
  { 25, 30, 25, 30,   0 },
  { 0, 30, 0,   0,    0 },
  { 30, 0, 30,  0, 1400 },
  { 0, 20, 0,   0,    0 },
  { 40, 0, 40,  0, -1400 },
  { 20, 25, 20, -110, 0 },
  { 20, 10, 20, 70,   0 },
  { 20, 10, 20, -70,  0 },
  { 0, 30, 0,   0,    0 },
  { 20, 0, 20,  0,  800 },
  { 20, 0, 20,  0, -800 },
  { 20, 0, 20,  0,  800 },
  { 20, 0, 20,  0, -800 },
  { 30, 30, 30, -40, 700 },
  { 25, 25, 25, 60, -700 },
  { 0, 30, 0,   0,    0 },
  { 15, 25, 15, 120,  0 },
  { 0, 30, 0,   0,    0 },
};

// Scenery: the sides alternate by stretches (each side has its own script of different length, so the combinations keep changing):
// forest, fence, fence with cottages, meadow, field, mill, empty. The density is low and the layout regular (fixed rhythm, the offsets only alternate).
enum Theme : uint8_t { T_EMPTY, T_FOREST, T_FENCE, T_HOUSES, T_MEADOW, T_FIELD, T_MILL };
struct Stretch { uint8_t theme, len; };
const Stretch SCRIPT_L[] = {{T_FOREST, 56}, {T_FENCE, 18}, {T_HOUSES, 64}, {T_FENCE, 14}, {T_MEADOW, 34}, {T_EMPTY, 10}, {T_FOREST, 44}, {T_FIELD, 46}, {T_FENCE, 16}, {T_HOUSES, 48}};
const Stretch SCRIPT_R[] = {{T_HOUSES, 44}, {T_FENCE, 20}, {T_FOREST, 64}, {T_MEADOW, 30}, {T_FENCE, 22}, {T_FIELD, 50}, {T_EMPTY, 12}, {T_FOREST, 38}, {T_MILL, 46}, {T_FENCE, 18}};
constexpr int FENCE_OFF = 1377;                // fence: 1.35 x road half-width
constexpr int FENCE_H = 300;

void put(Seg& s, int slot, uint8_t kind, int off) { s.kind[slot] = kind; s.off[slot] = (uint8_t)off; }

void placeSide(int side, const Stretch* sc, int n) {
  int near = side * 2, far = side * 2 + 1;
  static const uint8_t FOREST_K[5] = {RK_CONIFER, RK_TREE, RK_CONIFER, RK_CONIFER, RK_TREE};
  static const uint8_t FOREST_OFF[4] = {32, 40, 36, 44};
  int i = 0, si = 0;
  while (i < g_n) {
    const Stretch& st = sc[si % n]; si++;
    for (int j = 0; j < st.len && i < g_n; j++, i++) {
      Seg& s = g_seg[i];
      switch (st.theme) {
        case T_FOREST:
          if (j % 4 == 2) put(s, far, FOREST_K[(j / 4) % 5], FOREST_OFF[(j / 4) % 4]);
          break;
        case T_FENCE:
          s.fence |= (uint8_t)(1 << side);
          break;
        case T_HOUSES:
          s.fence |= (uint8_t)(1 << side);
          if (j % 16 == 8) put(s, far, RK_COTTAGE, 40);
          if (j % 16 == 0) put(s, near, (j / 16) & 1 ? RK_SUNFLOWER : RK_BUSH, 27);
          if (j == st.len - 3) put(s, near, RK_WELL, 25);
          break;
        case T_MEADOW:
          if (j % 10 == 4) put(s, near, (j / 10) & 1 ? RK_SUNFLOWER : RK_BUSH, 26 + ((j / 10) % 3) * 2);
          if (j % 20 == 12) put(s, far, (j / 20) & 1 ? RK_TREE : RK_CONIFER, 42);
          break;
        case T_FIELD:
          if (j % 10 == 5) put(s, near, RK_BALE, 27 + ((j / 10) & 1) * 4);
          if (j == st.len / 2) put(s, far, RK_SCARECROW, 32);
          break;
        case T_MILL:
          if (j == st.len / 2) put(s, far, RK_WINDMILL, 54);
          if (j % 12 == 6) put(s, near, RK_BALE, 28);
          break;
        default: break;
      }
    }
  }
}

void placeScenery() {
  placeSide(0, SCRIPT_L, (int)(sizeof(SCRIPT_L) / sizeof(SCRIPT_L[0])));
  placeSide(1, SCRIPT_R, (int)(sizeof(SCRIPT_R) / sizeof(SCRIPT_R[0])));
}

void buildTrack() {
  g_n = 0; g_lastY = 0; g_rng = 12345;
  for (const Sec& s : TRACK) addSection(s.enter, s.hold, s.leave, s.curve, s.dy);       // one lap ~1000 segments (~70 s); then the track repeats
  addSection(30, 0, 30, 0, -g_lastY);
  while (g_n % 6 && g_n < MAX_SEGS) addSection(0, 1, 0, 0, 0);
  placeScenery();
}

// A row with one letter in a random lane about every 48 segments; before every 3rd row a wall in the opposite lane, between the rows a wall across the road / a short wall
void placeLetters() {
  int j = 0;
  for (int i = LETTER_FIRST + (int)(rnd() % 9); i < g_n - 70; i += 40 + (int)(rnd() % 17), j++) {
    int lane = (int)(rnd() >> 7) & 1;
    Seg& s = g_seg[i];
    s.row = (uint8_t)(1 + lane);
    if (j % 3 == 1) s.obst = (uint8_t)(lane ? 2 : 3);
    Seg& m = g_seg[i + 18 + (int)(rnd() % 13)];
    int side = ((int)(rnd() >> 11) & 1);
    switch (j % 4) {
      case 0: m.obst = 1; break;
      case 2: m.obst = (uint8_t)(2 + side); break;
      default: break;
    }
    Seg& b = g_seg[i + 7 + (int)(rnd() % 6)];                 // bone between the letter and the obstacle, random lane
    if (!b.obst && !b.row) b.bone = (uint8_t)(1 + ((int)(rnd() >> 9) & 1));
  }
}

// --- path: circular window of joints (absolute segment index) --------------------------------------------------
struct Joint { int32_t x, z; int16_t y; uint16_t psi; };
constexpr int RING = 128;
Joint ring[RING];
int ringTop = -1;
inline Joint& J(int abs) { return ring[abs & (RING - 1)]; }

void ensureRing(int upTo) {
  if (ringTop < 0) { ring[0] = {0, 0, g_seg[0].y, 0}; ringTop = 0; }
  while (ringTop < upTo) {
    const Joint a = J(ringTop);
    int turn = g_seg[ringTop % g_n].curve * TURN_K;
    Ang mid = (Ang)(a.psi + turn / 2);
    Joint& b = J(ringTop + 1);
    b.x = a.x + ((SEG * sinq(mid) + 8192) >> 14);
    b.z = a.z + ((SEG * cosq(mid) + 8192) >> 14);
    b.psi = (Ang)(a.psi + turn);
    b.y = g_seg[(ringTop + 1) % g_n].y;
    ringTop++;
  }
}

struct PP { int32_t x, y, z; Ang psi; };
PP pathPoint(int32_t sQ4, int lat) {
  int i = sQ4 / R3_POS_SEG, f = sQ4 % R3_POS_SEG;
  const Joint& a = J(i); const Joint& b = J(i + 1);
  PP p;
  p.x = a.x + (int32_t)((int64_t)(b.x - a.x) * f / R3_POS_SEG);
  p.z = a.z + (int32_t)((int64_t)(b.z - a.z) * f / R3_POS_SEG);
  p.y = a.y + (b.y - a.y) * f / R3_POS_SEG;
  p.psi = (Ang)(a.psi + (int)(int16_t)(b.psi - a.psi) * f / R3_POS_SEG);
  p.x += (lat * cosq(p.psi)) >> 14;
  p.z -= (lat * sinq(p.psi)) >> 14;
  return p;
}
inline void jointPt(int i, int lat, int32_t* o) {
  const Joint& a = J(i);
  o[0] = a.x + ((lat * cosq(a.psi)) >> 14);
  o[1] = a.y;
  o[2] = a.z - ((lat * sinq(a.psi)) >> 14);
}


// --- 2D drawing (taken from the original 2D version of the game) --------------------------------------------------------
inline void setPx(uint8_t* b, int x, int y)   { b[(y >> 3) * ROAD_SCR + x] |= (uint8_t)(1 << (y & 7)); }
inline void clrPx(uint8_t* b, int x, int y)   { b[(y >> 3) * ROAD_SCR + x] &= (uint8_t)~(1 << (y & 7)); }

inline void rowSet(uint8_t* b, int y, int x0, int x1) {
  if (x0 < 0) x0 = 0;
  if (x1 > ROAD_SCR - 1) x1 = ROAD_SCR - 1;
  uint8_t* p = b + (y >> 3) * ROAD_SCR; uint8_t m = (uint8_t)(1 << (y & 7));
  for (int x = x0; x <= x1; x++) p[x] |= m;
}
inline void rowClear(uint8_t* b, int y, int x0, int x1) {
  if (x0 < 0) x0 = 0;
  if (x1 > ROAD_SCR - 1) x1 = ROAD_SCR - 1;
  uint8_t* p = b + (y >> 3) * ROAD_SCR; uint8_t m = (uint8_t)~(1 << (y & 7));
  for (int x = x0; x <= x1; x++) p[x] &= m;
}
// --- sprites -------------------------------------------------------------------------------------
inline uint8_t rd(const uint8_t* p) { return *p; }       // PROGMEM on the ESP32 is mapped into the address space

void blitPre(uint8_t* b, const RoadSprBmp& s, int border, int cx, int yBase, int clipY, bool flip = false) {
  int x0 = cx - s.w / 2, y0 = yBase - s.h + border;
  int bpr = (s.w + 7) >> 3;
  int cA = x0 < 0 ? -x0 : 0, cB = x0 + s.w > ROAD_SCR ? ROAD_SCR - x0 : s.w;
  for (int r = 0; r < s.h; r++) {
    int y = y0 + r;
    if (y < 0) continue;
    if (y >= clipY || y >= ROAD_SCR) break;
    const uint8_t* mk = s.mask + r * bpr; const uint8_t* fl = s.fill + r * bpr;
    for (int c = cA; c < cB; c++) {
      int sc = flip ? s.w - 1 - c : c;
      uint8_t sh = (uint8_t)(sc & 7);
      if ((rd(mk + (sc >> 3)) >> sh) & 1) {
        if ((rd(fl + (sc >> 3)) >> sh) & 1) setPx(b, x0 + c, y); else clrPx(b, x0 + c, y);
      }
    }
  }
}

// nearest-neighbour: scales the largest bitmap to the shape height dh px
void blitNN(uint8_t* b, const RoadSprBmp& s, int border, int dh, int cx, int yBase, int clipY, bool flip = false) {
  int shapeH = s.h - 2 * border;
  int32_t sc = (dh << 16) / shapeH;
  int tw = (int)(((int64_t)s.w * sc) >> 16), th = (int)(((int64_t)s.h * sc) >> 16);
  if (tw < 1 || th < 1) return;
  int bo = (int)(((int64_t)border * sc) >> 16);
  int x0 = cx - tw / 2, y0 = yBase - th + bo;
  int32_t sx = ((int32_t)s.w << 16) / tw, sy = ((int32_t)s.h << 16) / th;
  int bpr = (s.w + 7) >> 3;
  int dA = x0 < 0 ? -x0 : 0, dB = x0 + tw > ROAD_SCR ? ROAD_SCR - x0 : tw;
  for (int r = 0; r < th; r++) {
    int y = y0 + r;
    if (y < 0) continue;
    if (y >= clipY || y >= ROAD_SCR) break;
    int srow = (int)(((int64_t)r * sy + (sy >> 1)) >> 16);
    const uint8_t* mk = s.mask + srow * bpr; const uint8_t* fl = s.fill + srow * bpr;
    for (int d = dA; d < dB; d++) {
      int c = (int)(((int64_t)d * sx + (sx >> 1)) >> 16);
      if (flip) c = s.w - 1 - c;
      uint8_t sh = (uint8_t)(c & 7);
      if ((rd(mk + (c >> 3)) >> sh) & 1) {
        if ((rd(fl + (c >> 3)) >> sh) & 1) setPx(b, x0 + d, y); else clrPx(b, x0 + d, y);
      }
    }
  }
}

// draws a sprite of kind (RoadKind) with the shape height dh px; returns true if it drew something
constexpr int SCENERY_MIN_DH = 6;     // smaller (more distant) scenery sprites are not drawn - on the display they would be only blotches and add unrest

bool drawSprite(uint8_t* b, int kind, int dh, int cx, int yBase, int clipY, int mode, bool flip = false) {
  if (dh < 3 || dh > 150) return false;
  const RoadSprBmp* tbl = ROAD_KINDS[kind - 1].tbl;
  const RoadSprBmp& big = tbl[ROAD_SPR_SIZES - 1];
  if (cx + big.w * dh / ROAD_SPR_H[ROAD_SPR_SIZES - 1] / 2 + 2 < 0 || cx - big.w * dh / ROAD_SPR_H[ROAD_SPR_SIZES - 1] / 2 - 2 >= ROAD_SCR) return false;
  if (mode == 1) {
    blitNN(b, big, (big.h - ROAD_SPR_H[ROAD_SPR_SIZES - 1]) / 2, dh, cx, yBase, clipY, flip);
    return true;
  }
  int idx = ROAD_SPR_SIZES - 1;
  for (int i = 0; i < ROAD_SPR_SIZES; i++) {
    if (dh * 100 <= ROAD_SPR_H[i] * 122) { idx = i; break; }          // boundary = geometric mean of the neighbours
  }
  blitPre(b, tbl[idx], (tbl[idx].h - ROAD_SPR_H[idx]) / 2, cx, yBase, clipY, flip);
  return true;
}

// Scaling the largest bitmap to the exact height lh (averaging the source pixels - "box filter", threshold 50 %): unlike
// the prescaled sizes the shape changes smoothly when approaching and does not jump between the steps of the ladder (START gate).
// yBottom = bottom row of the shape (without the outline); xc = centre.
void blitBox(uint8_t* b, const RoadSprBmp& m, int border, int lh, int xc, int yBottom, int clipY, bool dither = false) {
  int shapeH = m.h - 2 * border;
  int dW = (m.w * lh + shapeH / 2) / shapeH, dH = (m.h * lh + shapeH / 2) / shapeH;
  if (dW < 1 || dH < 1) return;
  int bo = (border * lh + shapeH / 2) / shapeH;
  int x0 = xc - dW / 2, y0 = yBottom - dH + 1 + bo;
  int bpr = (m.w + 7) >> 3;
  for (int dy = 0; dy < dH; dy++) {
    int y = y0 + dy;
    if (y < 0) continue;
    if (y >= clipY || y >= ROAD_SCR) break;
    int sy0 = dy * m.h / dH, sy1 = (dy + 1) * m.h / dH; if (sy1 <= sy0) sy1 = sy0 + 1;
    for (int dx = 0; dx < dW; dx++) {
      int x = x0 + dx;
      if (x < 0 || x >= ROAD_SCR) continue;
      int sx0 = dx * m.w / dW, sx1 = (dx + 1) * m.w / dW; if (sx1 <= sx0) sx1 = sx0 + 1;
      int n = 0, fl = 0, mk = 0;
      for (int sy = sy0; sy < sy1; sy++) for (int sx = sx0; sx < sx1; sx++) {
        n++;
        fl += (rd(m.fill + sy * bpr + (sx >> 3)) >> (sx & 7)) & 1;
        mk += (rd(m.mask + sy * bpr + (sx >> 3)) >> (sx & 7)) & 1;
      }
      if (fl * 2 >= n) { if (!dither || ((x + y) & 1) == 0) setPx(b, x, y); else clrPx(b, x, y); }     // dither: a large white area only as a 50 % raster
      else if (mk * 2 >= n) clrPx(b, x, y);
    }
  }
}

// fills a rectangle (including the edges) with white/black; rows from clipY down are not drawn (hidden by a hill)
void fillRect(uint8_t* b, int x0, int y0, int x1, int y1, bool on, int clipY) {
  if (y0 < 0) y0 = 0;
  if (y1 >= ROAD_SCR) y1 = ROAD_SCR - 1;
  if (y1 >= clipY) y1 = clipY - 1;
  for (int y = y0; y <= y1; y++) { if (on) rowSet(b, y, x0, x1); else rowClear(b, y, x0, x1); }
}

// START gate: two posts across the whole road, at the top a black banner with a white frame and the letters START (badges)
constexpr int GATE_H = 1500, GATE_MARGIN = 250;
const uint8_t GATE_GLYPH[5] = {3, 5, 6, 7, 5};          // S T A R T in ROAD_LETTER

void drawGate(uint8_t* buf, int cx, int yb, int32_t inv, int clipY, bool finish) {
  int dh = (int)(((int64_t)GATE_H * FOCAL * inv) >> 30);
  int half = (int)(((int64_t)(ROAD_W + GATE_MARGIN) * FOCAL * inv) >> 30);
  if (dh < 4 || dh > 400) return;
  int pw = dh / 14 > 1 ? dh / 14 : 1;
  int yt = yb - dh;
  for (int s = -1; s <= 1; s += 2) {                      // posts: black outline + white body
    int xc = cx + s * half;
    fillRect(buf, xc - pw - 1, yt, xc + pw + 1, yb, false, clipY);
    if (pw < 5) fillRect(buf, xc - pw, yt, xc + pw, yb, true, clipY);
    else {                                                         // wide (near) post: white outline + 50 % raster (lower display load)
      for (int y = yt; y <= yb; y++) for (int x = xc - pw; x <= xc + pw; x++)
        if ((x == xc - pw || x == xc + pw || y == yt || ((x + y) & 1) == 0) && x >= 0 && x < ROAD_SCR && y >= 0 && y < ROAD_SCR && y < clipY) setPx(buf, x, y);
    }
  }
  int by1 = yt + dh * (finish ? 5 : 8) / 100, by2 = yt + dh * (finish ? 56 : 44) / 100;  // banner (the finish one is taller)
  fillRect(buf, cx - half, by1 - 1, cx + half, by2 + 1, true, clipY);
  fillRect(buf, cx - half + 1, by1, cx + half - 1, by2, false, clipY);
  if (finish) {                                           // finish: a checkerboard banner (black and white squares)
    int sq = (by2 - by1 + 1) / 2; if (sq < 2) sq = 2;          // 2 rows of large squares
    int cols = (2 * half) / sq;
    for (int c = 0; c < cols; c++) for (int r = 0; r * sq <= by2 - by1; r++) {
      if ((c + r) & 1) {
        int x0 = cx - half + c * sq, y0 = by1 + r * sq, x1 = cx - half + (c + 1) * sq - 1, y1 = by1 + (r + 1) * sq - 1 > by2 ? by2 : by1 + (r + 1) * sq - 1;
        if (sq <= 12) fillRect(buf, x0, y0, x1, y1, true, clipY);
        else for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (((x + y) & 1) == 0 && x >= 0 && x < ROAD_SCR && y >= 0 && y < ROAD_SCR && y < clipY) setPx(buf, x, y);   // near: 50 % raster, so that a large white area does not strain the source and does not glow on the whole display
      }
    }
    fillRect(buf, cx - half, by1 - 1, cx + half, by1 - 1, true, clipY);
    fillRect(buf, cx - half, by2 + 1, cx + half, by2 + 1, true, clipY);
    return;
  }
  int lh = by2 - by1 - 3;                                 // height of the letters in the banner
  if (lh < 5) return;
  if (lh > 90) lh = 90;
  const RoadSprBmp& r0 = ROAD_LETTER[GATE_GLYPH[0]][ROAD_SPR_SIZES - 1];
  int bd = (r0.h - ROAD_SPR_H[ROAD_SPR_SIZES - 1]) / 2;
  int lw = (r0.w * lh + 45) / 90;                        // width of the letter in px
  int gap = lw / 3 + 1, total = 5 * lw + 4 * gap;
  int x = cx - total / 2 + lw / 2;
  for (int i = 0; i < 5; i++, x += lw + gap)
    blitBox(buf, ROAD_LETTER[GATE_GLYPH[i]][ROAD_SPR_SIZES - 1], bd, lh, x, by2 - 2, clipY, lh > 22);
}

// --- brick wall (procedural) -----------------------------------------------------------------------------
// a long wall across the whole road (halfWorld = ROAD_W * 0.92) or a short piece in one lane: white base, black joints
// (3 rows of bricks, every other row shifted by half a brick), black outline and a dithered shadow under the wall. The joints scale with perspective.
void drawWall(uint8_t* buf, int cx, int yb, int32_t inv, int clipY, int halfWorld) {
  int dh = (int)(((int64_t)WALL_WORLD_H * FOCAL * inv) >> 30);
  int half = (int)(((int64_t)halfWorld * FOCAL * inv) >> 30);
  if (dh < 3) return;
  int top = yb - dh, xl = cx - half, xr = cx + half;
  if (dh >= 5) for (int x = xl + 1; x <= xr - 1; x++) {                 // shadow under the wall
    if (yb + 1 < clipY && yb + 1 < ROAD_SCR && x >= 0 && x < ROAD_SCR && ((x + yb) & 1) == 0) setPx(buf, x, yb + 1);
    if (dh >= 12 && yb + 2 < clipY && yb + 2 < ROAD_SCR && x >= 0 && x < ROAD_SCR && ((x + yb) & 1) == 1) setPx(buf, x, yb + 2);
  }
  fillRect(buf, xl - 1, top - 1, xr + 1, yb + 1, false, clipY);        // black outline
  fillRect(buf, xl, top, xr, yb, true, clipY);                         // white base
  if (dh < 6) return;
  int rows = dh >= 18 ? 3 : 2;
  int rh = dh / rows;                                                  // height of a brick row
  int bw = rh * 2 + 1;                                                 // width of a brick
  for (int k = 0; k < rows; k++) {
    int ry0 = top + k * rh, ry1 = (k == rows - 1) ? yb : ry0 + rh - 1;
    if (k > 0) fillRect(buf, xl, ry0, xr, ry0, false, clipY);          // horizontal joint
    int off = (k & 1) ? bw / 2 : 0;
    for (int x = xl + off + bw; x < xr; x += bw) fillRect(buf, x, ry0 + (k > 0 ? 1 : 0), x, ry1, false, clipY);   // vertical joints (shifted)
  }
}


// Smooth sprite scaling: source = the smallest prescaled bitmap that is not smaller than the target, box-filtered (threshold 50 %)
// down to the exact height lh (shape without the outline) - the size changes by one pixel when approaching, not in steps of the ladder.
void blitSmooth(uint8_t* b, const RoadSprBmp& m, int border, int lh, int xc, int yBottom, int clipY) {
  static int16_t cs0[256], cs1[256];
  int shapeH = m.h - 2 * border;
  int dW = (m.w * lh + shapeH / 2) / shapeH, dH = (m.h * lh + shapeH / 2) / shapeH;
  if (dW < 1 || dH < 1 || dW > 256) return;
  int bo = (border * lh + shapeH / 2) / shapeH;
  int x0 = xc - dW / 2, y0 = yBottom - dH + 1 + bo;
  int bpr = (m.w + 7) >> 3;
  int dxA = x0 < 0 ? -x0 : 0, dxB = x0 + dW > ROAD_SCR ? ROAD_SCR - x0 : dW;
  for (int dx = dxA; dx < dxB; dx++) {
    int a = dx * m.w / dW, c = (dx + 1) * m.w / dW;
    cs0[dx] = (int16_t)a; cs1[dx] = (int16_t)(c <= a ? a + 1 : c);
  }
  for (int dy = 0; dy < dH; dy++) {
    int y = y0 + dy;
    if (y < 0) continue;
    if (y >= clipY || y >= ROAD_SCR) break;
    int sy0 = dy * m.h / dH, sy1 = (dy + 1) * m.h / dH; if (sy1 <= sy0) sy1 = sy0 + 1;
    uint8_t* row = b + (y >> 3) * ROAD_SCR; uint8_t bit = (uint8_t)(1 << (y & 7));
    for (int dx = dxA; dx < dxB; dx++) {
      int n = 0, fl = 0, mk = 0;
      for (int sy = sy0; sy < sy1; sy++) {
        const uint8_t* fr = m.fill + sy * bpr; const uint8_t* mr = m.mask + sy * bpr;
        for (int sx = cs0[dx]; sx < cs1[dx]; sx++) {
          n++;
          fl += (rd(fr + (sx >> 3)) >> (sx & 7)) & 1;
          mk += (rd(mr + (sx >> 3)) >> (sx & 7)) & 1;
        }
      }
      if (fl * 2 >= n) row[x0 + dx] |= bit;
      else if (mk * 2 >= n) row[x0 + dx] &= (uint8_t)~bit;
    }
  }
}

void drawSpriteSmooth(uint8_t* b, const RoadSprBmp* tbl, int dh, int cx, int yBase, int clipY) {
  if (dh < 3 || dh > 150) return;
  int idx = ROAD_SPR_SIZES - 1;
  for (int i = 0; i < ROAD_SPR_SIZES; i++) if (ROAD_SPR_H[i] >= dh) { idx = i; break; }
  blitSmooth(b, tbl[idx], (tbl[idx].h - ROAD_SPR_H[idx]) / 2, dh, cx, yBase, clipY);
}

// --- mountains on the horizon (3D) ---------------------------------------------------------------------------------------
Mesh MESH_MOUNT, MESH_COTTAGE, MESH_TOWER, MESH_BLADES;
bool modelsBuilt = false;
void buildModels() {
  if (modelsBuilt) return;
  modelsBuilt = true;
  bBegin();
  bFrustum(0, 0, 0, 14400, 0, 12000, 6, M_MOUNT);
  bFrustum(0, 8400, 0, 4320, 0, 3600, 6, M_HOUSE);
  MESH_MOUNT = bEnd();
  // cottage: walls, gable roof (ridge along x), door, window, chimney; front = +z
  bBegin();
  bBox(0, 350, 0, 1200, 700, 880, M_HOUSE);
  bGable(0, 700, 0, 1440, 400, 1140, M_ROOF, true);
  bBox(-300, 260, 445, 240, 520, 36, M_DOOR);
  bBox(280, 400, 445, 260, 240, 36, M_DARK);
  bBox(430, 1010, -200, 160, 380, 160, M_BRICK);
  MESH_COTTAGE = bEnd();
  // mill: truncated pyramid + roof, blades separate (rotate about the z axis)
  bBegin();
  bFrustum(0, 0, 0, 560, 340, 1450, 4, M_HOUSE);
  bFrustum(0, 1450, 0, 470, 0, 480, 4, M_ROOF);
  bBox(0, 260, 235, 240, 520, 40, M_DOOR);
  MESH_TOWER = bEnd();
  bBegin();
  for (int a = 0; a < 4; a++) {
    int dx[4] = {0, 1, 0, -1}, dy[4] = {1, 0, -1, 0};
    bBox(dx[a] * 450, dy[a] * 450, 0, dx[a] ? 900 : 70, dy[a] ? 900 : 70, 36, M_WOOD);
    int sx = dx[a] * 560 + dy[a] * 170, sy = dy[a] * 560 - dx[a] * 170;
    bBox(sx, sy, 30, dx[a] ? 640 : 280, dy[a] ? 640 : 280, 20, M_WHITE);
  }
  bBox(0, 0, 40, 160, 160, 120, M_DARK);
  MESH_BLADES = bEnd();
}

void drawSky(int32_t camX, int32_t camY, int32_t camZ) {
  for (int k = 0; k < 9; k++) {
    Ang a = (Ang)(k * 7282 + (k * k * 977) % 2000);
    int R = 76000 + (k % 3) * 7200;
    int sc = 200 + ((k * 53) % 5) * 40;
    drawMesh(MESH_MOUNT, matRotY((Ang)(k * 11000)), camX + (int32_t)(((int64_t)R * sinq(a)) >> 14), camY - CAM_H, camZ + (int32_t)(((int64_t)R * cosq(a)) >> 14), sc);
  }
}

// --- drawing ----------------------------------------------------------------------------------------------------
uint8_t* g_out;

void quadW(const int32_t* a, const int32_t* b, const int32_t* c, const int32_t* d, int level, int outline = 0) {
  int32_t p[4][3];
  for (int k = 0; k < 3; k++) { p[0][k] = a[k]; p[1][k] = b[k]; p[2][k] = c[k]; p[3][k] = d[k]; }
  drawPolyW(p, 4, level, outline);
}

constexpr int LATS[6] = {-GR_W, -(ROAD_W + KERB), -ROAD_W, ROAD_W, ROAD_W + KERB, GR_W};

void drawGround(int i, int camSeg, int span) {        // span = 2: distance, two segments at once
  int32_t A[6][3], B[6][3];
  for (int k = 0; k < 6; k++) { jointPt(i, LATS[k], A[k]); jointPt(i + span, LATS[k], B[k]); }
  bool far = i - camSeg > 36;
  int grass = (!far && (i % 12) < 3) ? 6 : 2;
  quadW(A[0], A[1], B[1], B[0], grass);
  quadW(A[4], A[5], B[5], B[4], grass);
  int kc = (i & 1) ? 16 : 0;
  quadW(A[1], A[2], B[2], B[1], kc);
  quadW(A[3], A[4], B[4], B[3], kc);
  quadW(A[2], A[3], B[3], B[2], 0);
  int32_t a[3], b[3];
  for (int s = -1; s <= 1; s += 2) {                                       // edge lines
    jointPt(i, s * (ROAD_W - 40), a); jointPt(i + span, s * (ROAD_W - 40), b);
    drawLineW(a, b, 1);
  }
  if ((i & 3) < 2 && span == 1) { jointPt(i, 0, a); jointPt(i + 1, 0, b); drawLineW(a, b, 1); }
}

// point on the ground (segment sQ4, lateral offset lat) -> pixel, foot row, inv = (1<<30)/z
bool anchor(int32_t sQ4, int lat, int& cx, int& yb, int32_t& inv) {
  PP p = pathPoint(sQ4, lat);
  int32_t z;
  if (!projectW(p.x, p.y, p.z, cx, yb, z)) return false;
  inv = (1 << 30) / z;
  return true;
}

void drawFence(int i, int camSeg, int side) {            // fence: two rails and posts, real 3D lines
  int lat = (side ? 1 : -1) * FENCE_OFF;
  int32_t a[3], b[3], c[3], d[3];
  jointPt(i, lat, a); jointPt(i + 1, lat, b);
  c[0] = a[0]; c[1] = a[1] + FENCE_H; c[2] = a[2];
  for (int r = 1; r <= 2; r++) {
    int32_t p0[3] = {a[0], a[1] + r * FENCE_H * 4 / 9, a[2]}, p1[3] = {b[0], b[1] + r * FENCE_H * 4 / 9, b[2]};
    drawLineW(p0, p1, 1);
  }
  if (i - camSeg <= 40) drawLineW(a, c, 3);
  (void)d;
}

void drawObjs(int i, int camSeg, const R3View& v) {
  const Seg& sg = g_seg[i % g_n];
  bool gate = v.gateSeg == i;
  if (!gate && !sg.fence && !sg.vis && !sg.obst && !(sg.bone & 3) && !(sg.kind[0] | sg.kind[1] | sg.kind[2] | sg.kind[3])) return;
  int32_t sQ4 = i * R3_POS_SEG;
  int cxRoad, yb; int32_t inv;
  uint8_t* buf = g_out;
  const int cl = ROAD_SCR;
  if (sg.fence && i - camSeg <= 60) { if (sg.fence & 1) drawFence(i, camSeg, 0); if (sg.fence & 2) drawFence(i, camSeg, 1); }
  if (!anchor(sQ4, 0, cxRoad, yb, inv)) return;
  auto laneAnchor = [&](int lane, int& cx) { int y; int32_t iv; return anchor(sQ4, lane * (ROAD_W / 2), cx, y, iv); };
  static const uint8_t ORDER[4] = {1, 3, 0, 2};                      // far slots first
  for (int oi = 0; oi < 4; oi++) {
    int slot = ORDER[oi], side = slot >> 1;
    int kind = sg.kind[slot];
    if (!kind) continue;
    int dh = (int)(((int64_t)ROAD_KINDS[kind - 1].worldH * FOCAL * inv) >> 30);
    if (dh < SCENERY_MIN_DH) continue;
    int32_t offW = (sg.off[slot] * ROAD_W) >> 4;
    if (!side) offW = -offW;
    int cx, y; int32_t iv;
    if (!anchor(sQ4, (int)offW, cx, y, iv)) continue;
    if (kind == RK_COTTAGE || kind == RK_WINDMILL) {                       // these two kinds are real 3D models
      PP p = pathPoint(sQ4, (int)offW);
      Ang yaw = (Ang)(p.psi + (side ? -16384 : 16384));                    // front (+z) towards the road
      Mat3 M = matRotY(yaw);
      if (kind == RK_COTTAGE) drawMesh(MESH_COTTAGE, M, p.x, p.y, p.z, 256);
      else {
        drawMesh(MESH_TOWER, M, p.x, p.y, p.z, 256);
        int32_t o[3] = {(int32_t)(M.m[2] * 330LL >> 14), 1250, (int32_t)(M.m[8] * 330LL >> 14)};
        o[0] = (int32_t)(((int64_t)M.m[2] * 330) >> 14);
        drawMesh(MESH_BLADES, matMul(M, matRotZ((Ang)(v.ms * 11))), p.x + o[0], p.y + o[1], p.z + o[2], 256);
      }
      continue;
    }
    drawSpriteSmooth(buf, ROAD_KINDS[kind - 1].tbl, dh, cx, y, cl);
  }
  if (gate) drawGate(buf, cxRoad, yb, inv, cl, v.gateStyle == 1);
  // finish straight: the objects sink into the road (accelerating), whatever is below the road surface is not drawn
  int sinkT = 0, oc = cl;                                              // sinkT 0..256 = progress
  if (sg.sinkK) {
    int k = sg.sinkK - 1;
    int el = (int)(v.ms - g_sinkMs) - k * SINK_DELAY_MS;
    if (el > 0) { int dur = SINK_MS + k * SINK_MS_SEG; sinkT = el >= dur ? 256 : el * 256 / dur; sinkT = sinkT * sinkT >> 8; }
    if (sinkT >= 256) return;
    int g = yb + (sinkT ? 1 : 3);                                      // before it starts the wall keeps its shadow (2 rows below the base)
    oc = g < cl ? g : cl;
  }
  auto down = [&](int fullH) { return (fullH + 2) * sinkT >> 8; };      // how far the object of height fullH px has sunk
  if (sg.obst) {
    int dh = (int)(((int64_t)WALL_WORLD_H * FOCAL * inv) >> 30), cx = cxRoad;
    if (sg.obst == 1) drawWall(buf, cxRoad, yb + down(dh), inv, oc, ROAD_W * 92 / 100);
    else if (laneAnchor(sg.obst == 2 ? -1 : 1, cx)) drawWall(buf, cx, yb + down(dh), inv, oc, ROAD_W * 40 / 100);
  }
  if (sg.bone & 3) {                                                   // not collected (a missed one stays)
    int cx;
    int dh = (int)(((int64_t)BONE_WORLD_H * FOCAL * inv) >> 30);
    int hover = (int)(((int64_t)BONE_HOVER * FOCAL * inv) >> 30);
    if (laneAnchor((sg.bone & 3) == 1 ? -1 : 1, cx)) drawSpriteSmooth(buf, ROAD_LETTER[BONE_GLYPH], dh, cx, yb - hover + down(dh + hover), oc);
  }
  if (sg.vis) {
    int lane = (sg.vis & 0x80) ? 1 : -1, cx;
    int dh = (int)(((int64_t)LETTER_WORLD_H * FOCAL * inv) >> 30);
    int hover = (int)(((int64_t)LETTER_HOVER * FOCAL * inv) >> 30);
    if (laneAnchor(lane, cx)) drawSpriteSmooth(buf, ROAD_LETTER[WORD_GLYPH[(sg.vis & 0x7f) - 1]], dh, cx, yb - hover + down(dh + hover), oc);
  }
}

}  // namespace

// ================================================================================================================
void r3Seed(uint32_t seed) { g_seed = seed; }

void r3Init(R3State& s) {
  buildModels();
  buildTrack();
  g_rng = g_seed * 2654435761u + 0x9e3779b9u; if (!g_rng) g_rng = 1;
  placeLetters();
  g_rng = 12345;
  ringTop = -1;
  s.pos = 4 * R3_POS_SEG;
  s.playerX = 0;
  g_last = s.pos / R3_POS_SEG;
}

int r3TrackSegs() { return g_n; }
const char* r3Word() { return WORD; }
int r3WordLen() { return g_wordLen; }
void r3SetWord(const char* w) {
  g_wordLen = 0;
  for (; w[g_wordLen] && g_wordLen < R3_WORD_LEN; g_wordLen++) {
    const char* f = strchr(ROAD_LETTER_CHARS, w[g_wordLen]);
    WORD[g_wordLen] = w[g_wordLen];
    WORD_GLYPH[g_wordLen] = (uint8_t)(f ? f - ROAD_LETTER_CHARS : 0);
  }
  WORD[g_wordLen] = 0;
}
void r3Advance(R3State& s, int32_t dPosQ4) { s.pos += dPosQ4; }

void r3Render(uint8_t* buf, const R3State& st, const R3View& v) {
  g_out = buf;
  int32_t sCam = st.pos - CAM_BACK * 16;
  int camSeg = sCam / R3_POS_SEG;
  ensureRing(camSeg + DRAW_N + 6);
  PP c = pathPoint(sCam, st.playerX);
  PP look = pathPoint(st.pos, 0);
  begin(buf);
  clear();
  setCamera(c.x, c.y + CAM_H, c.z, look.psi, HZ, FOCAL);
  drawSky(c.x, c.y + CAM_H, c.z);
  fillRows(HZ, SCR - 1, 2);                                              // distance beyond the last segment: grassy plain + road to the horizon
  {
    int32_t a[2][3], b[2][3];
    int last = camSeg + DRAW_N + 1;
    jointPt(last, -ROAD_W, a[0]); jointPt(last, ROAD_W, a[1]);
    Ang psi = J(last).psi;
    int32_t dx = (SEG * 90 * sinq(psi)) >> 14, dz = (SEG * 90 * cosq(psi)) >> 14;
    for (int k = 0; k < 2; k++) { b[k][0] = a[k][0] + dx; b[k][1] = a[k][1]; b[k][2] = a[k][2] + dz; }
    int32_t q[4][3] = {{a[0][0], a[0][1], a[0][2]}, {a[1][0], a[1][1], a[1][2]}, {b[1][0], b[1][1], b[1][2]}, {b[0][0], b[0][1], b[0][2]}};
    drawPolyW(q, 4, 0, 0);
  }
  int top = camSeg + DRAW_N; if (!(top & 1)) top++;
  for (int i = top; i >= camSeg; i--) {
    if (i - camSeg <= FAR_PAIR) drawGround(i, camSeg, 1);
    else if (i & 1) drawGround(i - 1, camSeg, 2);
    drawObjs(i, camSeg, v);
  }
}

// --- game logic ------------------------------------------------------------------
int r3Collect(R3State& s, bool airborne) {
  int idxMax = s.pos / R3_POS_SEG;
  int res = 0;
  for (int guard = 0; g_last < idxMax && guard < 60; guard++) {
    g_last++;
    int idx = g_last % g_n;
    if (idx == 0) res |= 0x100;
    Seg& sg = g_seg[idx];
    if (sg.sinkK) continue;                                   // sinking on the finish straight: nothing to collect or hit
    auto near = [&](int lane) { int d = s.playerX - lane * R3_LANE_C; if (d < 0) d = -d; return d < HIT_DIST; };
    if (sg.letter) {
      int goodLane = (sg.letter & 0x80) ? 1 : -1;
      if (near(goodLane)) { res |= 1 << ((sg.letter & 0x7f) - 1); sg.vis = 0; }
      sg.letter = 0;
    }
    if (sg.bone == 1 || sg.bone == 2) {
      if (near(sg.bone == 1 ? -1 : 1)) { res |= 0x200; sg.bone = 0x80; }
      else { res |= 0x800; sg.bone |= 0x40; }                 // missed: stays visible, no longer counted
    }
    if (sg.obst && !airborne) {
      if (sg.obst == 1 || near(sg.obst == 2 ? -1 : 1)) res |= 0x400;
    }
  }
  return res;
}

void r3Spawn(const R3State& s, uint8_t filledMask) {
  int base = s.pos / R3_POS_SEG;
  uint8_t inFlight = 0;
  for (int k = 1; k <= SPAWN_AHEAD; k++) {
    const Seg& sg = g_seg[(base + k) % g_n];
    if (sg.letter) inFlight |= (uint8_t)(1 << ((sg.letter & 0x7f) - 1));
  }
  for (int k = 2; k <= SPAWN_AHEAD; k++) {
    Seg& sg = g_seg[(base + k) % g_n];
    if (!sg.row || sg.letter) continue;
    uint8_t missing = (uint8_t)(~filledMask & ((1 << g_wordLen) - 1));
    if (!missing) return;
    uint8_t cand = missing & (uint8_t)~inFlight;
    if (!cand) cand = missing;
    int slot = 0, n = 0;
    for (int b = 0; b < g_wordLen; b++) if ((cand >> b) & 1) { if ((int)(rnd() % (n + 1)) == 0) slot = b; n++; }
    sg.letter = (uint8_t)((slot + 1) | (sg.row == 2 ? 0x80 : 0));
    sg.vis = sg.letter;
    inFlight |= (uint8_t)(1 << slot);
  }
}

int r3NextLetterLane(const R3State& s) {
  int base = s.pos / R3_POS_SEG;
  for (int k = 1; k < 60; k++) {
    int i = (base + k) % g_n;
    if (g_seg[i].letter) return (g_seg[i].letter & 0x80) ? 1 : -1;
  }
  return 0;
}

int r3ObstacleAhead(const R3State& s, int maxAhead, int& lane, int& ahead) {
  int base = s.pos / R3_POS_SEG;
  for (int k = 1; k < maxAhead; k++) {
    int i = (base + k) % g_n;
    if (g_seg[i].obst && !g_seg[i].sinkK) { lane = g_seg[i].obst == 3 ? 1 : -1; ahead = k - 1; return g_seg[i].obst == 1 ? 1 : 2; }
  }
  return 0;
}

void r3ClearAhead(const R3State& s, int segs, uint32_t ms) {
  int base = s.pos / R3_POS_SEG;
  g_sinkMs = ms;
  for (int k = 0; k <= segs; k++) {
    Seg& sg = g_seg[(base + k) % g_n];
    sg.letter = 0; sg.row = 0;                                // no more letters; what is visible sinks into the road (drawObjs)
    if (sg.obst || sg.vis || (sg.bone & 3)) sg.sinkK = (uint8_t)(k + 1 < 255 ? k + 1 : 255);
  }
}

int r3SegAhead(const R3State& s, int ahead) { return s.pos / R3_POS_SEG + ahead; }

int r3DebugEvent(int fromAbs, int& row, int& obst) {      // debugging: next segment with a letter row / obstacle (-1 nothing)
  for (int i = fromAbs; i < fromAbs + g_n; i++) {
    const Seg& sg = g_seg[i % g_n];
    if (sg.row || sg.obst) { row = sg.row; obst = sg.obst; return i; }
  }
  return -1;
}
