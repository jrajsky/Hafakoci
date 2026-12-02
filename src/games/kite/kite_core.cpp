// Core of the "Kite" minigame ("Drak") - see kite_core.h. There are few objects, so float; drawing straight into the buffer (only solid black / white and lines,
// no rasterisation). World coordinates in px: x 0..127, y top to bottom, ground at GY, camera cam = vertical offset.

#include "games/kite/kite_core.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "sprites/dog/dog_small_walk.h"
#include "games/kite/dog_kite.h"          // standing dog holds the string in his paw: frames 0..2 stand (kite_hold 1..3), 3..18 walk (kite_walk); assets/animations/kite_walk

namespace kite {

namespace {

constexpr float DT = TICK_MS / 1000.0f;

// --- physics tuning (px, s) ---
constexpr float KV = 2.6f;                // how fast the kite takes over the vertical speed of the air
constexpr float UP_V = 30.0f;             // rise in the core of a rising stream
constexpr float DOWN_V = 34.0f;           // sinking in a sinking stream
constexpr float RAIN_V = 40.0f;           // sinking in the rain under the cloud
constexpr float DIVE_V = 45.0f;           // sinking with the string pulled in (button)
constexpr float CUSH_H = 50.0f, CUSH_V = 26.0f;   // ground wind: up to this height above the ground the kite is always carried, so it does not fall by itself
constexpr float OVERLAP = 30.0f;          // overlap reserve: how much lower (+ the loss on the way across) the next stream starts than where the previous one ends
constexpr float PULSE_ON = 4.5f, PULSE_OFF = 2.5f;   // pulsing stream: how long it blows / does not blow (s)
constexpr float DRAG = 1.4f;              // air drag, also pulls the kite to the wind speed
constexpr float WIND_V = 20.0f;           // wind speed at w = 1
constexpr float TILT_A = 70.0f;           // horizontal acceleration at full tilt
constexpr int TILT_DEAD = 12, TILT_FULL = 80;   // dead zone and full tilt (g * 256)
constexpr float LEN_MIN = 24.0f, LEN_START = 36.0f;   // shortest string, length after launching from the ground
constexpr float DOG_V = 18.0f, DOG_RUN = 60.0f; // the dog follows the kite / runs for a fallen one
constexpr float FALL_G = 140.0f;          // acceleration of the kite fall (after a collision)
constexpr int BIRD_TUMBLE = 36, WIRE_TUMBLE = 55;   // how long the kite falls after a bird / the wire (steps)
constexpr float RAIN_LEN = 40.0f;         // length of the rain column under the cloud

// --- world ---
constexpr float XMIN = 8, XMAX = 118;     // how far the kite can go (room on the right for the height gauge)
constexpr float CLOUD_Y = 46;             // centre of the sun (goal); the cloud* names remain from the first version with a cloud
constexpr float TREE_X = 100;             // tree (level 4); the dog must not get closer than 32 px
constexpr float WIRE_X0 = 4, WIRE_X1 = 50;   // wires: two posts with a wire between them; on the right is a free gap

// --- difficulty: world height, bows, birds; streams: leaning, swaying, sinking between them, pulsing; rain, wire (unused now),
// tree; stream half-width, sinking in neutral air (px/s), distance to the next stream (from-to); heights of the events above the ground ---
struct Level { int16_t wh; uint8_t bows, birds; bool gust, lean, sway, sinks, pulse, rain, wire, tree; uint8_t half, sinkN, dmin, dmax; int16_t rainH0, wireH; };
const Level LEVELS[5] = {
  {340, 3, 0, false, false, false, false, false, false, false, false, 16, 4, 28, 38, 0, 0},
  {400, 4, 0, true,  true,  false, false, false, false, false, false, 14, 6, 32, 46, 0, 0},
  {480, 5, 2, true,  true,  true,  true,  false, false, false, false, 13, 8, 36, 52, 0, 0},
  {560, 5, 3, true,  true,  true,  true,  true,  true,  false, false, 12, 9, 38, 56, 170, 0},
  {640, 6, 4, true,  true,  true,  true,  true,  true,  false, true,  11, 10, 38, 58, 250, 115},
};

enum Mode : uint8_t { M_FLY, M_TUMBLE, M_FALLEN };
enum Phase : uint8_t { P_PLAY, P_END };

struct Pt { float x, y, ox, oy; };
constexpr int NS = 18, NT = 8;            // string points, tail links
Pt str[NS], tail[NT];

struct { float x, y, vx, vy, ang, spin; float len; Mode mode; int timer; int cool, snagCool, wasRain, inLift, outT; } k;
struct { float x; int8_t dir; int anim; float hOff; int pick; bool walk; } dog;
struct Bow { float x, y; bool got; };
struct Bird { float x, y, v; int8_t dir; int wait; float baseY; };
struct Spark { float x, y; int t; };
struct Dash { float x, y, sp; };
struct Leaf { float x, y, ph; };
struct Decor { float x, y, v; bool flip; };

Bow bow[8];
Bird bird[4];
Spark spark[4];
Dash dash[16];
Leaf leaf[4];
Decor decor[8];
int nBow, nBird, nDecor;
float rainH;                              // height of the rain cloud above the ground (by the stream layout)
struct { float x, v; } rc;                // rain cloud
// air stream: centre x at y0 (bottom, larger y), slope = shift of the centre per px of height, y1 = top, sway amp / w / ph,
// sw = current shift from swaying, dir +1 rises / -1 sinks, pulse = blows only at times, on = blowing right now
struct Stream { float x, slope, y0, y1, half, amp, w, ph, sw; int8_t dir; bool pulse, on; };
constexpr int MAXS = 28;
Stream st[MAXS];
int nSt;
float cloudX = 70, dogStart = 60;
int8_t wdir = 1;
float ph1, ph2;
struct { int x, h; } tuft[18];
struct { int x, y; } pebble[14];
int rainPh[14], rainDx[14];

const Level* L;
int GY, WH, tick, endTick, starN, nFalls, nGot;
float cam;
float dogMax, dogMin;
Phase phase;
uint32_t rng = 1;
uint8_t* fb;

uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
float frand(float a, float b) { return a + (b - a) * (float)(rnd() & 0xFFFF) / 65535.0f; }
float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
float camMax() { return (float)(WH - 128); }

// ---------------------------------------------------------------------------------------------------------------
// text-art images ('#' = lit; looks left), drawn by blit() with a black 1 px border
const char* const BOW[] = {"#.......#", "##.....##", "###.#.###", "#########", "###.#.###", "##.....##", "#.......#", nullptr};
const char* const BOW_S[] = {"#.....#", "##.#.##", "#######", "##.#.##", "#.....#", nullptr};
const char* const BIRD_A[] = {"#...........#", "##....#....##", ".###.###.###.", "...#######...", "....#####....", nullptr};
const char* const BIRD_B[] = {"....#####....", "...#######...", ".###.###.###.", "##....#....##", "#...........#", nullptr};

inline void px(int x, int y, bool on) {
  if ((unsigned)x > 127 || (unsigned)y > 127) return;
  uint8_t m = (uint8_t)(1 << (y & 7));
  if (on) fb[(y >> 3) * 128 + x] |= m; else fb[(y >> 3) * 128 + x] &= (uint8_t)~m;
}
void hline(int x0, int x1, int y, bool on = true) { for (int x = x0; x <= x1; x++) px(x, y, on); }
void vline(int x, int y0, int y1, bool on = true) { for (int y = y0; y <= y1; y++) px(x, y, on); }
void line(int x0, int y0, int x1, int y1, bool on = true) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) {
    px(x0, y0, on);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}
void rimLine(int x0, int y0, int x1, int y1) {      // line with a black border (first a wide black one, then white)
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy, a = x0, b = y0;
  for (;;) {
    for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++) px(a + ox, b + oy, false);
    if (a == x1 && b == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) { e += dy; a += sx; }
    if (e2 <= dx) { e += dx; b += sy; }
  }
  line(x0, y0, x1, y1);
}

// Image from rows: centre bottom at (cx, by); first a black 1 px border, then the body
void blit(const char* const* rows, int cx, int by, bool flip) {
  int h = 0, w = (int)strlen(rows[0]);
  while (rows[h]) h++;
  int x0 = cx - w / 2, y0 = by - h + 1;
  for (int pass = 0; pass < 2; pass++)
    for (int r = 0; r < h; r++)
      for (int c = 0; c < w; c++) {
        if (rows[r][flip ? w - 1 - c : c] != '#') continue;
        if (pass) px(x0 + c, y0 + r, true);
        else for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++) px(x0 + c + ox, y0 + r + oy, false);
      }
}

void blitBits(const uint8_t* bits, int W, int H, int frame, int cx, int by, bool flip) {
  const int rb = (W + 7) / 8;
  const uint8_t* fr = bits + frame * rb * H;
  int x0 = cx - W / 2, y0 = by - H + 1;
  for (int pass = 0; pass < 2; pass++)
    for (int r = 0; r < H; r++)
      for (int c = 0; c < W; c++) {
        int sc = flip ? W - 1 - c : c;
        if (!((fr[r * rb + (sc >> 3)] >> (sc & 7)) & 1)) continue;   // on the ESP32 PROGMEM is read directly
        if (pass) px(x0 + c, y0 + r, true);
        else for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++) px(x0 + c + ox, y0 + r + oy, false);
      }
}
void blitDog(int frame, int cx, int by, bool flip) { blitBits(DOGSMALLWALK_bits, DOGSMALLWALK_W, DOGSMALLWALK_H, frame, cx, by, flip); }   // on all fours (runs for the fallen kite)

void bigStar(int cx, int cy, int r, bool full) {   // four-pointed star (full / outline only)
  int ri = (r * 2 + 2) / 5;
  for (int dy = -r; dy <= r; dy++)
    for (int dx = -r; dx <= r; dx++) {
      int ax = abs(dx), ay = abs(dy);
      auto in = [&](int a, int b) { return (a * r + b * ri <= r * ri) || (a * ri + b * r <= r * ri) || (a + b <= ri + 1); };
      if (!in(ax, ay)) continue;
      bool edge = !in(ax + 1, ay) || !in(ax, ay + 1);
      px(cx + dx, cy + dy, full || edge);
    }
}

// --- clouds and the tree crown: a shape of circles computed once into a mask (0 outside, 1 inside, 2 edge) ---
struct Circ { int8_t x, y, r; };
struct Mask { int w, h; uint8_t* m; };
uint8_t mRainB[48 * 24], mDecB[32 * 16], mCrownB[34 * 26];
Mask mRain{48, 24, mRainB}, mDec{32, 16, mDecB}, mCrown{34, 26, mCrownB};
const Circ C_RAIN[] = {{-14, 2, 8}, {-4, -3, 10}, {8, -2, 10}, {17, 3, 7}, {0, 4, 9}};      // centre (24, 14)
const Circ C_DEC[] = {{-8, 1, 5}, {0, -2, 7}, {8, 1, 5}};                                    // centre (16, 9)
const Circ C_CROWN[] = {{-8, 2, 8}, {0, -4, 10}, {8, 2, 8}};                                 // centre (17, 15), crown: y = GY-26

void buildMask(Mask& mk, const Circ* c, int n, int cx, int cy, int flat) {
  auto in = [&](int i, int j) {
    if (i < 0 || j < 0 || i >= mk.w || j >= mk.h || j > cy + flat) return false;
    for (int q = 0; q < n; q++) { int dx = i - cx - c[q].x, dy = j - cy - c[q].y; if (dx * dx + dy * dy <= c[q].r * c[q].r) return true; }
    return false;
  };
  for (int j = 0; j < mk.h; j++)
    for (int i = 0; i < mk.w; i++)
      mk.m[j * mk.w + i] = !in(i, j) ? 0 : (!in(i - 1, j) || !in(i + 1, j) || !in(i, j - 1) || !in(i, j + 1)) ? 2 : 1;
}
void blitMask(const Mask& mk, int x0, int y0, bool solid, bool flip = false) {
  if (y0 > 127 || y0 + mk.h < 0) return;
  for (int j = 0; j < mk.h; j++)
    for (int i = 0; i < mk.w; i++) {
      uint8_t v = mk.m[j * mk.w + (flip ? mk.w - 1 - i : i)];
      if (!v) continue;
      px(x0 + i, y0 + j, solid || v == 2);
    }
}

bool inCrown(float x, float y) {            // for the string: a point in the tree crown
  float cy = GY - 26;
  for (const Circ& c : C_CROWN) { float dx = x - (TREE_X + c.x), dy = y - (cy + c.y); float r = c.r + 1; if (dx * dx + dy * dy <= r * r) return true; }
  return false;
}

// ---------------------------------------------------------------------------------------------------------------
// wind: w = strength and direction (+ = right) at the given world height; in the calm band it hardly blows
float windAt(float y) {
  float t = tick * DT;
  return !L->gust ? wdir * (0.15f + 0.05f * sinf(t * 0.5f + y * 0.01f))
                  : 0.65f * sinf(t * 0.42f + y * 0.011f + ph1) + 0.45f * sinf(t * 0.77f + y * 0.017f + ph2) + 0.1f * wdir;
}
float rainTop() { return (float)(GY - rainH); }
bool inRain(float x, float y) {
  return L->rain && fabsf(x - rc.x) < 24 && y > rainTop() - 8 && y < rainTop() + 10 + RAIN_LEN;
}
float wireYAt(float x) {                     // slightly sagging wire
  float m = (WIRE_X0 + WIRE_X1) * 0.5f, hw = (WIRE_X1 - WIRE_X0) * 0.5f, u = (x - m) / hw;
  return (float)(GY - L->wireH) + 4.0f * (1.0f - u * u);
}
// --- air streams ---
void streamsTick() {                         // swaying and pulsing once per step
  float t = tick * DT;
  for (int i = 0; i < nSt; i++) {
    Stream& s = st[i];
    s.sw = s.amp > 0 ? s.amp * sinf(t * s.w + s.ph) : 0;
    s.on = !s.pulse || fmodf(t + s.ph, PULSE_ON + PULSE_OFF) < PULSE_ON;
  }
}
float stLeft(const Stream& s) { return !s.pulse ? 99.0f : PULSE_ON - fmodf(tick * DT + s.ph, PULSE_ON + PULSE_OFF); }   // how long it still blows (s)
float stCenter(const Stream& s, float y) { return clampf(s.x + s.slope * (s.y0 - y) + s.sw, 12, 114); }
float stAt(const Stream& s, float x, float y) {          // strength of the stream at a point: 0 outside, 1 in the core
  if (y > s.y0 || y < s.y1 || !s.on) return 0;
  float d = fabsf(x - stCenter(s, y));
  if (d >= s.half) return 0;
  float f = fminf(1.0f, (s.half - d) / (s.half * 0.45f));
  float e = fminf(s.y0 - y, y - s.y1);
  return e < 6 ? f * (0.4f + 0.1f * e) : f;
}
// Vertical air speed at a point (+ = up): rising / sinking streams, elsewhere neutral air (the kite slowly sinks),
// rain under the cloud, ground wind near the ground (the kite does not fall by itself), a pulled-in string pulls down
float airUp(float x, float y, bool dive, float& up, float& down, bool& rain) {
  up = down = 0;
  for (int i = 0; i < nSt; i++) {
    float f = stAt(st[i], x, y);
    if (st[i].dir > 0) { if (f > up) up = f; } else if (f > down) down = f;
  }
  float u = up * UP_V - down * DOWN_V - (1.0f - fmaxf(up, down)) * L->sinkN;
  rain = inRain(x, y);
  if (rain) u = -RAIN_V;
  float h = (float)GY - y;
  if (h < CUSH_H) u = fmaxf(u, CUSH_V * (1.0f - h / CUSH_H));
  if (dive) u -= DIVE_V * clampf((h - 30.0f) / 30.0f, 0, 1);
  return u;
}

// ---------------------------------------------------------------------------------------------------------------
// string and tail = Verlet chains
void chainInit(Pt* p, int n, float x0, float y0, float x1, float y1) {
  for (int i = 0; i < n; i++) {
    float f = (float)i / (n - 1);
    p[i].x = p[i].ox = x0 + (x1 - x0) * f; p[i].y = p[i].oy = y0 + (y1 - y0) * f;
  }
}
void relax(Pt* p, int n, float seg, bool pinLast, int iters) {
  for (int it = 0; it < iters; it++)
    for (int i = 0; i < n - 1; i++) {
      float dx = p[i + 1].x - p[i].x, dy = p[i + 1].y - p[i].y, d = sqrtf(dx * dx + dy * dy);
      if (d < 1e-4f) continue;
      float diff = (d - seg) / d, w0 = i == 0 ? 0.0f : 1.0f, w1 = (i == n - 2 && pinLast) ? 0.0f : 1.0f, s = w0 + w1;
      if (s == 0) continue;
      p[i].x += dx * diff * w0 / s; p[i].y += dy * diff * w0 / s;
      p[i + 1].x -= dx * diff * w1 / s; p[i + 1].y -= dy * diff * w1 / s;
    }
}

// The dog holds the kite standing in his paw (DOGKITE 22x41: frames 0..2 standing with a slight tug, 3..18 walking with the paw forward);
// a fallen kite he takes on all fours in his mouth
constexpr int KITE_HOLD = 3, KITE_WALK0 = 3, KITE_WALK_N = 16;
bool dogStands() { return k.mode != M_FALLEN; }
int holdFrame() {                                // calm holding, slowly
  static const uint8_t SEQ[] = {1, 1, 1, 1, 2, 2, 1, 1, 0, 0};
  return SEQ[(int)(tick / 6) % (int)sizeof(SEQ)];
}
float handOff() { return dogStands() ? 9.0f : 13.0f; }
float handX() { return dog.x + dog.hOff; }
float handY() {
  static const uint8_t PAW_UP[KITE_HOLD] = {20, 24, 27};      // paw height above the ground in the standing frames
  return (float)(GY - (!dogStands() ? 15 : dog.walk ? 24 : PAW_UP[holdFrame()]));
}

void kiteVerts(float* vx, float* vy) {           // top, right, bottom, left vertex (rotation by k.ang)
  static const float lx[4] = {0, 6.5f, 0, -6.5f}, ly[4] = {-9, -2, 8.5f, -2};
  float c = cosf(k.ang), s = sinf(k.ang);
  for (int i = 0; i < 4; i++) { vx[i] = k.x + lx[i] * c - ly[i] * s; vy[i] = k.y + lx[i] * s + ly[i] * c; }
}

void chainsStep() {
  float hx = handX(), hy = handY();
  float c = cosf(k.ang), s = sinf(k.ang);
  float tx = k.x + 0 * c - 3 * s, ty = k.y + 0 * s + 3 * c;        // string attachment a bit below the kite centre
  float dx = tx - hx, dy = ty - hy, d = sqrtf(dx * dx + dy * dy);
  float cl = fminf(k.len * 1.012f, d * 1.05f + 4);                  // a slackened string never shortens below the span, but does not drop in a heap
  float seg = cl / (NS - 1);
  for (int i = 1; i < NS - 1; i++) {
    float vx = (str[i].x - str[i].ox) * 0.97f, vy = (str[i].y - str[i].oy) * 0.97f;
    str[i].ox = str[i].x; str[i].oy = str[i].y;
    str[i].x += vx + windAt(str[i].y) * 14.0f * DT * DT; str[i].y += vy + 60.0f * DT * DT;
  }
  str[0].x = str[0].ox = hx; str[0].y = str[0].oy = hy;
  str[NS - 1].x = str[NS - 1].ox = tx; str[NS - 1].y = str[NS - 1].oy = ty;
  relax(str, NS, seg, true, 10);
  // tail: from the lower corner of the kite, waves with the kite movement and the wind
  float vxs[4], vys[4];
  kiteVerts(vxs, vys);
  tail[0].x = tail[0].ox = vxs[2]; tail[0].y = tail[0].oy = vys[2];
  float t = tick * DT, w = windAt(k.y);
  for (int i = 1; i < NT; i++) {
    float vx = (tail[i].x - tail[i].ox) * 0.93f, vy = (tail[i].y - tail[i].oy) * 0.93f;
    tail[i].ox = tail[i].x; tail[i].oy = tail[i].y;
    tail[i].x += vx + (w * 40.0f + sinf(t * 7.0f + i * 0.9f) * 26.0f) * DT * DT;
    tail[i].y += vy + 90.0f * DT * DT;
  }
  relax(tail, NT, 4.5f, false, 4);
}

void tether() {                              // kite on the string: no further than len
  float hx = handX(), hy = handY();
  float dx = k.x - hx, dy = k.y - hy, d = sqrtf(dx * dx + dy * dy);
  if (d > k.len && d > 0.01f) {
    float nx = dx / d, ny = dy / d;
    k.x = hx + nx * k.len; k.y = hy + ny * k.len;
    float vn = k.vx * nx + k.vy * ny;
    if (vn > 0) { k.vx -= vn * nx; k.vy -= vn * ny; }
  }
}

void startTumble(int ticks, float kick) {
  k.mode = M_TUMBLE; k.timer = ticks;
  k.spin = kick >= 0 ? 9.0f : -9.0f;
  k.vx += kick; k.vy += 8;
}

void relaunch() {                            // the dog lifted the kite and tossed it up
  float hx = handX(), hy = handY();
  k.mode = M_FLY; k.len = LEN_START; k.timer = 0; k.cool = 45; k.snagCool = 90;
  k.x = hx + (dog.dir > 0 ? 8 : -8); k.y = hy - 28; k.vx = 0; k.vy = -10; k.ang = 0; k.spin = 0;
  dog.pick = 0;
  chainInit(str, NS, hx, hy, k.x, k.y + 3);
  chainInit(tail, NT, k.x, k.y + 8, k.x, k.y + 8 + 4.5f * (NT - 1));
}

void doWin() {
  phase = P_END; endTick = 0;
  starN = nGot >= nBow ? 3 : nGot * 2 >= nBow ? 2 : 1;
}

// ---------------------------------------------------------------------------------------------------------------
void addStream(float x, float slope, float h0, float h1, float half, int dir) {      // heights above the ground: h0 bottom, h1 top
  if (nSt >= MAXS) return;
  st[nSt++] = Stream{x, slope, (float)GY - h0, (float)GY - h1, half, 0, 0, frand(0, 6.28f), 0, (int8_t)dir, false, true};
}

// The sky = a chain of rising streams from the ground to the sun: each next one starts OVERLAP lower than the previous one ends, and elsewhere,
// so one has to cross from one to the other (in neutral air the kite slowly sinks). Between them sometimes a sinking stream.
void placeLevel() {
  nSt = 0;
  float hb[MAXS];                            // bottoms of the rising streams (heights above the ground) in order from the bottom
  int nUp = 0;
  float hTop = (float)GY - (CLOUD_Y + 2);
  float b = 4, x = L->tree ? frand(52, 62) : clampf(dogStart + (rnd() & 1 ? 1 : -1) * frand(14, 24), 30, 98);
  for (int n = 0;; n++) {
    float top = b + frand(90, 125) + L->dmax * L->sinkN / 25.0f;
    bool last = top > hTop - 55 || nSt >= MAXS - 3;
    if (last) top = hTop;
    float slope = 0;
    if (L->lean && !last && n > 0) {
      float off = frand(10, 22) * (rnd() & 1 ? 1 : -1);
      if (x + off < 22 || x + off > 106) off = -off;
      slope = off / (top - b);
    }
    addStream(x, slope, b, top, L->half, 1);
    hb[nUp++] = b;
    Stream& s = st[nSt - 1];
    if (L->sway && n > 0) { s.amp = frand(4, 8); s.w = frand(0.5f, 0.9f); }
    if (L->pulse && n > 0 && !last && n % 3 == 2) s.pulse = true;
    if (last) { cloudX = x; break; }
    // next stream: d to the side; overlap = how much the kite loses crossing in neutral air + reserve. A sinking stream between them
    // takes only the top 30 px of the overlap: whoever flies out only from the top loses extra height, whoever flies out earlier passes under it.
    bool sink = L->sinks && rnd() % 10 < 6 && !(L->pulse && (n + 1) % 3 == 2);   // no sinking stream before a pulsing one
    float d = frand(L->dmin, L->dmax);
    float ov = OVERLAP + d * L->sinkN / 25.0f + (sink ? 26 : 0), nb = top - ov;
    float xa = x + slope * (top - ov * 0.5f - b);        // centre of this stream in the crossing band
    int side = rnd() & 1 ? 1 : -1;
    if (xa + side * d < 30 || xa + side * d > 98) side = -side;
    if (L->tree && nb < 100) side = -1;                  // low down one does not go right towards the tree
    float nx = clampf(xa + side * d, 30, 98);
    if (sink) addStream((xa + nx) * 0.5f, 0, top - 30, top + 8, fminf(9.0f, fabsf(nx - xa) * 0.5f - L->half * 0.6f), -1);
    b = nb; x = nx;
  }
  // rain cloud: above a separate part of the middle stream, just below the bottom of the next one (crossings stay free); the kite
  // under it does not rise in the stream until the cloud passes
  rainH = nUp >= 3 ? hb[nUp / 2 + 1] - 10 : (float)L->rainH0;
  // bows: beside a rising stream in neutral air (for a bow one has to fly out of the stream and come back)
  float hmin = 60.0f, hmax = hTop - 40;
  for (int i = 0; i < nBow; i++) {
    float h = hmin + (i + 0.5f) * (hmax - hmin) / nBow + frand(-12, 12);
    if (L->rain && h > rainH - RAIN_LEN - 25 && h < rainH + 22) h = rainH + 34;       // not into the rain column
    float y = (float)GY - h, cx = 64;
    for (int j = 0; j < nSt; j++) if (st[j].dir > 0 && y < st[j].y0 - 10 && y > st[j].y1 + 10) { cx = st[j].x + st[j].slope * (st[j].y0 - y); break; }
    float off = frand(24, 32) * (rnd() & 1 ? 1 : -1);
    for (int tr = 0; tr < 2; tr++) {
      bool bad = cx + off < 16 || cx + off > 106;
      for (int j = 0; j < nSt && !bad; j++)
        if (st[j].dir > 0 && y < st[j].y0 && y > st[j].y1 && fabsf(cx + off - (st[j].x + st[j].slope * (st[j].y0 - y))) < st[j].half + 10) bad = true;
      if (!bad) break;
      off = -off;
    }
    float bx = clampf(cx + off, 16, 106);
    if (L->tree && h < 80 && bx > TREE_X - 28) bx = clampf(cx - fabsf(off), 16, 106);
    bow[i] = Bow{bx, y, false};
  }
  for (int i = 0; i < nBird; i++) {
    float h = 150 + ((float)(i) + 0.5f) * ((float)WH - 300) / nBird + frand(-15, 15);
    bird[i].baseY = bird[i].y = GY - h;
    bird[i].dir = rnd() & 1 ? 1 : -1;
    bird[i].v = frand(22, 34);
    bird[i].x = bird[i].dir > 0 ? -14 : 142;
    bird[i].wait = (int)frand(30, 160) + i * 40;
  }
  streamsTick();
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------
void init(int level, uint32_t seed) {
  rng = seed * 2654435761u | 1;
  for (int i = 0; i < 5; i++) rnd();
  L = &LEVELS[level < 0 ? 0 : level > 4 ? 4 : level];
  WH = L->wh; GY = WH - 10;
  nBow = L->bows; nBird = L->birds;
  buildMask(mRain, C_RAIN, 5, 24, 14, 9);
  buildMask(mDec, C_DEC, 3, 16, 9, 6);
  buildMask(mCrown, C_CROWN, 3, 17, 15, 12);
  wdir = rnd() & 1 ? 1 : -1; ph1 = frand(0, 6.28f); ph2 = frand(0, 6.28f);
  dogStart = L->tree ? frand(40, 60) : frand(40, 88);
  rc.x = frand(10, 110); rc.v = (rnd() & 1 ? 1 : -1) * 14.0f;
  placeLevel();
  nDecor = 4;
  for (int i = 0; i < nDecor; i++) {
    decor[i].y = frand(110, (float)GY - 60); decor[i].x = frand(-10, 138); decor[i].v = frand(2, 5) * (rnd() & 1 ? 1 : -1); decor[i].flip = rnd() & 1;
    // avoid the bands of the events and the wire
    for (int tr = 0; tr < 8 && L->rain && fabsf(decor[i].y - rainTop()) < 30; tr++) decor[i].y = frand(110, (float)GY - 60);   // not into the rain cloud
  }
  for (auto& t : tuft) { t.x = (int)frand(2, 124); t.h = 2 + (int)(rnd() % 3); }
  for (auto& p : pebble) { p.x = (int)frand(1, 126); p.y = 3 + (int)(rnd() % 6); }
  for (int i = 0; i < 14; i++) { rainPh[i] = (int)(rnd() % 100); rainDx[i] = (int)frand(-21, 21); }
  for (auto& d : dash) { d.x = frand(0, 128); d.y = frand(4, 124); d.sp = frand(0.7f, 1.3f); }
  for (auto& l : leaf) { l.x = frand(0, 128); l.y = frand(4, 124); l.ph = frand(0, 6.28f); }
  memset(spark, 0, sizeof spark);
  dogMax = L->tree ? TREE_X - 32 : 114;
  dogMin = L->wire ? WIRE_X1 + 8 : 26;       // the dog does not go under the wire (the post stands in his way)
  dog.x = dogStart; dog.dir = 1; dog.anim = 0; dog.hOff = 5; dog.pick = 0;
  tick = 0; endTick = 0; starN = 0; nFalls = 0; nGot = 0; k.wasRain = 0; k.inLift = 0; k.outT = 100;
  phase = P_PLAY;
  relaunch();
  k.cool = 0; k.snagCool = 120;      // a moment after the start the tree cannot be hit by mistake
  cam = camMax();
  chainsStep();
}

bool finished() { return phase == P_END && endTick > 5600 / TICK_MS; }
int stars() { return starN; }
int falls() { return nFalls; }
int bowsGot() { return nGot; }
int bowsTotal() { return nBow; }
void debugEnd() {
  if (phase != P_PLAY) return;
  for (int i = 0; i < nBow; i++) bow[i].got = true;
  nGot = nBow; doWin();
}

void view(View& v) {
  v.kx = k.x; v.ky = k.y; v.vx = k.vx; v.vy = k.vy; v.hx = handX(); v.hy = handY(); v.len = k.len; v.wind = windAt(k.y); v.camY = cam;
  v.mode = k.mode; v.groundY = (float)GY; v.worldH = (float)WH; v.dogMaxX = dogMax;
  v.nBows = nBow; for (int i = 0; i < nBow; i++) { v.bowX[i] = bow[i].x; v.bowY[i] = bow[i].y; v.bowGot[i] = bow[i].got; }
  v.cloudX = cloudX; v.cloudY = CLOUD_Y;
  v.nBirds = nBird; for (int i = 0; i < nBird; i++) { v.birdX[i] = bird[i].x; v.birdY[i] = bird[i].y; v.birdV[i] = bird[i].dir * bird[i].v; }
  v.rain = L->rain; v.rainX = rc.x; v.rainY = rainTop(); v.rainLen = RAIN_LEN; v.rainHalf = 24; v.rainV = rc.v;
  v.sinkN = L->sinkN; v.cushH = CUSH_H;
  v.nSt = nSt;
  for (int i = 0; i < nSt; i++) {
    const Stream& s = st[i];
    v.sX[i] = stCenter(s, clampf(k.y, s.y1, s.y0)); v.sY0[i] = s.y0; v.sY1[i] = s.y1; v.sHalf[i] = s.half; v.sDir[i] = s.dir; v.sOn[i] = s.on; v.sLeft[i] = s.on ? stLeft(s) : 0;
  }
  v.wire = L->wire; v.wireY = (float)(GY - L->wireH); v.wireX0 = WIRE_X0; v.wireX1 = WIRE_X1;
  v.tree = L->tree; v.treeX = TREE_X; v.crownY = (float)(GY - 26);
}

// ---------------------------------------------------------------------------------------------------------------
namespace {

void updateParticles() {
  for (int i = 0; i < 16; i++) {
    Dash& d = dash[i];
    float w = windAt(cam + d.y);
    d.x += w * 55.0f * d.sp * DT;
    if (d.x > 132) { d.x = -6 - frand(0, 20); d.y = frand(4, 124); }
    if (d.x < -10) { d.x = 134 + frand(0, 20); d.y = frand(4, 124); }
  }
  float t = tick * DT;
  for (auto& l : leaf) {
    float w = windAt(cam + l.y);
    l.x += w * 42.0f * DT; l.y += (sinf(t * 3.0f + l.ph) * 7.0f + 5.0f) * DT;
    if (l.x > 132 || l.x < -6 || l.y > 128) { l.x = w > 0 ? -4.0f : 130.0f; l.y = frand(0, 100); }
  }
}

void endStep() {
  endTick++;
  float side = cloudX < 64 ? 1.0f : -1.0f;                 // the kite hovers beside the sun on the side where there is room
  float tx = clampf(cloudX + side * 28, 14, 112), ty = CLOUD_Y + 6 + sinf(endTick * 0.2f) * 2.5f;
  k.vx = (tx - k.x) * 0.1f / DT; k.vy = (ty - k.y) * 0.1f / DT;
  k.x += (tx - k.x) * 0.1f; k.y += (ty - k.y) * 0.1f;
  k.ang += (clampf((k.x - handX()) / 300.0f, -0.4f, 0.4f) + sinf(endTick * 0.25f) * 0.12f - k.ang) * 0.2f;
  k.len = fmaxf(k.len, sqrtf((k.x - handX()) * (k.x - handX()) + (k.y - handY()) * (k.y - handY())) + 3);
  dog.pick = 0;
  chainsStep();
  updateParticles();
  // a moment of focus on the kite at the sun, then the camera slides down to the dog and the cat
  cam += ((endTick < 45 ? clampf(k.y - 50, 0, camMax()) : camMax()) - cam) * 0.08f;
  for (auto& s : spark) if (s.t > 0) s.t--;
}

}  // namespace

uint32_t step(int tx, bool dive) {
  uint32_t ev = 0;
  tick++;
  if (phase == P_END) { endStep(); return 0; }

  // --- inputs ---
  float tf = 0;
  int a = abs(tx);
  if (a > TILT_DEAD) tf = fminf(1.0f, (a - TILT_DEAD) / (float)(TILT_FULL - TILT_DEAD));
  if (tx < 0) tf = -tf;
  if (k.cool > 0) k.cool--;
  if (k.snagCool > 0) k.snagCool--;

  // --- the rain cloud drifts back and forth ---
  if (L->rain) { rc.x += rc.v * DT; if (rc.x < -6) rc.v = fabsf(rc.v); if (rc.x > 134) rc.v = -fabsf(rc.v); }
  streamsTick();

  // --- birds ---
  for (int i = 0; i < nBird; i++) {
    Bird& b = bird[i];
    if (b.wait > 0) { if (--b.wait == 0) { b.dir = rnd() & 1 ? 1 : -1; b.v = frand(22, 34); b.x = b.dir > 0 ? -14 : 142; b.y = b.baseY + frand(-22, 22); } continue; }
    b.x += b.dir * b.v * DT;
    if (b.x < -16 || b.x > 144) b.wait = (int)frand(20, 120);
  }

  if (k.mode == M_FLY) {
    float wk = windAt(k.y), upF, downF;
    bool rain;
    float u = airUp(k.x, k.y, dive, upF, downF, rain);
    if (upF > 0.5f) {                        // flew into a rising stream (sound only after a longer pause)
      if (++k.inLift == 5 && k.outT > 20) ev |= EV_LIFT;
      if (k.inLift >= 5) k.outT = 0;
      if (k.inLift > 1000) k.inLift = 1000;
    } else { k.inLift = 0; if (k.outT < 1000) k.outT++; }
    bool bad = rain || downF > 0.5f;
    if (bad && !k.wasRain) ev |= EV_RAIN;
    k.wasRain = bad;
    float ax = TILT_A * tf + DRAG * (WIND_V * wk - k.vx);
    float ay = KV * (-u - k.vy);             // the kite takes over the vertical speed of the air it is in
    k.vx += ax * DT; k.vy += ay * DT;
    k.x += k.vx * DT; k.y += k.vy * DT;
    float hx = handX(), hy = handY();        // the string is let out and reeled in by the dog himself
    k.len = fmaxf(LEN_MIN, sqrtf((k.x - hx) * (k.x - hx) + (k.y - hy) * (k.y - hy)) + 1.0f);
    k.ang += (atan2f(k.x - handX(), handY() - k.y) * 0.8f + clampf(k.vx * 0.012f, -0.3f, 0.3f) - k.ang) * 0.2f;
  } else if (k.mode == M_TUMBLE) {
    float ax = DRAG * (0 - k.vx) * 0.5f, ay = FALL_G - DRAG * k.vy;
    k.vx += ax * DT; k.vy += ay * DT;
    k.x += k.vx * DT; k.y += k.vy * DT;
    tether();
    k.ang += k.spin * DT; k.spin *= 0.985f;
    if (k.timer < 1000000 && --k.timer <= 0) {
      k.mode = M_FLY; k.cool = 30;
      k.len = fminf(k.len, sqrtf((k.x - handX()) * (k.x - handX()) + (k.y - handY()) * (k.y - handY())) + 8);
      while (k.ang > 3.14159f) k.ang -= 6.28318f;
      while (k.ang < -3.14159f) k.ang += 6.28318f;
    }
  }
  if (k.mode != M_FALLEN) {
    if (k.x < XMIN) { k.x = XMIN; if (k.vx < 0) k.vx = 0; }
    if (k.x > XMAX) { k.x = XMAX; if (k.vx > 0) k.vx = 0; }
    if (k.y < 9) { k.y = 9; if (k.vy < 0) k.vy = 0; }
    if (k.y > GY - 9) {                      // landed on the ground
      k.mode = M_FALLEN; k.y = (float)GY - 5; k.vx = k.vy = 0; k.ang = k.x > handX() ? 1.3f : -1.3f; k.timer = 0;
      if (L->tree) k.x = fminf(k.x, TREE_X - 34);
      nFalls++; ev |= EV_FALL;
    }
  }

  if (k.mode != M_FALLEN) {
    // --- bows ---
    for (int i = 0; i < nBow; i++) {
      if (bow[i].got || fabsf(bow[i].x - k.x) > 11 || fabsf(bow[i].y - k.y) > 12) continue;
      bow[i].got = true; nGot++; ev |= EV_BOW;
      for (auto& s : spark) if (s.t <= 0) { s = Spark{bow[i].x, bow[i].y, 14}; break; }
    }
    // --- birds ---
    if (k.mode == M_FLY && k.cool == 0)
      for (int i = 0; i < nBird; i++) {
        Bird& b = bird[i];
        if (b.wait > 0 || fabsf(b.x - k.x) > 11 || fabsf(b.y - k.y) > 9) continue;
        startTumble(BIRD_TUMBLE, b.dir * 30.0f); ev |= EV_BIRD; k.cool = 50;
        break;
      }
    // --- wire: kite and string ---
    if (L->wire && k.mode == M_FLY && k.cool == 0) {
      bool hit = k.x > WIRE_X0 - 5 && k.x < WIRE_X1 + 5 && fabsf(k.y - wireYAt(k.x)) < 8;
      float hy = handY(), hx = handX(), wy = (float)(GY - L->wireH) + 2.0f;
      if (!hit && k.y < wy && hy > wy) {
        float f = (hy - wy) / (hy - k.y), x = hx + (k.x - hx) * f;
        hit = x > WIRE_X0 - 1 && x < WIRE_X1 + 1;
      }
      if (hit) { startTumble(WIRE_TUMBLE, k.x < (WIRE_X0 + WIRE_X1) * 0.5f ? 25.0f : -25.0f); ev |= EV_WIRE; k.cool = 60; }
    }
    // --- tree: the crown catches the string ---
    if (L->tree && k.mode == M_FLY && k.snagCool == 0) {
      bool hit = inCrown(k.x, k.y);
      float hx = handX(), hy = handY();
      for (int i = 1; i <= 16 && !hit; i++) { float f = i / 16.0f; hit = inCrown(hx + (k.x - hx) * f, hy + (k.y - hy) * f); }
      if (hit) { startTumble(1 << 24, -35.0f); k.vy = 0; ev |= EV_SNAG; }
    }
    // --- sun = goal ---
    if (k.mode == M_FLY && fabsf(k.x - cloudX) < 20 && k.y < CLOUD_Y + 16) { doWin(); ev |= EV_WIN; }
  }

  // --- dog ---
  bool flying = k.mode != M_FALLEN;
  if (flying) {
    dog.pick = 0;
    float tgt = clampf(k.x, dogMin, dogMax), d = tgt - dog.x;
    dog.walk = fabsf(d) > 6;
    if (dog.walk) { dog.x += (d > 0 ? 1 : -1) * DOG_V * DT; dog.anim++; }
    if (k.x > dog.x + 6) dog.dir = 1; else if (k.x < dog.x - 6) dog.dir = -1;
  } else {
    float d = k.x - handX();                 // the dog runs until his muzzle reaches the kite
    k.timer++;
    dog.walk = fabsf(d) > 5;
    if (dog.walk) { dog.x += (d > 0 ? 1 : -1) * DOG_RUN * DT; dog.dir = d > 0 ? 1 : -1; dog.anim += 2; }
    else if (k.timer > 12) {
      if (++dog.pick > 14) { relaunch(); ev |= EV_RELAUNCH; }
    }
  }
  dog.hOff += clampf(dog.dir * handOff() - dog.hOff, -3.0f, 3.0f);
  if (k.mode == M_FALLEN && dog.pick > 0) { k.x = handX(); k.y = handY() - 4; }      // the dog holds it

  chainsStep();
  updateParticles();
  for (auto& s : spark) if (s.t > 0) s.t--;
  cam += (clampf(k.y - 50, 0, camMax()) - cam) * 0.12f;
  return ev;
}

// ---------------------------------------------------------------------------------------------------------------
namespace {

int sy(float wy) { return (int)floorf(wy - cam + 0.5f); }

void drawSky() {
  float wk = windAt(k.y), aw = fabsf(wk);
  int active = 3 + (int)(13 * fminf(1.0f, aw));      // stronger gust = more dashes
  for (int i = 0; i < active && aw > 0.05f; i++) {
    const Dash& d = dash[i];
    float w = windAt(cam + d.y);
    int l = 2 + (int)(fabsf(w) * 5.5f);
    int x = (int)d.x, y = (int)d.y;
    hline(w > 0 ? x - l : x, w > 0 ? x : x + l, y);
  }
  if (aw > 0.12f)
    for (const Leaf& l : leaf) {
      int x = (int)l.x, y = (int)l.y;
      px(x, y, true); px(x + 1, y, true); px(x + ((tick / 5 + (int)(l.ph * 3)) & 1), y + 1, true);
    }
  for (int i = 0; i < nDecor; i++) {
    const Decor& d = decor[i];
    float x = d.x + d.v * tick * DT;
    x = fmodf(x + 400.0f, 180.0f) - 25.0f;              // it drifts and one that goes out comes back from the other side
    int yy = sy(d.y) - 9;
    if (yy < -16 || yy > 127) continue;
    blitMask(mDec, (int)x - 16, yy, false, d.flip);
  }
}

void chevron(int x, int y, bool up) {                   // arrow ^ (rises) / v (sinks), 5 px wide
  int s = up ? 1 : -1;
  px(x, y, true); px(x - 1, y + s, true); px(x + 1, y + s, true); px(x - 2, y + 2 * s, true); px(x + 2, y + 2 * s, true);
}

// Air streams: arrows floating up (rising) / down (sinking); a pulsing stream that is not blowing now shows only dots on its axis
void drawStreams() {
  float t = tick * DT;
  for (int i = 0; i < nSt; i++) {
    const Stream& s = st[i];
    if (sy(s.y1) > 127 || sy(s.y0) < 0) continue;
    float len = s.y0 - s.y1;
    if (!s.on) {
      for (float y = s.y0 - 6; y > s.y1; y -= 12) { int Y = sy(y); if (Y >= 0 && Y < 128) px((int)stCenter(s, y), Y, true); }
      continue;
    }
    // the dotted stream edges are not drawn (user 2026-11-17: the arrows are enough)
    int n = (int)(len / 13) + 1;
    bool fade = s.pulse && stLeft(s) < 1.2f;             // a pulsing stream is about to stop: the arrows thin out
    float sp = (s.dir > 0 ? 26.0f : 34.0f) / len;
    for (int j = 0; j < n; j++) {
      float frac = fmodf((float)j / n + t * sp, 1.0f);
      float y = s.dir > 0 ? s.y0 - frac * len : s.y1 + frac * len;
      int Y = sy(y);
      if (Y < -2 || Y > 129 || (fade && (j & 1))) continue;
      float u = (float)((j * 7) % 5 - 2) * 0.24f * s.half;
      chevron((int)(stCenter(s, y) + u), Y, s.dir > 0);
    }
  }
}

void drawRainCloud() {
  if (!L->rain) return;
  int x = (int)rc.x, y = sy(rainTop());
  for (int i = 0; i < 14; i++) {                        // rain dashes
    float frac = fmodf((rainPh[i] + tick * 2.7f) / 100.0f, 1.0f);
    int yy = y + 11 + (int)(frac * (RAIN_LEN - 3)), xx = x + rainDx[i];
    vline(xx, yy, yy + 2);
  }
  blitMask(mRain, x - 24, y - 14, true);
}

void drawWire() {
  if (!L->wire) return;
  for (int x = (int)WIRE_X0; x <= (int)WIRE_X1; x++) px(x, sy(wireYAt((float)x)), true);
  int top = GY - L->wireH;
  for (int p = 0; p < 2; p++) {
    int x = (int)(p ? WIRE_X1 : WIRE_X0);
    int y0 = sy((float)top) - 5, y1 = sy((float)GY);
    vline(x, y0, y1);                                   // column
    hline(x - 3, x + 3, y0 + 1);                        // crossbar
    px(x - 3, y0 + 2, true); px(x + 3, y0 + 2, true);   // insulators
  }
}

void drawTree() {
  if (!L->tree) return;
  int cy = sy((float)(GY - 26)), by = sy((float)GY);
  vline((int)TREE_X - 2, cy + 6, by); vline((int)TREE_X + 2, cy + 6, by);
  blitMask(mCrown, (int)TREE_X - 17, cy - 15, false);
  px((int)TREE_X - 5, cy - 1, true); px((int)TREE_X + 4, cy + 2, true); px((int)TREE_X, cy - 6, true);
}

void drawGround() {
  int g = sy((float)GY);
  if (g > 127) return;
  hline(0, 127, g + 1);
  for (auto& t : tuft) { int y = g + 1; vline(t.x, y - t.h, y - 1); px(t.x - 1, y - t.h + 1, true); px(t.x + 1, y - t.h + 1, true); }
  for (auto& p : pebble) px(p.x, g + 1 + p.y, true);
}

void drawKite() {
  float vx[4], vy[4];
  kiteVerts(vx, vy);
  int X[4], Y[4];
  for (int i = 0; i < 4; i++) { X[i] = (int)floorf(vx[i] + 0.5f); Y[i] = sy(vy[i]); }
  // fill with black (scanline across the convex quadrilateral), then a black border and white edges
  int ymin = Y[0], ymax = Y[0];
  for (int i = 1; i < 4; i++) { if (Y[i] < ymin) ymin = Y[i]; if (Y[i] > ymax) ymax = Y[i]; }
  for (int y = ymin; y <= ymax; y++) {
    int xl = 1000, xr = -1000;
    for (int i = 0; i < 4; i++) {
      int j = (i + 1) & 3, ya = Y[i], yb = Y[j];
      if ((y < ya && y < yb) || (y > ya && y > yb) || ya == yb) { if (ya == yb && y == ya) { xl = X[i] < xl ? X[i] : xl; xr = X[i] > xr ? X[i] : xr; xl = X[j] < xl ? X[j] : xl; xr = X[j] > xr ? X[j] : xr; } continue; }
      int x = X[i] + (X[j] - X[i]) * (y - ya) / (yb - ya);
      if (x < xl) xl = x;
      if (x > xr) xr = x;
    }
    if (xl <= xr) hline(xl, xr, y, false);
  }
  for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; rimLine(X[i], Y[i], X[j], Y[j]); }
  line(X[0], Y[0], X[2], Y[2]); line(X[1], Y[1], X[3], Y[3]);          // cross sticks
}

void drawTail() {
  for (int i = 0; i < NT - 1; i++) line((int)tail[i].x, sy(tail[i].y), (int)tail[i + 1].x, sy(tail[i + 1].y));
  for (int i = 2; i < NT; i += 2) {                     // bows on the tail
    int x = (int)tail[i].x, y = sy(tail[i].y);
    px(x - 2, y - 1, true); px(x - 2, y + 1, true); px(x + 2, y - 1, true); px(x + 2, y + 1, true);
    px(x - 1, y, true); px(x, y, true); px(x + 1, y, true); px(x - 2, y, true); px(x + 2, y, true);
  }
}

void drawSun(int cx, int cy, bool happy) {             // smiling sun; after the win it laughs more and the rays spin
  constexpr int R = 10;
  for (int dy = -R; dy <= R; dy++)
    for (int dx = -R; dx <= R; dx++) if (dx * dx + dy * dy <= R * R + R / 2) px(cx + dx, cy + dy, true);
  for (int i = 0; i < 8; i++) {
    float a = i * 0.7854f + (happy ? tick * 0.08f : 0.0f), c = cosf(a), sn = sinf(a);
    int r0 = R + 3, r1 = R + (((i + tick / 10) & 1) ? 6 : 8);
    line(cx + (int)(c * r0), cy + (int)(sn * r0), cx + (int)(c * r1), cy + (int)(sn * r1));
  }
  for (int e = -1; e <= 1; e += 2) { px(cx + e * 4, cy - 3, false); px(cx + e * 4, cy - 2, false); px(cx + e * 4 - (e < 0), cy - 3, false); px(cx + e * 4 - (e < 0), cy - 2, false); }
  for (int dx = -4; dx <= 4; dx++) px(cx + dx, cy + 2 + (int)((16 - dx * dx) * (happy ? 0.25f : 0.15f)), false);
}

void drawHud() {
  for (int i = 0; i < nBow; i++) {
    int x = 5 + i * 9;
    if (bow[i].got) blit(BOW_S, x, 6, false); else px(x, 3, true);
  }
  // height gauge on the right: dashed vertical line, marker = kite, a small cloud at the top
  int y0 = 12, y1 = 120;
  for (int y = y0; y <= y1; y += 4) px(126, y, true);
  hline(123, 127, y0 - 1);
  float h = clampf((float)(GY - k.y) / (float)(GY - CLOUD_Y), 0, 1);
  int my = y1 - (int)(h * (y1 - y0));
  for (int dy = -1; dy <= 1; dy++) hline(124, 128 - 1, my + dy, true);
  px(123, my, true);
}

}  // namespace

void draw(uint8_t* buf) {
  fb = buf;
  memset(buf, 0, 2048);
  drawSky();
  drawStreams();
  drawRainCloud();
  drawWire();
  drawTree();
  // sun at the top (goal)
  {
    int cy = sy(CLOUD_Y);
    if (cy > -24 && cy < 152) drawSun((int)cloudX, cy, phase == P_END);
  }
  for (int i = 0; i < nBow; i++) {
    if (bow[i].got) continue;
    int bob = (tick / 8 + i) % 2 ? 1 : 0;
    blit(BOW, (int)bow[i].x, sy(bow[i].y) + 3 + bob, false);
  }
  for (int i = 0; i < nBird; i++) {
    if (bird[i].wait > 0) continue;
    blit((tick / 4) & 1 ? BIRD_A : BIRD_B, (int)bird[i].x, sy(bird[i].y) + 2, bird[i].dir > 0);
  }
  for (auto& s : spark) {
    if (s.t <= 0) continue;
    int r = (14 - s.t) / 2 + 3, x = (int)s.x, y = sy(s.y);
    px(x - r, y, true); px(x + r, y, true); px(x, y - r, true); px(x, y + r, true);
    px(x - r + 1, y - 1, s.t & 1); px(x + r - 1, y + 1, s.t & 1);
  }
  drawGround();
  // dog
  {
    int by = sy((float)GY) + 1;
    int hop = (k.mode == M_FALLEN && dog.pick > 0 && dog.pick < 8) ? -2 : 0;
    if (phase == P_END && (endTick / 5) % 2 == 0) hop = -2;
    if (dogStands()) {
      int fr = dog.walk ? KITE_WALK0 + (dog.anim / 3) % KITE_WALK_N : holdFrame();
      blitBits(DOGKITE_bits, DOGKITE_W, DOGKITE_H, fr, (int)dog.x, by + hop, dog.dir > 0);
    } else {
      blitDog(dog.walk ? 1 + (dog.anim / 3) % 8 : 0, (int)dog.x, by + hop, dog.dir > 0);
    }
  }
  // string (after the dog, so that it starts at the mouth)
  for (int i = 0; i < NS - 1; i++) line((int)floorf(str[i].x + 0.5f), sy(str[i].y), (int)floorf(str[i + 1].x + 0.5f), sy(str[i + 1].y));
  drawKite();
  drawTail();
  drawHud();
  if (phase == P_END && endTick > 75) {          // stars: earned ones full and blinking, the others only an outline
    for (int i = 0; i < 3; i++) {
      bool got = i < starN && endTick > 75 + (i + 1) * 14;
      int cx = 42 + i * 22, cy = 44 - (got && (endTick / 6 + i) % 4 == 0 ? 2 : 0);
      for (int dy = -11; dy <= 11; dy++) hline(cx - 11, cx + 11, cy + dy, false);
      bigStar(cx, cy, 9, got);
    }
  }
}

}  // namespace kite
