// Minigame "Myti podlahy" (Scrub) - see game_scrub.h. Motion recognition is in scrub_core.cpp, here the stains, levels, drawing and sounds.

#include "games/scrub/game_scrub.h"
#include <U8g2lib.h>
#include <Wire.h>
#include "core/pins.h"
#include "core/sound.h"
#include "core/fast_send.h"
#include "core/accel.h"
#include "games/game_prog.h"
#include "games/game_stats.h"
#include "games/scrub/scrub_core.h"
#include "sprites/dog/dog_small_walk.h"

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;

namespace {

using scrub::Kind;

// --- tuning ---
constexpr float CLEAN_S = 3.0f;              // this many seconds of correct scrubbing (at strength RMS_FULL) wash off one part of a stain
constexpr float RMS_FULL = 0.4f;             // strength (g) at which cleaning runs at the base speed (weaker slower, stronger up to 1.5x)
constexpr float MUD_RMS = 0.4f;              // dried mud: weaker scrubbing hardly cleans
constexpr float MUD_WEAK = 0.15f;            // ... only by this factor
constexpr float MUD_SLOW = 0.75f;            // mud comes off more slowly even with strong scrubbing
constexpr float SMEAR = 0.12f;               // smearing: a motion that does not belong to the stain takes back this much progress per second
constexpr float HINT_S = 3.0f;               // after this many seconds of stillness the rag demonstrates the motion by itself
constexpr float PX_PER_MM = 1.0f;            // rag on the screen: pixels per mm of estimated displacement
constexpr int CX = 64, CY = 66;              // stain centre
constexpr int IN_TICKS = 15, DONE_TICKS = 26, END_TICKS = 160;
constexpr int MAX_ST = 10, N_PRINTS = 5;

enum Shape : uint8_t { S_H, S_V, S_RING, S_UP, S_DN, S_PLUS, S_X, S_COUNT };
constexpr uint8_t BASIC = 1 << S_H | 1 << S_V, ROUND = BASIC | 1 << S_RING, DIAG = ROUND | 1 << S_UP | 1 << S_DN;

struct Level { uint8_t n, shapes; float tol; uint8_t mud; bool smear; uint8_t cats, parS; };
const Level LEVELS[PROG_LEVELS] = {
  // stains, shapes, direction tolerance (deg), how many of them mud, smearing, cat prints, seconds per stain (3 stars)
  {4, BASIC,                         35,    0, false, 0, 7},
  {5, ROUND,                         35,    0, false, 0, 7},
  {6, ROUND,                         35,    2, true,  0, 8},
  {6, DIAG | 1 << S_PLUS,            22.5f, 2, true,  0, 9},
  {6, DIAG | 1 << S_PLUS | 1 << S_X, 22.5f, 2, true,  2, 9},
};

struct Stain { uint8_t n; Kind kind[2]; float prog[2]; bool mud, prints; };
enum Phase { P_IN, P_SCRUB, P_DONE, P_END };

const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
const char* const NAMES[] = {"none", "horiz", "vert", "diag /", "diag \\", "circle", "unclear"};

const Level* L;
Stain st[MAX_ST];
int nSt, cur, done, catsLeft, phT, tick, starN, lastResult;
Phase phase;
float playS, idleS, fakePh;
bool sRight, sWeak, sWrong;                  // what happened in the last step (for sound)
bool autoplay, wrongTest, overlay, rawLog;
uint32_t allSince, lastSnd, lastLog;
GameStats stats;

bool btn(int i) { return digitalRead(PIN_BTN[i]) == LOW; }
void setClock(uint32_t hz) { u8g2.setBusClock(hz); Wire.setClock(hz); }

float kindAngle(Kind k) { return k == scrub::LINE_V ? 90 : k == scrub::LINE_DN ? 45 : k == scrub::LINE_UP ? -45 : 0; }
void kindDir(Kind k, int& ux, int& uy) {     // unit direction in Q8
  ux = k == scrub::LINE_V ? 0 : k == scrub::LINE_H ? 256 : 181;
  uy = k == scrub::LINE_V ? 256 : k == scrub::LINE_H ? 0 : k == scrub::LINE_DN ? 181 : -181;
}

Stain makeStain(Shape s) {
  Stain t{};
  t.n = s >= S_PLUS ? 2 : 1;
  switch (s) {
    case S_H: t.kind[0] = scrub::LINE_H; break;
    case S_V: t.kind[0] = scrub::LINE_V; break;
    case S_RING: t.kind[0] = scrub::CIRCLE; break;
    case S_UP: t.kind[0] = scrub::LINE_UP; break;
    case S_DN: t.kind[0] = scrub::LINE_DN; break;
    case S_PLUS: t.kind[0] = scrub::LINE_H; t.kind[1] = scrub::LINE_V; break;
    default: t.kind[0] = scrub::LINE_UP; t.kind[1] = scrub::LINE_DN; break;
  }
  return t;
}

void newGame(int level) {
  L = &LEVELS[constrain(level, 0, PROG_LEVELS - 1)];
  Shape set[S_COUNT];
  int nSet = 0, at = 0;
  for (int s = 0; s < S_COUNT; s++) if (L->shapes >> s & 1) set[nSet++] = (Shape)s;
  nSt = L->n;
  for (int i = 0; i < nSt; i++) {            // shapes alternate: a set is always shuffled and dealt
    if (at == 0)
      for (int k = nSet - 1; k > 0; k--) { int r = random(k + 1); Shape x = set[k]; set[k] = set[r]; set[r] = x; }
    if (at == 0 && i > 0 && nSet > 1 && makeStain(set[0]).kind[0] == st[i - 1].kind[0] && makeStain(set[0]).n == st[i - 1].n) { Shape x = set[0]; set[0] = set[1]; set[1] = x; }
    st[i] = makeStain(set[at]);
    at = (at + 1) % nSet;
  }
  for (int m = 0; m < L->mud; ) {            // mud only on simple stains and not on the first one
    int i = 1 + random(nSt - 1);
    if (st[i].n == 1 && !st[i].mud) { st[i].mud = true; m++; }
  }
  cur = done = 0; catsLeft = L->cats;
  phase = P_IN; phT = 0; tick = 0; starN = 0; lastResult = 0;
  playS = idleS = 0;
  sRight = sWeak = sWrong = false;
  scrub::reset();
}

bool matches(Kind want, const scrub::Out& o) {
  if (want == scrub::CIRCLE) return o.kind == scrub::CIRCLE;
  if (!scrub::isLine(o.kind)) return false;
  float d = fabsf(o.ang - kindAngle(want));
  if (d > 90) d = 180 - d;
  return d < L->tol;
}

bool stainClean(const Stain& s) { return s.prog[0] >= 1 && (s.n < 2 || s.prog[1] >= 1); }
int firstDirty(const Stain& s) { return s.prog[0] < 1 ? 0 : 1; }

// one acceleration sample (g, screen axes)
void feed(float x, float y) {
  scrub::sample(x, y);
  if (rawLog) Serial.printf("%d,%d\n", (int)(x * 1000), (int)(y * 1000));
  if (phase != P_SCRUB) return;
  constexpr float DT = 1.0f / scrub::RATE;
  const scrub::Out& o = scrub::out();
  Stain& s = st[cur];
  playS += DT;
  sRight = sWeak = sWrong = false;
  if (o.kind == scrub::NONE) { idleS += DT; return; }
  idleS = 0;
  bool anyPart = false;
  for (int i = 0; i < s.n; i++) {
    if (!matches(s.kind[i], o)) continue;
    anyPart = true;
    if (s.prog[i] >= 1) continue;
    float r = DT / CLEAN_S * constrain(o.rms / RMS_FULL, 0.5f, 1.5f);
    if (s.mud) { r *= MUD_SLOW; if (o.rms < MUD_RMS) { r *= MUD_WEAK; sWeak = true; } }
    s.prog[i] += r;
    sRight = !sWeak;
  }
  if (!anyPart) {
    sWrong = true;
    if (L->smear && o.kind != scrub::UNCLEAR)
      for (int i = 0; i < s.n; i++) if (s.prog[i] < 1) s.prog[i] = max(0.0f, s.prog[i] - DT * SMEAR);
  }
}

void fakeSamples(Kind k) {                   // debug / without a sensor: artificial motion 3 Hz
  for (int i = 0; i < 3; i++) {
    fakePh += 2 * PI * 3 / scrub::RATE;
    float x = 0, y = 0;
    if (k == scrub::CIRCLE) { x = 0.45f * cosf(fakePh); y = 0.45f * sinf(fakePh); }
    else if (scrub::isLine(k)) { float a = kindAngle(k) / 57.29578f, v = 0.6f * cosf(fakePh); x = v * cosf(a); y = v * sinf(a); }
    feed(x, y);
  }
}

void readSensor(const bool b[3]) {
  if (autoplay || wrongTest || !accelOk()) {
    Kind k = scrub::NONE;
    if (phase == P_SCRUB) {
      Kind want = st[cur].kind[firstDirty(st[cur])];
      if (autoplay) k = want;
      else if (wrongTest) k = want == scrub::LINE_H ? scrub::LINE_V : scrub::LINE_H;
      else k = b[0] && b[1] ? scrub::LINE_UP : b[1] && b[2] ? scrub::LINE_DN : b[0] ? scrub::LINE_H : b[2] ? scrub::LINE_V : b[1] ? scrub::CIRCLE : scrub::NONE;
    }
    fakeSamples(k);
    int16_t dump[24][3];
    accelFifoRead(dump, 24);
    return;
  }
  int16_t s[24][3];
  int n = accelFifoRead(s, 24);
  for (int i = 0; i < n; i++) {
    float ax = s[i][0] / ACC_FIFO_LSB_PER_G, ay = s[i][1] / ACC_FIFO_LSB_PER_G;
    feed(ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay, ACC_DOWN[0] * ax + ACC_DOWN[1] * ay);
  }
}

// --- drawing ---

void pawPrint(int x, int y, int ux, int uy) {   // paw: pad + 3 toes in the direction (ux, uy) Q8
  u8g2.drawDisc(x, y, 4);
  int fx = x + ux * 7 / 256, fy = y + uy * 7 / 256;
  u8g2.drawDisc(fx, fy, 1);
  u8g2.drawDisc(fx - uy * 5 / 256 - ux * 2 / 256, fy + ux * 5 / 256 - uy * 2 / 256, 1);
  u8g2.drawDisc(fx + uy * 5 / 256 - ux * 2 / 256, fy - ux * 5 / 256 - uy * 2 / 256, 1);
}

// stain centred at (cx, CY): streaks = capsules, ring = annulus; dot density drops with progress, mud is solid with cracks
void drawStain(const Stain& s, int cx, int shown) {
  if (s.prints) {                            // cat prints vanish one by one
    int ux, uy;
    kindDir(s.kind[0], ux, uy);
    int left = min(shown, (int)ceilf(N_PRINTS * (1 - s.prog[0])));
    for (int i = 0; i < left; i++) {
      int t = -36 + i * 18, side = i & 1 ? 6 : -6;
      pawPrint(cx + (t * ux - side * uy) / 256, CY + (t * uy + side * ux) / 256, ux, uy);
    }
    return;
  }
  int lvl[2], ux[2], uy[2], len[2];
  for (int i = 0; i < s.n; i++) {
    float left = 1 - constrain(s.prog[i], 0.0f, 1.0f);
    lvl[i] = s.prog[i] >= 1 ? 0 : s.mud ? 3 + (int)(13 * left) : 2 + (int)(9 * left);
    kindDir(s.kind[i], ux[i], uy[i]);
    len[i] = s.kind[i] == scrub::LINE_H || s.kind[i] == scrub::LINE_V ? 44 : 38;
  }
  for (int y = CY - 46; y <= CY + 46; y++)
    for (int x = max(0, cx - 46); x <= min(127, cx + 46); x++) {
      int rx = x - cx, ry = y - CY, bay = BAYER[y & 3][x & 3];
      for (int i = 0; i < s.n; i++) {
        if (bay >= lvl[i]) continue;
        bool in;
        if (s.kind[i] == scrub::CIRCLE) { int d2 = rx * rx + ry * ry; in = d2 >= 15 * 15 && d2 <= 31 * 31; }
        else {
          int t = constrain((rx * ux[i] + ry * uy[i]) / 256, -len[i], len[i]);
          int px = rx - t * ux[i] / 256, py = ry - t * uy[i] / 256;
          in = px * px + py * py <= 10 * 10;
        }
        if (in) { u8g2.drawPixel(x, y); break; }
      }
    }
  if (s.mud && s.prog[0] < 0.7f) {           // cracks in the mud
    u8g2.setDrawColor(0);
    if (s.kind[0] == scrub::CIRCLE) {
      for (int k = 0; k < 7; k++) {
        float a = k * 0.9f + 0.3f;
        u8g2.drawLine(cx + (int)(16 * cosf(a)), CY + (int)(16 * sinf(a)), cx + (int)(30 * cosf(a + 0.25f)), CY + (int)(30 * sinf(a + 0.25f)));
      }
    } else {
      int px = cx - 40 * ux[0] / 256, py = CY - 40 * uy[0] / 256;
      for (int k = 1; k <= 8; k++) {
        int t = -40 + k * 10, side = k & 1 ? 6 : -6;
        int x = cx + (t * ux[0] - side * uy[0]) / 256, y = CY + (t * uy[0] + side * ux[0]) / 256;
        u8g2.drawLine(px, py, x, y);
        px = x; py = y;
      }
    }
    u8g2.setDrawColor(1);
  }
}

void drawFloor(int off) {                    // planks: dotted joints, they scroll on the way to the next stain
  for (int r = 0; r < 4; r++) {
    int y = 12 + r * 29;
    for (int x = 0; x < 128; x++) if ((x + off) % 3 == 0) u8g2.drawPixel(x, y);
    for (int k = 0; k < 2; k++) {
      int x = ((r * 47 + 20 + k * 64 - off) % 128 + 128) % 128;
      for (int dy = 2; dy < 29; dy += 3) if (y + dy < 128) u8g2.drawPixel(x, y + dy);
    }
  }
}

void sparkle(int x, int y, int r) {
  if (r <= 0) return;
  u8g2.drawLine(x - r, y, x + r, y);
  u8g2.drawLine(x, y - r, x, y + r);
}

void drawRag(int x, int y) {
  u8g2.setDrawColor(0);
  u8g2.drawRBox(x - 10, y - 7, 21, 15, 3);
  u8g2.setDrawColor(1);
  u8g2.drawRFrame(x - 9, y - 6, 19, 13, 3);
  u8g2.drawHLine(x - 5, y - 2, 11);
  u8g2.drawHLine(x - 5, y + 2, 11);
}

void bigStar(int cx, int cy, int r, bool full) {   // four-point star (filled / outline only)
  int ri = (r * 2 + 2) / 5;
  auto in = [&](int a, int b) { return (a * r + b * ri <= r * ri) || (a * ri + b * r <= r * ri) || (a + b <= ri + 1); };
  for (int dy = -r; dy <= r; dy++)
    for (int dx = -r; dx <= r; dx++) {
      int a = abs(dx), b = abs(dy);
      if (!in(a, b)) continue;
      u8g2.setDrawColor(full || !in(a + 1, b) || !in(a, b + 1) ? 1 : 0);
      u8g2.drawPixel(cx + dx, cy + dy);
    }
  u8g2.setDrawColor(1);
}

void drawHud() {                             // at the top: stains still remaining (filled), done = sparkle, the current one blinks
  u8g2.setDrawColor(0);
  u8g2.drawBox(0, 0, 128, 9);
  u8g2.setDrawColor(1);
  int x0 = 64 - (nSt - 1) * 5;
  for (int i = 0; i < nSt; i++) {
    int x = x0 + i * 10;
    if (i < done) sparkle(x, 4, 2);
    else if (i != cur || phase == P_END || (tick / 8) & 1) u8g2.drawDisc(x, 4, 2);
    else u8g2.drawCircle(x, 4, 2);
  }
}

void draw() {
  const scrub::Out& o = scrub::out();
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  if (phase == P_END) {
    drawFloor(0);
    for (int k = 0; k < 9; k++) {            // the clean floor sparkles
      int ph = (phT + k * 7) % 28;
      sparkle(10 + (k * 53) % 108, 18 + (k * 37) % 96, ph < 8 ? (ph < 4 ? ph : 8 - ph) : 0);
    }
    if (phT > 30)
      for (int i = 0; i < 3; i++) {
        bool got = i < starN && phT > 30 + (i + 1) * 14;
        bigStar(40 + i * 24, 46 - (got && (phT / 6 + i) % 4 == 0 ? 2 : 0), 9, got);
      }
    int hop = (phT / 4) % 4;                 // the dog hops
    u8g2.drawXBMP(CX - DOGSMALLWALK_W / 2, 84 - (hop == 1 || hop == 2 ? 4 : 0), DOGSMALLWALK_W, DOGSMALLWALK_H, DOGSMALLWALK_bits);
    drawHud();
    return;
  }
  bool slide = phase == P_IN && !st[cur].prints;
  int off = slide ? 128 - 128 * phT / IN_TICKS : 0;   // the new stain arrives from the right together with the floor
  drawFloor(cur * 128 - off);
  if (phase == P_DONE) {
    for (int k = 0; k < 6; k++) {
      float a = k * 1.047f + phT * 0.12f;
      int d = 10 + phT * 2;
      sparkle(CX + (int)(d * cosf(a)), CY + (int)(d * sinf(a)), phT < 20 ? 3 : 1);
    }
  } else drawStain(st[cur], CX + off, phase == P_IN ? 1 + phT * N_PRINTS / IN_TICKS : N_PRINTS);

  int rx = CX, ry = CY;                      // rag: follows the motion of the box, after a while of stillness it demonstrates the right motion
  if (phase == P_SCRUB && idleS > HINT_S) {
    Kind k = st[cur].kind[firstDirty(st[cur])];
    float ph = (idleS - HINT_S) * 7.5f;
    if (k == scrub::CIRCLE) { rx += (int)(23 * cosf(ph)); ry += (int)(23 * sinf(ph)); }
    else { int ux, uy; kindDir(k, ux, uy); int v = (int)(26 * sinf(ph)); rx += v * ux / 256; ry += v * uy / 256; }
  } else if (phase == P_SCRUB) {
    rx += constrain((int)(o.px * PX_PER_MM), -44, 44);
    ry += constrain((int)(o.py * PX_PER_MM), -40, 40);
  }
  drawRag(rx, ry);
  drawHud();
  if (overlay) {
    char buf[44];
    u8g2.setFont(u8g2_font_4x6_tf);
    snprintf(buf, sizeof buf, "%s %.2fg l%.2f r%+.2f %+.0f", NAMES[o.kind], o.rms, o.lin, o.rot, o.ang);
    u8g2.setDrawColor(0);
    u8g2.drawBox(0, 121, 128, 7);
    u8g2.setDrawColor(1);
    u8g2.drawStr(0, 127, buf);
  }
}

void finishGame(bool debug) {
  int par = nSt * L->parS;
  starN = debug || playS <= par ? 3 : playS <= 2 * par ? 2 : 1;
  lastResult = 2;
  if (!debug) progAdjust(GM_SCRUB, starN == 3 ? 1 : playS > 3 * par ? -1 : 0);
  Serial.printf("Scrub: end, %.0f s (%d s for 3 stars), stars %d\n", playS, par, starN);
  phase = P_END; phT = 0;
  soundPlay(SND_WIN);
}

void nextStain() {
  done++;
  if (catsLeft > 0 && (done == 2 || done == 4) && nSt < MAX_ST) {   // the cat ran past: new prints right after this stain
    for (int i = nSt; i > cur + 1; i--) st[i] = st[i - 1];
    Stain p{};
    p.n = 1; p.prints = true;
    const Kind dirs[] = {scrub::LINE_H, scrub::LINE_V, scrub::LINE_UP, scrub::LINE_DN};
    p.kind[0] = dirs[random(4)];
    st[cur + 1] = p;
    nSt++; catsLeft--;
  }
  if (++cur >= nSt) { finishGame(false); return; }
  phase = P_IN; phT = 0;
  if (st[cur].prints) soundPlay(SND_CALL);
}

void stepGame(uint32_t now) {
  tick++; phT++;
  if (phase == P_IN && phT >= IN_TICKS) { phase = P_SCRUB; phT = 0; idleS = 0; }
  else if (phase == P_SCRUB) {
    Stain& s = st[cur];
    if (stainClean(s)) {
      phase = P_DONE; phT = 0;
      soundPlay(SND_CATCH);
      Serial.printf("Scrub: stain %d / %d done, time %.1f s\n", done + 1, nSt, playS);
    } else if (now - lastSnd > 280 && (sRight || sWeak || sWrong)) {   // correct = rising tone, weak on mud = deep, wrong = scratching
      lastSnd = now;
      float p = s.n == 2 ? (min(s.prog[0], 1.0f) + min(s.prog[1], 1.0f)) / 2 : s.prog[0];
      if (sRight) soundPlay(SND_HOP, (int8_t)(p * 12));
      else if (sWeak) soundPlay(SND_HOP, -12);
      else soundPlay(SND_SCRATCH);
    }
  } else if (phase == P_DONE && phT >= DONE_TICKS) nextStain();
}

}  // namespace

void scrubStart() {
  allSince = lastSnd = lastLog = 0;
  autoplay = wrongTest = overlay = rawLog = false;
  fakePh = 0;
  if (!accelFifoStart()) Serial.println("Scrub: accelerometer not found, buttons 1 / 3 / 2 = scrub horizontally / vertically / in circles");
  newGame(progLevel(GM_SCRUB));
  stats.reset(millis());
  setClock(800000);
  soundPlay(SND_GO);
}

int scrubResult() { return lastResult; }

bool scrubTick(uint8_t) {
  bool b[3] = {btn(0), btn(1), btn(2)};
  uint32_t now = millis();
  auto leave = [] { accelFifoStop(); setClock(400000); return false; };
  if (b[0] && b[1] && b[2]) {                // all three ~1 s = leave
    if (!allSince) allSince = now;
    else if (now - allSince >= 1000) { soundPlay(SND_CLICK); return leave(); }
  } else allSince = 0;

  while (Serial.available()) {               // debug (D / P = display preview is handled by main.cpp)
    int c = Serial.peek();
    if (c == 'D' || c == 'P') break;
    Serial.read();
    if (c == 'g') { if (phase != P_END) { done = nSt; finishGame(true); } }
    else if (c == 'n') newGame(progLevel(GM_SCRUB));
    else if (c == 's') { if (phase == P_SCRUB) st[cur].prog[0] = st[cur].prog[1] = 1; }   // current stain done
    else if (c == 'a') autoplay = !autoplay;     // plays by itself (artificial correct motion)
    else if (c == 'w') wrongTest = !wrongTest;   // artificial wrong motion (smearing test)
    else if (c == 'o') overlay = !overlay;       // a line with the recognised motion at the bottom
    else if (c == 'r') rawLog = !rawLog;         // every sample as "x,y" in mg
    else if (c == 't') {
      const scrub::Out& o = scrub::out();
      Serial.printf("Scrub: stain %d / %d (%s%s%s) progress %.2f %.2f, motion %s rms %.2f lin %.2f rot %+.2f angle %+.0f, time %.1f s\n", cur + 1, nSt,
                    NAMES[st[cur].kind[0]], st[cur].n == 2 ? " + " : "", st[cur].n == 2 ? NAMES[st[cur].kind[1]] : "", st[cur].prog[0], st[cur].prog[1],
                    NAMES[o.kind], o.rms, o.lin, o.rot, o.ang, playS);
    }
  }

  uint32_t m0 = micros();
  readSensor(b);
  stepGame(now);
  uint32_t m1 = micros();
  if (overlay && scrub::out().kind != scrub::NONE && now - lastLog >= 500) {
    lastLog = now;
    const scrub::Out& o = scrub::out();
    Serial.printf("Scrub: %-9s rms %.2f lin %.2f rot %+.2f angle %+4.0f  %.1f Hz\n", NAMES[o.kind], o.rms, o.lin, o.rot, o.ang, o.hz);
  }
  draw();
  uint32_t m2 = micros();
  fastSendBuffer(u8g2.getBufferPtr());
  stats.add("Scrub", now, m1 - m0, m2 - m1, micros() - m2);
  if (phase == P_END && phT > END_TICKS) return leave();
  return true;
}

// Icon for the games menu (~24 x 24): a brush moves back and forth over a stain, clean floor sparkles beside it
void iconScrub(int cx, int cy, int t) {
  for (int y = cy + 6; y <= cy + 10; y++)                         // stain: a dotted streak on the floor
    for (int x = cx - 11; x <= cx + 11; x++)
      if (((x + y) & 1) && abs(x - cx) <= 11 - abs(y - cy - 8)) u8g2.drawPixel(x, y);
  int ph = (t / 3) % 8, bx = cx + (ph < 4 ? ph : 8 - ph) * 2 - 4;  // brush: -4 .. +4
  u8g2.setDrawColor(0);
  u8g2.drawBox(bx - 8, cy - 3, 17, 11);
  u8g2.setDrawColor(1);
  u8g2.drawRBox(bx - 7, cy - 2, 15, 5, 1);                        // brush body
  u8g2.drawRFrame(bx - 4, cy - 6, 9, 5, 2);                       // handle
  for (int x = bx - 6; x <= bx + 6; x += 2) u8g2.drawVLine(x, cy + 4, 3);   // bristles
  int s = (t / 4) % 4;                                            // sparkles
  int r = s < 2 ? 2 : 1;
  u8g2.drawHLine(cx + 9 - r, cy - 8, 2 * r + 1);
  u8g2.drawVLine(cx + 9, cy - 8 - r, 2 * r + 1);
  if (s >= 2) { u8g2.drawHLine(cx - 11, cy - 7, 3); u8g2.drawVLine(cx - 10, cy - 8, 3); }
  else u8g2.drawPixel(cx - 10, cy - 7);
}
