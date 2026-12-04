// Minigame "Yarn" (Yarn): a tilt maze (BMI160). See game_yarn.h. Coordinates in screen pixels (float),
// walls are WALL px thick rectangles on the grid lines; collision circle (yarn ball) vs rectangle, physics in fixed 5 ms substeps.

#include "games/yarn/game_yarn.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <math.h>
#include "core/accel.h"
#include "core/pins.h"
#include "core/sound.h"
#include "room/gfx.h"
#include "sprites/ui/pl_gameicons.h"
#include "games/game_prog.h"
#include "games/yarn/yarn_cactus.h"   // cactus (Pixellab + a hand-drawn arm, tools/sprites/yarn_cactus.py)
#include "sprites/cat/cat_yarn_v2.h"     // good ending: the cat plays with the yarn ball
#include "room/celebrate.h"           // good ending: the dog rejoices seen from the front (various moves)
#include "core/energy.h"           // dog energy: at 0 % the next win ends the game

namespace {

// --- Tuning constants ---
constexpr float TILT_K       = 600.0f;      // px/s^2 per 1 g of tilt
constexpr float TILT_DEAD    = 0.03f;       // dead zone (g)
constexpr float TILT_EMA     = 0.4f;        // tilt smoothing (share of the new value per step)
constexpr float DAMP         = 1.5f;        // speed damping (1/s) on the floor
constexpr float V_MAX        = 140.0f;      // px/s
constexpr float BOUNCE       = 0.35f;       // bounce off a wall
constexpr float GOAL_PULL_R  = 9.0f;        // hole with a flag: within this radius the yarn ball is gently pulled to the centre
constexpr float GOAL_PULL    = 220.0f;      // px/s^2
constexpr float GOAL_R       = 5.0f;        // ball centre closer than this = fell into the hole
constexpr float BALL_R       = 4.0f;       // yarn ball radius at the start
constexpr float MIN_R        = 1.5f;        // radius just before it is fully unwound
constexpr float BUDGET_MULT[PROG_LEVELS] = {2.2f, 2.0f, 1.8f, 1.7f, 1.6f};   // thread length = shortest path x this (by level) + BUDGET_SLACK extra cells
constexpr float EXTRA_YARN   = 0.6f;        // a collected extra yarn ball gives back this much thread length (share of the full length)
constexpr int   MAZES        = 3;           // mazes per game
constexpr uint8_t SIZES[PROG_LEVELS][MAZES] = {{4, 4, 4}, {4, 4, 5}, {4, 5, 5}, {5, 5, 6}, {5, 6, 6}};   // maze size by level and order
constexpr int   MAX_FISH     = 3;           // fish in a maze (optional; together they give the stars)
constexpr int   BUDGET_SLACK = 2;
constexpr float SUB_S        = 0.005f;      // physics substep
constexpr int   CAL_TICKS    = 8;           // steps of measuring the tilt zero after the start / after button 2
constexpr int   LOSE_TICKS   = 50;          // sad scene after unwinding
constexpr int   FALL_TICKS   = 9;           // fall into a hole
constexpr int   FINISH_TICKS = 22, GOOD_TICKS = 90;
constexpr int   THREAD_MAX   = 300;         // thread points (about 3 px apart)
constexpr int   MAX_N        = 6;
constexpr int   MARK_MS      = 1800;        // start marker: rings close in on the yarn ball after a new maze / a fall into a hole
constexpr int   MARK_PERIOD  = 450;         // a new ring every this many ms
constexpr int   MARK_LIFE    = 700;         // how long one ring takes to shrink onto the ball
constexpr int   MARK_R       = 26;          // radius where a ring appears (px)

constexpr int WALL = 4;                     // wall thickness (px), for collision and drawing
constexpr int FLOOR_Y = 122;
constexpr int GOOD_CAT_X = 46, GOOD_DOG_X = 96, DOG_JUMP_CX = 23;

enum Phase : uint8_t { K_CAL, K_PLAY, K_FALL, K_FINISH, K_GOOD, K_LOSE, K_NOSENSOR };

// --- Maze ---
// H[y][x] = wall on line y above cell (x, y), V[y][x] = wall on line x left of cell (x, y); the borders always
bool H[MAX_N + 1][MAX_N], V[MAX_N][MAX_N + 1];
int N, CS, OX, OY;
int startCell[2], goalCell[2];
int holeN, cactusN;
int8_t hole[2][2];
int16_t cactus[2][2];                        // cactus centre in pixels; the cactus stands in a dead end by the back wall
constexpr float CACTUS_R = 5.5f;             // reach of the spines (the yarn ball gets tangled when it touches)
bool tangled;                                // loss by tangling in the cactus (otherwise by unwinding)

Phase phase;
int pt;
float px, py, vx, vy;
float ballR = BALL_R, used, budget;           // used = distance rolled (px) = unwound thread, budget = thread length; ballR shrinks as it unwinds
float zeroX, zeroY, tiltX, tiltY;
float calSumX, calSumY;
int calN;
uint32_t lastMs, lastHitMs, goodStart, dbgMs, markMs;
bool dbgTilt;
int lastResult;
uint8_t thX[THREAD_MAX], thY[THREAD_MAX];
bool thBrk[THREAD_MAX];
int runLeft = 20, gapLeft;                    // points until the next thread break / how many more segments are still skipped
int thN, thHead;
int fallCell;
int level, wins, fails, fishGot;                // level = difficulty level (game_prog), wins = mazes finished in this game, fails = losses, fishGot = fish in total
int fishN; int16_t fish[MAX_FISH][2]; bool fishOn[MAX_FISH];   // fish (centre in px)
bool extraOn; int16_t extra[2];                 // an extra yarn ball to collect (lengthens the thread)

float cellCx(int c) { return OX + c * CS + CS / 2.0f; }
float cellCy(int c) { return OY + c * CS + CS / 2.0f; }

bool isHole(int x, int y) { for (int i = 0; i < holeN; i++) if (hole[i][0] == x && hole[i][1] == y) return true; return false; }

void genMaze() {
  for (int y = 0; y <= N; y++) for (int x = 0; x < N; x++) H[y][x] = true;
  for (int y = 0; y < N; y++) for (int x = 0; x <= N; x++) V[y][x] = true;
  bool seen[MAX_N][MAX_N] = {};
  int8_t stack[MAX_N * MAX_N][2];
  int sp = 0;
  int cx = random(N), cy = random(N);
  seen[cy][cx] = true;
  stack[sp][0] = cx; stack[sp][1] = cy; sp++;
  while (sp) {
    cx = stack[sp - 1][0]; cy = stack[sp - 1][1];
    int dirs[4], nd = 0;                                 // 0 up, 1 right, 2 down, 3 left (unvisited neighbours)
    if (cy > 0 && !seen[cy - 1][cx]) dirs[nd++] = 0;
    if (cx < N - 1 && !seen[cy][cx + 1]) dirs[nd++] = 1;
    if (cy < N - 1 && !seen[cy + 1][cx]) dirs[nd++] = 2;
    if (cx > 0 && !seen[cy][cx - 1]) dirs[nd++] = 3;
    if (!nd) { sp--; continue; }
    int d = dirs[random(nd)];
    int nx = cx + (d == 1) - (d == 3), ny = cy + (d == 2) - (d == 0);
    if (d == 0) H[cy][cx] = false;
    if (d == 2) H[cy + 1][cx] = false;
    if (d == 1) V[cy][cx + 1] = false;
    if (d == 3) V[cy][cx] = false;
    seen[ny][nx] = true;
    stack[sp][0] = nx; stack[sp][1] = ny; sp++;
  }
  for (int i = 0; i < N / 2; i++) {                      // a few extra walls removed = loops, an easier maze
    if (random(2)) H[1 + random(N - 1)][random(N)] = false;
    else V[random(N)][1 + random(N - 1)] = false;
  }
}

void placeItems() {
  startCell[0] = random(2) ? 0 : N - 1;
  startCell[1] = random(2) ? 0 : N - 1;
  goalCell[0] = N - 1 - startCell[0];
  goalCell[1] = N - 1 - startCell[1];
  holeN = N >= 6 ? 2 : N == 5 ? 1 : 0;
  for (int i = 0; i < holeN; i++) {
    int x, y;
    bool ok;
    do {
      x = random(N); y = random(N);
      ok = !(x == startCell[0] && y == startCell[1]) && !(x == goalCell[0] && y == goalCell[1]);
      for (int j = 0; j < i; j++) if (hole[j][0] == x && hole[j][1] == y) ok = false;
    } while (!ok);
    hole[i][0] = x; hole[i][1] = y;
  }
  // cactus: in a dead end (a cell with 3 walls) by the back wall, away from the start, goal and holes; never blocks the way
  int8_t cand[MAX_N * MAX_N][3];                          // x, y, direction of the back wall (0 top, 1 right, 2 bottom, 3 left)
  int nc = 0;
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      if ((x == startCell[0] && y == startCell[1]) || (x == goalCell[0] && y == goalCell[1]) || isHole(x, y)) continue;
      bool w[4] = {H[y][x], V[y][x + 1], H[y + 1][x], V[y][x]};
      if (w[0] + w[1] + w[2] + w[3] != 3) continue;
      int open = !w[0] ? 0 : !w[1] ? 1 : !w[2] ? 2 : 3;
      cand[nc][0] = x; cand[nc][1] = y; cand[nc][2] = (open + 2) % 4; nc++;
    }
  cactusN = 0;
  bool used[MAX_N][MAX_N] = {};
  used[startCell[1]][startCell[0]] = used[goalCell[1]][goalCell[0]] = true;
  for (int i = 0; i < holeN; i++) used[hole[i][1]][hole[i][0]] = true;
  int want = N >= 5 ? 2 : 1;
  while (cactusN < want && nc) {
    int k = random(nc);
    int dir = cand[k][2];
    float off = CS / 2.0f - WALL / 2.0f - ((dir & 1 ? YARNCACTUS_W : YARNCACTUS_H) + 1) / 2;   // by a vertical wall half the sprite width, by a horizontal one half the height
    cactus[cactusN][0] = (int)lroundf(cellCx(cand[k][0]) + (dir == 1 ? off : dir == 3 ? -off : 0));
    cactus[cactusN][1] = (int)lroundf(cellCy(cand[k][1]) + (dir == 2 ? off : dir == 0 ? -off : 0));
    cactusN++;
    used[cand[k][1]][cand[k][0]] = true;
    cand[k][0] = cand[nc - 1][0]; cand[k][1] = cand[nc - 1][1]; cand[k][2] = cand[nc - 1][2]; nc--;
  }
  // fish: first into the remaining dead ends (detours), then anywhere; the extra yarn ball into a random free cell
  auto freeCell = [&](bool deadEnd, int& fx, int& fy) {
    int8_t c[MAX_N * MAX_N][2];
    int n = 0;
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        if (used[y][x]) continue;
        if (deadEnd && H[y][x] + V[y][x + 1] + H[y + 1][x] + V[y][x] != 3) continue;
        c[n][0] = x; c[n][1] = y; n++;
      }
    if (!n) return false;
    int k = random(n);
    fx = c[k][0]; fy = c[k][1];
    used[fy][fx] = true;
    return true;
  };
  fishN = 0;
  for (int i = 0; i < MAX_FISH; i++) {
    int x, y;
    if (!freeCell(true, x, y) && !freeCell(false, x, y)) break;
    fish[fishN][0] = (int16_t)cellCx(x); fish[fishN][1] = (int16_t)cellCy(y); fishOn[fishN] = true; fishN++;
  }
  int x, y;
  extraOn = freeCell(false, x, y);
  if (extraOn) { extra[0] = (int16_t)cellCx(x); extra[1] = (int16_t)cellCy(y); }
}

// --- The yarn ball as a sphere: 2 "thread" great circles rotate according to the rolling direction ---
// Unit vectors, x right, y down, z into the screen (the visible half of the sphere has z < 0).
constexpr int YARN_CIRCLES = 2, YARN_PTS = 16;
float yarn[YARN_CIRCLES][YARN_PTS][3];

void yarnInit() {
  const float tilt = 1.2f;                                 // slope of the circle plane against the screen
  for (int k = 0; k < YARN_CIRCLES; k++) {
    float f = k * (float)PI / YARN_CIRCLES + 0.3f;
    float n[3] = {sinf(tilt) * cosf(f), sinf(tilt) * sinf(f), cosf(tilt)};
    float e1[3] = {n[1], -n[0], 0};                        // n x z
    float l = sqrtf(e1[0] * e1[0] + e1[1] * e1[1]);
    e1[0] /= l; e1[1] /= l;
    float e2[3] = {n[1] * e1[2] - n[2] * e1[1], n[2] * e1[0] - n[0] * e1[2], n[0] * e1[1] - n[1] * e1[0]};   // n x e1
    for (int i = 0; i < YARN_PTS; i++) {
      float t = i * 2 * (float)PI / YARN_PTS;
      for (int c = 0; c < 3; c++) yarn[k][i][c] = cosf(t) * e1[c] + sinf(t) * e2[c];
    }
  }
}

// Rolling by a displacement (dx, dy) px: the sphere rotates about the axis perpendicular to the motion by the angle d / r, so the visible side
// moves in the same direction as the yarn ball (as if rolling on the floor)
void yarnRoll(float dx, float dy, float r) {
  float d = sqrtf(dx * dx + dy * dy);
  if (d < 0.01f) return;
  float phi = d / max(r, 1.0f), ux = dx / d, uy = dy / d;
  float ax = uy, ay = -ux;                                 // rotation axis (in the screen plane)
  float c = cosf(phi), sn = sinf(phi);
  for (auto& circle : yarn)
    for (auto& v : circle) {
      float dot = ax * v[0] + ay * v[1];
      float cx_ = ay * v[2], cy_ = -ax * v[2], cz_ = ax * v[1] - ay * v[0];   // a x v
      float nx = v[0] * c + cx_ * sn + ax * dot * (1 - c);
      float ny = v[1] * c + cy_ * sn + ay * dot * (1 - c);
      float nz = v[2] * c + cz_ * sn;
      float l = sqrtf(nx * nx + ny * ny + nz * nz);
      v[0] = nx / l; v[1] = ny / l; v[2] = nz / l;
    }
}

void resetBall() {
  px = cellCx(startCell[0]); py = cellCy(startCell[1]);
  vx = vy = 0;
  thN = thHead = 0;
  gapLeft = 0;
  runLeft = random(10, 40);
  markMs = millis();
}

// Thread length: shortest path start -> goal (BFS over cells) x BUDGET_MULT + a little extra
float threadBudget() {
  int8_t dist[MAX_N][MAX_N];
  for (auto& r : dist) for (auto& d : r) d = -1;
  int8_t q[MAX_N * MAX_N][2];
  int qh = 0, qt = 0;
  q[qt][0] = startCell[0]; q[qt][1] = startCell[1]; qt++;
  dist[startCell[1]][startCell[0]] = 0;
  while (qh < qt) {
    int x = q[qh][0], y = q[qh][1]; qh++;
    int d = dist[y][x];
    if (x == goalCell[0] && y == goalCell[1]) return (d * BUDGET_MULT[level] + BUDGET_SLACK) * CS;
    auto go = [&](bool wall, int nx, int ny) {
      if (!wall && dist[ny][nx] < 0) { dist[ny][nx] = d + 1; q[qt][0] = nx; q[qt][1] = ny; qt++; }
    };
    go(H[y][x], x, y - 1); go(H[y + 1][x], x, y + 1); go(V[y][x], x - 1, y); go(V[y][x + 1], x + 1, y);
  }
  return 10.0f * CS;
}

void newMaze() {
  level = progLevel(GM_YARN);
  N = SIZES[level][min(wins, MAZES - 1)];
  CS = N == 4 ? 28 : N == 5 ? 24 : 20;
  OX = OY = (128 - N * CS) / 2;
  genMaze();
  placeItems();
  resetBall();
  yarnInit();
  used = 0;
  ballR = BALL_R;
  budget = threadBudget();
}

void startCal() { phase = K_CAL; pt = 0; calN = 0; calSumX = calSumY = 0; }

// Tilt in g (+ = right / down on the display), after subtracting the zero
bool readTilt(float& tx, float& ty) {
  float ax, ay;
  if (!accelReadG(ax, ay)) return false;
  tx = ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay;
  ty = ACC_DOWN[0] * ax + ACC_DOWN[1] * ay;
  return true;
}

// A wall as a rectangle [x0, x1] x [y0, y1]; returns true on a hit (ball pushed out, velocity reflected)
bool collideRect(float x0, float y0, float x1, float y1, float& impact) {
  float cx = constrain(px, x0, x1), cy = constrain(py, y0, y1);
  float dx = px - cx, dy = py - cy;
  float d2 = dx * dx + dy * dy;
  if (d2 >= ballR * ballR) return false;
  float nx, ny, d;
  if (d2 < 1e-6f) {                                      // centre inside the rectangle: push out along the shortest axis
    float l = px - x0, r = x1 - px, t = py - y0, b = y1 - py;
    float m = min(min(l, r), min(t, b));
    nx = ny = 0;
    if (m == l) nx = -1; else if (m == r) nx = 1; else if (m == t) ny = -1; else ny = 1;
    d = -m;
  } else {
    d = sqrtf(d2);
    nx = dx / d; ny = dy / d;
  }
  px += nx * (ballR - d); py += ny * (ballR - d);
  float vn = vx * nx + vy * ny;
  if (vn < 0) {
    impact = max(impact, -vn);
    vx -= (1 + BOUNCE) * vn * nx;
    vy -= (1 + BOUNCE) * vn * ny;
  }
  return true;
}

float collideWalls() {
  float impact = 0;
  for (int y = 0; y <= N; y++)
    for (int x = 0; x < N; x++)
      if (H[y][x]) {
        int ly = OY + y * CS;
        collideRect(OX + x * CS - WALL / 2, ly - WALL / 2, OX + (x + 1) * CS + WALL / 2, ly + WALL / 2, impact);
      }
  for (int y = 0; y < N; y++)
    for (int x = 0; x <= N; x++)
      if (V[y][x]) {
        int lx = OX + x * CS;
        collideRect(lx - WALL / 2, OY + y * CS - WALL / 2, lx + WALL / 2, OY + (y + 1) * CS + WALL / 2, impact);
      }
  return impact;
}

void addThreadPoint() {
  int last = (thHead + THREAD_MAX - 1) % THREAD_MAX;
  if (thN) {
    int dx = (int)px - thX[last], dy = (int)py - thY[last];
    if (dx * dx + dy * dy < 9) return;                     // a point every ~3 px
  }
  bool brk = false;                                        // brk = the segment from the previous point is not drawn
  if (gapLeft > 0) { brk = true; gapLeft--; }
  else if (--runLeft <= 0) { brk = true; gapLeft = random(1, 3); runLeft = random(10, 40); }   // random, not too frequent breaks
  thX[thHead] = (uint8_t)constrain((int)px, 0, 127);
  thY[thHead] = (uint8_t)constrain((int)py, 0, 127);
  thBrk[thHead] = brk;
  thHead = (thHead + 1) % THREAD_MAX;
  if (thN < THREAD_MAX) thN++;
}

void physics(float dt) {
  if (dt > 0.08f) dt = 0.08f;
  float ax = fabsf(tiltX) < TILT_DEAD ? 0 : tiltX * TILT_K;
  float ay = fabsf(tiltY) < TILT_DEAD ? 0 : tiltY * TILT_K;
  float impact = 0, x0 = px, y0 = py;
  for (float t = 0; t < dt; t += SUB_S) {
    float h = min(SUB_S, dt - t);
    float gx = cellCx(goalCell[0]) - px, gy = cellCy(goalCell[1]) - py, gd = sqrtf(gx * gx + gy * gy);
    float pull = gd < GOAL_PULL_R && gd > 0.01f ? GOAL_PULL / gd : 0;     // the hole gently pulls the yarn ball
    vx += (ax + gx * pull - DAMP * vx) * h;
    vy += (ay + gy * pull - DAMP * vy) * h;
    float v = sqrtf(vx * vx + vy * vy);
    if (v > V_MAX) { vx *= V_MAX / v; vy *= V_MAX / v; }
    px += vx * h; py += vy * h;
    impact = max(impact, collideWalls());
    addThreadPoint();                                     // in every substep so the dots are equally far apart even when moving fast
  }
  float moved = sqrtf((px - x0) * (px - x0) + (py - y0) * (py - y0));
  yarnRoll(px - x0, py - y0, ballR);
  used += moved;
  ballR = BALL_R - (BALL_R - MIN_R) * min(1.0f, used / budget);
  if (impact > 45 && millis() - lastHitMs > 120) { lastHitMs = millis(); soundPlay(SND_CLICK, impact > 90 ? -5 : 0); }
}

// --- Drawing ---
void drawGoal(int cx, int cy, int t) {                     // goal: a hole (ellipse) with a small checkered flag on a pole
  u8g2.drawEllipse(cx, cy + 1, 6, 3);
  u8g2.drawVLine(cx, cy - 9, 10);                          // pole
  for (int c = 0; c < 4; c++) {                            // flag 8x6, waves by columns
    int x = cx + 1 + c * 2, y0 = cy - 9 + (int)lroundf(sinf(t * 0.25f + c * 0.8f) * 0.7f);
    for (int r = 0; r < 3; r++) if ((c + r) & 1) u8g2.drawBox(x, y0 + r * 2, 2, 2);
    u8g2.drawHLine(x, y0 - 1, 2);
    u8g2.drawHLine(x, y0 + 6, 2);
    if (c == 3) u8g2.drawVLine(x + 2, y0 - 1, 8);
  }
}

void drawCactus(int cx, int cy) {
  gfxSprite(YARNCACTUS_bits, YARNCACTUS_W, YARNCACTUS_H, 0, cx - YARNCACTUS_W / 2, cy - YARNCACTUS_H / 2, false, true);
}

void drawBallAt(int cx, int cy, int r) {                   // yarn ball: outline + thread circles on the visible half of the sphere
  u8g2.setDrawColor(0);
  u8g2.drawDisc(cx, cy, r + 1);
  u8g2.setDrawColor(1);
  u8g2.drawCircle(cx, cy, r);
  if (r < 3) return;
  for (auto& circle : yarn)
    for (int i = 0; i < YARN_PTS; i++) {
      const float* p = circle[i];
      const float* q = circle[(i + 1) % YARN_PTS];
      if (p[2] < 0 && q[2] < 0)
        u8g2.drawLine(cx + (int)lroundf(p[0] * r), cy + (int)lroundf(p[1] * r), cx + (int)lroundf(q[0] * r), cy + (int)lroundf(q[1] * r));
    }
}

void drawMaze() {
  for (int y = 0; y <= N; y++)
    for (int x = 0; x < N; x++)
      if (H[y][x]) u8g2.drawBox(OX + x * CS - WALL / 2, OY + y * CS - WALL / 2, CS + WALL, WALL);
  for (int y = 0; y < N; y++)
    for (int x = 0; x <= N; x++)
      if (V[y][x]) u8g2.drawBox(OX + x * CS - WALL / 2, OY + y * CS - WALL / 2, WALL, CS + WALL);
  for (int i = 0; i < cactusN; i++) drawCactus(cactus[i][0], cactus[i][1]);
  for (int i = 0; i < fishN; i++) if (fishOn[i]) {         // fish: body + tail, flicks now and then
    int cx = fish[i][0], cy = fish[i][1], w = ((pt / 6 + i) & 3) == 0;
    u8g2.drawEllipse(cx - 1, cy, 4, 2);
    u8g2.drawLine(cx + 3, cy, cx + 6, cy - 3 + w);
    u8g2.drawLine(cx + 3, cy, cx + 6, cy + 3 - w);
    u8g2.drawVLine(cx + 6, cy - 3 + w, 7 - 2 * w);
    u8g2.drawPixel(cx - 3, cy - 1);
  }
  if (extraOn) {                                           // extra yarn ball: small, with a loose thread end; bobs
    int cx = extra[0], cy = extra[1] + ((pt / 8) & 1);
    u8g2.drawCircle(cx, cy, 3);
    u8g2.drawLine(cx - 2, cy - 1, cx + 1, cy + 2);
    u8g2.drawLine(cx - 1, cy - 2, cx + 2, cy + 1);
    u8g2.drawLine(cx + 3, cy + 2, cx + 6, cy + 3);
    u8g2.drawPixel(cx + 7, cy + 2);
  }
  for (int i = 0; i < holeN; i++) {                        // mouse hole: a ring with a dark centre
    int cx = (int)cellCx(hole[i][0]), cy = (int)cellCy(hole[i][1]);
    u8g2.drawDisc(cx, cy, 4);
    u8g2.setDrawColor(0);
    u8g2.drawPixel(cx - 1, cy - 1);
    u8g2.setDrawColor(1);
  }
}

void drawThread() {                                        // unwound thread = dashes of various lengths with occasional breaks
  int i = (thHead + THREAD_MAX - thN) % THREAD_MAX;
  for (int k = 1; k < thN; k++) {
    int j = (i + 1) % THREAD_MAX;
    if (!thBrk[j]) u8g2.drawLine(thX[i], thY[i], thX[j], thY[j]);
    i = j;
  }
}

void drawMark(int cx, int cy) {                            // start marker: rings shrink onto the ball (black edge so they show over walls too)
  uint32_t el = millis() - markMs;
  if (el >= (uint32_t)MARK_MS) return;
  int r0 = (int)lroundf(ballR) + 3;
  for (int s = 0; s + MARK_LIFE <= MARK_MS; s += MARK_PERIOD) {   // ring started at s ms, only whole ones
    int age = (int)el - s;
    if (age < 0 || age >= MARK_LIFE) continue;
    int f = age * 256 / MARK_LIFE;                           // 0 = just appeared (big), 256 = at the ball
    f = 256 - ((256 - f) * (256 - f) >> 8);                  // slows down at the ball
    int r = MARK_R - (MARK_R - r0) * f / 256;
    u8g2.setDrawColor(0);
    u8g2.drawCircle(cx, cy, r + 1);
    if (r > 1) u8g2.drawCircle(cx, cy, r - 1);
    u8g2.setDrawColor(1);
    u8g2.drawCircle(cx, cy, r);
  }
}

void drawPlay() {
  drawMaze();
  drawGoal((int)cellCx(goalCell[0]), (int)cellCy(goalCell[1]), pt);
  drawThread();
  if (phase == K_FALL) {
    int rr = (int)lroundf(ballR);
    int r = max(1, rr - pt * rr / FALL_TICKS);
    drawBallAt((int)cellCx(hole[fallCell][0]), (int)cellCy(hole[fallCell][1]), r);
  } else if (phase == K_LOSE) {                            // loss: a sad cloud above the yarn ball; at the cactus the ball is tangled in threads
    drawCloud((int)lroundf(px), max(10, (int)lroundf(py) - 13), pt);
    if (tangled) {
      int cx = (int)lroundf(px), cy = (int)lroundf(py);
      for (int i = 0; i < 9; i++) {                        // tangle of threads: a spiral with kinked points around the cactus
        float a1 = i * 2.4f, a2 = (i + 1) * 2.4f, r1 = 5.0f + (i & 1) * 3, r2 = 5.0f + ((i + 1) & 1) * 3;
        u8g2.drawLine(cx + (int)lroundf(r1 * cosf(a1)), cy + (int)lroundf(r1 * sinf(a1)), cx + (int)lroundf(r2 * cosf(a2)), cy + (int)lroundf(r2 * sinf(a2)));
      }
      drawBallAt(cx, cy, max(1, (int)lroundf(ballR)));
    }
  } else if (phase == K_FINISH) {                          // the yarn ball shrinks and vanishes into the hole
    int rr = (int)lroundf(ballR);
    drawBallAt((int)lroundf(px), (int)lroundf(py), max(1, rr - pt * rr / FINISH_TICKS));
  } else {
    drawMark((int)lroundf(px), (int)lroundf(py));
    drawBallAt((int)lroundf(px), (int)lroundf(py), (int)lroundf(ballR));
  }
}

void drawGood() {
  uint32_t el = millis() - goodStart;
  int k = el / 90;
  gfxSprite(CATYARN2_bits, CATYARN2_W, CATYARN2_H, (el / 100) % CATYARN2_FRAMES, GOOD_CAT_X - CATYARN2_CX, FLOOR_Y - CATYARN2_H + 1);
  celDogDraw(k, GOOD_DOG_X, FLOOR_Y);
  u8g2.drawHLine(0, FLOOR_Y, 128);
  drawSparkle(71 + 14 - (k & 3) * 3, FLOOR_Y - 30, k);
  drawSparkle(71 - 16 + (k & 3) * 2, FLOOR_Y - 20, k + 2);
  static const char* const P_STAR[] = {"....#....", "....#....", "...###...", "#########", ".#######.", "..#####..",
                                       "..##.##..", ".##...##.", ".#.....#."};
  int stars = fishGot >= 7 ? 3 : fishGot >= 4 ? 2 : 1, shown = min(stars, (int)(el / 500) + 1);   // stars by the fish collected
  int x0 = 64 - (stars * 9 + (stars - 1) * 6) / 2;
  for (int i = 0; i < shown; i++) gfxPic(P_STAR, 9, x0 + i * 15, 16);
}

void setClock(uint32_t hz) {
  u8g2.setBusClock(hz);
  Wire.setClock(hz);
}

}  // namespace

void yarnStart() {
  lastResult = 0;
  wins = fails = fishGot = 0;
  dbgTilt = false;
  if (!accelOk()) { phase = K_NOSENSOR; pt = 0; Serial.println("Yarn: accelerometer not found"); soundPlay(SND_BAD); return; }
  setClock(800000);
  newMaze();
  startCal();
  lastMs = millis();
  soundPlay(SND_GO);
}

int yarnResult() { return lastResult; }

bool yarnTick(uint8_t pressed) {
  static uint32_t allSince = 0;             // all three buttons held ~1 s = leave the game
  bool leave = false;
  if (digitalRead(PIN_BTN[0]) == LOW && digitalRead(PIN_BTN[1]) == LOW && digitalRead(PIN_BTN[2]) == LOW) {
    if (!allSince) allSince = millis();
    else if (millis() - allSince >= 1000) { allSince = 0; leave = true; }
  } else allSince = 0;
  if (leave || phase == K_NOSENSOR) {
    if (phase != K_NOSENSOR) { soundPlay(SND_CLICK); setClock(400000); lastResult = wins ? 2 : 0; return false; }
    if (leave || ++pt > 30) { lastResult = 0; return false; }
    u8g2.clearBuffer();
    drawBallAt(64, 64, 8);
    u8g2.drawLine(54, 54, 74, 74);
    u8g2.drawLine(54, 74, 74, 54);
    u8g2.sendBuffer();
    return true;
  }

  uint32_t now = millis();
  float dt = (now - lastMs) / 1000.0f;
  lastMs = now;

  while (Serial.available()) {              // debug: 'g' = good ending, 'n' = new maze, 't' = print tilt
    int c = Serial.read();
    if (c == 'g') { phase = K_FINISH; pt = 0; fishGot += 3; soundPlay(SND_WIN); }
    else if (c == 'n') { newMaze(); startCal(); }
    else if (c == 't') dbgTilt = !dbgTilt;
  }
  if ((pressed & 7) && phase == K_PLAY) { vx = vy = 0; startCal(); soundPlay(SND_CLICK); }   // any button = zero the tilt (however the child holds the box)

  float tx, ty;
  bool ok = readTilt(tx, ty);
  if (dbgTilt && now - dbgMs > 500) {
    dbgMs = now;
    Serial.printf("Yarn: tilt %.2f %.2f (zero %.2f %.2f) | ball %.1f %.1f\n", tx, ty, zeroX, zeroY, px, py);
  }

  switch (phase) {
    case K_CAL:
      if (ok) { calSumX += tx; calSumY += ty; calN++; }
      if (++pt >= CAL_TICKS && calN) { zeroX = calSumX / calN; zeroY = calSumY / calN; tiltX = tiltY = 0; phase = K_PLAY; pt = 0; }
      break;
    case K_PLAY: {
      pt++;
      if (ok) { tiltX += TILT_EMA * ((tx - zeroX) - tiltX); tiltY += TILT_EMA * ((ty - zeroY) - tiltY); }
      physics(dt);
      float gx = px - cellCx(goalCell[0]), gy = py - cellCy(goalCell[1]);
      if (gx * gx + gy * gy < GOAL_R * GOAL_R) { phase = K_FINISH; pt = 0; soundPlay(SND_WIN); break; }
      for (int i = 0; i < fishN; i++) if (fishOn[i]) {
        float fx = px - fish[i][0], fy = py - fish[i][1], rr = ballR + 4;
        if (fx * fx + fy * fy < rr * rr) { fishOn[i] = false; fishGot++; soundPlay(SND_LETTER, (int8_t)(fishGot * 2 % 12)); }
      }
      if (extraOn) {
        float ex = px - extra[0], ey = py - extra[1], rr = ballR + 3.5f;
        if (ex * ex + ey * ey < rr * rr) { extraOn = false; used = max(0.0f, used - EXTRA_YARN * budget); soundPlay(SND_CATCH); }
      }
      if (used >= budget) { phase = K_LOSE; pt = 0; tangled = false; fails++; soundPlay(SND_LOSE); break; }
      bool hit = false;
      for (int i = 0; i < cactusN; i++) {
        float kx = px - cactus[i][0], ky = py - cactus[i][1], rr = ballR + CACTUS_R;
        if (kx * kx + ky * ky < rr * rr) hit = true;
      }
      if (hit) { phase = K_LOSE; pt = 0; tangled = true; fails++; vx = vy = 0; soundPlay(SND_LOSE); break; }
      for (int i = 0; i < holeN; i++) {
        float hx = px - cellCx(hole[i][0]), hy = py - cellCy(hole[i][1]);
        if (hx * hx + hy * hy < 3.5f * 3.5f) { phase = K_FALL; pt = 0; fallCell = i; soundPlay(SND_STUMBLE); break; }
      }
      break;
    }
    case K_LOSE:
      if (++pt >= LOSE_TICKS) { newMaze(); startCal(); soundPlay(SND_GO); }    // loss: a new maze at the same level
      break;
    case K_FALL:
      if (++pt >= FALL_TICKS) { resetBall(); phase = K_PLAY; pt = 0; }
      break;
    case K_FINISH:
      px += (cellCx(goalCell[0]) - px) * 0.3f; py += (cellCy(goalCell[1]) - py) * 0.3f;   // settles into the centre of the hole
      if (++pt >= FINISH_TICKS) {
        wins++;
        if (wins < MAZES && energyPct() > 0) { newMaze(); startCal(); soundPlay(SND_GO); }      // next (bigger) maze; a dog without energy (0 %) ends the game after a win
        else {
          phase = K_GOOD; pt = 0; goodStart = millis(); soundPlay(SND_PARTY); celRoll();
          progAdjust(GM_YARN, fails <= 1 ? 1 : fails >= 3 ? -1 : 0);
        }
      }
      break;
    case K_GOOD:
      if (millis() - goodStart >= GOOD_TICKS * 33UL) {
        setClock(400000); lastResult = 2; return false;
      }
      break;
    default: break;
  }

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  if (phase == K_GOOD) drawGood();
  else drawPlay();
  u8g2.sendBuffer();
  return true;
}

// Icon in the games menu: a yarn ball with a thread (outline), the selected one bounces
void iconYarn(int cx, int cy, int t) {                  // Pixellab (see assets/README.md, game menu icons)
  (void)t;
  gfxSprite(PL_GYARN_bits, PL_GYARN_W, PL_GYARN_H, 0, cx - PL_GYARN_W / 2, cy - PL_GYARN_H / 2, false, false);
}
