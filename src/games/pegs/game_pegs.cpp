// Minigame "Pegs" ("Kolicky"): 3 pieces of laundry hang on a line, the wind loosens them (a piece flutters -> the first peg falls out and the piece
// hangs on the other -> the second one falls out too, the piece flies away and falls into the mud). The dog stands under one piece, buttons 1 / 2 / 3 = left / middle / right;
// a press at a loosening piece = the dog fixes it with a jump (the peg flies from his mouth to the line, the piece holds on two again). A piece that survives DRY_AFTER
// gusts dries and the cat puts it into the basket. GOAL pieces in the basket = good ending, MAX_RUINED spoiled = downpour.
// Same structure as game_cake.cpp (60 ms step, drawFrameHalo, pause after ~30 s of inactivity, stars).

#include "games/pegs/game_pegs.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <math.h>
#include "core/sound.h"
#include "core/pins.h"
#include "games/game_prog.h"
#include "sprites/cat/cat_h.h"           // cat from the side (looks at the dog), frame 0 = rest
#include "sprites/cat/cat_hello.h"       // the cat nods her head (a piece dried / the end)
#include "sprites/cat/cat_walk.h"        // intro: the cat arrives
#include "room/celebrate.h"           // good ending: joy from the front
#include "sprites/dog/dog_walk.h"         // intro and leaving: walk
#include "sprites/dog/dog_idle.h"         // the dog stands and wags its tail
#include "games/pegs/dog_fix.h"          // peg fix: the dog in profile crouches, jumps with the muzzle stretched to the line and lands
#include "games/pegs/pegs_icons.h"      // 5 pieces of laundry 32x32 (Pixellab, tools/sprites/pegs_icons.py), order = enum Shape
#include "sprites/dog/dog_turn.h"         // bad ending: turn (left to right) before leaving

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;
void drawXBMFlip(int x, int y, int w, int h, const unsigned char* bits, bool flip);

namespace {

// --- Rules and tempo (debug constants) ---
constexpr int GOAL_MAX      = 8;
constexpr int GOALS[PROG_LEVELS]   = {5, 6, 6, 7, 8};         // pieces in the basket = good ending (by level)
constexpr int WIN_LVL[PROG_LEVELS] = {64, 54, 54, 48, 44};    // window at the start of the game (steps), see WIN_END
constexpr int SUN_FROM = 1, BIRD_FROM = 2, STORM_FROM = 3;   // from which level: sun, bird, big gust
int GOAL = 6, level = 0;
constexpr int MAX_RUINED    = 3;            // spoiled pieces = bad ending
constexpr int DRY_AFTER     = 2;            // gusts survived before a piece dries
constexpr int WIN_END = 32;      // window from the first flutter to flying away (steps; 54 = 3.2 s, 32 = 1.9 s)
constexpr int RAMP_GUSTS    = 20;           // over how many gusts the window / gap shortens to its final value
constexpr int S1_PCT        = 50;           // share of the window: fluttering (the left peg has already fallen out, the piece hangs on the right one); then a corner lifts, at the end of the window the second falls out -> the piece falls
constexpr int GAP_START     = 28, GAP_END = 16;      // gap between gusts (steps)
constexpr int DOUBLE_FROM   = 14, DOUBLE_PCT = 25, DOUBLE_DELAY = 3;   // from which gust on sometimes 2 at once
constexpr int FALL_DELAY   = 5;            // after the second peg falls out the piece still hangs for a moment (~0.3 s), then flies away
constexpr int WIND_TICKS    = 8;            // flight of the wind (3 dashes) from the left edge to the target
constexpr int IDLE_TICKS    = 500;          // ~30 s without a press -> the wind dies down, no new gusts are started
constexpr int REHANG_TICKS  = 12;           // how long until another piece is hung in the empty place
constexpr int DROPIN_TICKS  = 5;            // hanging: the piece is "pulled out" of the line row by row
constexpr int BASKET_FLY    = 8;            // flight of a dried piece to the basket
constexpr int NOD_TICKS     = 12;
constexpr int SPLAT_TICKS   = 12;           // splat of a piece in the mud
constexpr int FINISH_TICKS  = 25, FAIL_TICKS = 34, GOOD_TICKS = 90, BAD_TICKS = 100;

// --- Scene (128x128, floor y=122) ---
constexpr int FLOOR_Y   = 122;
constexpr int LINE_Y    = 22;               // line; pegs (posts) at the sides
constexpr int PEG_X[2]  = {3, 124};
constexpr int PW = 32, PH = 32, PIECE_TOP = 24;      // piece icon and y of its top edge
constexpr int SLOT_CX[3] = {44, 76, 108};            // piece centres = x of the dog's centre under it
constexpr int CAT_CX    = 8;                         // centre of the cat's body (tail off the display)
constexpr int DOG_IDLE_CX = 14, DOG_WALK_CX = 12, DOG_TURN_CX = 15, DOG_JUMP_CX = 23, DOG_FIX_CX = 18;   // x of the body centre in the sprites (see ANIMS in main.cpp)
constexpr int BASKET_X  = 16, BASKET_W = 18, BASKET_Y = 110;   // basket next to the cat (top edge y)

// Peg fix (DOGFIX, 16 frames of 1 step): 0..3 crouch and gather, 4..9 stretch (muzzle up), 10..13 landing, 14..15 standing.
// In frame JUMP_APEX the muzzle is exactly at the line (y = LINE_Y) and the peg flies from it to the missing corner of the piece.
constexpr int JUMP_APEX = 7, PIN_FLY_TICKS = 3;
constexpr int APEX_TIP_X = 18, APEX_TIP_Y = 1;                              // muzzle tip in the sprite in frame JUMP_APEX (the peg flies off from here)
constexpr int FIX_TOP = FLOOR_Y - DOGFIX_H + 1;                          // y of the sprite top edge (feet on the floor)

enum Phase : uint8_t { K_INTRO, K_PLAY, K_FINISH, K_GOOD, K_FAIL, K_BAD };
enum PieceSt : uint8_t { P_NONE, P_DROPIN, P_HANG, P_FLY, P_LAND, P_BASKET };
enum Shape : uint8_t { TROUSERS, SKIRT, SHIRT, SOCK, TOWEL, SHAPE_N };

struct Piece {
  PieceSt st;
  uint8_t type, dry, pins, stage;           // dry = gusts survived, pins = peg bits (0 left, 1 right; always 2 pieces, on a save they come back), stage 0 rest / 1 fluttering / 2 hanging on one peg
  int8_t wait;                              // empty place: countdown to the next piece; P_LAND: countdown of the splat
  uint8_t ft, FT;                           // flight: step / flight length (P_FLY, P_BASKET)
  int8_t fall;                              // P_HANG without pegs: countdown to flying away
  int8_t drop;                              // P_DROPIN: how many "steps" have been pulled out
  int16_t landX;                            // where it falls (centre)
};
struct Pop { bool on; int16_t x, y; int8_t vx, vy; };            // a peg that jumped out
struct Gust { bool on; uint8_t slot, ph; int8_t delay; uint8_t t, win; bool saving, bird; };   // ph 0 = wind flies / bird arrives, 1 = the piece loosens; bird = a bird pulls the peg instead of the wind
struct PinFly { bool on; uint8_t t, slot; };                     // peg from the dog's mouth to the line

Piece pieces[3];
Pop pops[3][2];                             // pegs that jumped out of each piece (left, right)
Gust gusts[3];
struct { bool on; uint8_t slot; int16_t t; } sun;      // sun above a piece: dog under it = the piece dries at once
int sunIn, eventIn;                         // countdown (gusts) to the sun / to a special gust (bird, big gust)
constexpr int SUN_TICKS = 50;
PinFly pinFly;
Phase phase;
uint32_t tick;
int pt;
int ruined, basketN, toHang, gustNo, gapT, idleTicks, nextType, lastSlot;
int splatX[MAX_RUINED + 1], splatN;
int dogSlot, jumpF, jumpSlot, nodF;
bool jumpPending;

int lerpi(int a, int b, int t, int n) { return a + (b - a) * min(t, n) / n; }
int curWin()  { return lerpi(WIN_LVL[level], WIN_END, gustNo, RAMP_GUSTS); }
int curGap()  { return lerpi(GAP_START, GAP_END, gustNo, RAMP_GUSTS); }
int slotLeft(int slot) { return SLOT_CX[slot] - PW / 2; }

// --- Laundry: PEGS_bits icons (top edge of the shape on row 1, centred horizontally) ---
static_assert(PEGS_W == 32 && PEGS_H == 32 && PEGS_N == 5, "pegs_icons.h does not match PW/PH/SHAPE_N");
bool shapeBit(uint8_t type, int x, int y) {
  if (x < 0 || y < 0 || x >= PW || y >= PH) return false;
  return pgm_read_byte(PEGS_bits + (type * PH + y) * (PW / 8) + (x >> 3)) & (1 << (x & 7));
}
int pinX(uint8_t type, int idx) { return PEGS_PINX[type][idx]; }   // x of the peg on the piece (local): 0 left, 1 right corner

bool pieceLit(uint8_t type, int x, int y) { return shapeBit(type, x, y); }

int pieceBottom(uint8_t type, int col) {    // lowest lit row in a column (-1 = none)
  for (int y = PH - 1; y >= 0; y--) if (shapeBit(type, col, y)) return y;
  return -1;
}

// Fluttering piece: every row is shifted horizontally by a sine (nothing at the top, most at the bottom), the left corner lifts when it flutters
void drawPiece(const Piece& p, int x0, int y0, int rows, float amp, float omega, float bias, float lift) {
  for (int r = 0; r < rows; r++) {
    int dx = (int)lroundf(amp * (bias + (1.0f - bias) * sinf(omega * tick + r * 0.15f)) * r / (PH - 1));
    for (int c = 0; c < PW; c++) {
      if (!pieceLit(p.type, c, r)) continue;
      int dy = 0;
      if (lift > 0 && c < 16) dy = -(int)(lift * (16 - c) * (16 - c) / 256.0f);
      u8g2.drawPixel(x0 + c + dx, y0 + r + dy);
    }
  }
}

void drawPieceSmall(const Piece& p, int x0, int y0) {      // 16x16 (flight to the basket): every 2x2 block is lit if any pixel is lit (the outline stays connected)
  for (int r = 0; r < PH / 2; r++)
    for (int c = 0; c < PW / 2; c++)
      if (pieceLit(p.type, c * 2, r * 2) || pieceLit(p.type, c * 2 + 1, r * 2) ||
          pieceLit(p.type, c * 2, r * 2 + 1) || pieceLit(p.type, c * 2 + 1, r * 2 + 1)) u8g2.drawPixel(x0 + c, y0 + r);
}

void drawDrips(const Piece& p, int slot, const int* cols, int n) {   // drops hang under the bottom edge and drip off
  int x0 = slotLeft(slot);
  for (int i = 0; i < n; i++) {
    int c = cols[i], pb = pieceBottom(p.type, c);
    if (pb < 0) continue;
    int b = PIECE_TOP + pb;
    u8g2.drawVLine(x0 + c, b + 1, 2);
    int ph = (tick + c * 3 + slot * 5) % 10;
    if (ph > 1 && b + 2 + ph < FLOOR_Y) u8g2.drawPixel(x0 + c, b + 2 + ph);
  }
}

// --- Figures ---
// Figure with a black 1 px border (covers what is behind it)
void drawFrameHalo(const unsigned char* bits, int w, int h, int frame, int x, int y, bool flip = false) {
  const int rb = (w + 7) / 8;
  const unsigned char* f = bits + frame * rb * h;
  u8g2.setDrawColor(0);
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (pgm_read_byte(f + j * rb + (i >> 3)) & (1 << (i & 7))) u8g2.drawBox(x + (flip ? w - 1 - i : i) - 1, y + j - 1, 3, 3);
  u8g2.setDrawColor(1);
  drawXBMFlip(x, y, w, h, f, flip);
}

void drawPic(const char* const* rows, int n, int x, int y) {
  for (int j = 0; j < n; j++)
    for (int i = 0; rows[j][i]; i++)
      if (rows[j][i] == '#') u8g2.drawPixel(x + i, y + j);
}
const char* const P_STAR[] = {"....#....", "....#....", "...###...", "#########", ".#######.", "..#####..",
                              "..##.##..", ".##...##.", ".#.....#."};

void drawCat() {
  int x = CAT_CX - CATH_CX, y = FLOOR_Y - CATH_H + 1;
  if (nodF >= 0) drawFrameHalo(CATHELLO_bits, CATHELLO_W, CATHELLO_H, nodF * CATHELLO_FRAMES / NOD_TICKS,
                               CAT_CX - CATHELLO_CX, FLOOR_Y - CATHELLO_H + 1);
  else drawFrameHalo(CATH_bits, CATH_W, CATH_H, 0, x, y);
}

void drawDogIdle(int cx) {
  drawFrameHalo(DOGIDLE_bits, DOGIDLE_W, DOGIDLE_H, (tick * 3 / 7) % DOGIDLE_FRAMES,
                cx - DOG_IDLE_CX, FLOOR_Y - DOGIDLE_H + 1);
}


void drawPin(int x, int y) {                // peg over the line (black border so that it is visible on the piece)
  u8g2.setDrawColor(0);
  u8g2.drawBox(x - 2, y - 1, 5, 8);
  u8g2.setDrawColor(1);
  u8g2.drawBox(x - 1, y, 3, 6);
}

void drawDog() {
  int cx = SLOT_CX[dogSlot];
  if (jumpF < 0) { drawDogIdle(cx); return; }
  int x0 = cx - DOG_FIX_CX;
  drawFrameHalo(DOGFIX_bits, DOGFIX_W, DOGFIX_H, jumpF, x0, FIX_TOP);
}


// --- Basket: with every dried piece a pile of laundry grows ---
void drawBlock(int x, int y, int w, int h, bool wet) {
  if (!wet) { u8g2.drawBox(x, y, w, h); return; }
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (((i + j) & 1) == 0 || i == 0 || j == 0 || i == w - 1 || j == h - 1) u8g2.drawPixel(x + i, y + j);
}
void drawBasket(bool wet = false) {
  for (int i = 0; i < min(basketN, GOAL); i++)
    drawBlock(BASKET_X + 1 + (i % 3) * 6, BASKET_Y - 4 - (i / 3) * 5, 6, 5, wet);
  u8g2.setDrawColor(0);
  u8g2.drawBox(BASKET_X, BASKET_Y, BASKET_W, 12);
  u8g2.setDrawColor(1);
  u8g2.drawHLine(BASKET_X - 1, BASKET_Y, BASKET_W + 2);                 // rim
  u8g2.drawLine(BASKET_X, BASKET_Y, BASKET_X + 2, FLOOR_Y - 1);
  u8g2.drawLine(BASKET_X + BASKET_W - 1, BASKET_Y, BASKET_X + BASKET_W - 3, FLOOR_Y - 1);
  u8g2.drawHLine(BASKET_X + 2, FLOOR_Y - 1, BASKET_W - 4);
  for (int x = BASKET_X + 5; x < BASKET_X + BASKET_W - 3; x += 4) u8g2.drawVLine(x, BASKET_Y + 2, 9);   // wickerwork
}

// --- Floor puddle (as in Cake) ---
void drawSplash(int cx, int a) {
  static const int8_t VX[4] = {-2, -1, 1, 2}, VY[4] = {-3, -4, -4, -3};
  int hw = (a < 4) ? 3 + a * 2 : 9;
  u8g2.drawHLine(cx - hw, FLOOR_Y - 1, 2 * hw + 1);
  if (hw > 3) u8g2.drawHLine(cx - hw + 3, FLOOR_Y - 2, 2 * hw - 5);
  for (int i = 0; i < 4; i++) {
    int y = FLOOR_Y - 3 + VY[i] * a + a * (a - 1) / 2;
    if (y < FLOOR_Y - 2) u8g2.drawBox(cx + VX[i] * a, y, 2, 2);
  }
}
void drawSplatStatic(int cx) {
  u8g2.drawHLine(cx - 9, FLOOR_Y - 1, 19);
  u8g2.drawHLine(cx - 6, FLOOR_Y - 2, 13);
}

// --- Line, pegs, wind ---
void drawLine_() {
  for (int x : PEG_X) u8g2.drawBox(x - 1, LINE_Y - 6, 3, 13);
  u8g2.drawHLine(PEG_X[0], LINE_Y, PEG_X[1] - PEG_X[0]);
}

void drawPins(const Piece& p, int slot) {
  for (int i = 0; i < 2; i++) if (p.pins & (1 << i)) drawPin(slotLeft(slot) + pinX(p.type, i), LINE_Y - 1);
}

void drawWind() {                           // 3 dashes fly from the left to the target piece, above the line
  for (auto& g : gusts) {
    if (g.on && g.bird && !g.saving) {         // bird: arrives from the right, sits on the line above the piece and pecks at the peg
      int bx = g.ph == 0 ? 128 - (128 - SLOT_CX[g.slot]) * (g.t + 1) / WIND_TICKS : SLOT_CX[g.slot];
      int by = g.ph == 0 ? 6 + (LINE_Y - 12) * (g.t + 1) / WIND_TICKS : LINE_Y - 6;
      bool flap = g.ph == 0 && (tick & 2), peck = g.ph == 1 && (tick & 4);
      u8g2.setDrawColor(0); u8g2.drawBox(bx - 6, by - 4, 13, 10); u8g2.setDrawColor(1);
      u8g2.drawDisc(bx, by, 3);                                          // body
      u8g2.drawDisc(bx - 4, by - 2 + peck * 2, 2);                       // head
      u8g2.drawPixel(bx - 7, by - 2 + peck * 3);                         // beak
      u8g2.drawLine(bx + 3, by, bx + 6, by - 1);                         // tail
      if (flap) u8g2.drawLine(bx, by - 3, bx + 3, by - 7); else u8g2.drawLine(bx - 1, by, bx + 2, by + 1);
      if (g.ph == 1) { u8g2.drawVLine(bx - 1, by + 4, 2); u8g2.drawVLine(bx + 1, by + 4, 2); }
      continue;
    }
    if (!g.on || g.ph != 0 || g.delay > 0) continue;
    int head = SLOT_CX[g.slot] * (g.t + 1) / WIND_TICKS;
    for (int i = 0; i < 3; i++) {
      int y = 10 + i * 4, e = head - i * 4;
      u8g2.drawHLine(e - 6, y, 7);
    }
  }
}

void drawSun() {                            // sun above a piece (it would be in the way under the line): a disc with rays, blinks before the end
  if (!sun.on || (sun.t < 12 && (tick & 2))) return;
  int cx = SLOT_CX[sun.slot], cy = 9;
  u8g2.drawDisc(cx, cy, 4);
  for (int i = 0; i < 8; i++) {
    float a = i * 0.7854f + ((tick >> 2) & 1) * 0.39f;
    u8g2.drawLine(cx + (int)lroundf(cosf(a) * 6), cy + (int)lroundf(sinf(a) * 6), cx + (int)lroundf(cosf(a) * 8), cy + (int)lroundf(sinf(a) * 8));
  }
}

void drawHud() {
  for (int i = 0; i < MAX_RUINED; i++) {
    if (i < ruined) u8g2.drawDisc(5 + i * 8, 6, 3);
    else            u8g2.drawCircle(5 + i * 8, 6, 3);
  }
}

// Pieces: the degree of loosening determines the swing amplitude, frequency and the lifted corner
void drawPieces() {
  static const int DRIPS[3] = {16, 10, 22};   // drop columns; a wet piece (few gusts survived) has more
  for (int s = 0; s < 3; s++) {
    const Piece& p = pieces[s];
    int x0 = slotLeft(s);
    switch (p.st) {
      case P_DROPIN:
        drawPiece(p, x0, PIECE_TOP, min(PH, (p.drop + 1) * PH / DROPIN_TICKS), 0, 0, 0, 0);
        drawPins(p, s);
        break;
      case P_HANG: {
        static const float AMP[3] = {0, 3, 6}, OM[3] = {0, 0.6f, 1.5f}, LIFT[3] = {0, 0, 7};
        drawPiece(p, x0, PIECE_TOP, PH, AMP[p.stage], OM[p.stage], p.stage >= 2 ? 0.35f : 0, LIFT[p.stage]);
        if (phase == K_BAD) drawDrips(p, s, DRIPS, 3);
        else if (p.stage == 0) drawDrips(p, s, DRIPS, max(0, 3 - p.dry));
        drawPins(p, s);
        break;
      }
      case P_FLY: {
        int cx = lerpi(SLOT_CX[s], p.landX, p.ft, p.FT);
        int dy = min(FLOOR_Y - PH - PIECE_TOP, p.ft * p.ft / 2);
        drawPiece(p, cx - PW / 2, PIECE_TOP + dy, PH, 4, 1.4f, 0.35f, 0);
        break;
      }
      case P_LAND: drawSplash(p.landX, SPLAT_TICKS - p.wait); break;
      case P_BASKET: {
        int t = p.ft;
        int x = lerpi(x0, BASKET_X + 1, t, BASKET_FLY), y = lerpi(PIECE_TOP, BASKET_Y - 12, t, BASKET_FLY) - (t * (BASKET_FLY - t)) / 2;
        if (t < 2) drawPiece(p, x, y, PH, 0, 0, 0, 0); else drawPieceSmall(p, x + 8, y + 8);
        break;
      }
      default: break;
    }
    for (auto& o : pops[s]) if (o.on) u8g2.drawBox(o.x, o.y, 2, 5);
  }
}

void drawPinFly() {                         // peg from the muzzle to the line (after the dog, so that the border does not cover it)
  if (!pinFly.on) return;
  const Piece& p = pieces[pinFly.slot];
  int idx = (p.pins & 1) ? 1 : 0;           // the left peg is missing, otherwise the right one is just pressed again
  int tx = slotLeft(pinFly.slot) + pinX(p.type, idx), ty = LINE_Y - 1;
  int sx = SLOT_CX[dogSlot] - DOG_FIX_CX + APEX_TIP_X, sy = FIX_TOP + APEX_TIP_Y;
  drawPin(lerpi(sx, tx, pinFly.t + 1, PIN_FLY_TICKS), lerpi(sy, ty, pinFly.t + 1, PIN_FLY_TICKS));
}

// --- Logic ---
void beginBad();
bool anyGust() { for (auto& g : gusts) if (g.on) return true; return false; }
bool busy() {                              // one action at a time: no gust while a piece is falling, flying or splatting
  for (auto& p : pieces) if (p.st == P_FLY || p.st == P_LAND || p.st == P_BASKET || (p.st == P_HANG && p.fall > 0)) return true;
  return false;
}
bool targeted(int slot) { for (auto& g : gusts) if (g.on && g.slot == slot) return true; return false; }

void hangPiece(int slot) {
  Piece& p = pieces[slot];
  p = Piece{};
  p.st = P_DROPIN;
  p.type = nextType++ % SHAPE_N;
  p.pins = 0b11;
}

void popPin(int slot, int idx) {            // the peg jumps out (0 left backwards, 1 right forwards)
  pieces[slot].pins &= ~(1 << idx);
  pops[slot][idx] = { true, (int16_t)(slotLeft(slot) + pinX(pieces[slot].type, idx)), (int16_t)(LINE_Y - 2), (int8_t)(idx ? 1 : -1), -3 };
  soundPlay(SND_BAD);
}

void startFly(int slot) {                   // the piece falls down into the mud
  Piece& p = pieces[slot];
  p.st = P_FLY;
  p.stage = 0;
  p.ft = 0;
  int f = 0;
  while (f * f / 2 < FLOOR_Y - PH - PIECE_TOP) f++;
  p.FT = f;
  p.landX = SLOT_CX[slot];                  // falls straight down
  if (++ruined >= MAX_RUINED) {
    phase = K_FAIL;
    pt = 0;
    soundPlay(SND_LOSE);
    for (auto& g : gusts) if (g.on && !g.saving) { pieces[g.slot].stage = 0; g.on = false; }
  }
}

void finishSave(int slot) {                 // the peg appears on the line, the piece calms down
  jumpPending = false;
  pinFly.on = false;
  for (auto& g : gusts) {
    if (!g.on || !g.saving || g.slot != slot) continue;
    g.on = false;
    Piece& p = pieces[slot];
    p.stage = 0;
    p.pins = 0b11;
    for (auto& o : pops[slot]) o.on = false;
    soundPlay(SND_CATCH);
    gapT = max(gapT, curGap());
    if (++p.dry >= DRY_AFTER) {             // it has dried: the cat nods and the piece vanishes into the basket
      p.st = P_BASKET;
      p.ft = 0;
      nodF = 0;
    }
    return;
  }
}

void press(int s) {
  if (jumpPending && s == jumpSlot) return;
  if (jumpPending) finishSave(jumpSlot);
  bool moved = s != dogSlot;
  dogSlot = s;
  if (moved) soundPlay(SND_HOP);
  if (sun.on && sun.slot == s && pieces[s].st == P_HANG && pieces[s].fall == 0 && !targeted(s)) {   // under the sun: the piece dries at once
    sun.on = false;
    pieces[s].st = P_BASKET; pieces[s].ft = 0;
    nodF = 0;
    soundPlay(SND_LETTER, 7);
    return;
  }
  for (auto& g : gusts) {
    if (!g.on || g.slot != s || g.saving) continue;
    g.saving = true;                        // the countdown stands still, the jump is only visual
    jumpF = 0;
    jumpSlot = s;
    jumpPending = true;
    soundPlay(SND_JUMP);
    return;
  }
  if (moved) jumpF = -1;                    // a press at a calm piece: just a move, nothing is punished
}

void spawnGusts() {
  int cand[3], n = 0;
  for (int s = 0; s < 3; s++) if (pieces[s].st == P_HANG && pieces[s].fall == 0 && !targeted(s)) cand[n++] = s;
  if (!n) return;
  int cnt = (gustNo >= DOUBLE_FROM && n >= 2 && random(100) < DOUBLE_PCT) ? 2 : 1;
  bool bird = false, storm = false;           // special gust: bird (one piece, no wind) or big gust (all pieces, longer window)
  if (level >= BIRD_FROM && --eventIn <= 0) {
    eventIn = 3 + random(3);
    storm = level >= STORM_FROM && n == 3 && random(2);
    bird = !storm;
    cnt = storm ? 3 : 1;
  }
  if (level >= SUN_FROM && !sun.on && --sunIn <= 0 && n >= 2 && !storm) {   // sun above a different piece than where the gust goes
    sunIn = 4 + random(4);
    sun = { true, (uint8_t)cand[random(n)], SUN_TICKS };
  }
  for (int k = 0; k < cnt; k++) {
    int i = random(n);
    if (n > 1 && cand[i] == lastSlot && k == 0) i = (i + 1) % n;
    if (n > 1 && sun.on && cand[i] == sun.slot) i = (i + 1) % n;
    int slot = cand[i];
    cand[i] = cand[--n];
    if (sun.on && sun.slot == slot) sun.on = false;
    int win = storm ? curWin() * 3 / 2 + k * 10 : curWin();
    gusts[k] = { true, (uint8_t)slot, 0, (int8_t)(k * DOUBLE_DELAY), 0, (uint8_t)win, false, bird };
    lastSlot = slot;
    gustNo++;
  }
  soundPlay(bird ? SND_TURN : SND_SNIFF, storm ? -5 : 0);
}

void updateGusts() {
  for (auto& g : gusts) {
    if (!g.on) continue;
    if (g.delay > 0) { g.delay--; continue; }
    if (g.saving) continue;
    Piece& p = pieces[g.slot];
    if (g.ph == 0) { if (++g.t >= WIND_TICKS) { g.ph = 1; g.t = 0; } continue; }
    g.t++;
    uint8_t st = g.t <= g.win * S1_PCT / 100 ? 1 : 2;
    if (p.pins & 1) popPin(g.slot, 0);      // the first blows of the wind already knock out the left peg (the dog has something to pin)
    p.stage = st;
    if (g.t >= g.win) { g.on = false; popPin(g.slot, 1); p.fall = FALL_DELAY; }
  }
  if (sun.on && --sun.t <= 0) sun.on = false;
  if (!anyGust() && !busy() && phase == K_PLAY) {
    if (gapT > 0) gapT--;
    else spawnGusts();
  }
}

void calmGusts() {                          // inactivity: the wind dies down without a penalty
  for (auto& g : gusts) {
    if (!g.on || g.saving) continue;
    pieces[g.slot].stage = 0;
    pieces[g.slot].pins = 0b11;
    g.on = false;
    gapT = GAP_START;
  }
  sun.on = false;
}

void updateJump() {
  if (jumpF >= 0) {
    jumpF++;
    if (jumpF == JUMP_APEX && jumpPending) pinFly = { true, 0, (uint8_t)jumpSlot };
    if (jumpF >= DOGFIX_FRAMES) jumpF = -1;
  }
  if (pinFly.on && ++pinFly.t >= PIN_FLY_TICKS) finishSave(pinFly.slot);
}

void updatePieces() {
  for (int s = 0; s < 3; s++) {
    Piece& p = pieces[s];
    switch (p.st) {
      case P_NONE:
        if (phase != K_PLAY || toHang <= 0) break;
        if (p.wait > 0) p.wait--;
        else { hangPiece(s); toHang--; }
        break;
      case P_HANG: if (p.fall > 0 && --p.fall == 0) startFly(s); break;
      case P_DROPIN: if (++p.drop >= DROPIN_TICKS) p.st = P_HANG; break;
      case P_FLY:
        if (++p.ft >= p.FT) { p.st = P_LAND; p.wait = SPLAT_TICKS; soundPlay(SND_SPLAT); }
        break;
      case P_LAND:
        if (--p.wait <= 0) {
          if (splatN < MAX_RUINED) splatX[splatN++] = p.landX;
          p.st = P_NONE;
          p.wait = REHANG_TICKS;
          toHang++;                         // a spoiled piece is hung again (otherwise the goal could not be reached)
        }
        break;
      case P_BASKET:
        if (++p.ft >= BASKET_FLY) { basketN++; p.st = P_NONE; p.wait = REHANG_TICKS; }
        break;
      default: break;
    }
    for (auto& o : pops[s]) if (o.on) {
      o.x += o.vx; o.y += o.vy;
      if (o.vy < 6) o.vy++;
      if (o.y > FLOOR_Y) o.on = false;
    }
  }
}

void updateGame(uint8_t pressed) {
  if (pressed) idleTicks = 0; else if (idleTicks < IDLE_TICKS) idleTicks++;
  bool paused = idleTicks >= IDLE_TICKS;
  if (phase == K_PLAY) for (int i = 0; i < 3; i++) if (pressed & (1 << i)) press(i);
  updateJump();
  if (phase == K_PLAY) { if (paused) calmGusts(); else updateGusts(); }
  updatePieces();
  if (nodF >= 0 && ++nodF >= NOD_TICKS) nodF = -1;
  if (phase == K_PLAY && basketN >= GOAL) { phase = K_FINISH; pt = 0; soundPlay(SND_WIN); if (ruined <= 1) progAdjust(GM_PEGS, 1); }
  else if (phase == K_FINISH && ++pt >= FINISH_TICKS) { phase = K_GOOD; pt = 0; soundPlay(SND_PARTY); celRoll(); }
  else if (phase == K_FAIL && ++pt >= FAIL_TICKS) beginBad();
}

// --- Intro: the cat and the dog arrive, the cat nods ---
constexpr int INTRO_WALK = 20, INTRO_WAVE = 18, INTRO_TICKS = INTRO_WALK + INTRO_WAVE, INTRO_SKIP_AFTER = 6;
constexpr int INTRO_CAT_X = -10, INTRO_CAT_STEP = 2, INTRO_DOG_STEP = 3, INTRO_CAT_PHASE = 4;

void drawIntroChars() {
  if (pt < INTRO_WALK) {
    int left = INTRO_WALK - pt;
    int cf = (pt / 2 + INTRO_CAT_PHASE) % CATWALK_FRAMES, df = (pt * 2 / 3) % DOGWALK_FRAMES;
    drawFrameHalo(CATWALK_bits, CATWALK_W, CATWALK_H, cf, INTRO_CAT_X - left * INTRO_CAT_STEP, FLOOR_Y - CATWALK_H + 1);
    drawFrameHalo(DOGWALK_bits, DOGWALK_W, DOGWALK_H, df, SLOT_CX[1] + left * INTRO_DOG_STEP - DOG_WALK_CX, FLOOR_Y - DOGWALK_H + 1);
  } else {
    nodF = (pt - INTRO_WALK) * NOD_TICKS / INTRO_WAVE;
    drawCat();
    nodF = -1;
    drawDogIdle(SLOT_CX[1]);
  }
}

// --- Good ending: the wind has dropped, the basket is full, both jump, stars = 3 - spoiled ---
constexpr int GOOD_CAT_X = 46, GOOD_DOG_X = 96, GOOD_SLIDE = 8;
void drawGood() {
  drawLine_();
  drawBasket();
  int s = min(pt, GOOD_SLIDE), k = pt * 2 / 3;
  int cx = lerpi(CAT_CX, GOOD_CAT_X, s, GOOD_SLIDE), dx = lerpi(SLOT_CX[dogSlot], GOOD_DOG_X, s, GOOD_SLIDE);
  celCatDraw(k, cx, FLOOR_Y);
  celDogDraw(k, dx, FLOOR_Y);
  for (int i = 0; i < splatN; i++) drawSplatStatic(splatX[i]);
  u8g2.drawHLine(0, FLOOR_Y, 128);
  int stars = MAX_RUINED - ruined, shown = min(stars, pt / 8 + 1);
  int x0 = 64 - (stars * 9 + (stars - 1) * 6) / 2;
  for (int i = 0; i < shown; i++) drawPic(P_STAR, 9, x0 + i * 15, 34);
  drawHud();
}

// --- Bad ending: downpour. The laundry is wet again, drops, puddles; the dog turns and leaves, the cat stays ---
constexpr int N_DROPS = 24, N_RIPPLES = 4, RIPPLE_TICKS = 7;
constexpr int T_TURN = 12, T_WALK = T_TURN + DOGTURN_FRAMES, WALK_PX = 2;
struct Drop { int16_t x, y; uint8_t v; };
struct Ripple { int16_t x; int8_t age; };
Drop drops[N_DROPS];
Ripple ripples[N_RIPPLES];

void respawnDrop(Drop& d, bool anywhere) {
  d.x = random(0, 150);
  d.y = anywhere ? random(-20, FLOOR_Y) : -(int)random(12);
  d.v = 5 + random(3);
}

void beginBad() {
  if (phase == K_FAIL) progAdjust(GM_PEGS, -1);   // (not on the debug jump to the bad ending)
  phase = K_BAD;
  pt = 0;
  nodF = -1;
  jumpF = -1;
  pinFly.on = false;
  for (auto& d : drops) respawnDrop(d, true);
  for (auto& r : ripples) r.age = RIPPLE_TICKS;
  for (int s = 0; s < 3; s++) {              // the remaining pieces are wet again
    Piece& p = pieces[s];
    for (auto& o : pops[s]) o.on = false;
    if (p.st == P_HANG || p.st == P_DROPIN) { p.st = P_HANG; p.dry = 0; p.stage = 0; p.fall = 0; p.pins = 0b11; }
  }
  soundPlay(SND_LOSE);
}

void updateRain() {
  for (auto& d : drops) {
    d.y += d.v; d.x -= 2;
    if (d.y >= FLOOR_Y) {
      if (d.x >= 0 && d.x < 128) for (auto& r : ripples) if (r.age >= RIPPLE_TICKS) { r = { d.x, 0 }; break; }
      respawnDrop(d, false);
    }
  }
  for (auto& r : ripples) if (r.age < RIPPLE_TICKS) r.age++;
}

void drawBad() {
  drawLine_();
  drawCat();
  drawBasket(true);
  int cx0 = SLOT_CX[dogSlot];
  if (pt < T_TURN) drawDogIdle(cx0);
  else if (pt < T_WALK) drawFrameHalo(DOGTURN_bits, DOGTURN_W, DOGTURN_H, pt - T_TURN, cx0 - DOG_TURN_CX, FLOOR_Y - DOGTURN_H + 1);
  else {                                     // after the turn he looks right (mirrored sprite) and leaves
    int cx = cx0 + (pt - T_WALK) * WALK_PX;
    int left = cx - (DOGWALK_W - 1 - DOG_WALK_CX);
    if (left < 128) drawFrameHalo(DOGWALK_bits, DOGWALK_W, DOGWALK_H, ((pt - T_WALK) * 2 / 3) % DOGWALK_FRAMES, left, FLOOR_Y - DOGWALK_H + 1, true);
  }
  drawPieces();
  static const int PUDDLE_X[3] = {30, 64, 98}, PUDDLE_HW[3] = {14, 24, 16};
  for (int i = 0; i < splatN; i++) drawSplatStatic(splatX[i]);
  for (int i = 0; i < 3; i++) {
    int hw = min(PUDDLE_HW[i], pt / 3);
    if (hw < 2) continue;
    u8g2.drawHLine(PUDDLE_X[i] - hw, FLOOR_Y - 1, 2 * hw + 1);
    if (hw > 4) u8g2.drawHLine(PUDDLE_X[i] - hw + 3, FLOOR_Y - 2, 2 * hw - 5);
  }
  for (auto& r : ripples) if (r.age < RIPPLE_TICKS) {
    int hw = 1 + r.age;
    u8g2.drawPixel(r.x - hw, FLOOR_Y - 3);
    u8g2.drawPixel(r.x + hw, FLOOR_Y - 3);
    u8g2.drawHLine(r.x - hw + 1, FLOOR_Y - 4, max(1, 2 * hw - 1));
  }
  u8g2.drawHLine(0, FLOOR_Y, 128);
  for (auto& d : drops) u8g2.drawLine(d.x + 2, d.y - 5, d.x, d.y);
  drawHud();
}

void drawPlay() {
  drawLine_();
  drawCat();
  drawBasket();
  drawPieces();
  drawDog();                                // the dog in front of the laundry (when jumping he reaches up to the line)
  drawPinFly();
  drawWind();
  drawSun();
  for (int i = 0; i < splatN; i++) drawSplatStatic(splatX[i]);
  u8g2.drawHLine(0, FLOOR_Y, 128);
  drawHud();
}

void resetState() {
  for (auto& p : pieces) p = Piece{};
  for (auto& ps : pops) for (auto& o : ps) o.on = false;
  for (auto& g : gusts) g.on = false;
  pinFly.on = false;
  sun.on = false;
  level = progLevel(GM_PEGS);
  GOAL = GOALS[level];
  sunIn = 3; eventIn = 3;
  for (int s = 0; s < 3; s++) { pieces[s].st = P_HANG; pieces[s].type = s; pieces[s].pins = 0b11; }
  nextType = 3;
  toHang = GOAL - 3;
  ruined = basketN = gustNo = splatN = idleTicks = 0;
  gapT = GAP_START;
  lastSlot = -1;
  dogSlot = 1;
  jumpF = -1;
  jumpPending = false;
  nodF = -1;
  tick = pt = 0;
}

}  // namespace

void pegsStart() {
  resetState();
  phase = K_INTRO;
}

void pegsStartBadEnding() {
  resetState();
  ruined = MAX_RUINED;
  basketN = 2;
  splatN = 2;
  splatX[0] = 84; splatX[1] = 106;
  beginBad();
}

static int lastResult = 0;                  // 0 aborted, 1 bad ending, 2 good ending
int pegsResult() { return lastResult; }

bool pegsTick(uint8_t pressed) {
  static uint32_t allSince = 0;             // all three buttons held ~1 s = end the game (back to the dog)
  if (digitalRead(PIN_BTN[0]) == LOW && digitalRead(PIN_BTN[1]) == LOW && digitalRead(PIN_BTN[2]) == LOW) {
    if (!allSince) allSince = millis();
    else if (millis() - allSince >= 1000) { allSince = 0; soundPlay(SND_CLICK); lastResult = 0; return false; }
  } else allSince = 0;
  tick++;
#ifndef PEGS_HOST
  while (Serial.available()) {              // debugging: 'b' = bad ending, 'g' = good ending
    int c = Serial.read();
    if (c == 'b') pegsStartBadEnding();
    else if (c == 'g') { resetState(); basketN = GOAL; for (auto& p : pieces) p.st = P_NONE; phase = K_GOOD; }
  }
#endif
  switch (phase) {
    case K_INTRO:
      if (++pt >= INTRO_TICKS || (pressed && pt > INTRO_SKIP_AFTER)) { phase = K_PLAY; pt = 0; }
      break;
    case K_GOOD: if (++pt >= GOOD_TICKS) { lastResult = 2; return false; } break;
    case K_BAD:
      updateRain();
      nodF = (pt / 2) % NOD_TICKS;
      if (++pt >= BAD_TICKS) { lastResult = 1; return false; }
      break;
    default: updateGame(pressed); break;
  }
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  switch (phase) {
    case K_INTRO: drawLine_(); drawBasket(); drawPieces(); drawIntroChars(); u8g2.drawHLine(0, FLOOR_Y, 128); drawHud(); break;
    case K_GOOD:  drawGood(); break;
    case K_BAD:   drawBad(); break;
    default:      drawPlay(); break;
  }
  u8g2.sendBuffer();
  return true;
}

#ifdef PEGS_HOST
// Only for the PC preview (tools/pegs_host.cpp): autopilot and state
uint8_t pegsAuto(int react) {
  uint8_t b = 0;
  for (auto& g : gusts) if (g.on && !g.saving && g.ph == 1 && g.t >= react) b |= 1 << g.slot;
  return b;
}
void pegsState(int& ph, int& r, int& basket, int& gust) { ph = phase; r = ruined; basket = basketN; gust = gustNo; }
#endif
