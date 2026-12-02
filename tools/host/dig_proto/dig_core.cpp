// Prototype of "Dig" (Kopani) variant 1 (see dig_core.h). Rules:
// - the dog moves over blocks, gravity (it cannot go up), 1 press = dig out the neighbouring block of earth and climb into it
// - a (round) rock without support wobbles for 0.5 s and then falls; a falling rock stuns the dog and takes his bone (the rock breaks up)
// - a rock lying directly on the dog does not fall (the dog holds it); it can be pushed sideways when there is room behind it, otherwise it slowly breaks
// - hard rock (bricks) cannot be dug, it is only in bars with a gap
// - the mole walks in its corridor, on touch it steals a bone and disappears; a falling rock buries it (+1 bone)
// - loose sand: 2x2 px particles (cellular automaton, falls down and diagonally). Pockets of sand pour into the corridors once undermined,
//   bury the mole (+1 bone), support rocks and the dog (a block filled at least SUPPORT/64), the dog wades through sand quickly.
//   Dug earth and a broken rock leave a little loose rubble behind.
#include "dig_core.h"
#include "sprites/dog/dug_walk.h"
#include "sprites/dog/dug_dig.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace digcore {
namespace {

constexpr int MOVE_T = 4, DIG_T = 5, SMASH_T = 24, PUSH_T = 6, FALL_T = 3;   // lengths of actions in steps
constexpr int WOBBLE_T = 15, MOLE_T = 11, STUN_T = 25, INV_T = 70;
constexpr int N_BARS = 4;
constexpr int BAR_ROW[N_BARS] = {9, 16, 23, 30};
constexpr int MAX_ITEMS = 12, MAX_MOLES = 3, MAX_PTS = 28;
constexpr int SW = GW * 8, SH = GH * 8;       // sand grid (cell 2x2 px, 8x8 cells per block)
constexpr int SUPPORT = 40, WADE = 24, SAND_T = 3, SPOIL = 6;   // block fill (of 64): holds / must be waded through

enum Cell : uint8_t { C_EMPTY, C_DIRT, C_HARD, C_STONE, C_FALL };
enum Act : uint8_t { A_IDLE, A_MOVE, A_DIG, A_FALL };

struct Item { int8_t x, y, t; bool alive; };
struct Mole { int8_t x, y, fx, fy, dir, t, tot; bool alive; };
struct Pt { int16_t x, y, vx, vy; int8_t life; };     // Q4 px
struct Fx { int16_t x, y; int8_t life, kind; };       // flying bone (0) / spark (1)

uint8_t cell[GH][GW], aux[GH][GW];
uint8_t sand[SH][SW];
Item item[MAX_ITEMS]; int nItems;
Mole mole[MAX_MOLES];
Pt pts[MAX_PTS];
Fx fx[4];
int dx, dy, fromX, fromY, dir;
Act act; int actT, actTot, digX, digY;
int stun, inv, nBones, goalX, shake;
int pushX, pushY, pushDir, pushT;
int camQ;                                      // camera (px * 16)
uint32_t tick, rng, ev;
bool win;
uint8_t* F;

uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
int rnd(int n) { return (int)(rnd() % (uint32_t)n); }
uint32_t hash2(int x, int y) { uint32_t h = (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u; h ^= h >> 13; h *= 0x5bd1e995u; return h ^ (h >> 15); }
int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
bool inGrid(int x, int y) { return x >= 0 && x < GW && y >= 0 && y < GH; }
int cellAt(int x, int y) { return inGrid(x, y) ? cell[y][x] : C_HARD; }

// --- sand ---

int fill(int bx, int by) {                     // number of grains in the block (0..64)
  if (!inGrid(bx, by)) return 0;
  int n = 0;
  for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) n += sand[by * 8 + j][bx * 8 + i];
  return n;
}
void spawnPts(int px, int py, int n);
void clearSand(int bx, int by) {
  int n = 0;
  for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) { n += sand[by * 8 + j][bx * 8 + i]; sand[by * 8 + j][bx * 8 + i] = 0; }
  if (n) spawnPts(bx * B + 8, by * B + 8, n > 24 ? 6 : 2);
}
void fillSand(int bx, int by) { for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) sand[by * 8 + j][bx * 8 + i] = 1; }
void addSpoil(int bx, int by, int n) {         // rubble at the bottom of the block
  for (int k = 0; k < n * 3 && n > 0; k++) {
    int x = bx * 8 + rnd(8), y = by * 8 + 7 - (k > n ? 1 : 0);
    if (!sand[y][x]) { sand[y][x] = 1; n--; }
  }
}
bool sandFree(int x, int y) { return x >= 0 && x < SW && y < SH && !sand[y][x] && cell[y >> 3][x >> 3] == C_EMPTY; }
void sandStep() {
  for (int y = SH - 2; y >= 0; y--) {
    bool rev = (tick + y) & 1;
    for (int k = 0; k < SW; k++) {
      int x = rev ? SW - 1 - k : k;
      if (!sand[y][x]) continue;
      if (cell[y >> 3][x >> 3] != C_EMPTY) { sand[y][x] = 0; continue; }
      int nx = x;
      if (!sandFree(x, y + 1)) {
        int d = (hash2(x, y + tick) & 1) ? 1 : -1;
        if (sandFree(x + d, y + 1) && sandFree(x + d, y)) nx = x + d;
        else if (sandFree(x - d, y + 1) && sandFree(x - d, y)) nx = x - d;
        else continue;
      }
      sand[y][x] = 0; sand[y + 1][nx] = 1;
    }
  }
}

// --- generator ---

int secTop(int s) { return s == 0 ? 2 : BAR_ROW[s - 1] + 1; }
int secBot(int s) { return s == N_BARS ? GH - 3 : BAR_ROW[s] - 1; }

bool itemAt(int x, int y) { for (int i = 0; i < nItems; i++) if (item[i].alive && item[i].x == x && item[i].y == y) return true; return false; }
void addItem(int x, int y) { if (nItems < MAX_ITEMS && !itemAt(x, y)) item[nItems++] = {(int8_t)x, (int8_t)y, 0, true}; }

void generate() {
  memset(aux, 0, sizeof aux);
  memset(sand, 0, sizeof sand);
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) cell[y][x] = y < 2 ? C_EMPTY : y == GH - 1 ? C_HARD : C_DIRT;
  int side = rnd(2);
  for (int i = 0; i < N_BARS; i++) {           // bars of rock with a gap alternately left / right
    int g = (i + side) & 1 ? 5 + rnd(2) : rnd(2);
    for (int x = 0; x < GW; x++) if (x < g || x > g + 1) cell[BAR_ROW[i]][x] = C_HARD;
  }
  goalX = 1 + rnd(GW - 2);
  for (int x = goalX - 1; x <= goalX + 1; x++) cell[GH - 2][x] = C_EMPTY;
  nItems = 0;
  for (auto& m : mole) m.alive = false;
  for (int s = 1; s <= 3; s++) {               // corridors with a mole
    int row = secTop(s) + 2 + rnd(2), x0 = rnd(4);
    for (int x = x0; x < x0 + 5; x++) cell[row][x] = C_EMPTY;
    Mole& m = mole[s - 1];
    m = {(int8_t)(x0 + 2), (int8_t)row, 0, 0, (int8_t)(rnd(2) ? 1 : -1), (int8_t)(MOLE_T + rnd(8)), MOLE_T, true};
    m.fx = m.x; m.fy = m.y;
    addItem(rnd(2) ? x0 : x0 + 4, row);        // bone at the end of the corridor
    int sx = x0 + 1 + rnd(3);                  // rock above the corridor (can be dropped onto the mole)
    if (s != 2 && cell[row - 2][sx] == C_DIRT) cell[row - 2][sx] = C_STONE;
    if (s != 1) {                              // pocket of sand above the corridor (a ceiling of one block of earth)
      int px0 = x0 + rnd(3), pw = 2 + rnd(2);
      for (int x = px0; x < px0 + pw && x < GW; x++) if (cell[row - 2][x] == C_DIRT) { cell[row - 2][x] = C_EMPTY; fillSand(x, row - 2); }
      addItem(px0, row - 2);
    }
  }
  for (int s = 0; s <= N_BARS; s += 2) {       // more pockets of sand outside the corridors
    int w = 2 + rnd(2), x0 = rnd(GW - w + 1), y = secTop(s) + 2 + rnd(2);
    for (int yy = y; yy < y + 2; yy++) for (int x = x0; x < x0 + w; x++)
      if (cell[yy][x] == C_DIRT && cell[yy + 1][x] != C_EMPTY && !itemAt(x, yy)) { cell[yy][x] = C_EMPTY; fillSand(x, yy); }
  }
  static const int N_ST[N_BARS + 1] = {1, 2, 2, 3, 3};
  static const int N_BN[N_BARS + 1] = {2, 1, 1, 1, 2};
  for (int s = 0; s <= N_BARS; s++) {
    int top = secTop(s) + (s == 0 ? 2 : 0), bot = secBot(s);
    int stx[4], sty[4], ns = 0;
    for (int k = 0, tries = 0; k < N_ST[s] && tries < 60; tries++) {
      int x = rnd(GW), y = top + rnd(bot - top + 1);
      if (cell[y][x] != C_DIRT || (cell[y + 1][x] == C_EMPTY && fill(x, y + 1) < 64) || cellAt(x - 1, y) == C_STONE || cellAt(x + 1, y) == C_STONE) continue;
      if (itemAt(x, y)) continue;
      cell[y][x] = C_STONE; stx[ns] = x; sty[ns] = y; ns++; k++;
    }
    for (int k = 0, tries = 0; k < N_BN[s] && tries < 60; tries++) {
      int x, y;
      if (k == 0 && ns && s > 0) { x = stx[0]; y = sty[0] + 2; }       // a bone under a rock = a lure
      else { x = rnd(GW); y = secTop(s) + (s == 0 ? 1 : 0) + rnd(secBot(s) - secTop(s) + 1 - (s == 0 ? 1 : 0)); }
      if (!inGrid(x, y) || cell[y][x] != C_DIRT || itemAt(x, y)) { if (k == 0) k = 0, ns = 0; continue; }
      addItem(x, y); k++;
    }
  }
}

// --- effects ---

void spawnPts(int px, int py, int n) {
  for (auto& p : pts) {
    if (n <= 0) break;
    if (p.life > 0) continue;
    p = {(int16_t)((px + rnd(9) - 4) * 16), (int16_t)((py + rnd(9) - 4) * 16), (int16_t)(rnd(49) - 24), (int16_t)(-rnd(40) - 8), (int8_t)(8 + rnd(8))};
    n--;
  }
}
void spawnFx(int px, int py, int kind) {
  for (auto& f : fx) if (f.life <= 0) { f = {(int16_t)px, (int16_t)py, (int8_t)(kind ? 12 : 24), (int8_t)kind}; return; }
}

// --- simulation ---

Mole* moleAt(int x, int y) { for (auto& m : mole) if (m.alive && m.x == x && m.y == y) return &m; return nullptr; }

void loseBone() {
  if (nBones > 0) { nBones--; spawnFx(dx * B + 8, dy * B, 0); }
}

void hitDog() {
  ev |= EV_HIT;
  stun = STUN_T; inv = INV_T; shake = 6;
  loseBone();
}

void stoneEnters(int x, int y) {               // a rock fell into the cell: buries the mole
  if (Mole* m = moleAt(x, y)) {
    m->alive = false; nBones++; ev |= EV_SQUASH;
    spawnPts(x * B + 8, y * B + 8, 8); spawnFx(x * B + 8, y * B + 2, 1);
  }
}

void stonesStep() {
  for (int y = GH - 2; y >= 0; y--)
    for (int x = 0; x < GW; x++) {
      uint8_t c = cell[y][x];
      if (c != C_STONE && c != C_FALL) continue;
      bool dogBelow = dx == x && dy == y + 1;
      bool freeBelow = cell[y + 1][x] == C_EMPTY && fill(x, y + 1) < SUPPORT;
      if (c == C_STONE) {
        if (!freeBelow || dogBelow) { aux[y][x] = 0; continue; }       // the dog supports the rock
        if (aux[y][x] == 0) { aux[y][x] = WOBBLE_T; ev |= EV_WOBBLE; continue; }
        if (--aux[y][x] > 0) continue;
      } else {
        if (aux[y][x] > 0 && --aux[y][x] > 0) continue;
        if (freeBelow && dogBelow) {             // a falling rock hit the dog and broke up
          cell[y][x] = C_EMPTY; spawnPts(x * B + 8, y * B + 12, 10);
          hitDog(); continue;
        }
        if (!freeBelow) { cell[y][x] = C_STONE; aux[y][x] = 0; ev |= EV_THUD; shake = 3; spawnPts(x * B + 8, y * B + 15, 3); continue; }
      }
      cell[y][x] = C_EMPTY; clearSand(x, y + 1); cell[y + 1][x] = C_FALL; aux[y + 1][x] = FALL_T;
      stoneEnters(x, y + 1);
    }
}

void startDig(int x, int y, int need) { act = A_DIG; digX = x; digY = y; actT = actTot = need; }
void startMove(int nx, int t) { act = A_MOVE; fromX = dx; fromY = dy; dx = nx; actT = actTot = t; }

void dogStep(bool L, bool D, bool R) {
  if (stun > 0) stun--;
  if (inv > 0) inv--;
  if (act != A_IDLE) {
    if (act == A_DIG && actT % 8 == 0 && cell[digY][digX] == C_STONE) { ev |= EV_BONK; spawnPts(digX * B + 8, digY * B + 8, 2); }
    if (act == A_DIG && cell[digY][digX] == C_DIRT && (actT & 1)) spawnPts((digX * B + dx * B) / 2 + 8, (digY * B + dy * B) / 2 + 8, 1);
    if (--actT > 0) return;
    if (act == A_DIG) {
      uint8_t c = cell[digY][digX];
      act = A_IDLE;
      if (c == C_DIRT || (c == C_STONE && actTot == SMASH_T)) {
        cell[digY][digX] = C_EMPTY; aux[digY][digX] = 0; ev |= EV_DIG;
        spawnPts(digX * B + 8, digY * B + 8, c == C_STONE ? 10 : 5);
        addSpoil(digX, digY, c == C_STONE ? 20 : SPOIL);
        if (digY == dy) { startMove(digX, MOVE_T); return; }
      } else if (c == C_EMPTY) {                 // sand being waded through
        clearSand(digX, digY); ev |= EV_DIG;
        if (digY == dy) { startMove(digX, MOVE_T); return; }
      }
    } else act = A_IDLE;
  }
  if (cell[dy + 1][dx] == C_EMPTY && fill(dx, dy + 1) < SUPPORT) {           // gravity (a full block of sand holds)
    act = A_FALL; fromX = dx; fromY = dy; dy++; actT = actTot = FALL_T; return;
  }
  if (stun > 0) return;
  if (L || R) {
    dir = L ? -1 : 1;
    int nx = dx + dir, c = cellAt(nx, dy);
    if (c == C_EMPTY) { if (fill(nx, dy) >= WADE) startDig(nx, dy, SAND_T); else startMove(nx, MOVE_T); }
    else if (c == C_DIRT) startDig(nx, dy, DIG_T);
    else if (c == C_STONE) {
      if (cellAt(nx + dir, dy) == C_EMPTY && fill(nx + dir, dy) < WADE && !moleAt(nx + dir, dy)) {  // push the rock
        clearSand(nx + dir, dy);
        cell[dy][nx + dir] = C_STONE; aux[dy][nx + dir] = 0; cell[dy][nx] = C_EMPTY; aux[dy][nx] = 0;
        pushX = nx + dir; pushY = dy; pushDir = dir; pushT = PUSH_T; ev |= EV_PUSH;
        startMove(nx, PUSH_T);
      } else startDig(nx, dy, SMASH_T);
    } else if (c == C_HARD && tick % 12 == 0) ev |= EV_BONK;
  } else if (D) {
    int c = cell[dy + 1][dx];
    if (c == C_DIRT) startDig(dx, dy + 1, DIG_T);
    else if (c == C_EMPTY) startDig(dx, dy + 1, SAND_T);
    else if (c == C_STONE) startDig(dx, dy + 1, SMASH_T);
    else if (c == C_HARD && tick % 12 == 0) ev |= EV_BONK;
  }
}

void molesStep() {
  for (auto& m : mole) {
    if (!m.alive) continue;
    if (fill(m.x, m.y) >= WADE) {              // buried by sand
      m.alive = false; nBones++; ev |= EV_SQUASH; spawnFx(m.x * B + 8, m.y * B + 2, 1); continue;
    }
    if (m.t > 0 && --m.t > 0) continue;
    m.fx = m.x; m.fy = m.y;
    if (cell[m.y + 1][m.x] == C_EMPTY && fill(m.x, m.y + 1) < SUPPORT) { m.y++; m.t = m.tot = FALL_T; continue; }
    int nx = m.x + m.dir;
    if (cellAt(nx, m.y) == C_EMPTY && fill(nx, m.y) < 12 && (cellAt(nx, m.y + 1) != C_EMPTY || fill(nx, m.y + 1) >= SUPPORT)) { m.x = nx; m.t = m.tot = MOLE_T; }
    else { m.dir = -m.dir; m.t = m.tot = MOLE_T / 2; }
  }
  for (auto& m : mole) {
    if (!m.alive || m.x != dx || m.y != dy || inv > 0) continue;
    if (nBones > 0) {                          // the mole steals a bone and disappears
      ev |= EV_STEAL; loseBone(); m.alive = false; spawnPts(m.x * B + 8, m.y * B + 10, 8);
      stun = STUN_T / 2; inv = INV_T;
    } else { ev |= EV_BONK; stun = STUN_T / 2; inv = INV_T; m.dir = -m.dir; }
  }
}

void itemsStep() {
  for (int i = 0; i < nItems; i++) {
    Item& it = item[i];
    if (!it.alive) continue;
    if (it.t > 0) it.t--;
    else if (cell[it.y + 1][it.x] == C_EMPTY && cell[it.y][it.x] == C_EMPTY && fill(it.x, it.y + 1) < SUPPORT && fill(it.x, it.y) < SUPPORT) { it.y++; it.t = FALL_T; }
    if (it.x == dx && it.y == dy) {
      it.alive = false; nBones++; ev |= EV_BONE; spawnFx(dx * B + 8, dy * B + 2, 1);
    }
  }
}

int dogPxX() { return dx * B + (act == A_MOVE ? (fromX - dx) * B * actT / actTot : 0); }
int dogPxY() { return dy * B - (act == A_FALL ? B * actT / actTot : 0); }

// --- drawing (page-wise buffer: a byte = 8 px one under another) ---

void px(int x, int y, int c) {
  if ((unsigned)x >= 128 || (unsigned)y >= 128) return;
  uint8_t& b = F[(y >> 3) * 128 + x];
  if (c) b |= 1 << (y & 7); else b &= ~(1 << (y & 7));
}
void box(int x, int y, int w, int h, int c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c); }
void hline(int x, int y, int w, int c = 1) { box(x, y, w, 1, c); }
void vline(int x, int y, int h, int c = 1) { box(x, y, 1, h, c); }
void disc(int cx, int cy, int r, int c) {
  for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r + r / 2) px(cx + i, cy + j, c);
}
void pic(const char* const* rows, int n, int x, int y, bool flip = false, bool halo = true) {
  int w = (int)strlen(rows[0]);
  if (halo) for (int j = 0; j < n; j++) for (int i = 0; i < w; i++) if (rows[j][i] == '#') box(x + (flip ? w - 1 - i : i) - 1, y + j - 1, 3, 3, 0);
  for (int j = 0; j < n; j++) for (int i = 0; i < w; i++) {
    char ch = rows[j][i];
    if (ch == '#') px(x + (flip ? w - 1 - i : i), y + j, 1);
    else if (ch == 'o') px(x + (flip ? w - 1 - i : i), y + j, 0);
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

const char* const P_BONE[] = { ".#.......#.", "###.....###", "###########", "###.....###", ".#.......#." };
const char* const P_BIG[] = {
  ".##.........##.", "####.......####", "####.......####", "###############", "###############", "####.......####", "####.......####", ".##.........##." };
const char* const P_MOLE[] = {
  "....######...",
  "..#########..",
  ".##o########.",
  "o###########.",
  "#############",
  ".############",
  ".##..##..##.." };
const char* const P_STAR[] = { ".#.", "###", ".#." };
const char* const P_SPARK[] = { "..#..", "..#..", "##.##", "..#..", "..#.." };

void drawStone(int x, int y, int crack) {
  box(x, y, B, B, 0);
  disc(x + 8, y + 8, 7, 1);
  px(x + 5, y + 5, 0); px(x + 6, y + 4, 0); px(x + 4, y + 6, 0);       // highlight
  px(x + 10, y + 11, 0); px(x + 11, y + 10, 0);
  if (crack > 0) { for (int i = 0; i < 4 + crack * 3 && i < 13; i++) px(x + 8 + ((i & 1) ? 1 : 0) - (i > 6 ? 1 : 0), y + 2 + i, 0); }
  if (crack > 1) { for (int i = 0; i < 6; i++) px(x + 3 + i, y + 9 - ((i & 1) ? 1 : 0), 0); }
}

void drawCells(int cam) {
  int y0 = cam / B, y1 = (cam + 127) / B;
  for (int cy = y0; cy <= y1 && cy < GH; cy++)
    for (int cx = 0; cx < GW; cx++) {
      uint8_t c = cell[cy][cx];
      int x = cx * B, y = cy * B - cam;
      if (c == C_DIRT) {
        uint32_t h = hash2(cx, cy), h2 = hash2(cy + 77, cx);
        for (int k = 0; k < 4; k++) { px(x + (h & 15), y + ((h >> 4) & 15), 1); h >>= 8; }
        for (int k = 0; k < 3; k++) { px(x + (h2 & 15), y + ((h2 >> 4) & 15), 1); h2 >>= 8; }
        auto open = [](int ax, int ay) { int t = cellAt(ax, ay); return t == C_EMPTY || t == C_FALL; };
        if (open(cx, cy - 1)) hline(x, y, B);
        if (open(cx, cy + 1)) hline(x, y + B - 1, B);
        if (open(cx - 1, cy)) vline(x, y, B);
        if (open(cx + 1, cy)) vline(x + B - 1, y, B);
      } else if (c == C_HARD) {                // bricks
        box(x, y, B, B, 1);
        for (int j = 3; j < B; j += 4) hline(x, y + j, B, 0);
        for (int j = 0; j < 4; j++) vline(x + ((j & 1) ? 3 : 11) + ((cx & 1) ? 2 : 0), y + j * 4, 3, 0);
      }
    }
  if (act == A_DIG && cell[digY][digX] == C_DIRT) {      // the block being dug away vanishes from the dog
    int k = (actTot - actT) * B / actTot, x = digX * B, y = digY * B - cam;
    if (digY > dy) box(x + 1, y, B - 2, k, 0);
    else if (digX < dx) box(x + B - k, y + 1, k, B - 2, 0);
    else box(x, y + 1, k, B - 2, 0);
  }
}

void drawSand(int cam) {
  int y0 = cam / 2, y1 = (cam + 127) / 2;
  for (int y = y0; y <= y1 && y < SH; y++)
    for (int x = 0; x < SW; x++) {
      if (!sand[y][x]) continue;
      int sx = x * 2, sy = y * 2 - cam, o = (x + y) & 1;
      px(sx + o, sy, 1); px(sx + 1 - o, sy + 1, 1);
      if (y > 0 && !sand[y - 1][x] && cell[(y - 1) >> 3][x >> 3] == C_EMPTY) { px(sx, sy, 1); px(sx + 1, sy, 1); }   // surface
    }
}

void drawStones(int cam) {
  int y0 = cam / B - 1, y1 = (cam + 127) / B;
  for (int cy = y0 < 0 ? 0 : y0; cy <= y1 && cy < GH; cy++)
    for (int cx = 0; cx < GW; cx++) {
      uint8_t c = cell[cy][cx];
      if (c != C_STONE && c != C_FALL) continue;
      int x = cx * B, y = cy * B - cam, crack = 0;
      if (c == C_FALL) y -= B * aux[cy][cx] / FALL_T;
      else if (aux[cy][cx]) x += (aux[cy][cx] >> 1) & 1 ? 1 : -1;      // wobbling
      if (pushT > 0 && cx == pushX && cy == pushY) x -= pushDir * B * pushT / PUSH_T;
      if (act == A_DIG && digX == cx && digY == cy) crack = 1 + (actTot - actT) * 3 / actTot;
      drawStone(x, y, crack);
    }
}

void drawSky(int cam) {
  if (cam >= 2 * B) return;
  disc(108, 11 - cam, 5, 1); disc(108, 11 - cam, 3, 0);
  for (int k = 0; k < 4; k++) { static const int8_t ox[4] = {-9, 9, 0, 0}, oy[4] = {0, 0, -9, 9}; px(108 + ox[k], 11 + oy[k] - cam, 1); px(108 + ox[k] * 8 / 9, 11 + oy[k] * 8 / 9 - cam, 1); }
  for (int x = 0; x < 128; x++) {              // grass
    uint32_t h = hash2(x, 5);
    if (h % 3 || cell[2][x / B] != C_DIRT) continue;
    vline(x, 2 * B - 1 - (int)(h >> 5) % 3 - cam, 1 + (h >> 5) % 3);
  }
}

void drawHud() {
  int n = nItems;
  box(0, 0, n * 5 + 3, 8, 0);
  for (int i = 0; i < n; i++) {
    if (i < nBones) box(2 + i * 5, 2, 3, 4, 1);
    else { box(2 + i * 5, 2, 3, 4, 1); box(3 + i * 5, 3, 1, 2, 0); }
  }
  for (int i = n; i < nBones; i++) box(2 + i * 5, 2, 3, 4, 1);         // bonus for the mole
  box(124, 3, 4, 122, 0);                      // depth
  for (int y = 5; y < 119; y += 3) px(126, y, 1);
  box(125, 5 + (dy - 1) * 108 / (GH - 3), 3, 3, 1);
  box(124, 121, 4, 2, 1);
}

}  // namespace

void init(uint32_t seed) {
  rng = seed ? seed : 1;
  for (int i = 0; i < 8; i++) rnd();
  generate();
  dx = 3; dy = 1; fromX = dx; fromY = dy; dir = -1;
  act = A_IDLE; actT = 0; actTot = 1; stun = inv = 0; nBones = 0; shake = 0; pushT = 0;
  camQ = 0; tick = 0; win = false;
  memset(pts, 0, sizeof pts); memset(fx, 0, sizeof fx);
}

uint32_t step(bool L, bool D, bool R) {
  ev = 0;
  tick++;
  if (win) return 0;
  if (pushT > 0) pushT--;
  if (shake > 0) shake--;
  dogStep(L, D, R);
  stonesStep();
  sandStep(); sandStep();
  molesStep();
  itemsStep();
  for (auto& p : pts) { if (p.life <= 0) continue; p.vy += 6; p.x += p.vx; p.y += p.vy; p.life--; }
  for (auto& f : fx) { if (f.life <= 0) continue; f.life--; if (f.kind == 0) f.y -= 1; }
  if (dx == goalX && dy == GH - 2 && act == A_IDLE) { win = true; ev |= EV_WIN; }
  int tgt = clampi(dogPxY() + 8 - 56, 0, GH * B - 128) * 16;
  camQ += (tgt - camQ) / 5;
  return ev;
}

void draw(uint8_t* fb) {
  F = fb;
  memset(fb, 0, 2048);
  int cam = camQ / 16 + (shake ? ((shake & 1) ? 1 : -1) : 0);
  if (cam < 0) cam = 0;
  drawSky(cam);
  drawCells(cam);
  drawSand(cam);
  for (int i = 0; i < nItems; i++) {
    const Item& it = item[i];
    if (!it.alive) continue;
    int x = it.x * B + 2, y = it.y * B + 6 - cam - B * it.t / FALL_T;
    if (y < -8 || y > 130) continue;
    pic(P_BONE, 5, x, y);
    if (((tick / 8) + it.x * 3) % 7 == 0) pic(P_STAR, 3, x + 10, y - 3, false, false);
  }
  {                                            // big bone in the chamber
    int x = goalX * B, y = (GH - 2) * B + 6 - cam;
    if (y < 130) {
      pic(P_BIG, 8, x, y);
      if ((tick / 6) % 3) pic(P_SPARK, 5, x + 13 - ((tick / 6) & 3), y - 7, false, false);
    }
  }
  drawStones(cam);
  for (auto& m : mole) {
    if (!m.alive) continue;
    int x = m.x * B + (m.fx - m.x) * B * m.t / m.tot + 1, y = m.y * B + (m.fy - m.y) * B * m.t / m.tot + 8 - cam;
    pic(P_MOLE, 7, x, y + ((tick / 4) & 1 && m.t ? -1 : 0), m.dir > 0);
  }
  for (auto& p : pts) if (p.life > 0) px(p.x >> 4, (p.y >> 4) - cam, 1);
  if (!(inv > 0 && stun == 0 && (tick & 2))) {  // the dog (blinks after a hit)
    const unsigned char* bits = DUGWALK_bits; int w = DUGWALK_W, h = DUGWALK_H, fr = 3;
    if (act == A_DIG) {
      static const uint8_t CYC[6] = {3, 4, 5, 6, 5, 4};
      int t = (actTot - actT) * TICK_MS / 70;
      bits = DUGDIG_bits; w = DUGDIG_W; h = DUGDIG_H; fr = t < 3 ? t : CYC[(t - 3) % 6];
    } else if (act == A_MOVE) fr = (tick / 3) % DUGWALK_FRAMES;
    int cxp = dogPxX() + 8, feet = dogPxY() + B - 1 - cam;
    sprite(bits, w, h, fr, cxp - w / 2, feet - h + 1, dir > 0);
    if (stun > 0) for (int k = 0; k < 3; k++) {  // stars above the head
      static const int8_t ox[8] = {-9, -6, 0, 6, 9, 6, 0, -6}, oy[8] = {0, -2, -3, -2, 0, 2, 3, 2};
      int a = (tick / 2 + k * 3) & 7;
      pic(P_STAR, 3, cxp + ox[a] - 1, feet - h - 3 + oy[a], false, false);
    }
  }
  for (auto& f : fx) {
    if (f.life <= 0) continue;
    if (f.kind == 0) { if (f.life & 2) pic(P_BONE, 5, f.x - 5, f.y - cam); }
    else pic(P_SPARK, 5, f.x - 2, f.y - cam - (12 - f.life) / 2, false, false);
  }
  drawHud();
  if (win && (tick & 4)) { hline(0, 0, 128); hline(0, 127, 128); vline(0, 0, 128); vline(127, 0, 128); }
}

// Autopilot for demos: goes for the nearest bone below, then to the big bone; does not dig under a rock, dodges falling ones.
void autopilot(bool& L, bool& D, bool& R) {
  L = D = R = false;
  if (act != A_IDLE || stun) return;
  int tx = goalX, ty = GH - 2, best = 1000;
  int bar = GH;                                // nearest bar of rock below the dog
  for (int i = 0; i < N_BARS; i++) if (BAR_ROW[i] > dy) { bar = BAR_ROW[i]; break; }
  for (int i = 0; i < nItems; i++) {
    const Item& it = item[i];
    if (!it.alive || it.y < dy || it.y > bar) continue;
    if (it.y == dy) {                          // in the same row only when the way to it has no fall
      bool ok = true;
      for (int x = dx; x != it.x; x += it.x > dx ? 1 : -1) if (cell[dy + 1][x] == C_EMPTY) ok = false;
      if (!ok) continue;
    }
    int d = (it.y - dy) * 3 + abs(it.x - dx);
    if (d < best) { best = d; tx = it.x; ty = it.y; }
  }
  if (best == 1000 && bar < GH) {              // no bone: to the gap in the bar
    for (int x = 0; x < GW; x++) if (cell[bar][x] != C_HARD) { tx = x; break; }
    ty = bar;
  }
  bool danger = false;                         // a rock in the column above the dog that is falling or will fall
  for (int y = dy - 1; y >= 0; y--) {
    uint8_t c = cell[y][dx];
    if (c == C_EMPTY) continue;
    danger = c == C_FALL || (c == C_STONE && y < dy - 1);
    break;
  }
  bool stoneAbove = cellAt(dx, dy - 1) == C_STONE;
  auto side = [&](int d) { int c = cellAt(dx + d, dy); return c == C_EMPTY || c == C_DIRT; };
  if (ty > dy && dx == tx && cell[dy + 1][dx] == C_EMPTY) { D = true; return; }
  if (danger || (stoneAbove && dx == tx && ty > dy)) {
    int d = tx < dx ? -1 : tx > dx ? 1 : (dx > 3 ? -1 : 1);
    if (!side(d) || (!danger && cellAt(dx + d, dy + 1) == C_HARD && side(-d))) d = -d;
    (d < 0 ? L : R) = true;
    return;
  }
  if (dx == tx || (ty > dy && cell[dy + 1][dx] != C_HARD && abs(tx - dx) <= ty - dy)) {
    if (ty > dy) D = true;
  } else if (cellAt(dx + (tx < dx ? -1 : 1), dy) == C_HARD) D = true;      // in the gap of a bar: down first
  else (tx < dx ? L : R) = true;
}

bool won() { return win; }
int bones() { return nBones; }
int bonesTotal() { return nItems; }
int stars() { return 1 + (nBones * 2 >= nItems) + (nBones >= nItems - 1); }

void dumpAscii() {
  for (int y = 0; y < GH; y++) {
    for (int x = 0; x < GW; x++) {
      char ch = " .#Oo"[cell[y][x]];
      if (fill(x, y) >= WADE) ch = ':';
      if (itemAt(x, y)) ch = 'b';
      if (moleAt(x, y)) ch = 'M';
      if (x == dx && y == dy) ch = '@';
      if (x == goalX && y == GH - 2) ch = 'B';
      putchar(ch);
    }
    printf("  %2d\n", y);
  }
}

}  // namespace digcore
