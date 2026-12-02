// Core of the minigame "Hens" (Slepice) - see hens_core.h. There are few animals (up to 14), so float; drawing straight into the buffer.
// Coordinates in screen px, an animal's position = centre at the feet.

#include "games/hens/hens_core.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "games/hens/dog_iso_se.h"   // isometric dog (Pixellab character, see assets/README.md "Slepice")
#include "games/hens/dog_iso_ne.h"
#include "games/hens/dog_iso_s.h"
#include "games/hens/dog_iso_n.h"
#include "games/hens/hens_hen_se.h"       // hens, chicks and fox: Pixellab characters, see assets/README.md "Slepice"
#include "games/hens/hens_hen_ne.h"
#include "games/hens/hens_hen_s.h"
#include "games/hens/hens_hen_n.h"
#include "games/hens/hens_hen_se_peck.h"
#include "games/hens/hens_chick_se.h"
#include "games/hens/hens_chick_ne.h"
#include "games/hens/hens_chick_s.h"
#include "games/hens/hens_chick_n.h"
#include "games/hens/hens_fox_se.h"
#include "games/hens/hens_fox_ne.h"
#include "games/hens/hens_fox_s.h"
#include "games/hens/hens_fox_n.h"

namespace hens {

namespace {

// --- yard ---
constexpr int X0 = 4, X1 = 99, Y0 = 18, Y1 = 122;   // how far the animals may go (X1 = fence with the gate)
constexpr int GATE_Y = 72;                          // gate centre
constexpr int MAX_HENS = 14;

// --- difficulty: hens, chicks, gate height, obstacles, fox ---
struct Level { uint8_t hens, chicks, gate; bool obst, fox; };
const Level LEVELS[5] = {
  {5, 0, 40, false, false},
  {7, 0, 32, false, false},
  {7, 2, 28, false, false},
  {8, 3, 26, true, false},
  {9, 3, 24, true, true},
};

// --- behaviour (px, px/s, s) ---
constexpr float DOG_K = 190.0f;               // dog speed at 1 g of tilt
constexpr float DOG_MAX = 50.0f;
constexpr int   DOG_DEAD = 9;                 // tilt dead zone (g * 256)
constexpr float SEP_R = 12.0f;                // spacing of hens from each other (sprites are 15 px wide)
constexpr float FEAR_R = 26.0f;               // distance at which a hen backs away from the dog (+ by his speed)
constexpr float FLEE_MIN = 12.0f, FLEE_ADD = 52.0f;
constexpr float PANIC_SPEED = 37.0f;          // a faster dog nearby = the hens scatter
constexpr float PANIC_R = 34.0f, BARK_R = 48.0f;
constexpr float PANIC_V = 56.0f;
constexpr float FOX_V = 15.0f, FOX_RUN = 44.0f, FOX_SCARE_R = 17.0f, FOX_BARK_R = 60.0f;

enum HenState : uint8_t { H_OUT, H_IN, H_TAKEN, H_GONE };
struct Hen {
  float x, y, vx, vy, wa;                     // position, velocity, wander direction (rad)
  uint8_t state, chick;
  int8_t dir;                                 // -1 looks left, 1 right
  int16_t panic, peck, wander;                // remaining steps
  float pa;                                   // escape direction when panicking
  uint8_t anim, face;                         // face: facing direction in 45 deg steps (see dog)
};
Hen hen[MAX_HENS];
int nHens;

// face = facing direction in 45 deg steps clockwise (y down): 0 right, 1 right down, 2 down, 3 left down, 4 left, 5 left up, 6 up, 7 right up
struct { float x, y, vx, vy; int8_t dir; uint8_t anim; int bark; uint8_t face; bool up; } dog;
struct { float x, y; uint8_t st; int8_t dir; int timer; int carry; uint8_t face, anim; } fox;   // st: 0 absent, 1 going for a hen, 2 fleeing, 3 carrying a hen
enum Phase : uint8_t { P_PLAY, P_END };
Phase phase;
const Level* L;
int tick, endTick, nIn, nTaken, starN;
bool won;
uint32_t rng = 1;
struct { int x, y; } tuft[10];
constexpr float BUSH_X = 52, BUSH_Y = 50, BUSH_R = 9, PUD_X = 46, PUD_Y = 98, PUD_RX = 15, PUD_RY = 7;

uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
float frand(float a, float b) { return a + (b - a) * (float)(rnd() & 0xFFFF) / 65535.0f; }

// --- animals: isometric sprites (4 directions, left = mirrored) ---
struct Spr { const uint8_t* bits; int w, h, frames, cx; };   // cx = body centre in the frame (not mirrored)
struct SprSet { Spr se, ne, s, n; };
#define SPR(P, CX) {P##_bits, P##_W, P##_H, P##_FRAMES, CX}
const SprSet HEN_SET = {SPR(HENSHENSE, 7), SPR(HENSHENNE, 7), SPR(HENSHENS, 7), SPR(HENSHENN, 6)};
const SprSet CHICK_SET = {SPR(HENSCHICKSE, 6), SPR(HENSCHICKNE, 4), SPR(HENSCHICKS, 6), SPR(HENSCHICKN, 6)};
const SprSet FOX_SET = {SPR(HENSFOXSE, 11), SPR(HENSFOXNE, 10), SPR(HENSFOXS, 8), SPR(HENSFOXN, 7)};
const Spr HEN_PECK = SPR(HENSHENSEPECK, 8);   // pecks towards right down, left is mirrored

// face: 0 right, 1 right down, 2 down, 3 left down, 4 left, 5 left up, 6 up, 7 right up (y down)
const Spr& pick(const SprSet& set, uint8_t face, bool& flip) {
  flip = face == 3 || face == 4 || face == 5;
  switch (face) {
    case 0: case 1: case 3: case 4: return set.se;
    case 7: case 5: return set.ne;
    case 6: return set.n;
    default: return set.s;
  }
}
// new facing direction from the velocity: 8 sectors with hysteresis (against jitter at the edge)
uint8_t faceFrom(float vx, float vy, uint8_t cur) {
  float a = atan2f(vy, vx) * (4.0f / 3.14159265f);
  float d = a - cur; while (d > 4) d -= 8; while (d < -4) d += 8;
  return fabsf(d) > 0.5f + 8.0f / 45.0f ? (uint8_t)(((int)lroundf(a) + 8) % 8) : cur;
}

uint8_t* fb;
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

void blitBits(const uint8_t* bits, int W, int H, int cxs, bool flip, int frame, int cx, int by) {
  const int rb = (W + 7) / 8;
  const uint8_t* fr = bits + frame * rb * H;
  int x0 = cx - (flip ? W - 1 - cxs : cxs), y0 = by - H + 1;
  for (int pass = 0; pass < 2; pass++)
    for (int r = 0; r < H; r++)
      for (int c = 0; c < W; c++) {
        int sc = flip ? W - 1 - c : c;
        if (!((fr[r * rb + (sc >> 3)] >> (sc & 7)) & 1)) continue;   // on the ESP32 PROGMEM is read directly
        if (pass) px(x0 + c, y0 + r, true);
        else for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++) px(x0 + c + ox, y0 + r + oy, false);
      }
}

// Dog view by walking direction: 4 Pixellab sets (right down, right up, straight down, straight up), the rest mirrored.
struct DogView {
  const uint8_t* bits; int w, h, cx;   // cx = body centre in the frame (not mirrored)
  bool flip;
  bool diag;                           // looks to the side (muzzle on the side flips) / from the front and the back: bark by dog.dir
  int mx, my;                          // muzzle relative to the centre / to the feet (not mirrored)
};
DogView dogView() {
  switch (dog.face) {
    case 0: case 1: return {DOGISOSE_bits, DOGISOSE_W, DOGISOSE_H, 13, false, true, 10, -14};
    case 3: case 4: return {DOGISOSE_bits, DOGISOSE_W, DOGISOSE_H, 13, true, true, 10, -14};
    case 7: return {DOGISONE_bits, DOGISONE_W, DOGISONE_H, 11, false, true, 8, -21};
    case 5: return {DOGISONE_bits, DOGISONE_W, DOGISONE_H, 11, true, true, 8, -21};
    case 6: return {DOGISON_bits, DOGISON_W, DOGISON_H, 8, false, false, 5, -22};
    default: return {DOGISOS_bits, DOGISOS_W, DOGISOS_H, 8, false, false, 5, -14};
  }
}

void blitDog(const DogView& v, int frame, int cx, int by) { blitBits(v.bits, v.w, v.h, v.cx, v.flip, frame, cx, by); }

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

int gateTop() { return GATE_Y - L->gate / 2; }
int gateBot() { return GATE_Y + L->gate / 2; }

void drawYard() {
  // fence at the top and bottom: two boards + posts
  hline(1, X1 + 3, 11); hline(1, X1 + 3, 14);
  for (int x = 3; x <= X1 + 3; x += 12) vline(x, 8, 16);
  hline(1, X1 + 3, 125);
  for (int x = 3; x <= X1 + 3; x += 12) vline(x, 123, 127);
  vline(1, 11, 125);                          // left
  // fence on the right with the gate
  int gt = gateTop(), gb = gateBot();
  vline(X1 + 3, 14, gt); vline(X1 + 3, gb, 125);
  for (int y = 24; y < gt - 4; y += 12) hline(X1 + 1, X1 + 5, y);
  for (int y = gb + 8; y < 122; y += 12) hline(X1 + 1, X1 + 5, y);
  for (int d = -1; d <= 1; d++) { vline(X1 + 3 + d, gt - 4, gt); vline(X1 + 3 + d, gb, gb + 4); }   // gate posts
  // coop behind the gate: a house with a roof, dots inside = hens at home
  int hx0 = X1 + 8, hx1 = 126, hy0 = gt - 14, hy1 = gb + 6;
  vline(hx1, hy0, hy1); hline(hx0, hx1, hy1); hline(hx0, hx1, hy0);
  vline(hx0, hy0, gt); vline(hx0, gb, hy1);
  line(hx0 - 3, hy0, (hx0 + hx1) / 2, hy0 - 11); line(hx1 + 1, hy0 - 1, (hx0 + hx1) / 2, hy0 - 11);
  hline(hx0 - 3, hx0, hy0);
  for (int i = 0; i < nIn; i++) {             // hens at home: heads in rows
    int cx = hx0 + 4 + (i % 3) * 6, cy = hy1 - 4 - (i / 3) * 7 - ((tick / 12 + i) % 5 == 0 ? 1 : 0);
    for (int dy = -1; dy <= 1; dy++) hline(cx - 1, cx + 1, cy + dy);
    px(cx, cy - 2, true); px(cx - 2, cy, true);
  }
  if (phase == P_END && won) {                // closed gate
    for (int y = gt + 2; y < gb; y += 4) hline(X1 + 1, X1 + 6, y);
    vline(X1 + 1, gt, gb); vline(X1 + 6, gt, gb);
  } else {                                    // open wing
    line(X1 + 3, gt, X1 - 5, gt - 7); line(X1 + 3, gt - 3, X1 - 5, gt - 10); line(X1 - 5, gt - 7, X1 - 5, gt - 10);
  }
  for (auto& t : tuft) { px(t.x, t.y, true); px(t.x - 1, t.y - 1, true); px(t.x + 1, t.y - 1, true); }
  if (L->obst) {
    for (int a = 0; a < 24; a++) {            // bush: bumpy circle
      float an = a * 0.2618f; int r = (int)BUSH_R + ((a & 1) ? 1 : -1);
      px((int)(BUSH_X + cosf(an) * r), (int)(BUSH_Y - 5 + sinf(an) * r * 0.8f), true);
    }
    px((int)BUSH_X - 3, (int)BUSH_Y - 7, true); px((int)BUSH_X + 2, (int)BUSH_Y - 4, true); px((int)BUSH_X - 1, (int)BUSH_Y - 2, true);
    for (int a = 0; a < 40; a++) {            // puddle: dashed ellipse + a wave
      if ((a & 3) == 3) continue;
      float an = a * 0.15708f;
      px((int)(PUD_X + cosf(an) * PUD_RX), (int)(PUD_Y + sinf(an) * PUD_RY), true);
    }
    hline((int)PUD_X - 5, (int)PUD_X - 1, (int)PUD_Y - 1); hline((int)PUD_X + 2, (int)PUD_X + 6, (int)PUD_Y + 2);
  }
}

void scare(Hen& h, float fromX, float fromY, int ticks) {   // scare: away from the source with a random deviation
  h.panic = (int16_t)ticks;
  h.pa = atan2f(h.y - fromY, h.x - fromX) + frand(-1.2f, 1.2f);
  h.peck = 0;
}

void finish(bool win) {
  phase = P_END; endTick = 0; won = win;
  int t = tick * TICK_MS / 1000, par = 30 + nHens * 8;      // the automatic player on the PC manages it in 30-80 s
  starN = !win ? 0 : (t <= par ? 3 : t <= 2 * par ? 2 : 1);
  if (win && nTaken && starN > 1) starN--;
}

}  // namespace

void init(int level, uint32_t seed) {
  rng = seed | 1;
  L = &LEVELS[level < 0 ? 0 : level > 4 ? 4 : level];
  nHens = L->hens + L->chicks;
  for (int i = 0; i < nHens; i++) {
    Hen& h = hen[i];
    h = Hen{};
    h.chick = i >= L->hens;
    do { h.x = frand(X0 + 8, X1 - 34); h.y = frand(Y0 + 10, Y1 - 6); }
    while (L->obst && (hypotf(h.x - BUSH_X, h.y - BUSH_Y) < BUSH_R + 6 || hypotf(h.x - PUD_X, h.y - PUD_Y) < PUD_RX + 3));
    h.wa = frand(0, 6.28f); h.dir = rnd() & 1 ? 1 : -1; h.face = h.dir > 0 ? 1 : 3; h.wander = (int16_t)(rnd() % 60);
    h.state = H_OUT;
  }
  dog = {X0 + 14.0f, GATE_Y + 30.0f, 0, 0, 1, 0, 0, 1, false};
  fox = {0, 0, 0, 1, L->fox ? 14000 / TICK_MS : 0, -1};
  for (auto& t : tuft) { t.x = (int)frand(X0 + 4, X1 - 6); t.y = (int)frand(Y0 + 6, Y1 - 2); }
  phase = P_PLAY; tick = 0; endTick = 0; nIn = 0; nTaken = 0; starN = 0; won = false;
}

bool finished() { return phase == P_END && endTick > 4600 / TICK_MS; }
int stars() { return starN; }
void debugEnd(bool win) { if (phase == P_PLAY) { if (win) { for (int i = 0; i < nHens; i++) if (hen[i].state == H_OUT) { hen[i].state = H_IN; nIn++; } } finish(win); } }
int henCount() { return nHens; }
bool henOut(int i, float& x, float& y) { x = hen[i].x; y = hen[i].y; return hen[i].state == H_OUT; }
void gatePos(float& x, float& y) { x = X1; y = GATE_Y; }
void dogPos(float& x, float& y) { x = dog.x; y = dog.y; }

uint32_t step(int tx, int ty, bool bark) {
  uint32_t ev = 0;
  const float dt = TICK_MS / 1000.0f;
  tick++;
  if (phase == P_END) { endTick++; return 0; }

  // --- dog: speed by tilt ---
  float wx = abs(tx) < DOG_DEAD ? 0 : (tx - (tx > 0 ? DOG_DEAD : -DOG_DEAD)) * (DOG_K / 256.0f);
  float wy = abs(ty) < DOG_DEAD ? 0 : (ty - (ty > 0 ? DOG_DEAD : -DOG_DEAD)) * (DOG_K / 256.0f);
  float wl = hypotf(wx, wy);
  if (wl > DOG_MAX) { wx *= DOG_MAX / wl; wy *= DOG_MAX / wl; }
  bool inPud = L->obst && (dog.x - PUD_X) * (dog.x - PUD_X) / (PUD_RX * PUD_RX) + (dog.y - PUD_Y) * (dog.y - PUD_Y) / (PUD_RY * PUD_RY) < 1;
  if (inPud) { wx *= 0.45f; wy *= 0.45f; }    // wades in the puddle
  dog.vx += (wx - dog.vx) * 0.22f; dog.vy += (wy - dog.vy) * 0.22f;
  dog.x += dog.vx * dt; dog.y += dog.vy * dt;
  if (L->obst) {
    float d = hypotf(dog.x - BUSH_X, dog.y - BUSH_Y);
    if (d < BUSH_R + 4 && d > 0.01f) { dog.x = BUSH_X + (dog.x - BUSH_X) * (BUSH_R + 4) / d; dog.y = BUSH_Y + (dog.y - BUSH_Y) * (BUSH_R + 4) / d; }
  }
  if (dog.x < X0 + 6) dog.x = X0 + 6; if (dog.x > X1 - 8) dog.x = X1 - 8;
  if (dog.y < Y0 + 6) dog.y = Y0 + 6; if (dog.y > Y1) dog.y = Y1;
  float dspeed = hypotf(dog.vx, dog.vy);
  if (dog.vx > 4) dog.dir = 1; else if (dog.vx < -4) dog.dir = -1;
  if (dog.vy > 4) dog.up = false; else if (dog.vy < -4) dog.up = true;
  if (dspeed > 5) dog.face = faceFrom(dog.vx, dog.vy, dog.face);   // facing direction
  if (dspeed > 3) dog.anim++;
  if (dog.bark > 0) dog.bark--;
  bool barked = false;
  if (bark && dog.bark <= 0) { dog.bark = 700 / TICK_MS; barked = true; ev |= EV_BARK; }

  // --- fox ---
  if (L->fox) {
    if (fox.st == 0) {
      if (--fox.timer <= 0) {
        int out = 0; for (int i = 0; i < nHens; i++) out += hen[i].state == H_OUT;
        if (out > 1) { fox.st = 1; fox.x = X0 - 6; fox.y = frand(Y0 + 10, Y1 - 10); fox.dir = 1; fox.face = 1; fox.carry = -1; ev |= EV_FOX; }
        else fox.timer = 3000 / TICK_MS;
      }
    } else {
      bool scared = hypotf(fox.x - dog.x, fox.y - dog.y) < FOX_SCARE_R || (barked && hypotf(fox.x - dog.x, fox.y - dog.y) < FOX_BARK_R);
      if (scared && fox.st != 2) {
        if (fox.st == 3 && fox.carry >= 0) {   // dropped the hen
          Hen& h = hen[fox.carry]; h.state = H_OUT; h.x = fox.x + 4; h.y = fox.y; nTaken--;
          if (h.x < X0 + 8) h.x = X0 + 8;
          scare(h, fox.x - 10, fox.y, 30); ev |= EV_SAVED;
        }
        fox.st = 2; fox.carry = -1;
      }
      if (fox.st == 1) {
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < nHens; i++) if (hen[i].state == H_OUT) { float d = hypotf(hen[i].x - fox.x, hen[i].y - fox.y); if (d < bd) { bd = d; best = i; } }
        if (best < 0) fox.st = 2;
        else {
          float fvx = (hen[best].x - fox.x) / bd * FOX_V * (bd < 22 ? 2.6f : 1.0f), fvy = (hen[best].y - fox.y) / bd * FOX_V * (bd < 22 ? 2.6f : 1.0f);   // jumps at the end
          fox.x += fvx * dt; fox.y += fvy * dt;
          fox.dir = hen[best].x > fox.x ? 1 : -1;
          fox.face = faceFrom(fvx, fvy, fox.face); fox.anim++;
          if (bd < 5) { hen[best].state = H_TAKEN; fox.carry = best; fox.st = 3; nTaken++; ev |= EV_TAKEN; }
        }
      } else {
        fox.x -= (fox.st == 3 ? FOX_RUN * 0.55f : FOX_RUN) * dt; fox.dir = -1; fox.face = 4; fox.anim += 2;
        if (fox.x < X0 - 10) {
          if (fox.st == 3 && fox.carry >= 0) hen[fox.carry].state = H_GONE;
          fox.st = 0; fox.carry = -1; fox.timer = (int)frand(14000, 22000) / TICK_MS;
        }
      }
    }
  }

  // --- hens ---
  float cxs = 0, cys = 0; int nOut = 0;
  for (int i = 0; i < nHens; i++) if (hen[i].state == H_OUT && !hen[i].chick) { cxs += hen[i].x; cys += hen[i].y; nOut++; }
  if (nOut) { cxs /= nOut; cys /= nOut; }
  int gt = gateTop(), gb = gateBot();
  bool anyPanic = false;
  for (int i = 0; i < nHens; i++) {
    Hen& h = hen[i];
    if (h.state != H_OUT) continue;
    float ddx = h.x - dog.x, ddy = h.y - dog.y, dd = hypotf(ddx, ddy);
    float fear = FEAR_R + dspeed * 0.25f;
    if (h.panic <= 0 && ((dspeed > PANIC_SPEED && dd < PANIC_R) || (barked && dd < BARK_R))) { scare(h, dog.x, dog.y, barked ? 36 : 27); anyPanic = true; }
    float tx2 = 0, ty2 = 0;
    bool fleeing = false;
    if (h.panic > 0) {
      h.panic--;
      tx2 = cosf(h.pa) * PANIC_V; ty2 = sinf(h.pa) * PANIC_V;
      fleeing = true;
    } else if (dd < fear && dd > 0.01f) {
      float f = (fear - dd) / fear, v = FLEE_MIN + FLEE_ADD * f;
      tx2 = ddx / dd * v; ty2 = ddy / dd * v;
      if (dd < 9) { tx2 += -ddy / dd * 40 * (i & 1 ? 1 : -1); ty2 += ddx / dd * 40 * (i & 1 ? 1 : -1); }   // in a corner it slips around
      fleeing = true; h.peck = 0;
    } else {
      // wandering and pecking
      if (h.peck > 0) h.peck--;
      else {
        float ws = h.chick ? 10.0f : 5.0f;
        tx2 = cosf(h.wa) * ws; ty2 = sinf(h.wa) * ws;
        if (--h.wander <= 0) {
          h.wander = (int16_t)(h.chick ? 20 + rnd() % 40 : 45 + rnd() % 90);
          h.wa = frand(0, 6.28f);
          if (!h.chick && rnd() % 3 == 0) h.peck = (int16_t)(18 + rnd() % 30);
        }
      }
      if (!h.chick && nOut > 1) {              // keep to the flock
        float cx = cxs - h.x, cy = cys - h.y, cd = hypotf(cx, cy);
        if (cd > 18) { tx2 += cx / cd * 7; ty2 += cy / cd * 7; if (h.peck > 0 && cd > 30) h.peck = 0; }
      }
    }
    if (fox.st == 1) {                         // they also dodge the fox
      float fx = h.x - fox.x, fy = h.y - fox.y, fd = hypotf(fx, fy);
      if (fd < 16 && fd > 0.01f) { tx2 += fx / fd * 14; ty2 += fy / fd * 14; }
    }
    for (int j = 0; j < nHens; j++) {          // do not climb on each other
      if (j == i || hen[j].state != H_OUT) continue;
      float sx = h.x - hen[j].x, sy = h.y - hen[j].y, sd = hypotf(sx, sy);
      if (sd < SEP_R && sd > 0.01f) { tx2 += sx / sd * (SEP_R - sd) * 5; ty2 += sy / sd * (SEP_R - sd) * 5; }
    }
    if (fleeing && h.x > X1 - 24 && h.y > gt - 10 && h.y < gb + 10) {   // near the gate it gets pulled inside
      float gx = X1 + 4 - h.x, gy = GATE_Y - h.y, gd = hypotf(gx, gy);
      if (gd > 0.01f) { tx2 += gx / gd * 26; ty2 += gy / gd * 26; }
    }
    if (fleeing && h.x > X1 - 9 && (h.y <= gt + 2 || h.y >= gb - 1)) ty2 += (h.y < GATE_Y ? 1 : -1) * 16;   // at the fence with the gate it slides towards the gate
    h.vx += (tx2 - h.vx) * 0.3f; h.vy += (ty2 - h.vy) * 0.3f;
    h.x += h.vx * dt; h.y += h.vy * dt;
    if (L->obst) {
      float d = hypotf(h.x - BUSH_X, h.y - BUSH_Y);
      if (d < BUSH_R + 3 && d > 0.01f) { h.x = BUSH_X + (h.x - BUSH_X) * (BUSH_R + 3) / d; h.y = BUSH_Y + (h.y - BUSH_Y) * (BUSH_R + 3) / d; }
      float ex = (h.x - PUD_X) / (PUD_RX + 2), ey = (h.y - PUD_Y) / (PUD_RY + 2), e = hypotf(ex, ey);   // walks around the puddle
      if (e < 1 && e > 0.01f) { h.x = PUD_X + ex / e * (PUD_RX + 2); h.y = PUD_Y + ey / e * (PUD_RY + 2); }
    }
    bool inGate = h.y > gt + 2 && h.y < gb - 1;
    if (h.x < X0 + 8) { h.x = X0 + 8; h.wa = 0; }                 // further from the fence on the left, so the dog can get behind them
    if (h.y < Y0 + 4) { h.y = Y0 + 4; h.wa = 1.57f; }
    if (h.y > Y1) { h.y = Y1; h.wa = -1.57f; }
    if (h.x > X1 - 3 && !inGate) { h.x = X1 - 3; h.wa = 3.14f; }
    if (h.x > X1 + 3) { h.state = H_IN; nIn++; ev |= EV_IN; continue; }
    if (h.vx > 3) h.dir = 1; else if (h.vx < -3) h.dir = -1;
    if (hypotf(h.vx, h.vy) > 3) h.face = faceFrom(h.vx, h.vy, h.face);
    if (fabsf(h.vx) + fabsf(h.vy) > 2) h.anim++;
  }
  if (anyPanic) ev |= EV_PANIC;

  int left = 0, gone = 0;
  for (int i = 0; i < nHens; i++) { left += hen[i].state == H_OUT || hen[i].state == H_TAKEN; gone += hen[i].state == H_GONE; }
  if (gone >= 2) { finish(false); ev |= EV_LOSE; }
  else if (!left) { nTaken = gone; finish(true); ev |= EV_WIN; }
  return ev;
}

void draw(uint8_t* buf) {
  fb = buf;
  memset(buf, 0, 2048);
  drawYard();
  // animals from back to front (by y)
  int order[MAX_HENS + 2], n = 0;
  for (int i = 0; i < nHens; i++) if (hen[i].state == H_OUT) order[n++] = i;
  order[n++] = 100;
  if (fox.st) order[n++] = 101;
  auto yOf = [&](int id) { return id == 100 ? dog.y : id == 101 ? fox.y : hen[id].y; };
  for (int i = 1; i < n; i++) { int v = order[i], j = i; while (j > 0 && yOf(order[j - 1]) > yOf(v)) { order[j] = order[j - 1]; j--; } order[j] = v; }
  for (int k = 0; k < n; k++) {
    int id = order[k];
    if (id == 100) {
      bool moving = hypotf(dog.vx, dog.vy) > 3 && phase == P_PLAY;
      int by = (int)dog.y + (phase == P_END && won && (endTick / 5) % 4 < 2 ? -3 : 0);   // hops after the win
      const DogView& v = dogView();
      blitDog(v, moving ? (dog.anim / 3) % 8 : 0, (int)dog.x, by);
      if (dog.bark > 12) {                     // bark: lines from the muzzle (front / back to the side the dog last moved)
        int s = v.diag ? (v.flip ? -1 : 1) : dog.dir;
        int mx = (int)dog.x + s * v.mx, my = by + v.my;
        for (int a = -1; a <= 1; a++) line(mx, my + a * 3, mx + s * 5, my + a * 6);
      }
    } else if (id == 101) {
      bool ff; const Spr& fs = pick(FOX_SET, fox.face, ff);
      blitBits(fs.bits, fs.w, fs.h, fs.cx, ff, (fox.anim / 2) % fs.frames, (int)fox.x, (int)fox.y);
      if (fox.st == 3) {                       // carries a hen in its mouth
        bool hf; const Spr& hs = pick(HEN_SET, 1, hf);
        blitBits(hs.bits, hs.w, hs.h, hs.cx, false, 0, (int)fox.x - 10, (int)fox.y - 3);
      }
    } else {
      Hen& h = hen[id];
      bool hf;
      if (!h.chick && h.peck > 0) {            // pecks: right down, left mirrored
        hf = h.face == 3 || h.face == 4 || h.face == 5;
        blitBits(HEN_PECK.bits, HEN_PECK.w, HEN_PECK.h, HEN_PECK.cx, hf, (h.peck / 2) % HEN_PECK.frames, (int)h.x, (int)h.y);
      } else {
        const Spr& sp = pick(h.chick ? CHICK_SET : HEN_SET, h.face, hf);
        bool moving = fabsf(h.vx) + fabsf(h.vy) > 2;
        blitBits(sp.bits, sp.w, sp.h, sp.cx, hf, moving ? (h.anim / (h.chick ? 2 : 3)) % sp.frames : 0, (int)h.x, (int)h.y);
      }
      if (h.panic > 0 && (tick & 2)) { px((int)h.x - 6, (int)h.y - 11, true); px((int)h.x + 6, (int)h.y - 12, true); px((int)h.x, (int)h.y - 13, true); }   // feathers
    }
  }
  if (phase == P_END && endTick > 20) {        // stars: earned ones full and blinking, the others only an outline
    for (int i = 0; i < 3; i++) {
      bool got = i < starN && endTick > 20 + (i + 1) * 14;
      int cx = 28 + i * 22, cy = 44 - (got && (endTick / 6 + i) % 4 == 0 ? 2 : 0);
      for (int dy = -11; dy <= 11; dy++) hline(cx - 11, cx + 11, cy + dy, false);
      bigStar(cx, cy, 9, got);
    }
  }
}

}  // namespace hens
