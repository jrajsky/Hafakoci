// Minigame "Tower" ("Tower") - see game_tower.h. World: 1 unit = 8 px, y down, the stool in the middle, the crane at the top.

#include "games/tower/game_tower.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <math.h>
#include "games/tower/phys2d.h"
#include "core/pins.h"
#include "core/accel.h"
#include "games/game_prog.h"
#include "core/sound.h"
#include "room/gfx.h"
#include "sprites/ui/pl_gameicons.h"
#include "sprites/cat/cat_hello.h"
#include "games/tower/cat_toss_v3b.h"
#include "games/tower/cat_tower_down.h"
#include "games/tower/cat_tower_tail.h"
#include "games/tower/cat_tower_whiskers.h"
#include "games/tower/cat_tower_look.h"
#include "games/tower/cat_tower_rock.h"
#include "games/tower/cat_tower_tap.h"
#include "games/tower/cat_tower_yawn.h"
#include "games/tower/cat_tower_lick.h"
#include "games/tower/cat_tower_clap.h"
#include "games/tower/cat_tower_ears.h"
#include "games/tower/cat_tower_hips.h"
#include "games/tower/cat_tower_shoulders.h"
#include "sprites/cat/cat_yarn_v2.h"
#include "sprites/dog/dog_idle.h"
#include "games/tower/dog_toss.h"
#include "sprites/dog/dog_bone.h"

namespace {

constexpr float PX          = 8.0f;          // px per world unit
constexpr float TABLE_X     = 8.6f, TABLE_TOP = 14.0f;   // stool (centre x, top edge y)
constexpr float SHELF_X0    = 13.2f;                     // shelf at the right edge: left edge
// By difficulty level (game_prog): shelf height, stool width, book friction, sway speed, number of book shapes;
// from level TILT_FROM the box tilt applies (BMI160): gravity points where the box is tilted - the tower can be knocked down and saved.
// Tilt signalling: a card before the game (the box rocks) and a lamp on a string top-left that hangs along the real gravity.
constexpr float SHELF_LVL[PROG_LEVELS]  = {7.0f, 4.75f, 4.75f, 4.75f, 4.25f};
constexpr float TABLE_LVL[PROG_LEVELS]  = {6.5f, 6.5f, 5.4f, 5.4f, 4.8f};
constexpr float FRIC_LVL[PROG_LEVELS]   = {0.6f, 0.6f, 0.45f, 0.45f, 0.4f};
constexpr float SWAYW_LVL[PROG_LEVELS]  = {1.5f, 1.7f, 2.1f, 2.1f, 2.4f};
constexpr int   SHAPES_LVL[PROG_LEVELS] = {6, 6, 9, 9, 9};
constexpr int   TILT_FROM   = 3;
constexpr float TILT_MAX    = 0.38f;         // largest effective tilt (g) = ~22 degrees
constexpr float TILT_WAKE   = 0.04f;         // tilt change that wakes the sleeping books
constexpr int   HINT_MS     = 2200;          // "tilt the box" card before the game
constexpr float G           = 12.0f;
float SHELF_TOP = 4.75f, TABLE_W = 6.5f, bookFric = 0.6f, SWAY_W = 1.7f;
int level = 0, nShapes = 6, fallen = 0;
bool tiltOn = false;
float tiltZero, tiltX, tiltWake, calSum; int calN;
constexpr float HAND_X      = 4.9f, HAND_Y = 10.4f;   // where the character holds the book (book centre, world units)
constexpr float SWAY_Y      = 1.8f;          // height where the book hangs and sways (book centre)
constexpr float SWAY_AMP    = 2.9f;          // sway amplitude (units) around the stool centre
constexpr int   CAT_TOSS_REL = 10;           // CATTOSS3B: frame in which she releases the book (10 = book above the head, 11 has empty hands)
constexpr float HOLD_CAT    = CAT_TOSS_REL * 0.1f;   // how long the cat holds the new book before tossing it
constexpr int   TOSS_MS     = 100;           // dog: length of a frame of the toss animation (DOGTOSS)
constexpr int   TOSS_REL    = 6;             // frame in which he releases the book (from it on he has empty hands)
constexpr float HOLD_DOG    = TOSS_REL * TOSS_MS / 1000.0f;
constexpr float TOSS_FROM_X = 3.94f, TOSS_FROM_Y = 8.1f;   // where the book leaves the dog (at the head; book centre from frame 5)
constexpr float CAT_FROM_X  = 5.4f, CAT_FROM_Y = 9.0f;   // where the book leaves the cat (above the head, from frame 7)
constexpr int   TOSS_LEFT_X = 3;             // x of the animation (mirrored); the body centre matches DOGIDLE at x=4
constexpr float TOSS_S      = 0.55f;         // time of the book toss upward
constexpr float NEXT_DELAY  = 0.5f;          // s until the next book in hand after a drop
constexpr int   FLOOR_Y     = 122;
constexpr float FLOOR_TOP   = (FLOOR_Y + 1) / 8.0f;   // top edge of the floor in world units
constexpr float LIE_S       = 1.6f;          // how long a fallen book lies on the floor before it vanishes
constexpr float BLINK_FROM  = 1.0f;          // from when before vanishing it blinks
constexpr float STEP        = 1.0f / 45.0f;
constexpr int   MAX_STEPS   = 2;             // physics steps per frame at most
constexpr float REST_V      = 0.3f, REST_W = 0.3f;    // below what speed the book is "at rest"
constexpr float WIN_REST_S  = 1.8f;          // the tower must stand this long at the shelf level (the countdown shows it)
constexpr int   FUSE_TICKS  = 6;             // countdown ticks while the goal line fills (rising pitch)
constexpr int   GOOD_MS     = 4200;
constexpr uint8_t KIND_STATIC = 255;         // stool and shelf (do not draw as a book)

struct Shape { float w, h; };
const Shape SHAPES[] = {{3.2f, 1.0f}, {2.8f, 1.4f}, {3.6f, 1.2f}, {2.4f, 1.7f}, {3.0f, 0.9f}, {2.0f, 1.2f},
                        {1.5f, 1.5f}, {4.2f, 0.8f}, {1.3f, 2.2f}};   // the last 3 (cube, long thin, tall narrow) only on higher levels
constexpr int N_SHAPES = sizeof(SHAPES) / sizeof(SHAPES[0]);

enum Phase : uint8_t { V_PLAY, V_WIN, V_GOOD, V_HINT };
enum Who : uint8_t { W_DOG, W_CAT };       // who reaches for the shelf

phys::World world;
Phase phase;
int lastResult;
int heldShape = 0;                           // which book is in hand / up (-1 = none)
float swayT, bookT, nextIn;                  // sway time, time since the book was taken into hand, waiting for the next
Who who;
float restFor;                               // how long the tower has been at rest above the line
uint32_t lastMs, goodStart, dbgMs;

// The cat between the tosses (2026-12-04; before she froze with her paws up): after the toss she lowers her paws
// (CATTDOWN), then stands (rest = frame 0 of the idle clips) and now and then plays a calm idle clip picked at random.
// All the idle clips start and end in the same standing pose (Pixellab, start and end pinned), frame 0 = that pose.
enum CatAct : uint8_t { CA_TOSS, CA_DOWN, CA_REST, CA_IDLE, CA_BACK };   // CA_BACK = an idle clip runs back to the rest pose fast (the next book is waiting)
struct CatClip { const unsigned char* bits; uint8_t w, h, cx; uint16_t ms; };
constexpr int CAT_IDLE_FRAMES = 12;          // every idle clip: frame 0 = rest pose, 1..11 the move (frame 12 of the source = frame 0 again)
const CatClip CAT_IDLES[] = {
  {CATTTAIL_bits, CATTTAIL_W, CATTTAIL_H, CATTTAIL_CX, 120},      // the tail sways
  {CATTWHISK_bits, CATTWHISK_W, CATTWHISK_H, CATTWHISK_CX, 110},  // smooths her whiskers
  {CATTLOOK_bits, CATTLOOK_W, CATTLOOK_H, CATTLOOK_CX, 120},      // looks up (at the book), the tail curls
  {CATTROCK_bits, CATTROCK_W, CATTROCK_H, CATTROCK_CX, 110},      // paws clasped, rocks a little
  {CATTTAP_bits, CATTTAP_W, CATTTAP_H, CATTTAP_CX, 110},          // taps her foot
  {CATTYAWN_bits, CATTYAWN_W, CATTYAWN_H, CATTYAWN_CX, 110},      // yawns behind her paw
  {CATTLICK_bits, CATTLICK_W, CATTLICK_H, CATTLICK_CX, 110},      // licks her paw
  {CATTCLAP_bits, CATTCLAP_W, CATTCLAP_H, CATTCLAP_CX, 110},      // claps softly
  {CATTEARS_bits, CATTEARS_W, CATTEARS_H, CATTEARS_CX, 120},      // tilts her head, ears twitch (the quietest)
  {CATTHIPS_bits, CATTHIPS_W, CATTHIPS_H, CATTHIPS_CX, 110},      // paws on hips, nods
  {CATTSHRUG_bits, CATTSHRUG_W, CATTSHRUG_H, CATTSHRUG_CX, 110},  // shrugs and shakes her paws loose
};
constexpr int N_CAT_IDLES = sizeof(CAT_IDLES) / sizeof(CAT_IDLES[0]);
constexpr int CAT_DOWN_MS = 100, CAT_BACK_MS = 45;
constexpr int CAT_REST_MIN_MS = 1500, CAT_REST_MAX_MS = 4500;
constexpr int CAT_BODY_X = CATTOSS3B_W - 1 - CATTOSS3B_CX;      // screen x of her body centre (the toss is drawn mirrored at x = 0)
CatAct catAct;
int catClip = -1, catFrame;
uint32_t catT, catRest;                       // ms in the current act, rest length
float accum;
bool autoDrop;
int dbgSteps;
uint32_t dbgCost;

// Half-height of the envelope of a rotated box in the y direction (how far it reaches above the centre)
float halfHeight(const phys::Body& b) { return 0.5f * (fabsf(sinf(b.rot)) * b.size.x + fabsf(cosf(b.rot)) * b.size.y); }

float swayX() { return TABLE_X + SWAY_AMP * sinf(swayT * SWAY_W); }

// Book position: in hand -> tossed up in an arc -> sways above the stool (same as before on the crane)
float holdS() { return who == W_DOG ? HOLD_DOG : HOLD_CAT; }
bool bookReady() { return heldShape >= 0 && bookT >= holdS() + TOSS_S; }
void bookPos(float& x, float& y) {
  float hx = who == W_DOG ? TOSS_FROM_X : CAT_FROM_X, hy = who == W_DOG ? TOSS_FROM_Y : CAT_FROM_Y;
  if (bookT < holdS()) { x = hx; y = hy; return; }
  float u = min(1.0f, (bookT - holdS()) / TOSS_S);
  float e = 1.0f - (1.0f - u) * (1.0f - u);                    // slows down towards the top
  x = hx + (swayX() - hx) * e;
  y = hy + (SWAY_Y - hy) * e - sinf(3.14159f * u) * 1.6f;   // arc
}

void setClock(uint32_t hz) {
  u8g2.setBusClock(hz);
  Wire.setClock(hz);
}

void newTower() {
  world.clear();
  world.add({TABLE_X, TABLE_TOP + 0.5f}, {TABLE_W, 1.0f}, 1e9f, 0.7f, KIND_STATIC);
  world.add({(SHELF_X0 + 16.0f) / 2, SHELF_TOP + 0.25f}, {16.0f - SHELF_X0, 0.5f}, 1e9f, 0.7f, KIND_STATIC);   // shelf
  world.add({8.0f, FLOOR_TOP + 1.0f}, {24.0f, 2.0f}, 1e9f, 0.7f, KIND_STATIC);                                  // floor
  heldShape = random(nShapes);
  bookT = 0;
  nextIn = 0;
  restFor = 0;
}

void dropBook() {                             // drop: same as before from the crane (the book falls from where it sways)
  if (!bookReady()) return;
  const Shape& sh = SHAPES[heldShape];
  float x, y;
  bookPos(x, y);
  int i = world.add({x, y}, {sh.w, sh.h}, sh.w * sh.h, bookFric, heldShape);
  if (i < 0) { newTower(); soundPlay(SND_LOSE); return; }     // full = new tower
  heldShape = -1;
  nextIn = NEXT_DELAY;
  soundPlay(SND_CLICK);
}

void physicsStep() {
  world.step(STEP);
  for (int i = 0; i < world.nBody; i++) {                      // a book that fell beside the stool: lies on the floor, then blinks and vanishes
    phys::Body& b = world.body[i];
    if (!b.alive || b.kind == KIND_STATIC) continue;
    if (b.pos.y + halfHeight(b) > FLOOR_TOP - 0.2f) {          // touches the floor (never on the stool: that is higher)
      if (b.life == 0) { soundPlay(SND_STUMBLE); fallen++; }
      b.life += STEP;
      if (b.life > LIE_S) world.remove(i);
    } else b.life = 0;
  }
}

bool towerStands() {                          // everything at rest and some book (other than the shelf) has its top edge at the shelf level
  bool above = false;
  for (int i = 0; i < world.nBody; i++) {
    const phys::Body& b = world.body[i];
    if (!b.alive || b.kind == KIND_STATIC) continue;
    if (fabsf(b.vel.x) + fabsf(b.vel.y) > REST_V || fabsf(b.angVel) > REST_W) return false;
    if (b.pos.x < SHELF_X0 - 0.5f && b.pos.y - halfHeight(b) <= SHELF_TOP + 0.3f) above = true;
  }
  return above;
}

// --- Drawing ---
void corners(const phys::Body& b, int sx[4], int sy[4]) {
  float c = cosf(b.rot), s = sinf(b.rot), hx = b.size.x * 0.5f, hy = b.size.y * 0.5f;
  const float k[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (int i = 0; i < 4; i++) {
    float lx = k[i][0] * hx, ly = k[i][1] * hy;
    sx[i] = (int)lroundf((b.pos.x + c * lx - s * ly) * PX);
    sy[i] = (int)lroundf((b.pos.y + s * lx + c * ly) * PX);
  }
}

void toScreen(const phys::Body& b, float lx, float ly, int& sx, int& sy) {
  float c = cosf(b.rot), sn = sinf(b.rot);
  sx = (int)lroundf((b.pos.x + c * lx - sn * ly) * PX);
  sy = (int)lroundf((b.pos.y + sn * lx + c * ly) * PX);
}

void drawBlock(const phys::Body& b, bool fill = false) {   // book: outline + spine (vertical line at the short edge) and decoration by kind
  int x[4], y[4];
  corners(b, x, y);
  if (fill) {                                  // a book in hand covers the figure behind it
    u8g2.setDrawColor(0);
    u8g2.drawTriangle(x[0], y[0], x[1], y[1], x[2], y[2]);
    u8g2.drawTriangle(x[0], y[0], x[2], y[2], x[3], y[3]);
    u8g2.setDrawColor(1);
  }
  for (int i = 0; i < 4; i++) u8g2.drawLine(x[i], y[i], x[(i + 1) & 3], y[(i + 1) & 3]);
  float hx = b.size.x * 0.5f, hy = b.size.y * 0.5f, sp = 0.3f;        // sp = spine width (units)
  int k = b.kind % 3, ax, ay, bx, by;
  float side = (k == 1) ? 1.0f : -1.0f;                               // spine left / right
  toScreen(b, side * (hx - sp), -hy, ax, ay); toScreen(b, side * (hx - sp), hy, bx, by);
  u8g2.drawLine(ax, ay, bx, by);
  if (k != 2) {                                                       // label on the cover
    toScreen(b, -side * 0.2f, -hy * 0.35f, ax, ay); toScreen(b, -side * 0.2f + 0.6f, -hy * 0.35f, bx, by);
    u8g2.drawLine(ax, ay, bx, by);
  } else {                                                            // two stripes on the spine
    toScreen(b, -(hx - sp) + 0.0f, -hy * 0.4f, ax, ay); toScreen(b, -(hx - sp) + 0.0f, hy * 0.4f, bx, by);
    u8g2.drawLine(ax, ay, bx, by);
  }
}

void drawItem(int cx, int baseY) {            // what lies on the shelf: bone (for the dog) / yarn ball (for the cat)
  if (who == W_DOG) { drawBoneFloor(cx, baseY); return; }
  u8g2.drawCircle(cx, baseY - 6, 6);
  u8g2.drawLine(cx - 5, baseY - 9, cx + 4, baseY - 2);
  u8g2.drawLine(cx - 6, baseY - 5, cx + 2, baseY + 0);
  u8g2.drawLine(cx + 5, baseY - 2, cx + 9, baseY + 1);                // thread
}

void catDraw(const unsigned char* bits, int w, int h, int cx, int frame) {   // mirrored like the toss, body centre at CAT_BODY_X, feet on the floor
  gfxSprite(bits, w, h, frame, CAT_BODY_X - (w - 1 - cx), FLOOR_Y - h + 1, true);
}

void catStep(uint32_t dms) {
  if (heldShape >= 0 && bookT * 1000.0f < CATTOSS3B_FRAMES * TOSS_MS) { catAct = CA_TOSS; catT = 0; return; }   // a new book in her paws
  catT += dms;
  switch (catAct) {
    case CA_TOSS: catAct = CA_DOWN; catT = 0; catFrame = 0; break;
    case CA_DOWN:
      catFrame = catT / CAT_DOWN_MS;
      if (catFrame >= CATTDOWN_FRAMES) { catAct = CA_REST; catT = 0; catRest = random(CAT_REST_MIN_MS, CAT_REST_MAX_MS); }
      break;
    case CA_REST:
      if (catT >= catRest && heldShape >= 0) {             // only while a book sways (after a drop the next one comes in 0.5 s)
        int c = catClip < 0 ? random(N_CAT_IDLES) : random(N_CAT_IDLES - 1);
        if (catClip >= 0 && c >= catClip) c++;            // never the same clip twice in a row
        catClip = c;
        catAct = CA_IDLE; catT = 0; catFrame = 1;
      }
      break;
    case CA_IDLE:
      if (heldShape < 0) { catAct = CA_BACK; catT = 0; break; }   // book dropped: hurry back to the rest pose
      catFrame = 1 + catT / CAT_IDLES[catClip].ms;
      if (catFrame >= CAT_IDLE_FRAMES) { catAct = CA_REST; catT = 0; catRest = random(CAT_REST_MIN_MS, CAT_REST_MAX_MS); }
      break;
    case CA_BACK:
      if (catT >= CAT_BACK_MS) { catT = 0; if (--catFrame <= 0) { catAct = CA_REST; catRest = random(CAT_REST_MIN_MS, CAT_REST_MAX_MS); } }
      break;
  }
}

// Goal line: where a book's top edge must reach (the win test in towerStands()); dots march towards the shelf,
// drawn only where no book lies (books are outlines, the line must not show through them); while the tower
// stands high enough it fills from the stool to the shelf like a fuse (the win countdown, WIN_REST_S)
constexpr uint32_t GOAL_STEP_MS = 150;       // the dots move 1 px per step
bool inBook(int px, int py) {
  for (int i = 0; i < world.nBody; i++) {
    const phys::Body& b = world.body[i];
    if (!b.alive || b.kind == KIND_STATIC) continue;
    float dx = px / PX - b.pos.x, dy = py / PX - b.pos.y, c = cosf(b.rot), s = sinf(b.rot);
    if (fabsf(c * dx + s * dy) <= b.size.x * 0.5f + 0.1f && fabsf(-s * dx + c * dy) <= b.size.y * 0.5f + 0.1f) return true;
  }
  return false;
}
void drawGoalLine(uint32_t now, int x0, int x1, int y) {
  int fill = x0 - 1 + (int)((x1 - x0 + 1) * min(restFor / WIN_REST_S, 1.0f));
  int shift = (now / GOAL_STEP_MS) % 4;
  for (int x = x0; x <= x1; x++)
    if ((x <= fill || (x - shift) % 4 == 0) && !inBook(x, y)) u8g2.drawPixel(x, y);
}

bool catBusy() { return who == W_CAT && (catAct == CA_DOWN || catAct == CA_IDLE || catAct == CA_BACK); }   // she takes the next book only standing

void drawScene(uint32_t now) {
  int fy = FLOOR_Y + 1;
  u8g2.drawHLine(0, fy, 128);
  // stool: board + legs
  int tx0 = (int)((TABLE_X - TABLE_W / 2) * PX), tx1 = (int)((TABLE_X + TABLE_W / 2) * PX), ty = (int)(TABLE_TOP * PX);
  u8g2.drawFrame(tx0, ty, tx1 - tx0, 8);
  u8g2.drawBox(tx0 + 3, ty + 8, 4, fy - ty - 8);
  u8g2.drawBox(tx1 - 7, ty + 8, 4, fy - ty - 8);
  // shelf with an object
  int sx0 = (int)(SHELF_X0 * PX), sy = (int)(SHELF_TOP * PX);
  u8g2.drawFrame(sx0, sy, 128 - sx0, 4);
  u8g2.drawLine(sx0 + 4, sy + 4, sx0 + 4, sy + 14);
  u8g2.drawLine(sx0 + 4, sy + 14, sx0 + 14, sy + 4);
  drawItem((sx0 + 128) / 2 + 2, sy);
  if (phase == V_PLAY) drawGoalLine(now, tx0, sx0 - 2, sy);
  // the character that cannot reach the shelf (turns towards it)
  int frame = (now / 140) % DOGIDLE_FRAMES;
  int tossFrame = (int)(bookT * 1000.0f) / TOSS_MS;               // the dog takes the book and tosses it (the book in the hands is in the frames)
  if (who == W_DOG && phase == V_PLAY && heldShape >= 0 && tossFrame < DOGTOSS_FRAMES)
    gfxSprite(DOGTOSS_bits, DOGTOSS_W, DOGTOSS_H, tossFrame, TOSS_LEFT_X, FLOOR_Y - DOGTOSS_H + 1, true);
  else if (who == W_DOG) gfxSprite(DOGIDLE_bits, DOGIDLE_W, DOGIDLE_H, frame, 4, FLOOR_Y - DOGIDLE_H + 1, true);
  else if (catAct == CA_TOSS)                                                                          // the cat takes the book and tosses it
    gfxSprite(CATTOSS3B_bits, CATTOSS3B_W, CATTOSS3B_H, min(tossFrame, CATTOSS3B_FRAMES - 1), 0, FLOOR_Y - CATTOSS3B_H + 1, true);
  else if (catAct == CA_DOWN) catDraw(CATTDOWN_bits, CATTDOWN_W, CATTDOWN_H, CATTDOWN_CX, catFrame);
  else {
    const CatClip& c = CAT_IDLES[catAct == CA_REST ? 0 : catClip];
    catDraw(c.bits, c.w, c.h, c.cx, catAct == CA_REST ? 0 : catFrame);
  }
  for (int i = 0; i < world.nBody; i++) {
    const phys::Body& b = world.body[i];
    if (!b.alive || b.kind == KIND_STATIC) continue;
    if (b.life > BLINK_FROM && ((int)(b.life * 12) & 1)) continue;        // blinks before vanishing
    drawBlock(b);
  }
  if (phase == V_PLAY && heldShape >= 0 && bookT >= holdS()) {   // the dog and the cat hold the book already in the frames
    const Shape& sh = SHAPES[heldShape];
    float x, y;
    bookPos(x, y);
    phys::Body b{}; b.pos = {x, y}; b.size = {sh.w, sh.h}; b.rot = 0; b.kind = heldShape;
    drawBlock(b, bookT < holdS() + 0.15f);                      // in hand it covers the figure
  }

}

// Tilt: the lamp on a string top-left hangs along the gravity (the child sees that the tilt does something)
void drawLamp() {
  float a = asinf(constrain(tiltX, -TILT_MAX, TILT_MAX)) * 1.6f;
  int x0 = 14, x1 = x0 + (int)lroundf(sinf(a) * 16), y1 = (int)lroundf(cosf(a) * 16);
  u8g2.drawLine(x0, 0, x1, y1);
  u8g2.drawDisc(x1, y1 + 2, 4, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  u8g2.drawHLine(x1 - 5, y1 + 3, 11);
  u8g2.drawPixel(x1, y1 + 5);
}

void drawHint(uint32_t el) {                  // card before the game: the box (a square with a tower) rocks left and right, arrows at the sides
  float a = sinf(el * 0.0045f) * 0.38f, c = cosf(a), sn = sinf(a);
  auto pt = [&](float x, float y, int& sx, int& sy) { sx = 64 + (int)lroundf(c * x - sn * y); sy = 62 + (int)lroundf(sn * x + c * y); };
  auto line = [&](float xa, float ya, float xb, float yb) { int a0, a1, b0, b1; pt(xa, ya, a0, a1); pt(xb, yb, b0, b1); u8g2.drawLine(a0, a1, b0, b1); };
  for (int k = 0; k < 2; k++) {               // double outline of the box
    float r = 30 - k;
    line(-r, -r, r, -r); line(r, -r, r, r); line(r, r, -r, r); line(-r, r, -r, -r);
  }
  line(-14, 22, 14, 22);                      // stool and three books
  for (int i = 0; i < 3; i++) { float y = 22 - i * 9; line(-9, y - 9, 9, y - 9); line(-9, y - 9, -9, y); line(9, y - 9, 9, y); }
  for (int d = -1; d <= 1; d += 2) {          // arrows down at the sides (the one the box tips towards alternates)
    if ((a > 0) != (d > 0)) continue;
    int x = 64 + d * 52, y = 62;
    u8g2.drawVLine(x, y - 10, 20);
    u8g2.drawLine(x, y + 10, x - 4, y + 5);
    u8g2.drawLine(x, y + 10, x + 4, y + 5);
  }
}

void readTilt(float dt) {
  float ax, ay;
  if (!accelReadG(ax, ay)) return;
  float t = ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay;
  if (phase == V_HINT) { calSum += t; calN++; tiltZero = calSum / calN; return; }   // zero = how the child holds the box
  tiltX += min(1.0f, dt * 8.0f) * (constrain(t - tiltZero, -TILT_MAX, TILT_MAX) - tiltX);
  world.gravity = {G * tiltX, G * sqrtf(1.0f - tiltX * tiltX)};
  if (fabsf(tiltX - tiltWake) > TILT_WAKE) {   // sleeping books did not feel the tilt: wake them
    tiltWake = tiltX;
    for (int i = 0; i < world.nBody; i++) { world.body[i].asleep = false; world.body[i].restT = 0; }
  }
}

void drawGood(uint32_t now) {                 // reward: the dog gnaws a bone / the cat plays with the yarn ball
  uint32_t el = now - goodStart;
  int k = el / 110;
  if (who == W_DOG) {
    int f = k < 5 ? k : 5 + (k - 5) % 12;
    gfxSprite(DOGBONE_bits, DOGBONE_W, DOGBONE_H, f, 64 - 24, FLOOR_Y - DOGBONE_H + 1, false);
  } else {
    gfxSprite(CATYARN2_bits, CATYARN2_W, CATYARN2_H, (el / 100) % CATYARN2_FRAMES, 64 - CATYARN2_CX, FLOOR_Y - CATYARN2_H + 1);    // the cat plays with the yarn ball (the ball is in the sprite)
  }
  u8g2.drawHLine(0, FLOOR_Y + 1, 128);
  drawSparkle(24 + (k & 3) * 2, 40, k);
  drawSparkle(104 - (k & 3) * 2, 52, k + 2);
  drawSparkle(64, 18 + (k & 3) * 2, k + 1);
  static const char* const P_STAR[] = {"....#....", "....#....", "...###...", "#########", ".#######.", "..#####..",
                                       "..##.##..", ".##...##.", ".#.....#."};
  int stars = fallen <= 1 ? 3 : fallen <= 4 ? 2 : 1, shown = min(stars, (int)(el / 500) + 1);   // stars by fallen books
  int x0 = 64 - (stars * 9 + (stars - 1) * 6) / 2;
  for (int i = 0; i < shown; i++) gfxPic(P_STAR, 9, x0 + i * 15, 4);
}

}  // namespace

void towerStart() {
  lastResult = 0;
  level = progLevel(GM_TOWER);
  SHELF_TOP = SHELF_LVL[level]; TABLE_W = TABLE_LVL[level]; bookFric = FRIC_LVL[level]; SWAY_W = SWAYW_LVL[level];
  nShapes = SHAPES_LVL[level];
  tiltOn = level >= TILT_FROM && accelOk();
  tiltX = tiltWake = tiltZero = calSum = 0; calN = 0;
  fallen = 0;
  world.gravity = {0, G};
  phase = tiltOn ? V_HINT : V_PLAY;
  goodStart = millis();
  who = random(2) ? W_CAT : W_DOG;
  catAct = CA_TOSS; catClip = -1;
  autoDrop = false;
  setClock(800000);
  newTower();
  swayT = 0;
  accum = 0;
  lastMs = millis();
  dbgMs = lastMs;
  soundPlay(SND_GO);
}

int towerResult() { return lastResult; }

bool towerTick(uint8_t pressed) {
  static uint32_t allSince = 0;             // all three buttons held ~1 s = exit
  if (digitalRead(PIN_BTN[0]) == LOW && digitalRead(PIN_BTN[1]) == LOW && digitalRead(PIN_BTN[2]) == LOW) {
    if (!allSince) allSince = millis();
    else if (millis() - allSince >= 1000) { allSince = 0; soundPlay(SND_CLICK); setClock(400000); return false; }
  } else allSince = 0;

  uint32_t now = millis();
  float dt = (now - lastMs) / 1000.0f;
  lastMs = now;
  if (dt > 0.1f) dt = 0.1f;

  while (Serial.available()) {              // debugging: 'w' = winning end, 'r' = new tower
    int c = Serial.read();
    if (c == 'w') { phase = V_WIN; goodStart = now; soundPlay(SND_WIN); }
    else if (c == 'r') { newTower(); phase = V_PLAY; }
    else if (c == 'b') pressed |= 1;
    else if (c == 'c') who = who == W_DOG ? W_CAT : W_DOG;      // debugging: switch dog / cat
    else if (c == 'i' && catAct == CA_REST) catT = catRest;      // debugging: the cat starts an idle clip now (needs a swaying book)
    else if (c == 'h') { newTower(); for (int i = 0; i < 10; i++) world.add({TABLE_X, TABLE_TOP - 0.5f - i * 1.0f}, {3.0f, 1.0f}, 3.0f, 0.6f, i); }   // debugging: finished tower
    else if (c == 'k') world.add({4.6f, 6.0f}, {3.0f, 1.0f}, 3.0f, 0.6f, 0);   // debugging: a book falls beside the stool onto the floor
    else if (c == 'p') autoDrop = !autoDrop;      // debugging: the autopilot drops when the book lands in the middle of the stool
  }

  if (tiltOn && phase != V_GOOD) readTilt(dt);
  if (phase == V_HINT) {
    if (now - goodStart >= HINT_MS || ((pressed & 7) && now - goodStart > 400)) { phase = V_PLAY; soundPlay(SND_GO); }
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);
    drawHint(now - goodStart);
    u8g2.sendBuffer();
    return true;
  }
  if (phase == V_PLAY) {
    swayT += dt;
    if (heldShape >= 0) bookT += dt;
    else if ((nextIn -= dt) <= 0 && !catBusy()) { heldShape = random(nShapes); bookT = 0; }
    if (autoDrop && bookReady() && fabsf(swayX() - TABLE_X) < 0.4f) pressed |= 1;      // debugging: the autopilot releases books above the stool centre
    if (pressed & 7) dropBook();
    if (who == W_CAT) catStep((uint32_t)(dt * 1000.0f));
    accum += dt;
    int steps = 0;
    uint32_t t0 = micros();
    while (accum >= STEP && steps < MAX_STEPS) { physicsStep(); accum -= STEP; steps++; }
    if (accum > STEP * MAX_STEPS) accum = 0;
    dbgCost += micros() - t0; dbgSteps += steps;
    if (towerStands()) {
      int t0 = (int)(restFor / WIN_REST_S * FUSE_TICKS);
      restFor += dt;
      if ((int)(restFor / WIN_REST_S * FUSE_TICKS) > t0 && t0 < FUSE_TICKS - 1) soundPlay(SND_CLICK, -12 + 2 * t0);   // tick, rising
    } else restFor = 0;
    if (restFor >= WIN_REST_S) { phase = V_WIN; goodStart = now; soundPlay(SND_WIN); progAdjust(GM_TOWER, fallen <= 2 ? 1 : fallen >= 7 ? -1 : 0); }
  } else if (phase == V_WIN) {
    if (now - goodStart > 700) { phase = V_GOOD; goodStart = now; soundPlay(SND_PARTY); }
  } else if (now - goodStart >= GOOD_MS) {
    setClock(400000);
    lastResult = 2;
    return false;
  }
  if (now - dbgMs > 3000) {
    dbgMs = now;
    int sleeping = 0;
    for (int i = 0; i < world.nBody; i++) if (world.body[i].alive && world.body[i].asleep) sleeping++;
    Serial.printf("Tower: %d bodies (%d asleep), physics %lu us/step (%d steps)\n", world.nBody, sleeping, dbgSteps ? (unsigned long)(dbgCost / dbgSteps) : 0UL, dbgSteps);
    dbgCost = 0; dbgSteps = 0;
  }

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  if (phase == V_GOOD) drawGood(now);
  else {
    drawScene(now);
    if (tiltOn) drawLamp();
    if (phase == V_WIN && ((now - goodStart) / 100) & 1) u8g2.drawFrame(0, 0, 128, 128);     // flash
  }
  u8g2.sendBuffer();
  return true;
}

// Games menu icon: three books on top of each other (the top one slightly tilted)
void iconTower(int cx, int cy, int t) {                  // Pixellab (see assets/README.md, games menu icons)
  (void)t;
  gfxSprite(PL_GBOOKS_bits, PL_GBOOKS_W, PL_GBOOKS_H, 0, cx - PL_GBOOKS_W / 2, cy - PL_GBOOKS_H / 2, false, false);
}
