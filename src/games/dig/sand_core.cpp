#include "games/dig/sand_core.h"
#include "sprites/dog/dog_small_walk.h"
#include "games/dig/worm.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

namespace sandcore {
namespace {

constexpr int N = 64;                          // grid of 2x2 px cells
constexpr int T = 4;                           // level tile = 4x4 cells (8x8 px), level 16x16 tiles
constexpr int DOG_HW = 2, DOG_H = 7;           // dog: columns cx-2..cx+2, rows fy-6..fy
constexpr int STEP_UP = 5;                     // how many cells he can step up: a step of 1 tile (4) he climbs, of 2 he does not
enum : uint8_t { EMPTY, WALL, SAND };

// Levels: # wall, s sand, D dog, B bone, M earthworm
const char* const LEVELS[][16] = {
  { // { // ledge ramp
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#..........#####",
    "#sssss.....#####",
    "#sssss.....#####",
    "#sssss..D..#####",
    "################",
    "################",
    "################" },
  { // { // the sand lifts the dog
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.B............#",
    "#####..........#",
    "#####......ssss#",
    "#####......ssss#",
    "#####..D...ssss#",
    "################",
    "################",
    "################",
    "################" },
  { // { // bone in a pen
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..........#...#",
    "#sss.......#...#",
    "#sssD......#.B.#",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // bridge over a hole
    "################",
    "#..............#",
    "#ssss..........#",
    "#ssss..........#",
    "#ssss..........#",
    "########.......#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D............B#",
    "########...#####",
    "########...#####",
    "########...#####",
    "################",
    "################" },
  { // { // two holes
    "################",
    "#..............#",
    "#sss...........#",
    "#sss...........#",
    "#sss...........#",
    "######.........#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D............B#",
    "#####..##..#####",
    "#####..##..#####",
    "################",
    "################",
    "################",
    "################" },
  { // { // elevator in a shaft
    "################",
    "#..............#",
    "#ssssss........#",
    "#ssssss........#",
    "#ssssss......B.#",
    "#########...####",
    "#########...####",
    "#########...####",
    "#########...####",
    "#########D..####",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // bone at the bottom of a pit with sand
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D.............#",
    "######sss#######",
    "######sss#######",
    "######sBs#######",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // stairs
    "################",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#..........#####",
    "#..........#####",
    "#ssss......#####",
    "#ssss....#######",
    "#ssss.D.########",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // bury the earthworm and then uncover the bone
    "################",
    "#..............#",
    "#..............#",
    "#......ssss....#",
    "#......ssss....#",
    "#....########..#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D......M....B.#",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // pit with an earthworm
    "################",
    "#..............#",
    "#..............#",
    "#sss...........#",
    "#sss...........#",
    "#sss...........#",
    "#####..........#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D...........B.#",
    "#####.....######",
    "#####..M..######",
    "################",
    "################",
    "################" },
  { // { // two steps
    "################",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#..........#####",
    "#..........#####",
    "#..........#####",
    "#......#########",
    "#ssss..#########",
    "#ssss..#########",
    "#ssssD.#########",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // two bridges
    "################",
    "#..............#",
    "#ss.......ss...#",
    "#ss.......ss...#",
    "####......######",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D............B#",
    "###...###...####",
    "###...###...####",
    "################",
    "################",
    "################",
    "################" },
  { // { // buried bone
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.........sss#.#",
    "#........#sss#.#",
    "#D.......#sBs#.#",
    "################",
    "################",
    "################",
    "################" },
  { // { // up through a hole in the ceiling
    "################",
    "#..............#",
    "#sssss.........#",
    "#sssss.........#",
    "#sssss.......B.#",
    "#######...######",
    "#..............#",
    "#D.............#",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // earthworm, then a ramp
    "################",
    "#..............#",
    "#ssss..........#",
    "#ssss..........#",
    "#ssss..........#",
    "######.........#",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#..........#####",
    "#D....M....#####",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // earthworm on a ledge
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#ssss..........#",
    "#ssss..........#",
    "#ssss..........#",
    "#######........#",
    "#..............#",
    "#..........M.B.#",
    "#.......########",
    "#.......########",
    "#D......########",
    "################",
    "################",
    "################" },
  { // { // trough
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#B.............#",
    "#####......#ss.#",
    "#####......#ss.#",
    "#####.D....#ss.#",
    "################",
    "################",
    "################",
    "################" },
  { // { // pocket in the ceiling
    "################",
    "#.....#sss#....#",
    "#.....#sss#....#",
    "#.....#...#....#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#..........#####",
    "#..........#####",
    "#..........#####",
    "#D.........#####",
    "################",
    "################",
    "################",
    "################" },
  { // { // over a wall
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#......#.......#",
    "#......#.....B.#",
    "#ssss..#....####",
    "#ssss..#....####",
    "#ssss..#D...####",
    "################",
    "################",
    "################",
    "################" },
  { // { // sand behind a partition
    "################",
    "#..............#",
    "#....#.........#",
    "#sss.#.........#",
    "#sss.#.........#",
    "#sss.#.......B.#",
    "######.....#####",
    "#..........#####",
    "#..........#####",
    "#D.........#####",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // earthworm guards the bone on a ledge
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.........M..B.#",
    "#......#########",
    "#ssss..#########",
    "#ssss..#########",
    "#ssssD.#########",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // { // long way
    "################",
    "#..............#",
    "#.ssss.........#",
    "#.ssss.........#",
    "#######........#",
    "#..............#",
    "#..............#",
    "#.........######",
    "#..............#",
    "#..............#",
    "#D...........B.#",
    "####...##...####",
    "####...##...####",
    "####...##...####",
    "################",
    "################" },
  { // { // sand in a basket: the box has to be tilted properly
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#..#...#...#####",
    "#..#sss#...#####",
    "#..#sss#D..#####",
    "################",
    "################",
    "################",
    "################" },
  { // { // elevator from a pit
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.B........sss.#",
    "#####......sss.#",
    "#####..#########",
    "#####..........#",
    "#####..#.ss....#",
    "#####..#.ss....#",
    "#####D.#.ss....#",
    "################",
    "################",
    "################",
    "################" },
  { // pour over the rim
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.#ssss#.......#",
    "#.#ssss#.......#",
    "#.######.......#",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#...........####",
    "#...........####",
    "#D..........####",
    "################",
    "################",
    "################" },
  { // sand from the right goes left
    "################",
    "#..............#",
    "#.........ssss.#",
    "#.........ssss.#",
    "#.........######",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.B............#",
    "####...........#",
    "####...........#",
    "####........D..#",
    "################",
    "################",
    "################",
    "################" },
  { // the sand is in the way
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.........sssss#",
    "#..##.....sssss#",
    "#..##.....ssssB#",
    "#D.##.....######",
    "################",
    "################",
    "################",
    "################" },
  { // bridge, then a ramp
    "################",
    "#..............#",
    "#sss...........#",
    "#sss...........#",
    "#sss...........#",
    "#######........#",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#...........####",
    "#D..........####",
    "####...#########",
    "####...#########",
    "################",
    "################",
    "################" },
  { // earthworm in the hole, then over a wall
    "################",
    "#..............#",
    "#sss...........#",
    "#sss...........#",
    "#sss...........#",
    "######.........#",
    "#..............#",
    "#.........#....#",
    "#.........#..B.#",
    "#D........#..###",
    "####....########",
    "####.M..########",
    "################",
    "################",
    "################",
    "################" },
  { // uncover the bone and build a step
    "################",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#.......#sss#..#",
    "#.......#sss#..#",
    "#.......#sBs####",
    "#D......########",
    "################",
    "################",
    "################",
    "################" },
  { // the shaft has to be filled twice
    "################",
    "#..............#",
    "#ssss.....ssss.#",
    "#ssss.....ssssB#",
    "######...#######",
    "######...#######",
    "######...#######",
    "######...#######",
    "######.D.#######",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // two floors up
    "################",
    "#..............#",
    "#sss...........#",
    "#sss.........B.#",
    "#####.....######",
    "#.........######",
    "#.........######",
    "#.......########",
    "#.......########",
    "#sss....########",
    "#sssD...########",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // earthworm under the shelf
    "################",
    "#..............#",
    "#..............#",
    "#.....ssss.....#",
    "#.....ssss.....#",
    "#...########...#",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#...........####",
    "#D.....M....####",
    "################",
    "################",
    "################",
    "################",
    "################" },
  { // earthworm in a wide pit
    "################",
    "#..............#",
    "#..............#",
    "#.....ssss.....#",
    "#.....ssss.....#",
    "#....######....#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D...........B.#",
    "####........####",
    "####....M...####",
    "################",
    "################",
    "################" },
  { // earthworm on the bridge
    "################",
    "#..............#",
    "#..............#",
    "#..ssss........#",
    "#..ssss........#",
    "#..#####.......#",
    "#..............#",
    "#..............#",
    "#..............#",
    "#D.....M.....B.#",
    "######...#######",
    "######...#######",
    "######...#######",
    "################",
    "################",
    "################" },
  { // long journey
    "################",
    "#..............#",
    "#..............#",
    "#ss.........ss.#",
    "#ss.........ss.#",
    "#####.....######",
    "#..............#",
    "#..............#",
    "#............B.#",
    "#...........####",
    "#D....M.....####",
    "####...#########",
    "####...#########",
    "################",
    "################",
    "################" },
};
constexpr int N_LEVELS = sizeof LEVELS / sizeof LEVELS[0];

const int8_t DX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, DY[8] = {1, 1, 0, -1, -1, -1, 0, 1};

uint8_t g[N][N], mv[N][N], mp[N][N], fly[N][N];   // mv = the grain moved in this step (drawn as a flying dot), mp = in this pass, fly = in the previous step
int cx, fy, dir, walkPh, stun;                 // dog (cells): centre, row of the feet
int boneX, boneY;                              // bone: centre and bottom (px)
struct Mole { int x, y, dir, t, home, shake; bool alive; } mole;   // guards the section home +-10 cells; shake = sand on it, it shakes and stands
struct Pt { int16_t x, y, vx, vy; int8_t life; } pts[20];
uint32_t tick, ev, rng = 1;
bool win;
uint8_t* F;

uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
uint32_t hash2(int x, int y) { uint32_t h = (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u; h ^= h >> 13; h *= 0x5bd1e995u; return h ^ (h >> 15); }
int at(int x, int y) { return (unsigned)x < N && (unsigned)y < N ? g[y][x] : WALL; }

void spawnPts(int px, int py, int n) {
  for (auto& p : pts) {
    if (n <= 0) break;
    if (p.life > 0) continue;
    p = {(int16_t)(px * 16), (int16_t)(py * 16), (int16_t)((int)(rnd() % 49) - 24), (int16_t)(-(int)(rnd() % 40) - 8), (int8_t)(8 + rnd() % 8)};
    n--;
  }
}

// --- sand ---

// Grain movement (3 passes per 2 steps): free fall in the direction of gravity with p = 7/8 (the stream breaks into dots), slide diagonally with p = 1/2
// (a slope pours grain by grain, not at once), and when the box is tilted off the axis of the direction (lean), a grain also slides sideways
// with a probability proportional to the tilt - so the sand pours even at a small tilt, only more slowly.
constexpr int MOLE_BURY = 5;                   // so many grains on the earthworm (of 5x4 cells) bury it
constexpr int DEAD_G = 36;                     // |g| in the display plane below 0.14 g = the box lies flat, the sand stays (256 = 1 g)
constexpr float LEAN_MIN = 2.0f;               // deg: a smaller deviation from the direction axis moves nothing sideways
int gK = -1;                                   // main falling direction (0..7, -1 not yet)
bool gFlat;                                    // box lies flat: only grains that were already moving land (the last direction)
float gLean;                                   // deviation from the main direction, -22.5..22.5 deg (+ = towards direction k+1)

bool tryMove(int x, int y, int dx, int dy) {
  int tx = x + dx, ty = y + dy;
  if (at(tx, ty) != EMPTY) return false;
  if (dx && dy && at(tx, y) != EMPTY && at(x, ty) != EMPTY) return false;      // does not flow around the corner
  g[y][x] = EMPTY; g[ty][tx] = SAND; mv[ty][tx] = 1; mp[ty][tx] = 1;
  return true;
}

void setGravity(int gx, int gy) {
  gFlat = gx * gx + gy * gy < DEAD_G * DEAD_G;
  if (gFlat) return;
  float ang = atan2f((float)gx, (float)gy) * 57.29578f;       // 0 = down, 90 = right
  if (ang < 0) ang += 360;
  gK = ((int)lroundf(ang / 45)) & 7;
  gLean = ang - gK * 45;
  if (gLean > 180) gLean -= 360;
}

void sandStep() {
  memset(mp, 0, sizeof mp);
  int k = gK;
  if (k < 0) return;
  int dx = DX[k], dy = DY[k], a = (k + 1) & 7, b = (k + 7) & 7;
  float al = fabsf(gLean);
  uint32_t pSide = al < LEAN_MIN ? 0 : (uint32_t)(al / 22.5f * 110);           // out of 256
  uint32_t pFirstA = (uint32_t)(128 + gLean / 22.5f * 120);                    // a diagonal slide rather to the side of the tilt
  int sideK = gLean > 0 ? (k + 2) & 7 : (k + 6) & 7;
  for (int yi = 0; yi < N; yi++) {             // from the side the sand falls to
    int y = dy > 0 ? N - 1 - yi : yi;
    bool rev = dx > 0 || (dx == 0 && ((tick + y) & 1));
    for (int xi = 0; xi < N; xi++) {
      int x = rev ? N - 1 - xi : xi;
      if (g[y][x] != SAND || mp[y][x] || (gFlat && !fly[y][x] && !mv[y][x])) continue;
      uint32_t r = rnd();
      if (at(x + dx, y + dy) == EMPTY) { if ((r & 7) != 0) tryMove(x, y, dx, dy); continue; }
      if (r & 0x100) {
        int first = ((r >> 9) & 255) < pFirstA ? a : b, second = first == a ? b : a;
        if (tryMove(x, y, DX[first], DY[first]) || tryMove(x, y, DX[second], DY[second])) continue;
      }
      if (pSide && ((r >> 17) & 255) < pSide) tryMove(x, y, DX[sideK], DY[sideK]);
    }
  }
}

// --- dog and earthworm ---

bool boxFree(int x, int y, int hw, int h) {
  for (int j = y - h + 1; j <= y; j++) for (int i = x - hw; i <= x + hw; i++) if (at(i, j) == WALL) return false;
  return true;
}
bool sunk(int x, int y) { for (int i = x - 1; i <= x + 1; i++) if (at(i, y) == SAND) return true; return false; }
bool supported(int x, int y, int hw) {
  for (int i = x - hw; i <= x + hw; i++) if (at(i, y + 1) == WALL) return true;
  for (int i = x - 1; i <= x + 1; i++) if (at(i, y + 1) == SAND) return true;
  return false;
}
bool walk(int& x, int& y, int d, int hw, int h) {
  for (int s = 0; s <= STEP_UP; s++)
    if (boxFree(x + d, y - s, hw, h) && !sunk(x + d, y - s)) { x += d; y -= s; return true; }
  return false;
}
void settle(int& x, int& y, int hw, int h) {    // sand under the feet lifts him, without support he falls
  if (sunk(x, y)) { if (boxFree(x, y - 1, hw, h)) y--; return; }
  for (int k = 0; k < 2; k++) if (!supported(x, y, hw) && boxFree(x, y + 1, hw, h)) y++;
}

void dogStep(bool L, bool R) {
  if (stun > 0) stun--;
  else if (L != R) {
    dir = L ? -1 : 1;
    if (walk(cx, fy, dir, DOG_HW, DOG_H)) { walkPh++; if (walkPh % 6 == 0) ev |= EV_STEP; }
  }
  settle(cx, fy, DOG_HW, DOG_H);
}

void moleStep() {
  if (!mole.alive) return;
  int n = 0;
  for (int j = mole.y - 3; j <= mole.y; j++) for (int i = mole.x - 2; i <= mole.x + 2; i++) n += at(i, j) == SAND;
  if (n >= MOLE_BURY) { mole.alive = false; ev |= EV_MOLE; spawnPts(mole.x * 2, mole.y * 2 - 4, 10); return; }
  bool hit = false;                            // sand falls on the earthworm: it stops and shakes (moving grains on it or just above it)
  for (int j = mole.y - 6; j <= mole.y && !hit; j++) for (int i = mole.x - 2; i <= mole.x + 2; i++) if (at(i, j) == SAND && mv[j][i]) { hit = true; break; }
  if (hit) { if (!mole.shake) ev |= EV_SAND; mole.shake = 12; }
  if (mole.shake > 0) mole.shake--;
  else if (++mole.t % 4 == 0) {
    int nx = mole.x + mole.dir;
    bool floor = at(nx, mole.y + 1) != EMPTY;
    if (!floor || abs(nx - mole.home) > 10 || !walk(mole.x, mole.y, mole.dir, 2, 4)) mole.dir = -mole.dir;
  }
  for (int k = 0; k < 2; k++)                  // the earthworm does not climb out of sand (unlike the dog), it only falls when there is nothing under it
    if (!supported(mole.x, mole.y, 2) && boxFree(mole.x, mole.y + 1, 2, 4)) mole.y++;
  if (abs(mole.x - cx) <= 4 && abs(mole.y - fy) <= 5 && stun == 0) {     // the earthworm pushes the dog away
    ev |= EV_BUMP; stun = 18;
    int d = cx < mole.x ? -1 : 1;
    for (int k = 0; k < 6; k++) walk(cx, fy, d, DOG_HW, DOG_H);
    mole.dir = d;                              // follows the dog, cannot be bypassed
  }
}

// --- drawing ---

void px(int x, int y, int c) {
  if ((unsigned)x >= 128 || (unsigned)y >= 128) return;
  uint8_t& b = F[(y >> 3) * 128 + x];
  if (c) b |= 1 << (y & 7); else b &= ~(1 << (y & 7));
}
void box(int x, int y, int w, int h, int c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c); }
void pic(const char* const* rows, int n, int x, int y, bool flip = false, bool halo = true) {
  int w = (int)strlen(rows[0]);
  if (halo) for (int j = 0; j < n; j++) for (int i = 0; i < w; i++) if (rows[j][i] == '#') box(x + (flip ? w - 1 - i : i) - 1, y + j - 1, 3, 3, 0);
  for (int j = 0; j < n; j++) for (int i = 0; i < w; i++) {
    char ch = rows[j][i];
    if (ch == '#') px(x + (flip ? w - 1 - i : i), y + j, 1); else if (ch == 'o') px(x + (flip ? w - 1 - i : i), y + j, 0);
  }
}
void sprite(const unsigned char* bits, int w, int h, int frame, int x, int y, bool flip) {
  const int rb = (w + 7) / 8;
  const unsigned char* f = bits + frame * rb * h;
  for (int pass = 0; pass < 2; pass++)
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
      if (!(f[j * rb + (i >> 3)] & (1 << (i & 7)))) continue;
      int sx = x + (flip ? w - 1 - i : i);
      if (pass == 0) box(sx - 1, y + j - 1, 3, 3, 0); else px(sx, y + j, 1);
    }
}
const char* const P_BIG[] = {
  ".##.........##.", "####.......####", "####.......####", "###############", "###############", "####.......####", "####.......####", ".##.........##." };
const char* const P_STAR[] = { ".#.", "###", ".#." };

}  // namespace

int levels() { return N_LEVELS; }

void init(int level) {
  const char* const* L = LEVELS[((level % N_LEVELS) + N_LEVELS) % N_LEVELS];
  memset(g, 0, sizeof g); memset(mv, 0, sizeof mv); memset(mp, 0, sizeof mp); memset(fly, 0, sizeof fly); gK = -1; gFlat = true; memset(pts, 0, sizeof pts);
  mole.alive = false; win = false; tick = 0; stun = 0; walkPh = 0; dir = 1;
  cx = 6; fy = 20; boneX = 100; boneY = 100;
  for (int ty = 0; ty < 16; ty++) for (int tx = 0; tx < 16; tx++) {
    char ch = L[ty][tx];
    uint8_t v = ch == '#' ? WALL : ch == 's' ? SAND : EMPTY;
    for (int j = 0; j < T; j++) for (int i = 0; i < T; i++) g[ty * T + j][tx * T + i] = v;
    if (ch == 'D') { cx = tx * T + 2; fy = ty * T + 3; }
    if (ch == 'B') { boneX = tx * 8 + 4; boneY = ty * 8 + 7; }
    if (ch == 'M') mole = {tx * T + 2, ty * T + 3, -1, 0, tx * T + 2, 0, true};
  }
}

uint32_t step(bool L, bool R, int gx, int gy) {
  ev = 0; tick++;
  for (auto& p : pts) { if (p.life <= 0) continue; p.vy += 6; p.x += p.vx; p.y += p.vy; p.life--; }
  if (win) return 0;
  setGravity(gx, gy);
  memcpy(fly, mv, sizeof mv);
  memset(mv, 0, sizeof mv);
  sandStep();
  if (tick & 1) sandStep();
  dogStep(L, R);
  moleStep();
  if (abs(cx * 2 + 1 - boneX) < 9 && abs(fy * 2 + 1 - boneY) < 10) { win = true; ev |= EV_WIN; }
  return ev;
}

void draw(uint8_t* fb) {
  F = fb;
  memset(fb, 0, 2048);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    uint8_t c = g[y][x];
    int sx = x * 2, sy = y * 2;
    if (c == WALL) {                           // wall: outline + sparse dots
      bool edge = at(x - 1, y) != WALL || at(x + 1, y) != WALL || at(x, y - 1) != WALL || at(x, y + 1) != WALL;
      if (edge) box(sx, sy, 2, 2, 1);
      else if (hash2(x, y) % 9 == 0) px(sx + (hash2(y, x) & 1), sy + ((hash2(y, x) >> 1) & 1), 1);
    } else if (c == SAND) {                    // grains: random texture, the surface from above solid, a flying grain = 1 dot
      if (mv[y][x]) { uint32_t h = hash2(x + tick * 7, y); px(sx + (h & 1), sy + ((h >> 1) & 1), 1); continue; }
      uint32_t h = hash2(x, y);
      if (at(x, y - 1) == EMPTY) { px(sx, sy, 1); px(sx + 1, sy, 1); if (h & 4) px(sx + ((h >> 3) & 1), sy + 1, 1); continue; }
      px(sx + (h & 1), sy + ((h >> 1) & 1), 1);
      if ((h >> 4) % 3 == 0) px(sx + ((h >> 6) & 1), sy + ((h >> 7) & 1), 1);
    }
  }
  pic(P_BIG, 8, boneX - 7, boneY - 8);
  if (mole.alive) {
    int mx = mole.x * 2 + 1, mf = mole.y * 2 + 1;                 // centre and bottom; the earthworm looks left, mirrored to the right
    if (mole.shake) sprite(WORMSHAKE_bits, WORMSHAKE_W, WORMSHAKE_H, (tick / 3) % WORMSHAKE_FRAMES,
                           mx - WORMSHAKE_W / 2, mf - WORMSHAKE_H + 1, mole.dir > 0);
    else sprite(WORMWALK_bits, WORMWALK_W, WORMWALK_H, (tick / 4) % WORMWALK_FRAMES, mx - WORMWALK_W / 2, mf - WORMWALK_H + 1, mole.dir > 0);
  }
  for (auto& p : pts) if (p.life > 0) px(p.x >> 4, p.y >> 4, 1);
  int fr;
  fr = walkPh ? 1 + (walkPh / 2) % (DOGSMALLWALK_FRAMES - 1) : 0;   // frame 0 = standing, 1..8 walking
  int feet = fy * 2 + 1, cpx = cx * 2 + 1;
  if (!(stun && (tick & 2))) sprite(DOGSMALLWALK_bits, DOGSMALLWALK_W, DOGSMALLWALK_H, fr, cpx - DOGSMALLWALK_W / 2 + (dir > 0 ? 2 : -2), feet - DOGSMALLWALK_H + 1, dir > 0);
  if (stun) for (int k = 0; k < 3; k++) {
    static const int8_t ox[8] = {-9, -6, 0, 6, 9, 6, 0, -6}, oy[8] = {0, -2, -3, -2, 0, 2, 3, 2};
    int a = (tick / 2 + k * 3) & 7;
    pic(P_STAR, 3, cpx + ox[a] - 1, feet - DOGSMALLWALK_H - 3 + oy[a], false, false);
  }
  if (win && (tick & 4)) { box(0, 0, 128, 1, 1); box(0, 127, 128, 1, 1); box(0, 0, 1, 128, 1); box(127, 0, 1, 128, 1); }
}

bool won() { return win; }

// --- for the host level solver ---
struct Snap { uint8_t g[N][N]; int cx, fy, dir, walkPh, stun; Mole mole; uint32_t tick, rng; bool win; };
int snapSize() { return sizeof(Snap); }
void save(void* p) { Snap& s = *(Snap*)p; memcpy(s.g, g, sizeof g); s.cx = cx; s.fy = fy; s.dir = dir; s.walkPh = walkPh; s.stun = stun; s.mole = mole; s.tick = tick; s.rng = rng; s.win = win; }
void load(const void* p) { const Snap& s = *(const Snap*)p; memcpy(g, s.g, sizeof g); cx = s.cx; fy = s.fy; dir = s.dir; walkPh = s.walkPh; stun = s.stun; mole = s.mole; tick = s.tick; rng = s.rng; win = s.win; }
uint32_t stateKey() {                          // rough state fingerprint: dog, earthworm, sand layout by tiles
  uint32_t h = cx / 2 * 31 + fy / 2 * 977 + (mole.alive ? 7919 : 0);
  for (int ty = 0; ty < 16; ty++) for (int tx = 0; tx < 16; tx++) {
    int n = 0;
    for (int j = 0; j < T; j++) for (int i = 0; i < T; i++) n += g[ty * T + j][tx * T + i] == SAND;
    h = h * 16777619u ^ (uint32_t)(n / 6);
  }
  return h;
}
int dogX() { return cx; }
int dogY() { return fy; }

}  // namespace sandcore
