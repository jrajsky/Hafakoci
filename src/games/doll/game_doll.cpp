// Minigame "Doll" (Doll) - see game_doll.h. Toys, hiding places and the doll = Pixellab sprites (doll_items.h, doll_tall.h),
// the cat and small things drawn by code, the dog = the small sprite DOGSMALLWALK.

#include "games/doll/game_doll.h"
#include <U8g2lib.h>
#include <Wire.h>
#include "core/pins.h"
#include "core/sound.h"
#include "core/fast_send.h"
#include "core/accel.h"
#include "games/game_prog.h"
#include "room/gfx.h"
#include "sprites/dog/dog_small_walk.h"
#include "games/doll/doll_items.h"
#include "games/doll/doll_tall.h"
#include "games/cake/cake_big.h"
#include "games/doll/doll_cry.h"
#include "games/doll/doll_sniff.h"
#include "games/doll/doll_cheer.h"
#include "games/doll/doll_laugh.h"

namespace {

// --- Difficulty tuning ---
struct Level { uint8_t spots, toys; bool peek, distract, mouse, dark; };
const Level LEVELS[PROG_LEVELS] = {
  // hiding places, toys, toys peek out, playing on the way, mouse, darkness
  {4, 3, true,  false, false, false},
  {6, 4, false, false, false, false},
  {7, 5, false, true,  false, false},
  {8, 5, false, true,  true,  false},
  {8, 6, false, true,  true,  true},
};
constexpr int FLOOR = 110;                   // y of the floor (below it a strip with the delivered toys)
constexpr int SPEED = 2;                     // px per step
constexpr int REACH = 14;                    // how far from the centre of a hiding place the dog can still open it
constexpr int INTRO_T = 80, OPEN_T = 24, GIVE_T = 30, END_T = 130;
constexpr int PLAY_HINT_T = 50, PLAY_MAX_T = 260;   // playing with a toy: shake hint after 2.5 s, he stops by himself after 13 s
constexpr int SHAKE_LSB = 5000;              // change of acceleration between steps (sum of 3 axes, 16384 = 1 g) that counts as a shake
constexpr int LIGHT_R = 36, DOLL_LIGHT_R = 20;
constexpr int MAXS = 8, MAXT = 6;

enum Phase { P_INTRO, P_SEEK, P_OPEN, P_CARRY, P_PLAY, P_GIVE, P_END };
enum { C_EMPTY = -1, C_MOUSE = -2, C_SPIDER = -3, C_SOCK = -4, C_DUST = -5 };   // content of a hiding place: 0..5 toy, negative = the rest
enum Kind { K_CHEST, K_BASKET, K_WARDROBE, K_BED, K_STOVE, K_BOOT, K_DRESSER, K_BOX, K_N };
// --- Sprites: id 0..8 = DOLLITEM toys 0..5 + spider, dust bunny, sock; 9..15 hiding places closed, 16..22 open (order of Kind without the wardrobe);
// 23 / 24 = doll crying / laughing; 25 / 26 = wardrobe closed / open; 27 = mouse (CAKEBIG)
enum { IM_SPIDER = 6, IM_DUST = 7, IM_SOCK = 8, IM_PLACE = 9, IM_OPEN = 16, IM_DOLL_CRY = 23, IM_DOLL_LAUGH = 24, IM_WARD = 25, IM_WARD_OPEN = 26, IM_MOUSE = 27, IM_N = 28 };
struct Img { const unsigned char* bits; uint8_t w, h, frame; };
struct BB { int8_t x0, x1, y0, y1; };          // rectangle of drawn points (x1, y1 inclusive)
BB bb[IM_N];
Img img(int id) {
  if (id < 23) return {DOLLITEM_bits, DOLLITEM_W, DOLLITEM_H, (uint8_t)id};
  if (id < 27) return {DOLLTALL_bits, DOLLTALL_W, DOLLTALL_H, (uint8_t)(id - 23)};
  return {CAKEBIG_bits, CAKEBIG_W, CAKEBIG_H, 4};
}
const uint8_t KIND_ID[K_N] = {IM_PLACE + 0, IM_PLACE + 1, IM_WARD, IM_PLACE + 2, IM_PLACE + 3, IM_PLACE + 4, IM_PLACE + 5, IM_PLACE + 6};
int placeId(int kind, bool open) { return kind == K_WARDROBE ? (open ? IM_WARD_OPEN : IM_WARD) : KIND_ID[kind] + (open ? IM_OPEN - IM_PLACE : 0); }
bool imLit(const Img& im, int x, int y) {
  if (x < 0 || y < 0 || x >= im.w || y >= im.h) return false;
  return pgm_read_byte(im.bits + im.frame * ((im.w + 7) / 8) * im.h + y * ((im.w + 7) / 8) + (x >> 3)) & (1 << (x & 7));
}
void initBB() {
  static bool done = false;
  if (done) return;
  done = true;
  for (int id = 0; id < IM_N; id++) {
    Img im = img(id);
    int x0 = 99, x1 = -1, y0 = 99, y1 = -1;
    for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) if (imLit(im, x, y)) { x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); }
    bb[id] = {(int8_t)x0, (int8_t)x1, (int8_t)y0, (int8_t)y1};
  }
}
int imH(int id, bool half = false) { int h = bb[id].y1 - bb[id].y0 + 1; return half ? (h + 1) / 2 : h; }
int imW(int id, bool half = false) { int w = bb[id].x1 - bb[id].x0 + 1; return half ? (w + 1) / 2 : w; }

const char* const CAT[] = {                  // the cat (looks left), the same as in the Kite game
  "..#...#........", "..##.##........", "..#######......", ".#########.....", ".##.###.##.....", ".#########.....",
  "..#######......", "..########.....", "..##########...", "..###########..", ".############..", ".############.#",
  ".############.#", ".###########.##", "..##########.#.", "..####..####..."};
const char* const HEART[] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
const char* const NOTE[] = {"..##", "..#.", "..#.", "###.", "###."};

struct Spot { int16_t x; uint8_t kind; int8_t content; bool seen; };
Spot spot[MAXS];
Level L;
Phase phase;
int level, nSp, worldW, dollX, catX, cam;
int dogX, dogDir, walkPh;
int order[MAXT], given, carried, openIdx, misses, starN, lastResult;
int phT, tick, cryIn, playAt, playsLeft, shakeN;
int mouseIn, mouseX, mouseTo, mouseToy;      // the mouse carries a toy (mouseToy < 0 = not running)
int16_t accPrev[3];
bool accPrevOk, autoplay, hold[2], prevBtn[3], armed;
float tx0, ty0, txF, tyF;
int zeroN;
uint32_t allSince;

bool btn(int i) { return digitalRead(PIN_BTN[i]) == LOW; }
void setClock(uint32_t hz) { u8g2.setBusClock(hz); Wire.setClock(hz); }
int wanted() { return given < L.toys ? order[given] : -1; }

void pic(const char* const* r, int n, int x, int y, bool flip = false, bool halo = true) {   // text bitmaps (cat, heart, note)
  int w = strlen(r[0]);
  if (x > 130 || x + w < -2) return;
  for (int pass = halo ? 0 : 1; pass < 2; pass++) {
    u8g2.setDrawColor(pass);
    for (int j = 0; j < n; j++)
      for (int i = 0; i < w; i++) {
        if (r[j][i] != '#') continue;
        int px = x + (flip ? w - 1 - i : i), py = y + j;
        if (px < 1 || px > 126 || py < 1 || py > 126) continue;
        if (pass) u8g2.drawPixel(px, py); else u8g2.drawBox(px - 1, py - 1, 3, 3);
      }
  }
  u8g2.setDrawColor(1);
}

// Pixellab sprite: cx = centre, bottom = last drawn row; half = downscaled 2x (2x2 blocks, lit when at least 2 points)
void blit(int id, int cx, int bottom, bool flip = false, bool halo = true, bool half = false) {
  const Img im = img(id);
  const BB b = bb[id];
  int sw = imW(id, half), sh = imH(id, half), ox = cx - sw / 2, oy = bottom - sh + 1;
  if (ox > 130 || ox + sw < -2) return;
  for (int pass = halo ? 0 : 1; pass < 2; pass++) {
    u8g2.setDrawColor(pass);
    for (int j = 0; j < sh; j++)
      for (int i = 0; i < sw; i++) {
        int si = flip ? sw - 1 - i : i;
        bool on;
        if (half) {
          int c = 0;
          for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) c += imLit(im, b.x0 + si * 2 + dx, b.y0 + j * 2 + dy);
          on = c >= 2;
        } else on = imLit(im, b.x0 + si, b.y0 + j);
        if (!on) continue;
        int px = ox + i, py = oy + j;
        if (pass) { if (px >= 0 && px < 128 && py >= 0 && py < 128) u8g2.drawPixel(px, py); }
        else u8g2.drawBox(px - 1, py - 1, 3, 3);
      }
  }
  u8g2.setDrawColor(1);
}

int contentId(int c) {
  return c >= 0 ? c : c == C_MOUSE ? IM_MOUSE : c == C_SPIDER ? IM_SPIDER : c == C_SOCK ? IM_SOCK : c == C_DUST ? IM_DUST : -1;
}

void newGame(int lvl) {
  initBB();
  level = constrain(lvl, 0, PROG_LEVELS - 1);
  L = LEVELS[level];
  nSp = L.spots;
  int pitch = level == 0 ? 30 : 36, gap = level == 0 ? 72 : 66, nl = nSp / 2;   // room for the dog and the cat between the hiding places and the doll
  worldW = max(128, nSp * pitch + gap);
  dollX = nl * pitch + gap / 2;               // doll centre
  catX = dollX + 24;                          // left edge of the cat
  uint8_t kinds[K_N];
  for (int i = 0; i < K_N; i++) kinds[i] = i;
  for (int i = K_N - 1; i > 0; i--) { int j = random(i + 1); uint8_t t = kinds[i]; kinds[i] = kinds[j]; kinds[j] = t; }
  int8_t cont[MAXS];
  int toyIds[MAXT];
  for (int i = 0; i < MAXT; i++) toyIds[i] = i;
  for (int i = MAXT - 1; i > 0; i--) { int j = random(i + 1); int t = toyIds[i]; toyIds[i] = toyIds[j]; toyIds[j] = t; }
  for (int i = 0; i < nSp; i++) cont[i] = i < L.toys ? toyIds[i] : (int8_t)(C_MOUSE - (i - L.toys) % 4);
  for (int i = 0; i < L.toys; i++) order[i] = toyIds[i];
  for (int i = L.toys - 1; i > 0; i--) { int j = random(i + 1); int t = order[i]; order[i] = order[j]; order[j] = t; }
  for (int i = nSp - 1; i > 0; i--) { int j = random(i + 1); int8_t t = cont[i]; cont[i] = cont[j]; cont[j] = t; }
  for (int i = 0; i < nSp; i++)
    spot[i] = { (int16_t)(i < nl ? pitch / 2 + i * pitch : nl * pitch + gap + pitch / 2 + (i - nl) * pitch), kinds[i], cont[i], false };
  phase = P_INTRO; phT = 0; tick = 0;
  given = 0; carried = -1; openIdx = -1; misses = 0; starN = 0;
  dogX = dollX - 26; dogDir = 1; walkPh = 0;
  cam = constrain(dogX - 64, 0, worldW - 128);
  cryIn = 4; playsLeft = L.distract ? (level >= 3 ? 2 : 1) : 0; playAt = -1; shakeN = 0;
  mouseToy = -1; mouseIn = 400;
  accPrevOk = false; hold[0] = hold[1] = false;
  zeroN = 6; tx0 = ty0 = txF = tyF = 0;
  Serial.printf("Doll: level %d, hiding places %d, toys %d, room %d px\n", level + 1, nSp, L.toys, worldW);
}

// --- Sensor: tilt (flashlight in the dark) and shaking ---
void readTilt() {
  float ax, ay;
  if (!accelOk() || !accelReadG(ax, ay)) return;
  float tx = ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay, ty = ACC_DOWN[0] * ax + ACC_DOWN[1] * ay;
  if (zeroN > 0) { tx0 += tx / 6; ty0 += ty / 6; if (--zeroN == 0) { txF = tx0; tyF = ty0; } return; }
  txF += 0.3f * (tx - txF); tyF += 0.3f * (ty - tyF);
}

bool shaken() {
  int16_t a[3];
  if (!accelOk() || !accelReadRaw(a)) return false;
  int d = accPrevOk ? abs(a[0] - accPrev[0]) + abs(a[1] - accPrev[1]) + abs(a[2] - accPrev[2]) : 0;
  memcpy(accPrev, a, sizeof(a)); accPrevOk = true;
  if (d > SHAKE_LSB) shakeN += 2; else if (shakeN > 0) shakeN--;
  return shakeN >= 6;
}

// --- Logic ---
int nearSpot() {
  int best = -1, bd = REACH + 1;
  for (int i = 0; i < nSp; i++) { int d = abs(spot[i].x - dogX); if (d < bd) { bd = d; best = i; } }
  return best;
}

void walk(int d) {
  dogDir = d;
  dogX = constrain(dogX + d * SPEED, 14, worldW - 14);
  walkPh++;
}

void finishGame(bool debug) {
  starN = debug || misses <= nSp ? 3 : misses <= 2 * nSp ? 2 : 1;
  lastResult = 2;
  if (!debug) progAdjust(GM_DOLL, starN == 3 ? 1 : misses > 3 * nSp ? -1 : 0);
  Serial.printf("Doll: end, useless openings %d (3 stars up to %d), stars %d\n", misses, nSp, starN);
  phase = P_END; phT = 0; carried = -1; mouseToy = -1;
  dogX = dollX - 26; dogDir = 1;
  soundPlay(SND_WIN);
}

void startCarry() {
  phase = P_CARRY; phT = 0; playAt = -1;
  int dist = abs(dollX - 26 - dogX);
  if (playsLeft > 0 && dist > 40 && random(100) < 70) { playsLeft--; playAt = dogX + (dollX - 26 > dogX ? 1 : -1) * dist / 2; }
}

void openSpot(int i) {
  openIdx = i; phase = P_OPEN; phT = 0;
  dogDir = spot[i].x >= dogX ? 1 : -1;
  int c = spot[i].content;
  spot[i].seen = true;
  if (c == wanted()) soundPlay(SND_CATCH);
  else {
    misses++;
    soundPlay(c >= 0 ? SND_HOP : c == C_MOUSE ? SND_CALL : c == C_SPIDER ? SND_DOWN : c == C_SOCK ? SND_SPLAT : c == C_DUST ? SND_SNIFF : SND_CLICK);
  }
}

void mouseStep() {
  if (mouseToy >= 0) {                       // running with a toy
    int d = spot[mouseTo].x - mouseX;
    if (abs(d) <= 3) { spot[mouseTo].content = mouseToy; spot[mouseTo].seen = false; mouseToy = -1; mouseIn = 300 + random(200); }
    else mouseX += d > 0 ? 3 : -3;
    return;
  }
  if (!L.mouse || phase != P_SEEK || --mouseIn > 0) return;
  int src[MAXS], ns = 0, dst[MAXS], nd = 0;
  for (int i = 0; i < nSp; i++) {
    if (abs(spot[i].x - dogX) < 20) continue;              // not where the dog is standing right now
    if (spot[i].content >= 0 && abs(spot[i].x - cam - 64) < 56) src[ns++] = i;   // from where: only what is visible
    else if (spot[i].content < 0) dst[nd++] = i;
  }
  if (!ns || !nd) { mouseIn = 60; return; }
  int s = src[random(ns)], d = dst[random(nd)];
  mouseToy = spot[s].content; mouseTo = d; mouseX = spot[s].x;
  spot[s].content = spot[d].content; spot[s].seen = false;
  spot[d].content = C_EMPTY;
  soundPlay(SND_CALL, 5);
}

int autoTarget() {                           // debug autoplayer: knows what it has already seen
  for (int i = 0; i < nSp; i++) if (spot[i].seen && spot[i].content == wanted()) return i;
  int best = -1;
  for (int i = 0; i < nSp; i++) if (!spot[i].seen && (best < 0 || abs(spot[i].x - dogX) < abs(spot[best].x - dogX))) best = i;
  return best;
}

void stepGame(bool left, bool right, bool act, bool anyPress) {
  tick++; phT++;
  int cryEvery = 50 + 30 * given;            // crying gets rarer with every delivered toy
  switch (phase) {
    case P_INTRO:
      if (phT == 4 || phT == 36) soundPlay(SND_CRY);
      if (phT >= INTRO_T || (anyPress && phT > 10)) { phase = P_SEEK; phT = 0; cryIn = 30; soundPlay(SND_GO); }
      return;
    case P_SEEK:
      if (autoplay) {
        int t = autoTarget();
        left = right = act = false;
        if (t >= 0) { int d = spot[t].x - dogX; if (abs(d) > 4) (d > 0 ? right : left) = true; else act = true; }
      }
      if (act) { int i = nearSpot(); if (i >= 0) { openSpot(i); break; } soundPlay(SND_BARK); }
      if (left != right) walk(right ? 1 : -1); else walkPh = 0;
      if (--cryIn <= 0) { soundPlay(SND_CRY); cryIn = cryEvery; }
      break;
    case P_OPEN:
      if (phT >= OPEN_T) {
        Spot& s = spot[openIdx];
        if (s.content == wanted()) { carried = s.content; s.content = C_EMPTY; startCarry(); }
        else { phase = P_SEEK; phT = 0; }
        openIdx = -1;
      }
      break;
    case P_CARRY: {
      int goal = dollX - 26, d = goal - dogX;
      if (playAt >= 0 && abs(playAt - dogX) <= SPEED) { phase = P_PLAY; phT = 0; playAt = -1; shakeN = 0; accPrevOk = false; walkPh = 0; break; }
      if (abs(d) <= SPEED) { dogX = goal; dogDir = 1; walkPh = 0; phase = P_GIVE; phT = 0; soundPlay(SND_GIGGLE); }
      else walk(d > 0 ? 1 : -1);
      break;
    }
    case P_PLAY: {                           // the dog plays by himself and forgot about the doll: shake the box
      if (phT % 20 == 1) soundPlay(SND_CRY, 3);
      bool wake = shaken() || (!accelOk() && anyPress) || (autoplay && phT > 40) || phT > PLAY_MAX_T;
      if (wake) { soundPlay(SND_BARK); phase = P_CARRY; phT = 0; }
      break;
    }
    case P_GIVE:
      if (phT >= GIVE_T) {
        given++; carried = -1;
        if (given >= L.toys) finishGame(false);
        else { phase = P_SEEK; phT = 0; cryIn = 40; }
      }
      break;
    case P_END:
      if (phT == 50) soundPlay(SND_PARTY);
      break;
  }
  mouseStep();
  int target = constrain(dogX - 64, 0, worldW - 128);
  cam += constrain(target - cam, -4, 4);
}

// --- Drawing ---
void drawSpot(const Spot& s, bool open) {
  int x = s.x - cam;
  if (x < -24 || x > 152) return;
  int top = FLOOR - imH(placeId(s.kind, false)) + 1;
  if (L.peek && s.content >= 0 && !open) blit(s.content, x, top + 11, false, false);   // peeks out from behind the hiding place
  blit(placeId(s.kind, open), x, FLOOR);
}

// Doll: mood 0 cries (3x cry loop, then sniffles and wipes an eye), 1 cries a lot (faster, shaking),
// 2 rejoices: since = steps since the toy was received (first joy, then laughing); cx = centre, bottom = feet
void drawDoll(int cx, int bottom, int mood, int since = 99) {
  const unsigned char* bits; int w, h, fr;
  if (mood == 2) {
    if (since < DOLLCHEER_FRAMES * 2) { bits = DOLLCHEER_bits; w = DOLLCHEER_W; h = DOLLCHEER_H; fr = since / 2; }
    else { bits = DOLLLAUGH_bits; w = DOLLLAUGH_W; h = DOLLLAUGH_H; fr = (tick / 2) % DOLLLAUGH_FRAMES; }
  } else if (mood == 1) {
    bits = DOLLCRY_bits; w = DOLLCRY_W; h = DOLLCRY_H; fr = tick % DOLLCRY_FRAMES; cx += (tick & 1) ? 1 : -1;
  } else {
    int cry = DOLLCRY_FRAMES * 2 * 3, c = tick % (cry + DOLLSNIFF_FRAMES * 2);   // 3x cry, 1x sniffle
    if (c < cry) { bits = DOLLCRY_bits; w = DOLLCRY_W; h = DOLLCRY_H; fr = (c / 2) % DOLLCRY_FRAMES; }
    else { bits = DOLLSNIFF_bits; w = DOLLSNIFF_W; h = DOLLSNIFF_H; fr = (c - cry) / 2; }
  }
  gfxSprite(bits, w, h, fr, cx - w / 2, bottom - h + 1, false, true);
}

void drawDog(int sx, int lift) {
  int fr = walkPh ? 1 + (walkPh / 2) % (DOGSMALLWALK_FRAMES - 1) : 0;
  gfxSprite(DOGSMALLWALK_bits, DOGSMALLWALK_W, DOGSMALLWALK_H, fr, sx - DOGSMALLWALK_W / 2, FLOOR - DOGSMALLWALK_H + 1 - lift, dogDir > 0, true);
}

void bigStar(int cx, int cy, int r, bool full) {   // four-point star (filled / outline only), as in Scrub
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

void darken(int lx, int ly) {                // darkness: only the flashlight circle and a small circle at the doll light up
  uint8_t* fb = u8g2.getBufferPtr();
  int dx2 = dollX - cam, dy2 = FLOOR - 18;
  for (int y = 0; y <= FLOOR; y++) {
    int a = LIGHT_R * LIGHT_R - (y - ly) * (y - ly), b = DOLL_LIGHT_R * DOLL_LIGHT_R - (y - dy2) * (y - dy2);
    uint8_t m = (uint8_t)~(1 << (y & 7));
    uint8_t* row = fb + (y >> 3) * 128;
    for (int x = 0; x < 128; x++) {
      if (a >= 0 && (x - lx) * (x - lx) <= a) continue;
      if (b >= 0 && (x - dx2) * (x - dx2) <= b) continue;
      row[x] &= m;
    }
  }
  for (int i = 0; i < 24; i++) {             // outline of the light so it is visible even on an empty wall
    float an = i * 0.2618f;
    int x = lx + (int)(LIGHT_R * cosf(an)), y = ly + (int)(LIGHT_R * sinf(an));
    if (x >= 0 && x < 128 && y >= 0 && y < FLOOR) u8g2.drawPixel(x, y);
  }
}

void drawBubble() {                          // at the top: which toy the doll wants; the tail / arrow points to the doll
  int w = wanted();
  if (w < 0) return;
  int dx = dollX - cam, bx = constrain(dx, 20, 107);
  if (phase == P_PLAY) bx += (tick & 1) ? 1 : -1;
  u8g2.setDrawColor(0); u8g2.drawBox(bx - 19, 0, 39, 37);
  u8g2.setDrawColor(1); u8g2.drawRFrame(bx - 18, 1, 37, 32, 5);
  if (!(phase == P_SEEK && phT < 24 && (phT / 4) % 2)) blit(w, bx, 30, false, false);   // a new toy blinks for a while
  if (dx < 2) { u8g2.drawLine(bx - 18, 13, bx - 20, 15); u8g2.drawLine(bx - 20, 15, bx - 18, 17); }                    // the doll is off screen to the left
  else if (dx > 125) { u8g2.drawLine(bx + 18, 13, bx + 20, 15); u8g2.drawLine(bx + 20, 15, bx + 18, 17); }             // off screen to the right
  else { u8g2.drawLine(bx - 2, 33, constrain(dx, bx - 4, bx + 4), 37); u8g2.drawLine(bx + 2, 33, constrain(dx, bx - 4, bx + 4), 37); }
}

void drawIntro() {                           // outdoors: the doll sits in the grass and cries thinly, the dog and the cat walk up to her
  u8g2.drawHLine(0, FLOOR, 128);
  for (int x = 5; x < 128; x += 13) { u8g2.drawLine(x, FLOOR - 1, x - 2, FLOOR - 5 - (x % 3)); u8g2.drawLine(x + 1, FLOOR - 1, x + 3, FLOOR - 4); }
  u8g2.drawCircle(104, 22, 9);               // little sun
  for (int i = 0; i < 8; i++) { float a = i * 0.785f + tick * 0.05f; u8g2.drawLine(104 + (int)(12 * cosf(a)), 22 + (int)(12 * sinf(a)), 104 + (int)(15 * cosf(a)), 22 + (int)(15 * sinf(a))); }
  int dx = min(-18 + phT * 2, 72), cx = min(-52 + phT * 2, 30);
  drawDoll(108, FLOOR, phT > 62 ? 2 : 0, phT - 62);
  if (phT < 60 && (phT / 6) % 2) { u8g2.drawLine(89, FLOOR - 30, 85, FLOOR - 34); u8g2.drawLine(127, FLOOR - 30, 127, FLOOR - 36); }   // "cries thinly"
  pic(CAT, 16, cx, FLOOR - 16, true);
  walkPh = dx < 72 ? phT : 0; dogDir = 1;
  drawDog(dx, 0);
  if (phT > 62) pic(HEART, 6, 105, FLOOR - 46 - (phT - 62) / 3);
}

void drawEnd() {
  u8g2.drawHLine(0, FLOOR, 128);
  int c = 64 - dollX;                        // doll in the middle
  drawDoll(dollX + c, FLOOR, 2);
  pic(CAT, 16, catX + c + 2, FLOOR - 16 - ((phT / 5) % 2 ? 0 : 2));
  walkPh = 0; dogDir = 1;
  drawDog(dollX - 26 + c, (phT / 5) % 2 ? 3 : 0);
  if ((phT / 3) % 5 != 4) pic(HEART, 6, 61, FLOOR - 46 - (phT / 4) % 3);
  for (int i = 0; i < 3; i++) {
    bool got = i < starN && phT > 24 + (i + 1) * 14;
    bigStar(40 + i * 24, 36 - (got && (phT / 6 + i) % 4 == 0 ? 2 : 0), 9, got);
  }
  for (int i = 0; i < L.toys; i++) blit(order[i], 64 - L.toys * 7 + i * 14 + 7, 125, false, false, true);
}

void draw() {
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  if (phase == P_INTRO) { drawIntro(); return; }
  if (phase == P_END) { drawEnd(); return; }
  // wall: dotted wallpaper and a window, floor
  for (int wx = (cam / 16) * 16; wx < cam + 128; wx += 16)
    for (int y = 30; y < FLOOR - 4; y += 16) u8g2.drawPixel(wx - cam + ((y / 16) & 1) * 8, y);
  u8g2.drawHLine(0, FLOOR, 128);
  for (int i = 0; i < nSp; i++) drawSpot(spot[i], i == openIdx && phT > 2);
  int mood = phase == P_GIVE ? 2 : phase == P_PLAY ? 1 : 0;
  pic(CAT, 16, catX - cam, FLOOR - 16);
  drawDoll(dollX - cam, FLOOR, mood, phase == P_GIVE ? phT : 99);
  if (phase == P_GIVE) {
    blit(carried, dollX - cam - 19, FLOOR, false, true, true);
    pic(HEART, 6, dollX - 3 - cam, FLOOR - 46 - phT / 4);
  }
  if (mouseToy >= 0) {                       // the mouse runs with a toy on its back
    bool r = spot[mouseTo].x > mouseX;
    blit(mouseToy, mouseX - cam, FLOOR - 8 - (tick & 1), false, true, true);
    blit(IM_MOUSE, mouseX - cam, FLOOR, !r, true, true);
  }
  int sx = dogX - cam;
  if (carried >= 0 && phase == P_CARRY)      // toy in the mouth: under the head, the dog covers it (first the toy, then the dog)
    blit(carried, sx + dogDir * 17, FLOOR - 9 + ((walkPh / 2) & 1), false, true, true);
  drawDog(sx, 0);
  if (phase == P_OPEN) {                     // the content pops out of the hiding place and crawls back (the right toy stays out)
    const Spot& s = spot[openIdx];
    int pc = contentId(s.content);
    bool keep = s.content == wanted();
    int up = phT < 6 ? phT * 2 : (keep || phT < OPEN_T - 6) ? 12 : (OPEN_T - phT) * 2;
    int wob = s.content < 0 && s.content != C_EMPTY ? ((phT / 2) & 1) : 0;
    int pt = FLOOR - imH(placeId(s.kind, false)) + 1;
    if (pc >= 0) blit(pc, s.x - cam + wob, pt + 10 - up);
    else if (phT < 12) for (int i = 0; i < 3; i++) u8g2.drawCircle(s.x - cam - 6 + i * 6, FLOOR - imH(placeId(s.kind, false)) + 4 - phT / 2 - (i & 1) * 3, 1 + phT / 5);   // only puffs of dust
  } else if (carried >= 0 && phase == P_PLAY) {               // playing: the toy bounces above the muzzle, notes
    int b = phT % 12, h = (b < 6 ? b : 12 - b) * 2;
    blit(carried, sx + dogDir * 18, FLOOR - 6 - h, false, true, true);
    pic(NOTE, 5, sx - dogDir * 8, FLOOR - 36 - (phT / 3) % 6);
    pic(NOTE, 5, sx - dogDir * 16, FLOOR - 30 - (phT / 3 + 3) % 6);
  }
  if (L.dark) {
    int lx = sx, ly = FLOOR - 22;
    if (accelOk() && !zeroN) { lx += constrain((int)((txF - tx0) * 220), -80, 80); ly += constrain((int)((tyF - ty0) * 220), -60, 14); }
    darken(constrain(lx, 0, 127), ly);
  }
  if (phase == P_PLAY && phT > PLAY_HINT_T) {               // hint: shake the box
    int w = (phT / 2) % 4, ox = (w == 1 ? 3 : w == 3 ? -3 : 0), hx = constrain(sx, 20, 107), hy = 40;
    u8g2.setDrawColor(0); u8g2.drawBox(hx - 17, hy - 9, 35, 19);
    u8g2.setDrawColor(1);
    u8g2.drawRFrame(hx - 8 + ox, hy - 6, 17, 13, 2);
    u8g2.drawFrame(hx - 5 + ox, hy - 3, 11, 7);
    u8g2.drawLine(hx - 13, hy - 4, hx - 15, hy); u8g2.drawLine(hx - 15, hy, hx - 13, hy + 4);
    u8g2.drawLine(hx + 13, hy - 4, hx + 15, hy); u8g2.drawLine(hx + 15, hy, hx + 13, hy + 4);
  }
  if (phase != P_GIVE) drawBubble();
  // strip at the bottom: delivered toys, the rest as dots
  for (int i = 0; i < L.toys; i++) {
    int x = 64 - L.toys * 7 + i * 14 + 1;
    if (i < given) blit(order[i], x + 5, 125, false, false, true);
    else u8g2.drawBox(x + 4, FLOOR + 9, 3, 3);
  }
}

bool leave() { setClock(400000); return false; }

}  // namespace

void dollStart() {
  lastResult = 0; allSince = 0; armed = false; autoplay = false;
  for (bool& b : prevBtn) b = true;          // a button held from the games menu does not count
  if (!accelOk()) Serial.println("Doll: accelerometer not found (shake = any button, the flashlight shines on the dog)");
  randomSeed(micros());
  newGame(progLevel(GM_DOLL));
  setClock(800000);
}

int dollResult() { return lastResult; }

bool dollTick(uint8_t) {
  bool b[3] = {btn(0), btn(1), btn(2)};
  uint32_t now = millis();
  if (b[0] && b[1] && b[2]) {                // all three ~1 s = leave
    if (!allSince) allSince = now;
    else if (now - allSince >= 1000) { soundPlay(SND_CLICK); return leave(); }
  } else allSince = 0;
  if (!armed) { if (!b[0] && !b[1] && !b[2]) armed = true; else b[0] = b[1] = b[2] = false; }
  bool press[3];
  for (int i = 0; i < 3; i++) { press[i] = armed && b[i] && !prevBtn[i]; prevBtn[i] = b[i]; }

  while (Serial.available()) {               // debug (D / P = display preview is handled by main.cpp)
    int c = Serial.peek();
    if (c == 'D' || c == 'P') break;
    Serial.read();
    if (c == 'g') { if (phase != P_END) { given = L.toys; finishGame(true); } }
    else if (c == 'n') newGame(progLevel(GM_DOLL));
    else if (c == 'a') autoplay = !autoplay;                 // plays by itself (remembers what it saw)
    else if (c == 'h') { hold[0] = true; hold[1] = false; }  // hold left / right / release
    else if (c == 'l') { hold[1] = true; hold[0] = false; }
    else if (c == 'k') hold[0] = hold[1] = false;
    else if (c == 'o') press[1] = true;                      // button 2
    else if (c == 's') shakeN = 10;                          // shake
    else if (c == 'm') mouseIn = 1;                          // mouse now
    else if (c == 'p') { if (phase == P_SEEK && carried < 0) { carried = wanted(); for (int i = 0; i < nSp; i++) if (spot[i].content == carried) spot[i].content = C_EMPTY; phase = P_PLAY; phT = 0; } }   // test of playing with a toy
    else if (c == 't') {
      Serial.printf("Doll: phase %d, dog %d, delivered %d / %d, wants %d, useless %d, hiding places:", phase, dogX, given, L.toys, wanted(), misses);
      for (int i = 0; i < nSp; i++) Serial.printf(" %d@%d", spot[i].content, spot[i].x);
      Serial.println();
    }
  }

  if (L.dark) readTilt();
  stepGame(b[0] || hold[0], b[2] || hold[1], press[1], press[0] || press[1] || press[2]);
  draw();
  fastSendBuffer(u8g2.getBufferPtr());
  if (phase == P_END && phT > END_T) return leave();
  return true;
}

// Icon for the games menu: the doll's head with pigtails, a tear runs down her face
void iconDoll(int cx, int cy, int t) {
  u8g2.drawCircle(cx, cy + 2, 10);
  u8g2.drawDisc(cx - 10, cy - 8, 3); u8g2.drawDisc(cx + 10, cy - 8, 3);                 // bows
  u8g2.drawHLine(cx - 5, cy, 3); u8g2.drawHLine(cx + 3, cy, 3);                         // closed eyes
  u8g2.drawCircle(cx, cy + 7, 2);                                                       // mouth
  int ph = t % 6;
  u8g2.drawBox(cx - 5, cy + 2 + ph, 2, 2);
  u8g2.drawBox(cx + 4, cy + 2 + (ph + 3) % 6, 2, 2);
}
