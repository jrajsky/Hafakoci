// Minigame "Cake" ("Jak pejsek a kocicka varili dort") - HORIZONTAL layout: the cat on the left (CATH, Pixellab, side view
// with the head in 3/4 view) sends ingredients along 3 parallel sloped shelves to the right, the dog on the right (DOGBOWL, Pixellab)
// holds a bowl at the end of one of the shelves. Buttons 1 / 2 / 3 = shelf bottom / middle / top (diagonal "/").
// Still provisional: drawing of the shelves, HUD and the final scenes.
// Same rules as in the vertical layout (game_cake.cpp): catch the good ones, let the bad ones fall, GOAL good ones
// fill the mold, MAX_RUINED bad ones in the bowl = spoiled cake -> ending from the fairy tale.

#include "games/cake/game_cake.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include "core/sound.h"
#include "core/pins.h"
#include "games/game_prog.h"
#include "sprites/dog/dog_bowl.h"         // dog with a bowl: 0 at the chest, 1..5 raising above the head, 6..11 squat with the bowl low
#include "games/cake/cake_items.h"          // ingredient icons 16x16, order = Kind
#include "sprites/cat/cat_h.h"           // cat from the side (looks at the dog) with the head in 3/4 view, reaches to the shelves
#include "games/cake/cake_big.h"            // the same 32x32 - above the cat before the throw
#include "games/cake/dog_eat.h"          // happy ending: the dog takes a piece of the cake and eats it
#include "games/cake/cat_eat.h"         // happy ending: the cat too (from the side, head in 3/4 view)
#include "room/celebrate.h"           // happy ending: joy from the front (various movements, no jumping)
#include "sprites/cat/cat_walk.h"          // intro: the cat arrives and waves (Pixellab, head swap)
#include "sprites/cat/cat_hello.h"         // intro: the cat sideways, head nods to the player as a greeting (tools/sprites/cat_hello_h.py)
#include "sprites/dog/dog_walk.h"           // intro: the dog arrives (same walk as in the dog's life in the room)
#include "sprites/dog/dog_idle.h"           // intro: the dog wags its tail (same clip as the idle dog in the room)
#include "games/cake/bad_dog.h"              // foreign bad bulldog (Pixellab): run 0..7, gobbling 8..15
#include "games/cake/bad_dog_belly.h"        // bad bulldog (Pixellab): fall on the back 0..1, rocking on the back with a full belly 2..5

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;
void drawXBMFlip(int x, int y, int w, int h, const unsigned char* bits, bool flip);

namespace {

// --- Rules and tempo ---
// By difficulty level (game_prog): how many good ingredients fill the cake, from how many caught the game speeds up (and 2 ingredients
// at once), share of bad ingredients; from level RECIPE_FROM the cat sets a recipe (2 of the 4 good ingredients, shown top-left):
// only those count, another good ingredient in the bowl = the dog spits it out (no penalty, just a delay).
constexpr int GOALS[PROG_LEVELS]   = {8, 10, 12, 12, 12};
constexpr int LATES[PROG_LEVELS]   = {8, 8, 6, 6, 3};
constexpr int BAD_PCT[PROG_LEVELS] = {25, 35, 35, 25, 25};
constexpr int RECIPE_FROM = 3, RECIPE_PCT = 65;   // RECIPE_PCT = share of good ingredients that come from the recipe
int GOAL = 12, LATE = 8, level = 0;
uint8_t recipe = 0;                         // Kind bits of the wanted ingredients (0 = all good ones)
constexpr int MAX_RUINED  = 3;
constexpr int IDLE_TICKS  = 500;            // ~30 s without a press, a catch or a bad one dodged -> the cat stops sending
constexpr int PICK_TICKS  = 4;              // the cat reaches for an ingredient
constexpr int HOLD_TICKS  = 16;             // how long she shows it (big icon) before sending
constexpr int REST_TICKS  = 4;              // arm stretched after sending
constexpr int STUN_TICKS  = 16;
constexpr int SPLAT_TICKS = 16;
constexpr int HAPPY_TICKS = 8;
constexpr int FINISH_TICKS = 25, FAIL_TICKS = 30, END_GOOD_TICKS = 140;

// --- Scene (see the layout design) ---
constexpr int FLOOR_Y    = 122;
constexpr int ITEM_SZ    = CAKEITEM_W;      // 16
// Shelves (0 bottom, 1 middle, 2 top): they start at the cat's paw, end at the bowl rim in the dog's poses
constexpr int RAMP_X0    = 26;              // all shelves start one below the other just before the cat (the arm is in front of them)
constexpr int RAMP_Y0[3] = {97, 86, 61};    // the shelves are parallel (slope 7 px) - the top one starts 2 px higher than where the cat reaches
constexpr int HELD_X[3]  = {24, 22, 5};    // ingredient in the paw: centred above the paw (end of the clip CATH_REACH_*)
constexpr int HELD_Y[3]  = {81, 70, 45};    // = ingredient height at the start of the shelf (no jump on release)    //   and with its bottom on it; after release it moves to the start of the shelf
// CATH (Cat v2): frame 0 = rest, then 3 frames to the paw position for each shelf (bottom / middle / top)
constexpr int REACH_OFS[3] = {1, 4, 6}, REACH_LEN[3] = {3, 2, 3};
constexpr int RAMP_X1    = 93;
constexpr int RAMP_Y1[3] = {103, 84, 64};   // = BOWL_RIM
constexpr int CATCH_X    = 91;              // x of the ingredient in the bowl
constexpr int CATCH_STEP = 6;               // at this position the ingredient is at the end of the shelf = in the bowl
constexpr int MISS_DX    = 2;               // fall from the end of the shelf: horizontal px per step, vertically it accelerates
constexpr int MISS_GRACE = 6;               // how many px it has already fallen and can still be caught (late press)
constexpr int DOG_X      = 90;              // left edge of the dog sprite (looks left)
constexpr int BOWL_CX[3] = {DOG_X + 8, DOG_X + 10, DOG_X + 12};   // bowl centre in the poses (bottom / chest / top)
constexpr int BOWL_RIM[3] = {103, 84, 64};  // top edge of the bowl in the poses
constexpr int POSE_TOP = 5, POSE_LOW = -6;
constexpr int BLEH_FIRST = 12, BLEH_N = 6;   // DOGBOWL frames with the "yuck" reaction (bowl at the chest)  // dogPos: 0 chest, 1..5 raising (frame = dogPos), -1..-6 squat (5 - dogPos)
constexpr int CAT_CX     = 8;               // centre of the cat's body (tail off the display on the left)
constexpr int BIG_X      = (128 - CAKEBIG_W) / 2, BIG_Y = 4;   // big icon at the top centre of the display

const char* const P_STAR[] = {"....#....", "....#....", "...###...", "#########", ".#######.", "..#####..",
                              "..##.##..", ".##...##.", ".#.....#."};

enum Kind : uint8_t { EGG, MILK, BUTTER, SUGAR, MOUSE, BONE, ONION, PICKLE, KIND_N };
constexpr int GOOD_N = MOUSE;
static_assert(CAKEITEM_N == KIND_N && CAKEBIG_N == KIND_N, "cake_items.h / cake_big.h must have the icons in Kind order");
inline bool isBad(uint8_t k) { return k >= GOOD_N; }
inline bool wanted(uint8_t k) { return !isBad(k) && (!recipe || ((recipe >> k) & 1)); }

enum Phase : uint8_t { G_PLAY, G_FINISH, G_FAIL, G_END_GOOD, G_END_BAD, G_INTRO };
enum ItemSt : uint8_t { I_NONE, I_HELD, I_ROLL, I_MISS, I_SPLAT, I_FLY };
enum CatSt : uint8_t { C_PICK, C_HOLD, C_REST };

struct Item {
  ItemSt st;
  uint8_t kind, lane;
  int8_t step;
  int8_t t;                                 // countdown of steps to the next move
  int8_t dur;                               // length of the current move (for smooth drawing between positions)
  int16_t x, y;
  int8_t vx, vy;
};

constexpr int MAX_ITEMS = 4;
Item items[MAX_ITEMS];

struct Puff { int16_t x, y; int8_t age; };  // stink trail: a wisp rises from the place where the bad ingredient passed
constexpr int MAX_PUFFS = 8, PUFF_TICKS = 12;
Puff puffs[MAX_PUFFS];

void addPuff(int x, int y) {
  for (auto& p : puffs) if (p.age >= PUFF_TICKS) { p = { (int16_t)x, (int16_t)y, 0 }; return; }
}

Phase phase;
uint32_t tick;
int pt;
int caught, ruined, throws, badStreak, idleTicks;
int dogLane, dogPos, stun, happy, sparkle;   // dogLane = where he wants to go (logic), dogPos = where he is (animation)
CatSt cat;
int catT;
int endFirst;                               // happy ending: who goes first and thus twice (0 cat, 1 dog)
int catClip, catK, catGoal;                 // paw: clip (shelf 0..2), frame in it (0 = bottom), goal (-1 = down)
int lastLane, nextKind;

int rampY(int lane, int x) {                // height of the top edge of the shelf at x
  x = constrain(x, RAMP_X0, RAMP_X1);
  return RAMP_Y0[lane] + (RAMP_Y1[lane] - RAMP_Y0[lane]) * (x - RAMP_X0) / (RAMP_X1 - RAMP_X0);
}
int stepX(int lane, int step) {             // x of the ingredient at position step (0 = in the paw, 1 = start of the shelf, CATCH_STEP = in the bowl)
  if (step == 0) return HELD_X[lane];
  return RAMP_X0 + 1 + (CATCH_X - RAMP_X0 - 1) * (step - 1) / (CATCH_STEP - 1);
}
int itemY(int lane, int x) { return rampY(lane, x + ITEM_SZ / 2) - ITEM_SZ; }   // the ingredient stands on the shelf

int stepTicks()  { return caught >= LATE ? 4 : throws > 3 ? 5 : 7; }
int maxRolling() { return caught >= LATE ? 2 : 1; }

int rolling() {
  int n = 0;
  for (auto& it : items) if (it.st == I_ROLL) n++;
  return n;
}

Item* freeItem() {
  for (auto& it : items) if (it.st == I_NONE) return &it;
  return nullptr;
}

void planThrow() {
  int lane = random(3);
  if (lane == lastLane && random(100) < 70) lane = (lane + 1 + random(2)) % 3;
  bool bad;
  if (throws < 3)       bad = false;
  else if (throws == 3) bad = true;
  else                  bad = badStreak < 2 && random(100) < BAD_PCT[level] + (caught >= LATE ? 5 : 0);
  nextKind = bad ? GOOD_N + random(KIND_N - GOOD_N) : random(GOOD_N);
  if (!bad && recipe && (throws < 3 || random(100) < RECIPE_PCT)) while (!wanted(nextKind)) nextKind = random(GOOD_N);
  lastLane = lane;
  catGoal = lane;
  cat = C_PICK;
  catT = PICK_TICKS;
}

void updateCat() {
  // paw: to another shelf first down (clip backwards), then up with its clip; 1 frame per step
  if (catK > 0 && catGoal != catClip) catK--;
  else if (catGoal >= 0 && catK == 0) catClip = catGoal, catK = 1;
  else if (catGoal >= 0 && catK < REACH_LEN[catClip]) catK++;
  switch (cat) {
    case C_PICK:                             // the arm reaches the shelf, then places the ingredient there
      if (catT > 0) catT--;
      if (catT > 0 || catClip != catGoal || catK < REACH_LEN[catClip]) break;
      if (Item* it = freeItem()) {
        *it = { I_HELD, (uint8_t)nextKind, (uint8_t)lastLane, 0, 0, 0,
                (int16_t)HELD_X[lastLane], (int16_t)HELD_Y[lastLane], 0, 0 };
        cat = C_HOLD;
        catT = HOLD_TICKS;
      } else catT = 1;
      break;
    case C_HOLD:
      if (rolling() >= maxRolling()) break;
      if (--catT > 0) break;
      for (auto& it : items) if (it.st == I_HELD) { it.st = I_ROLL; it.t = it.dur = stepTicks(); }
      throws++;
      badStreak = isBad(nextKind) ? badStreak + 1 : 0;
      cat = C_REST;
      catT = REST_TICKS;
      break;
    case C_REST:
      if (catT > 0) catT--;
      else if (idleTicks < IDLE_TICKS) planThrow();
      else catGoal = -1;                     // nobody is playing: paw down and waits
      break;
  }
}

void catchItem(Item& it) {
  if (!wanted(it.kind)) {                   // yuck: spit it back to the left (a bad ingredient spoils the cake, a good one outside the recipe only delays)
    if (isBad(it.kind)) ruined++;
    soundPlay(SND_BAD);
    stun = STUN_TICKS;
    it.st = I_FLY;
    it.vx = -3;
    it.vy = -4;
  } else {
    caught++;
    soundPlay(SND_CATCH);
    idleTicks = 0;
    happy = HAPPY_TICKS;
    sparkle = HAPPY_TICKS;
    it.st = I_NONE;
  }
}

void landed(Item& it) {
  if (isBad(it.kind)) {
    idleTicks = 0;
    it.st = I_FLY;
    it.vx = -2;
    it.vy = -4;
  } else {
    it.st = I_SPLAT;
    soundPlay(SND_SPLAT);
    it.t = SPLAT_TICKS;
  }
}

void updateItems() {
  for (auto& it : items) {
    switch (it.st) {
      case I_ROLL:
        if (--it.t <= 0) {
          it.t = it.dur = stepTicks();
          if (it.step < CATCH_STEP) {
            if (isBad(it.kind) && it.step > 0) addPuff(it.x + ITEM_SZ / 2, rampY(it.lane, it.x + ITEM_SZ / 2) - 1);
            it.step++;
            it.x = stepX(it.lane, it.step);
            it.y = itemY(it.lane, it.x);
          }
        }
        if (it.step == CATCH_STEP) {          // at the end of the shelf: into the bowl, otherwise it falls on smoothly
          if (it.lane == dogLane && stun == 0) catchItem(it);
          else { it.st = I_MISS; it.vx = MISS_DX; it.vy = 0; it.t = it.y; }   // t: height of the end of the shelf
        }
        break;
      case I_MISS:                          // fall from the end of the shelf (accelerating); can still be caught for a moment
        it.x += it.vx;
        it.y += it.vy;
        if (it.vy < 6) it.vy++;
        if (it.lane == dogLane && stun == 0 && it.y <= it.t + MISS_GRACE) { catchItem(it); break; }
        if (it.y + ITEM_SZ >= FLOOR_Y) { it.y = FLOOR_Y - ITEM_SZ; landed(it); }
        break;
      case I_SPLAT:
        if (--it.t <= 0) it.st = I_NONE;
        break;
      case I_FLY:
        it.x += it.vx;
        it.y += it.vy;
        it.vy++;
        if ((it.vy > 0 && it.y + ITEM_SZ >= FLOOR_Y) || it.x < -ITEM_SZ || it.x > 128) it.st = I_NONE;
        break;
      default: break;
    }
  }
}

// --- Drawing ---
void drawPic(const char* const* rows, int n, int x, int y) {
  for (int j = 0; j < n; j++)
    for (int i = 0; rows[j][i]; i++)
      if (rows[j][i] == '#') u8g2.drawPixel(x + i, y + j);
}

void drawIcon(uint8_t kind, int x, int y) {
  drawXBMFlip(x, y, CAKEITEM_W, CAKEITEM_H, CAKEITEM_bits + kind * ((CAKEITEM_W + 7) / 8) * CAKEITEM_H, false);
}

// Figure in front of the shelves: first a black 1 px border around the body (covers the shelves behind it), then the body
void drawFrameHalo(const unsigned char* bits, int w, int h, int frame, int x, int y) {
  const int rb = (w + 7) / 8;
  const unsigned char* f = bits + frame * rb * h;
  u8g2.setDrawColor(0);
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (pgm_read_byte(f + j * rb + (i >> 3)) & (1 << (i & 7))) u8g2.drawBox(x + i - 1, y + j - 1, 3, 3);
  u8g2.setDrawColor(1);
  drawXBMFlip(x, y, w, h, f, false);
}

void drawFrame(const unsigned char* bits, int w, int h, int frame, int x, int y, bool flip) {
  drawXBMFlip(x, y, w, h, bits + frame * ((w + 7) / 8) * h, flip);
}

void drawStink(int x, int y) {
  for (int i = 0; i < 5; i++) u8g2.drawPixel(x + (((i + (tick >> 1)) >> 1) & 1), y + i);
}

// Stink trail: a wavy wisp rises from a place on the shelf (fits under the shelf above it) and vanishes at the top
void drawPuff(const Puff& p) {
  static const int8_t WAVE[6] = {0, 1, 2, 2, 1, 0};
  constexpr int LEN = 5;
  int len = (p.age < PUFF_TICKS - LEN) ? LEN : PUFF_TICKS - p.age;
  for (int r = 0; r < len; r++) u8g2.drawPixel(p.x + WAVE[(r + p.age + (tick >> 1)) % 6] - 1, p.y - p.age - r);
}

void drawSparkle(int x, int y) {
  u8g2.drawHLine(x - 2, y, 5);
  u8g2.drawVLine(x, y - 2, 5);
}

// Cat from the side (looks at the dog), head in 3/4 view: frame by the paw
void drawCat() {
  int catPos = catK ? REACH_OFS[catClip] + catK - 1 : 0;
  int x = CAT_CX - CATH_CX, y = FLOOR_Y - CATH_H + 1;
  drawFrameHalo(CATH_bits, CATH_W, CATH_H, catPos, x, y);
}

// Shelf = a board: top edge (ingredients rolled along it), bottom edge 2 px lower, tree rings and ends
void drawRamps() {
  constexpr int THICK = 2, GRAIN = 11;
  for (int l = 0; l < 3; l++) {
    u8g2.drawLine(RAMP_X0, RAMP_Y0[l], RAMP_X1, RAMP_Y1[l]);
    u8g2.drawLine(RAMP_X0, RAMP_Y0[l] + THICK, RAMP_X1, RAMP_Y1[l] + THICK);
    u8g2.drawVLine(RAMP_X0, RAMP_Y0[l], THICK + 1);
    u8g2.drawVLine(RAMP_X1, RAMP_Y1[l], THICK + 1);
    for (int x = RAMP_X0 + 14; x < RAMP_X1 - 4; x += GRAIN) u8g2.drawVLine(x, rampY(l, x) + 1, THICK - 1);
  }
}

void drawStinkCloud(int cx, int y0);

// The dog stands on the right and holds the bowl at the chest / above the head / in a squat - by dogPos, which catches up to the chosen shelf.
// After catching a bad ingredient (stun): "yuck" - sniffs into the bowl and recoils with the head (holds the bowl at the chest); the first half of the clip
// (frames 12..17) plays during half of the stun, then he stays turned away.
void drawDog(int hop) {
  int x = DOG_X, y = FLOOR_Y - DOGBOWL_H + 1 - hop;
  int frame = (dogPos >= 0) ? dogPos : 5 - dogPos;
  if (stun) frame = BLEH_FIRST + min(BLEH_N - 1, (STUN_TICKS - stun) * BLEH_N / (STUN_TICKS / 2));
  drawFrameHalo(DOGBOWL_bits, DOGBOWL_W, DOGBOWL_H, frame, x, y);
  if (stun) return;
  int bx = BOWL_CX[dogLane], by = BOWL_RIM[dogLane] - hop;
  if (sparkle && (tick & 2)) { drawSparkle(bx - 8, by - 4); drawSparkle(bx + 8, by - 6); }
}

void updateDogPose() {                      // by 1 frame per step, on a long way (top <-> bottom) by 2
  if (stun) { dogPos = 0; return; }         // "yuck" is at the chest, then returns to the shelf
  int target = (dogLane == 2) ? POSE_TOP : (dogLane == 1) ? 0 : POSE_LOW;
  int d = target - dogPos;
  if (d) dogPos += (d > 0 ? 1 : -1) * ((abs(d) > 3) ? 2 : 1);
}

void drawSplash(int cx, int a) {
  static const int8_t VX[4] = {-2, -1, 1, 2}, VY[4] = {-3, -4, -4, -3};
  int hw = (a < 4) ? 3 + a * 2 : (a > SPLAT_TICKS - 5) ? (SPLAT_TICKS - a) * 2 : 9;
  if (hw > 0) {
    u8g2.drawHLine(cx - hw, FLOOR_Y - 1, 2 * hw + 1);
    if (hw > 3) u8g2.drawHLine(cx - hw + 3, FLOOR_Y - 2, 2 * hw - 5);
  }
  for (int i = 0; i < 4; i++) {
    int y = FLOOR_Y - 3 + VY[i] * a + a * (a - 1) / 2;
    if (y < FLOOR_Y - 2) u8g2.drawBox(cx + VX[i] * a, y, 2, 2);
  }
}

void drawItem(const Item& it) {
  bool bad = isBad(it.kind);
  if (it.st == I_SPLAT) { drawSplash(it.x + ITEM_SZ / 2, SPLAT_TICKS - it.t); return; }
  int x = it.x, y = it.y;
  if (it.st == I_ROLL && it.step < CATCH_STEP && it.dur > 0) {         // smoothly between position step and step+1
    int nx = stepX(it.lane, it.step + 1), ny = itemY(it.lane, nx);
    int k = it.dur - it.t;                                             // steps since the start of the move
    x += (nx - it.x) * k / it.dur;
    y = (it.step == 0) ? it.y + (ny - it.y) * k / it.dur : itemY(it.lane, x);   // from the paw to the shelf / along the shelf
  }
  if (bad) y += ((tick >> 1) & 1) ? 1 : -1;                           // the bad one shakes
  drawIcon(it.kind, x, y);
}

int bigTop(uint8_t kind) {                  // first lit row of the big icon (icons have different heights)
  constexpr int rb = (CAKEBIG_W + 7) / 8;
  const unsigned char* bits = CAKEBIG_bits + kind * rb * CAKEBIG_H;
  for (int y = 0; y < CAKEBIG_H; y++)
    for (int b = 0; b < rb; b++) if (pgm_read_byte(bits + y * rb + b)) return y;
  return 0;
}

// Stink above the big icon: 3 wavy wisps rise up, each with a different phase, at the top they shorten and vanish
void drawStinkCloud(int cx, int y0) {       // cx = centre, y0 = where the wisps start (top edge of the object)
  static const int8_t WAVE[6] = {0, 1, 2, 2, 1, 0};
  constexpr int RISE = 14, LEN = 6;         // how far it rises, length of a wisp
  for (int i = 0; i < 3; i++) {
    int ph = (tick + i * 5) % RISE;         // shift upward
    int len = (ph < RISE - LEN) ? LEN : RISE - ph;   // it fades out at the top
    int x = cx - 9 + i * 8;
    for (int r = 0; r < len; r++) {
      int y = y0 - ph - r;
      u8g2.drawPixel(x + WAVE[(r + ph + (tick >> 1)) % 6], y);
    }
  }
}

void drawBigHint(const Item& it) {          // big icon at the top centre
  drawXBMFlip(BIG_X, BIG_Y, CAKEBIG_W, CAKEBIG_H, CAKEBIG_bits + it.kind * ((CAKEBIG_W + 7) / 8) * CAKEBIG_H, false);
  if (isBad(it.kind)) drawStinkCloud(BIG_X + CAKEBIG_W / 2, BIG_Y + bigTop(it.kind) - 2);
}

// Counter: a three-tier cake top-right - first only an outline, with each caught ingredient it fills from the bottom;
// a full cake gets a burning candle. Spoiled ingredients: circles top-left.
struct Tier { int8_t x0, x1, y0, y1; };     // outline of a tier (inclusive)
constexpr Tier CAKE[3] = { {88, 124, 28, 40}, {94, 118, 18, 28}, {99, 113, 10, 18} };   // bottom, middle, top
void drawHud() {
  if (recipe && !(phase == G_INTRO && (tick & 4))) {   // recipe: a small frame with 2 wanted ingredients (blinks in the intro)
    u8g2.drawRFrame(1, 12, 38, 20, 3);
    int x = 4;
    for (int k = 0; k < GOOD_N; k++) if ((recipe >> k) & 1) { drawIcon(k, x, 14); x += 17; }
  }
  int rows = 0;                             // the inside is filled, offset 1 px from the outline (the tiers stay distinguishable)
  for (auto& t : CAKE) rows += t.y1 - t.y0 - 3;
  int fill = min(caught, GOAL) * rows / GOAL;                          // how many rows are full (from the bottom)
  for (auto& t : CAKE) {
    u8g2.drawFrame(t.x0, t.y0, t.x1 - t.x0 + 1, t.y1 - t.y0 + 1);
    for (int y = t.y1 - 2; y > t.y0 + 1 && fill > 0; y--, fill--) u8g2.drawHLine(t.x0 + 2, y, t.x1 - t.x0 - 3);
  }
  u8g2.drawHLine(CAKE[0].x0 - 2, CAKE[0].y1 + 1, CAKE[0].x1 - CAKE[0].x0 + 5);   // plate
  int cx = (CAKE[2].x0 + CAKE[2].x1) / 2;                              // candle
  if (caught >= GOAL) {
    u8g2.drawBox(cx - 1, CAKE[2].y0 - 6, 3, 6);
    u8g2.drawDisc(cx, CAKE[2].y0 - 9 - (tick & 1), 1);                 // flame
  } else {
    u8g2.drawFrame(cx - 1, CAKE[2].y0 - 6, 3, 6);
  }
  for (int i = 0; i < MAX_RUINED; i++) {
    if (i < ruined) u8g2.drawDisc(5 + i * 8, 6, 3);
    else            u8g2.drawCircle(5 + i * 8, 6, 3);
  }
}

void drawPlay() {
  drawHud();
  drawRamps();                              // the shelves are behind the figures
  drawCat();
  drawDog(happy > HAPPY_TICKS / 2 ? 2 : 0);
  u8g2.drawHLine(0, FLOOR_Y, 128);          // floor up to the figures (the border would erase it under the feet)
  for (auto& p : puffs) if (p.age < PUFF_TICKS) drawPuff(p);
  for (auto& it : items) if (it.st != I_NONE) drawItem(it);
  for (auto& it : items) if (it.st == I_HELD) drawBigHint(it);
}

// --- Intro: the cat (from the left) and the dog (from the right, without the bowl) walk to their places; the cat stands sideways, turns her head to the player and nods as a greeting, the dog wags its tail
// (idle dog clip), then the dog gets the bowl and raises it above the head, then the game starts. After arriving the feet match the game figures.
constexpr int INTRO_WALK = 20, INTRO_WAVE = 18, INTRO_RAISE = 9, INTRO_TICKS = INTRO_WALK + INTRO_WAVE + INTRO_RAISE + 3;   // ~3 s
constexpr int INTRO_SKIP_AFTER = 6;                    // from when it can be skipped by a press
constexpr int INTRO_CAT_X = -10, INTRO_DOG_X = 98;     // left edge of the sprite after arriving (feet like the game figure)
constexpr int INTRO_STEP = 2;                          // px per step when walking (where they run in from: INTRO_WALK * INTRO_STEP)
constexpr int INTRO_CAT_PHASE = 4;                     // the cat arrives in the rest pose (feet together)

void drawIntro() {
  drawHud();
  drawRamps();
  if (pt < INTRO_WALK) {
    int off = (INTRO_WALK - pt) * INTRO_STEP;
    int cf = (pt / 2 + INTRO_CAT_PHASE) % CATWALK_FRAMES;       // 10 frames = 2 steps per 40 px
    int df = (pt * 2 / 3) % DOGWALK_FRAMES;                      // 7 frames per 21 px
    drawFrameHalo(CATWALK_bits, CATWALK_W, CATWALK_H, cf,
                  INTRO_CAT_X - off, FLOOR_Y - CATWALK_H + 1);
    drawFrameHalo(DOGWALK_bits, DOGWALK_W, DOGWALK_H, df,
                  INTRO_DOG_X + off, FLOOR_Y - DOGWALK_H + 1);
  } else {
    static const int8_t DOG_RAISE[INTRO_RAISE] = {1, 2, 3, 4, 5, 4, 3, 2, 1};   // bowl up and back
    int w = pt - INTRO_WALK;
    if (w < INTRO_WAVE) {                                           // the cat nods her head, the dog wags its tail (without the bowl)
      drawFrameHalo(CATHELLO_bits, CATHELLO_W, CATHELLO_H, w * CATHELLO_FRAMES / INTRO_WAVE,
                    CAT_CX - CATHELLO_CX, FLOOR_Y - CATHELLO_H + 1);
      drawFrameHalo(DOGIDLE_bits, DOGIDLE_W, DOGIDLE_H, w % DOGIDLE_FRAMES,
                    INTRO_DOG_X, FLOOR_Y - DOGIDLE_H + 1);
    } else {
      int r = w - INTRO_WAVE;
      catClip = 2; catK = 0;
      drawCat();
      dogPos = (r < INTRO_RAISE) ? DOG_RAISE[r] : 0;
      drawDog(0);
    }
  }
  u8g2.drawHLine(0, FLOOR_Y, 128);
}

// --- Final scenes (same as in the vertical layout, with a provisional small cat) ---

// Happy ending (~8 s): the cake with a candle between the cat (left) and the dog (right). They alternate by tiers (each
// ~1.5 s, the top one with the candle too); who starts - and thus eats two tiers - is drawn at random. At the end they jump for joy and stars
// appear above them (3 - number of spoiled).
constexpr int END_CAT_X = 14, END_DOG_X = 112, END_CAKE_CX = 66;   // x of the cat's and dog's feet, centre of the cake
constexpr int END_DOG_CX = 38;              // x of the feet in the DOGEAT sprite
constexpr int HAPPY_CAT_X = 32, HAPPY_DOG_X = 96, HAPPY_SLIDE = 8;   // where they jump (body centre) and in how many steps they move there from the eating positions
constexpr int T_EAT = 14, EAT_LEN = 26, T_HAPPY = T_EAT + 3 * EAT_LEN;
constexpr int EAT_GRAB = 5;                 // frame when he takes a piece (the tier vanishes)
constexpr Tier END_CAKE[3] = { {END_CAKE_CX - 18, END_CAKE_CX + 18, 108, 120},
                               {END_CAKE_CX - 12, END_CAKE_CX + 12, 98, 108},
                               {END_CAKE_CX - 7,  END_CAKE_CX + 7,  90, 98} };

void drawEndCake(int tiers, bool candle, bool flame, int dx = 0) {   // dx = shift of the whole cake sideways
  u8g2.drawHLine(END_CAKE[0].x0 - 3 + dx, FLOOR_Y - 1, END_CAKE[0].x1 - END_CAKE[0].x0 + 7);   // plate
  for (int i = 0; i < tiers; i++) {
    const Tier& t = END_CAKE[i];
    u8g2.drawFrame(t.x0 + dx, t.y0, t.x1 - t.x0 + 1, t.y1 - t.y0 + 1);
    u8g2.drawBox(t.x0 + 2 + dx, t.y0 + 2, t.x1 - t.x0 - 3, t.y1 - t.y0 - 3);
  }
  if (!candle) return;
  u8g2.drawBox(END_CAKE_CX - 1 + dx, END_CAKE[2].y0 - 7, 3, 7);
  if (flame) u8g2.drawDisc(END_CAKE_CX + dx, END_CAKE[2].y0 - 10 - (tick & 1), 2);
}

void drawEndGood() {
  // who (0 cat, 1 dog, 2 cat) and which frame
  int eater = -1, ef = 0;
  if (pt >= T_EAT && pt < T_HAPPY) { eater = (pt - T_EAT) / EAT_LEN; ef = min(12, ((pt - T_EAT) % EAT_LEN) / 2); }
  int eaten = (pt < T_EAT) ? 0 : (pt >= T_HAPPY) ? 3 : eater + (ef >= EAT_GRAB ? 1 : 0);   // eaten tiers (from the top)
  if (pt < T_HAPPY) drawEndCake(3 - eaten, eaten == 0, true);   // after the cake is eaten not even the plate
  bool happy = pt >= T_HAPPY;
  if (happy) {                              // joy: both jump from the front with arms up (Pixellab)
    int t = pt - T_HAPPY, k = t * 2 / 3;      // frame every ~90 ms (steps of 60 ms)
    int s = min(t, HAPPY_SLIDE);              // from the eating positions to the display centre
    int cx = END_CAT_X + (HAPPY_CAT_X - END_CAT_X) * s / HAPPY_SLIDE, dx = END_DOG_X + (HAPPY_DOG_X - END_DOG_X) * s / HAPPY_SLIDE;
    celCatDraw(k, cx, FLOOR_Y);
    celDogDraw(k, dx, FLOOR_Y);
  } else {
    int who = (eater < 0) ? -1 : (eater % 2 == 0) ? endFirst : 1 - endFirst;   // 0 cat, 1 dog
    int cf = (who == 0) ? min(ef, CATEAT_FRAMES - 1) : 0, df = (who == 1) ? ef : 0;
    drawFrameHalo(CATEAT_bits, CATEAT_W, CATEAT_H, cf, END_CAT_X - CATEAT_CX, FLOOR_Y - CATEAT_H + 1);
    drawFrameHalo(DOGEAT_bits, DOGEAT_W, DOGEAT_H, df, END_DOG_X - END_DOG_CX, FLOOR_Y - DOGEAT_H + 1);
  }
  u8g2.drawHLine(0, FLOOR_Y, 128);
  if (happy) {
    int stars = MAX_RUINED - ruined;
    int shown = min(stars, (pt - T_HAPPY) / 8 + 1);
    int x0 = 64 - (stars * 9 + (stars - 1) * 6) / 2;
    for (int i = 0; i < shown; i++) drawPic(P_STAR, 9, x0 + i * 15, 20);
  }
}

// Spoiled ending: the same cake as in the happy ending (3 tiers + candle), but it stinks. A foreign bad dog (Pixellab) runs in,
// eats it in three gulps (tier by tier from the top) and then lies on its back with a full belly - and stinks like the cake.
constexpr int ZP_RUN = 0, ZP_RUN_N = 8, ZP_GOBBLE = 8, ZP_GOBBLE_N = 8;    // BADDOG frames
constexpr int BAD_CAKE_CX = 40;                                            // cake centre (left so that the dog fits on the display)
constexpr int BAD_DX = BAD_CAKE_CX - END_CAKE_CX;                          // shift relative to the happy ending
constexpr int B_RUN = 15, ZP_SPEED = 3;
constexpr int ZP_EAT_X = END_CAKE[0].x1 + BAD_DX + 1 - 2;                  // x of the dog at the cake (the muzzle is at x~2 in the sprite)
constexpr int B_EAT = B_RUN + (128 - ZP_EAT_X) / ZP_SPEED, BITE_LEN = 18, BITE_AT = 8, GOBBLE_TICKS = 2, BELLY_TICKS = 3;
constexpr int B_FULL = B_EAT + 3 * BITE_LEN, B_BELLY = B_FULL + 4;
constexpr int BELLY_SHOW = 100;                                            // how long (steps) he lies on his back (~6 s)
constexpr int END_BAD_TICKS = B_BELLY + BELLY_SHOW;
void drawEndBad() {
  int bites = 0, zx = 128, zf = ZP_RUN;
  if (pt >= B_RUN && pt < B_EAT) {                                     // runs in
    zx = 128 - (pt - B_RUN) * ZP_SPEED; zf = ZP_RUN + (pt / 2) % ZP_RUN_N;
  } else if (pt >= B_EAT && pt < B_FULL) {                             // three gulps, each eats one tier
    int bi = (pt - B_EAT) / BITE_LEN, t = (pt - B_EAT) % BITE_LEN;
    bites = bi + (t >= BITE_AT ? 1 : 0);
    zx = ZP_EAT_X;
    int gl = ZP_GOBBLE_N * GOBBLE_TICKS;
    zf = ZP_GOBBLE + min(t, gl - 1) / GOBBLE_TICKS;
  } else if (pt >= B_FULL) { bites = 3; zx = ZP_EAT_X; zf = ZP_GOBBLE + ZP_GOBBLE_N - 1; }
  int tiers = 3 - bites;
  drawEndCake(tiers, bites == 0, true, BAD_DX);
  if (tiers > 0) {                         // the cake stinks (same stink as with bad ingredients)
    int top = (bites == 0) ? END_CAKE[2].y0 - 12 : END_CAKE[tiers - 1].y0;
    drawStinkCloud(BAD_CAKE_CX, top - 2);
  }
  if (pt >= B_BELLY) {                     // lies on his back with a full belly and stinks
    int bt = (pt - B_BELLY) / BELLY_TICKS;                           // 2 fall frames, then rocking
    int bf = bt < 2 ? bt : 2 + (bt - 2) % 4;
    int x = 128 - BADDOGBELLY_W - 4;
    int y = FLOOR_Y - BADDOGBELLY_H + 1;
    drawFrameHalo(BADDOGBELLY_bits, BADDOGBELLY_W, BADDOGBELLY_H, bf, x, y);
    if (bt >= 2) drawStinkCloud(x + BADDOGBELLY_W / 2, y + 2);
  } else if (pt >= B_RUN) {
    drawFrameHalo(BADDOG_bits, BADDOG_W, BADDOG_H, zf, zx, FLOOR_Y - BADDOG_H + 1 + (zf < ZP_GOBBLE ? 1 : 0));   // run: the landing one row lower
  }
  u8g2.drawHLine(0, FLOOR_Y, 128);
}

}  // namespace

void cakeStart() {
  for (auto& it : items) it.st = I_NONE;
  for (auto& p : puffs) p.age = PUFF_TICKS;
  phase = G_INTRO;
  tick = pt = 0;
  caught = ruined = throws = badStreak = idleTicks = 0;
  level = progLevel(GM_CAKE);
  GOAL = GOALS[level];
  LATE = LATES[level];
  recipe = 0;
  if (level >= RECIPE_FROM) { int a = random(GOOD_N), b = (a + 1 + random(GOOD_N - 1)) % GOOD_N; recipe = (uint8_t)((1 << a) | (1 << b)); }
  dogLane = 1;
  dogPos = 0;
  stun = happy = sparkle = 0;
  lastLane = 1;                             // the first (good) ingredient goes to the middle shelf, where the bowl is
  nextKind = random(GOOD_N);
  while (!wanted(nextKind)) nextKind = random(GOOD_N);
  catClip = 1;
  catK = 0;
  catGoal = 1;
  cat = C_PICK;
  catT = 12;                                // a moment to look around
}

void cakeStartBadEnding() {
  cakeStart();
  ruined = MAX_RUINED;
  phase = G_END_BAD;
  pt = 0;
}

static int lastResult = 0;                  // 0 aborted, 1 bad ending, 2 good ending
int cakeResult() { return lastResult; }

bool cakeTick(uint8_t pressed) {
  static uint32_t allSince = 0;             // all three buttons held ~1 s = end the game (back to the dog)
  if (digitalRead(PIN_BTN[0]) == LOW && digitalRead(PIN_BTN[1]) == LOW && digitalRead(PIN_BTN[2]) == LOW) {
    if (!allSince) allSince = millis();
    else if (millis() - allSince >= 1000) { allSince = 0; soundPlay(SND_CLICK); lastResult = 0; return false; }
  } else allSince = 0;
  tick++;
  if (phase == G_INTRO) {
    if (++pt >= INTRO_TICKS || (pressed && pt > INTRO_SKIP_AFTER)) {
      phase = G_PLAY; pt = 0;
      catClip = 1; catK = 0; dogPos = 0;
    }
  }
  if (phase == G_INTRO) {
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);
    drawIntro();
    u8g2.sendBuffer();
    return true;
  }
  if (phase <= G_FAIL) {
    if (pressed) idleTicks = 0;
    else if (idleTicks < IDLE_TICKS) idleTicks++;
    if (phase == G_PLAY && stun == 0)
      for (int i = 0; i < 3; i++) if ((pressed & (1 << i)) && dogLane != i) { dogLane = i; soundPlay(SND_HOP); }   // button 1 = bottom shelf

    updateDogPose();
    if (stun) stun--;
    if (happy) happy--;
    if (sparkle) sparkle--;
    if (phase == G_PLAY) updateCat();
    updateItems();
    for (auto& p : puffs) if (p.age < PUFF_TICKS) p.age++;

    if (phase == G_PLAY && caught >= GOAL) {
      phase = G_FINISH; pt = 0;
      soundPlay(SND_WIN);
      if (ruined <= 1) progAdjust(GM_CAKE, 1);
      for (auto& it : items) it.st = I_NONE;
    } else if (phase == G_PLAY && ruined >= MAX_RUINED) {
      phase = G_FAIL; pt = 0;
      soundPlay(SND_LOSE);
      progAdjust(GM_CAKE, -1);
      for (auto& it : items) if (it.st != I_FLY) it.st = I_NONE;
    } else if (phase == G_FINISH) {
      if (pt % 6 == 0) { happy = HAPPY_TICKS; sparkle = HAPPY_TICKS; }
      if (++pt >= FINISH_TICKS) { phase = G_END_GOOD; pt = 0; soundPlay(SND_PARTY); endFirst = random(2); celRoll(); }
    } else if (phase == G_FAIL) {
      if (++pt >= FAIL_TICKS) { phase = G_END_BAD; pt = 0; }
    }
  } else {
    pt++;
    if (phase == G_END_GOOD && pt >= END_GOOD_TICKS) { lastResult = 2; return false; }
    if (phase == G_END_BAD && pt >= END_BAD_TICKS) { lastResult = 1; return false; }
  }

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  if (phase == G_END_GOOD)     drawEndGood();
  else if (phase == G_END_BAD) drawEndBad();
  else                         drawPlay();
  u8g2.sendBuffer();
  return true;
}

