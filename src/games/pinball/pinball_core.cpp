// Core of the minigame "Flipr" (Pinball) - see pinball_core.h. One ball, a few dozen segments and circles, so float and several substeps per tick.
// Table coordinates in px (x 0..127, y 0..TH downwards); the camera scrolls only vertically. Drawing straight into the buffer.

#include "games/pinball/pinball_core.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace pinball {

namespace {

// ===== tuning: table =====
constexpr float TH = 234.0f;                // table height
constexpr int HUD_H = 8;                    // black strip at the top (balls + bones), does not scroll
constexpr int VIEW_H = 128 - HUD_H;         // how many table rows are visible
constexpr float DT = TICK_MS / 1000.0f;
constexpr float CAM_MAX = TH - VIEW_H;      // lowest camera position (the bottom of the table with the flippers is visible)
constexpr float MIRROR = 116.0f;            // axis of symmetry of the playfield (x' = MIRROR - x)
constexpr float LANE_X = 119.0f, LANE_FLOOR = 226.0f, LANE_REST = 215.0f;   // spring lane on the right: floor, resting position of the ball
constexpr float LANE_PULL = 7.0f;           // how much the ball lowers while the spring is tensioned
constexpr float DRAIN_Y = 229.0f;           // below this the ball has drained (centre)

// ===== tuning: physics =====
constexpr float G = 150.0f;                 // gravity px/s^2 (tilted table; larger = faster game)
constexpr float DRAG = 0.10f;               // rolling resistance 1/s so that the ball slows down over time
constexpr float VMAX = 360.0f;              // speed cap (with 4+ substeps always < 2.3 px per substep, i.e. below the radius)
constexpr float BALL_R = 3.0f;              // ball radius
constexpr float WALL_E = 0.45f;             // restitution of the walls
constexpr float WALL_TL = 0.03f;            // loss of the tangential component on a bounce
constexpr float REST_V = 32.0f;             // slower than this the ball does not bounce (rest, no rattling)
constexpr int SUB_MIN = 4, SUB_MAX = 7;     // substeps per tick
constexpr float NUDGE_K = 170.0f;           // acceleration from tilt per 1 g (px/s^2)
constexpr float NUDGE_MAX = 50.0f;          // cap of that acceleration: it helps but cannot carry the ball
constexpr int NUDGE_DEAD = 14;              // tilt dead zone (g * 256)

// ===== tuning: spring =====
constexpr float LAUNCH_MIN = 285.0f, LAUNCH_MAX = 325.0f;   // launch speed px/s (even a tap gets to the top)
constexpr float CHARGE_S = 0.7f;            // how long until the spring is fully tensioned

// ===== tuning: flippers =====
constexpr float REST_DEG = 30.0f, UP_DEG = -30.0f;   // resting angle (tip down) and raised angle (above horizontal)
constexpr float OMEGA_UP = 11.0f, OMEGA_DN = 8.0f;   // rad/s: up fast (shot), down slower
constexpr float FLIP_R0 = 2.8f, FLIP_R1 = 1.8f;      // thickness at the pivot / at the tip
constexpr float FLIP_E = 0.30f;                      // restitution of the flippers
constexpr float FLIP_Y = 207.0f;                     // flipper pivot (y)

// ===== tuning: elements =====
constexpr float POT_R = 8.0f;               // pot (bumper)
constexpr float BUMP_K = 105.0f;            // added impulse from the pot (px/s)
constexpr float SLING_K = 130.0f;           // impulse from the slingshot edge
constexpr int SLING_CHAIN = 5, POT_CHAIN = 16;   // this many kicks in a row without a flipper / bone / cat and the next one no longer kicks (otherwise the ball could bounce between the slingshots forever)
constexpr float MOUSE_R = 4.5f, MOUSE_Y = 118.0f, MOUSE_V = 24.0f, MOUSE_X0 = 14.0f, MOUSE_X1 = 102.0f, MOUSE_K = 70.0f;
constexpr float BONE_HALF = 5.0f, BONE_R = 2.4f;     // bone: segment +- BONE_HALF with a radius
constexpr float POST_R = 2.2f;              // centre post between the flippers
constexpr float PAW_V = 200.0f;             // ball speed after the cat bats it
constexpr int RESCUE_TICKS = 4000 / TICK_MS;// the ball is almost motionless this long = a small nudge

// ===== difficulty =====
struct Level { uint8_t balls, bones; bool post, mouse, shield; float ps, fl, save; };
//                balls bones post   mouse bones behind pots  half-spacing of flippers, length, ball save (s after the shot)
const Level LEVELS[5] = {
  {5, 4, true,  false, false, 23, 22, 5.0f},
  {4, 5, true,  false, false, 23, 22, 3.0f},
  {4, 6, false, false, false, 25, 21, 2.0f},
  {3, 7, false, true,  false, 27, 21, 0.0f},
  {3, 8, false, true,  true,  25, 19, 0.0f},
};

// bones: x, y, angle (degrees); the first 7 free, the last 2 hidden just above the pots (only by a bounce from the side / top)
struct BoneDef { float x, y, deg; };
const BoneDef BONES[9] = {
  {58, 60, 0}, {14, 56, 35}, {102, 56, -35}, {58, 128, 0}, {16, 104, 75}, {100, 104, 105}, {22, 140, -30},
  {38, 61, 0}, {78, 61, 0},
};
const float POTS[3][2] = {{38, 74}, {78, 74}, {58, 98}};

// ===== walls =====
enum SegKind : uint8_t { K_WALL, K_SLING };
struct Seg { float ax, ay, bx, by, dx, dy, il2, minx, maxx, miny, maxy, nx, ny; uint8_t kind, id; };
Seg segs[40];
int nseg;

void addSeg(float ax, float ay, float bx, float by, uint8_t kind = K_WALL, uint8_t id = 0) {
  Seg& s = segs[nseg++];
  s.ax = ax; s.ay = ay; s.bx = bx; s.by = by; s.dx = bx - ax; s.dy = by - ay;
  float l2 = s.dx * s.dx + s.dy * s.dy;
  s.il2 = l2 > 0 ? 1.0f / l2 : 0;
  s.minx = fminf(ax, bx); s.maxx = fmaxf(ax, bx); s.miny = fminf(ay, by); s.maxy = fmaxf(ay, by);
  float l = sqrtf(l2);
  s.nx = l > 0 ? s.dy / l : 0; s.ny = l > 0 ? -s.dx / l : 0;     // one of the normals (only for drawing the slingshot edge)
  s.kind = kind; s.id = id;
}
void addMir(float ax, float ay, float bx, float by) { addSeg(ax, ay, bx, by); addSeg(MIRROR - ax, ay, MIRROR - bx, by); }

// ===== state =====
struct Flip { float px, py, a, w; int8_t s; bool held; };
struct Bone { float x, y, ax, ay, bx, by; bool on; };
struct FlyBone { float x, y; int t, slot; };

const Level* L;
Flip fl[2];
float bx, by, vx, vy;
BallMode mode;
float charge;
bool plungerReady, pulling;
int waitT, launchTick, slowT;
int nBones, got, ballsLeftN, lostN, savedN, tick, endTick, starN;
Bone bone[8];
FlyBone fly[8]; int nFly;
int potHit[3], slingHit[2], catAnim, catCool, blinkT, chainSling, chainPot;
float mouseX; int mouseDir;
float cam, ps, fLen;
bool prevL, prevR, ended, phaseWin;
uint32_t rng = 1;
uint32_t evAcc;
int camI;
float tiltAcc;

uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
float frand(float a, float b) { return a + (b - a) * (float)(rnd() & 0xFFFF) / 65535.0f; }
float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

void buildTable() {
  nseg = 0;
  // outer outline: left side, chamfered top left corner, ceiling, arc at the top right (the ball from the lane curves to the left), right side
  addSeg(3, 21, 3, TH - 2);
  addSeg(21, 3, 3, 21);
  addSeg(80, 3, 21, 3);
  for (int k = 0; k < 6; k++) {
    float a0 = (-90 + 15 * k) * 0.0174533f, a1 = (-90 + 15 * (k + 1)) * 0.0174533f;
    addSeg(80 + 45 * cosf(a0), 48 + 45 * sinf(a0), 80 + 45 * cosf(a1), 48 + 45 * sinf(a1));
  }
  addSeg(125, 48, 125, TH - 2);
  addSeg(113, 62, 113, TH - 2);               // wall between the lane and the playfield
  addSeg(113, LANE_FLOOR, 125, LANE_FLOOR);   // lane floor (when the ball falls back)
  // cat pocket at the top centre (the cat sits on the roof)
  addSeg(46, 46, 46, 31); addSeg(46, 31, 58, 25); addSeg(58, 25, 70, 31); addSeg(70, 31, 70, 46);   // the roof is a tent so the ball does not settle on it
  // outlane: vertical wall + slope to the flipper pivot; between the wall and the guide is a drain (outlane)
  float pl = MIRROR / 2 - ps;                 // x of the left flipper pivot
  addMir(12, 160, 12, 196);
  addMir(12, 196, pl - 2, FLIP_Y - 3);
  // slingshot triangles above the flippers
  addSeg(pl - 12, 168, pl + 4, 190, K_SLING, 0);
  addSeg(MIRROR - (pl - 12), 168, MIRROR - (pl + 4), 190, K_SLING, 1);
  addMir(pl - 12, 168, pl - 12, 190);
  addMir(pl - 12, 190, pl + 4, 190);
}

void setBonesAndFlippers() {
  float pl = MIRROR / 2 - ps;
  fl[0] = {pl, FLIP_Y, REST_DEG * 0.0174533f, 0, 1, false};
  fl[1] = {MIRROR - pl, FLIP_Y, REST_DEG * 0.0174533f, 0, -1, false};
  nBones = L->bones;
  for (int i = 0; i < nBones; i++) {
    const BoneDef& d = BONES[L->shield && i >= 6 ? i + 1 : i];   // with shields: 6 free + 2 hidden (indices 7, 8)
    float c = cosf(d.deg * 0.0174533f), s = sinf(d.deg * 0.0174533f);
    bone[i] = {d.x, d.y, d.x - c * BONE_HALF, d.y - s * BONE_HALF, d.x + c * BONE_HALF, d.y + s * BONE_HALF, true};
  }
}

void ballToLane() {
  mode = BM_LANE; bx = LANE_X; by = LANE_REST; vx = vy = 0;
  charge = 0; pulling = false; plungerReady = false; slowT = 0; launchTick = -100000;
}

void finish(bool win) {
  if (ended) return;
  ended = true; phaseWin = win; endTick = 0;
  starN = !win ? 0 : lostN <= 1 ? 3 : lostN == 2 ? 2 : 1;
}

// ===== collisions =====
// Response of the ball to a solid surface: normal n (out of the surface), penetration pen, surface velocity (vcx, vcy).
// Returns the approach speed (px/s, 0 = no hit).
float respond(float nx, float ny, float pen, float vcx, float vcy, float e, float tl) {
  bx += nx * pen; by += ny * pen;
  float rvx = vx - vcx, rvy = vy - vcy;
  float vn = rvx * nx + rvy * ny;
  if (vn >= 0) return 0;
  float ee = -vn > REST_V ? e : 0;
  vx -= (1 + ee) * vn * nx; vy -= (1 + ee) * vn * ny;
  float tnx = -ny, tny = nx, vt = rvx * tnx + rvy * tny;
  vx -= vt * tl * tnx; vy -= vt * tl * tny;
  return -vn;
}

// closest point of a segment to the ball: returns t (0..1) and the distance, normal from the segment to the ball
bool segContact(float ax, float ay, float dx, float dy, float il2, float rad, float& t, float& nx, float& ny, float& pen) {
  float rx = bx - ax, ry = by - ay;
  t = (rx * dx + ry * dy) * il2;
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  float ex = rx - t * dx, ey = ry - t * dy;
  float d2 = ex * ex + ey * ey;
  if (d2 >= rad * rad) return false;
  float d = sqrtf(d2);
  if (d < 1e-4f) { float l = sqrtf(dx * dx + dy * dy); nx = l > 0 ? dy / l : 0; ny = l > 0 ? -dx / l : -1; pen = rad; return true; }
  nx = ex / d; ny = ey / d; pen = rad - d;
  return true;
}

bool collideOnce() {
  bool any = false;
  // walls + slingshot edges (rough selection by bounding box)
  for (int i = 0; i < nseg; i++) {
    const Seg& s = segs[i];
    if (by < s.miny - BALL_R || by > s.maxy + BALL_R || bx < s.minx - BALL_R || bx > s.maxx + BALL_R) continue;
    float t, nx, ny, pen;
    if (!segContact(s.ax, s.ay, s.dx, s.dy, s.il2, BALL_R, t, nx, ny, pen)) continue;
    float ap = respond(nx, ny, pen, 0, 0, WALL_E, WALL_TL);
    any = true;
    if (s.kind == K_SLING && ap > 25.0f && slingHit[s.id] == 0) {
      if (chainSling < SLING_CHAIN) {
        float j = frand(-0.12f, 0.12f), c = cosf(j), sn = sinf(j);   // a kick with a slight deviation so they are not perfectly repeatable
        vx += (nx * c - ny * sn) * SLING_K; vy += (nx * sn + ny * c) * SLING_K;
      }
      chainSling++; slingHit[s.id] = 6; evAcc |= EV_SLING;
    } else if (ap > 85.0f) evAcc |= EV_WALL;
  }
  // pots
  for (int i = 0; i < 3; i++) {
    float ex = bx - POTS[i][0], ey = by - POTS[i][1], rr = POT_R + BALL_R;
    if (fabsf(ex) > rr || fabsf(ey) > rr) continue;
    float d2 = ex * ex + ey * ey;
    if (d2 >= rr * rr) continue;
    float d = sqrtf(d2), nx = d > 1e-4f ? ex / d : 0, ny = d > 1e-4f ? ey / d : -1;
    float ap = respond(nx, ny, rr - d, 0, 0, 0.35f, 0);
    any = true;
    if (ap > 0 && potHit[i] == 0) { if (chainPot < POT_CHAIN) { vx += nx * BUMP_K; vy += ny * BUMP_K; } chainPot++; potHit[i] = 6; evAcc |= EV_BUMPER; }
  }
  // centre post
  if (L->post) {
    float ex = bx - MIRROR / 2, ey = by - 212.0f, rr = POST_R + BALL_R, d2 = ex * ex + ey * ey;
    if (d2 < rr * rr) {
      float d = sqrtf(d2), nx = d > 1e-4f ? ex / d : 0, ny = d > 1e-4f ? ey / d : -1;
      float ap = respond(nx, ny, rr - d, 0, 0, 0.4f, 0);
      any = true;
      if (ap > 85.0f) evAcc |= EV_WALL;
    }
  }
  // mouse (moving bumper)
  if (L->mouse) {
    float ex = bx - mouseX, ey = by - MOUSE_Y, rr = MOUSE_R + BALL_R, d2 = ex * ex + ey * ey;
    if (d2 < rr * rr) {
      float d = sqrtf(d2), nx = d > 1e-4f ? ex / d : 0, ny = d > 1e-4f ? ey / d : -1;
      float ap = respond(nx, ny, rr - d, mouseDir * MOUSE_V, 0, 0.6f, 0);
      any = true;
      if (ap > 0) { vx += nx * MOUSE_K; vy += ny * MOUSE_K; evAcc |= EV_BUMPER; }
    }
  }
  // bones (collected = vanishes, the ball bounces off it like off a wall)
  for (int i = 0; i < nBones; i++) {
    Bone& b = bone[i];
    if (!b.on || by < fminf(b.ay, b.by) - 6 || by > fmaxf(b.ay, b.by) + 6) continue;
    float dx = b.bx - b.ax, dy = b.by - b.ay, il2 = 1.0f / (dx * dx + dy * dy), t, nx, ny, pen;
    if (!segContact(b.ax, b.ay, dx, dy, il2, BONE_R + BALL_R, t, nx, ny, pen)) continue;
    respond(nx, ny, pen, 0, 0, 0.5f, 0);
    any = true;
    b.on = false;
    if (nFly < 8) fly[nFly++] = {b.x, b.y - camI + HUD_H, 0, got};
    got++; evAcc |= EV_BONE; chainSling = chainPot = 0;
  }
  // flippers (capsule with the radius tapering to the tip; velocity of the contact point = angular velocity * arm)
  for (int k = 0; k < 2; k++) {
    Flip& f = fl[k];
    float ca = cosf(f.a), sa = sinf(f.a);
    float dx = f.s * fLen * ca, dy = fLen * sa;
    if (by < f.py - fLen - 6 || by > f.py + fLen + 6 || fabsf(bx - f.px) > fLen + 6) continue;
    float t, nx, ny, pen;
    // the radius depends on t, so try an enlarged capsule and then check exactly
    if (!segContact(f.px, f.py, dx, dy, 1.0f / (fLen * fLen), BALL_R + FLIP_R0, t, nx, ny, pen)) continue;
    float r = FLIP_R0 + (FLIP_R1 - FLIP_R0) * t;
    float cx = f.px + t * dx, cy = f.py + t * dy;
    float ex = bx - cx, ey = by - cy, d2 = ex * ex + ey * ey, rr = BALL_R + r;
    if (d2 >= rr * rr) continue;
    float d = sqrtf(d2);
    if (d > 1e-4f) { nx = ex / d; ny = ey / d; } else { nx = 0; ny = -1; d = 0; }
    float rho = t * fLen;
    float ap = respond(nx, ny, rr - d, rho * f.w * (-f.s * sa), rho * f.w * ca, FLIP_E, 0.02f);
    any = true;
    if (ap > 30.0f) chainSling = chainPot = 0;
    if (ap > 60.0f) evAcc |= EV_WALL;
  }
  return any;
}

void substep(float dts) {
  // flippers
  for (int k = 0; k < 2; k++) {
    Flip& f = fl[k];
    float tgt = f.held ? UP_DEG * 0.0174533f : REST_DEG * 0.0174533f, old = f.a;
    float om = f.held ? OMEGA_UP : OMEGA_DN;
    if (f.a > tgt) { f.a -= om * dts; if (f.a < tgt) f.a = tgt; }
    else if (f.a < tgt) { f.a += om * dts; if (f.a > tgt) f.a = tgt; }
    f.w = (f.a - old) / dts;
  }
  // mouse
  if (L->mouse) {
    mouseX += mouseDir * MOUSE_V * dts;
    if (mouseX > MOUSE_X1) { mouseX = MOUSE_X1; mouseDir = -1; }
    if (mouseX < MOUSE_X0) { mouseX = MOUSE_X0; mouseDir = 1; }
  }
  // ball
  vy += G * dts; vx += tiltAcc * dts;
  float dr = 1.0f - DRAG * dts; vx *= dr; vy *= dr;
  float sp2 = vx * vx + vy * vy;
  if (sp2 > VMAX * VMAX) { float k = VMAX / sqrtf(sp2); vx *= k; vy *= k; }
  bx += vx * dts; by += vy * dts;
  for (int pass = 0; pass < 2; pass++) if (!collideOnce()) break;
}

void rescueBall() {   // the ball is stuck: a small nudge up and sideways
  vx += frand(-70, 70) + (bx < 58 ? 30 : -30); vy -= 140; slowT = 0;
}

}  // namespace

// ===== public interface =====

void init(int level, uint32_t seed) {
  rng = seed | 1; for (int i = 0; i < 4; i++) rnd();
  L = &LEVELS[level < 0 ? 0 : level > 4 ? 4 : level];
  ps = L->ps; fLen = L->fl;
  buildTable();
  setBonesAndFlippers();
  got = 0; nFly = 0; lostN = 0; savedN = 0; ballsLeftN = L->balls; tick = 0; endTick = 0; starN = 0;
  for (int& h : potHit) h = 0;
  slingHit[0] = slingHit[1] = 0; chainSling = chainPot = 0; catAnim = 0; catCool = 0; blinkT = 60;
  mouseX = frand(MOUSE_X0, MOUSE_X1); mouseDir = rnd() & 1 ? 1 : -1;
  prevL = prevR = false; ended = false; phaseWin = false; evAcc = 0; tiltAcc = 0;
  ballToLane();
  cam = CAM_MAX; camI = (int)lroundf(cam);
}

bool over() { return ended; }
bool finished() { return ended && endTick > 4700 / TICK_MS; }
bool won() { return ended && phaseWin; }
int stars() { return starN; }
void debugEnd(bool win) {
  if (ended) return;
  if (win) for (int i = 0; i < nBones; i++) if (bone[i].on) { bone[i].on = false; got++; }
  finish(win);
}

float ballX() { return bx; }
float ballY() { return by; }
float ballVX() { return vx; }
float ballVY() { return vy; }
BallMode ballMode() { return mode; }
int ballsLeft() { return ballsLeftN; }
int ballsLost() { return lostN; }
int bonesLeft() { return nBones - got; }
int bonesTotal() { return nBones; }
int ticks() { return tick; }
float chargeNow() { return charge; }
float camY() { return cam; }
void flipperGeom(int side, float& px, float& py, float& tx, float& ty) {
  const Flip& f = fl[side & 1];
  px = f.px; py = f.py; tx = f.px + f.s * fLen * cosf(f.a); ty = f.py + fLen * sinf(f.a);
}
bool flipperIsUp(int side) { return fl[side & 1].held; }
bool boneInfo(int i, float& x, float& y) { if (i < 0 || i >= nBones) return false; x = bone[i].x; y = bone[i].y; return bone[i].on; }
void debugBall(float x, float y, float vx_, float vy_) { mode = BM_PLAY; bx = x; by = y; vx = vx_; vy = vy_; launchTick = tick - 100000; slowT = 0; }   // without the ball save
bool debugInside(float x, float y) { return x > 0 && x < 128 && y > 0 && y < TH + 18; }

uint32_t step(bool left, bool right, bool plunger, int tx) {
  tick++;
  evAcc = 0;
  if (ended) {
    endTick++;
    if (!phaseWin) {   // after a bad ending the camera slowly moves up to the remaining bones
      float want = endTick < 36 ? CAM_MAX : CAM_MAX * (1.0f - clampf((endTick - 36) / 80.0f, 0, 1));
      cam = want; camI = (int)lroundf(cam);
    }
    if (blinkT > 0) blinkT--;
    return 0;
  }

  // --- flippers ---
  if ((left && !prevL) || (right && !prevR)) evAcc |= EV_FLIPPER;
  prevL = left; prevR = right;
  fl[0].held = left; fl[1].held = right;

  // --- tilt -> gentle nudge ---
  float tl = (float)tx;
  if (abs(tx) < NUDGE_DEAD) tl = 0; else tl -= tx > 0 ? NUDGE_DEAD : -NUDGE_DEAD;
  tiltAcc = clampf(tl / 256.0f * NUDGE_K, -NUDGE_MAX, NUDGE_MAX);

  // --- spring / waiting for the ball ---
  if (mode == BM_WAIT) {
    if (--waitT <= 0) ballToLane();
  } else if (mode == BM_LANE) {
    if (!plunger) { if (pulling) {                       // released = shot
        float v = LAUNCH_MIN + (LAUNCH_MAX - LAUNCH_MIN) * charge;
        mode = BM_PLAY; vx = frand(-4, 4); vy = -v; launchTick = tick; pulling = false; evAcc |= EV_LAUNCH; chainSling = chainPot = 0;
      } else plungerReady = true; }
    else if (plungerReady) {
      pulling = true;
      charge = clampf(charge + DT / CHARGE_S, 0, 1);
    }
    if (mode == BM_LANE) { bx = LANE_X; by = LANE_REST + charge * LANE_PULL; }
  }

  // --- ball physics ---
  if (mode == BM_PLAY) {
    float sp = sqrtf(vx * vx + vy * vy);
    int n = (int)ceilf(sp * DT / 2.2f);
    n = n < SUB_MIN ? SUB_MIN : n > SUB_MAX ? SUB_MAX : n;
    float dts = DT / n;
    for (int i = 0; i < n; i++) substep(dts);
    // thrown off the table (should not happen): back to the spring
    if (bx < 2 || bx > 126 || by < 1 || by > TH + 20) { ballToLane(); }
  } else {            // the mouse and flippers move even without a ball
    float dts = DT;
    if (L->mouse) { mouseX += mouseDir * MOUSE_V * dts; if (mouseX > MOUSE_X1) { mouseX = MOUSE_X1; mouseDir = -1; } if (mouseX < MOUSE_X0) { mouseX = MOUSE_X0; mouseDir = 1; } }
    for (int k = 0; k < 2; k++) {
      Flip& f = fl[k];
      float tgt = f.held ? UP_DEG * 0.0174533f : REST_DEG * 0.0174533f;
      float om = f.held ? OMEGA_UP : OMEGA_DN;
      if (f.a > tgt) { f.a -= om * dts; if (f.a < tgt) f.a = tgt; } else if (f.a < tgt) { f.a += om * dts; if (f.a > tgt) f.a = tgt; }
      f.w = 0;
    }
  }

  // --- the ball settled in the lane (fell back) = on the spring again ---
  if (mode == BM_PLAY && bx > 114.0f && by > 218.0f && fabsf(vy) < 25 && fabsf(vx) < 25) { ballToLane(); }

  // --- cat: a ball in the pocket below her gets a paw ---
  if (catCool > 0) catCool--;
  if (catAnim > 0) catAnim--;
  if (mode == BM_PLAY && catCool == 0 && bx > 50 && bx < 66 && by > 33 && by < 43) {
    vx = frand(-60, 60); vy = PAW_V; catAnim = 9; catCool = 20; evAcc |= EV_PAW; chainSling = chainPot = 0;
  }

  // --- stuck ball: almost motionless for a while = nudge ---
  if (mode == BM_PLAY) {
    if (vx * vx + vy * vy < 100.0f) { if (++slowT > RESCUE_TICKS) rescueBall(); } else slowT = 0;
  }

  // --- drain ---
  if (mode == BM_PLAY && by > DRAIN_Y && bx < 113.5f) {
    if ((tick - launchTick) * TICK_MS < (int)(L->save * 1000)) { savedN++; evAcc |= EV_SAVED; ballToLane(); }
    else {
      lostN++; ballsLeftN--; evAcc |= EV_DRAIN;
      if (ballsLeftN <= 0) { finish(false); evAcc |= EV_LOSE; }
      else { mode = BM_WAIT; waitT = 22; }
    }
  }

  // --- win ---
  if (!ended && got >= nBones) { finish(true); evAcc |= EV_WIN; }

  // --- drawing timers ---
  for (int& h : potHit) if (h > 0) h--;
  for (int& h : slingHit) if (h > 0) h--;
  if (blinkT > 0) blinkT--; else blinkT = 70 + (int)(rnd() % 80);
  for (int i = 0; i < nFly; i++) fly[i].t++;

  // --- camera: follows the ball, leading by its speed ---
  float target = by + (mode == BM_PLAY ? vy * 0.1f : 0) - VIEW_H * 0.6f;
  target = clampf(target, 0, CAM_MAX);
  cam += (target - cam) * 0.25f;
  camI = (int)lroundf(cam);
  return evAcc;
}

// ===== drawing =====
namespace {

uint8_t* fb;
int gy;           // y offset (table -> screen)
int clipTop;      // nothing is drawn above this row

inline void px(int x, int y, bool on = true) {
  y += gy;
  if ((unsigned)x > 127 || y < clipTop || y > 127) return;
  uint8_t m = (uint8_t)(1 << (y & 7));
  if (on) fb[(y >> 3) * 128 + x] |= m; else fb[(y >> 3) * 128 + x] &= (uint8_t)~m;
}
void hline(int x0, int x1, int y, bool on = true) { for (int x = x0; x <= x1; x++) px(x, y, on); }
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
void fline(float x0, float y0, float x1, float y1, bool on = true) { line((int)lroundf(x0), (int)lroundf(y0), (int)lroundf(x1), (int)lroundf(y1), on); }
// disc filled / outline (r as float; compared in quarter px so halves work)
void disc(int cx, int cy, float r, bool on = true) {
  int r2 = (int)(r * r * 4 + 0.5f), ri = (int)ceilf(r);
  for (int dy = -ri; dy <= ri; dy++)
    for (int dx = -ri; dx <= ri; dx++)
      if (4 * (dx * dx + dy * dy) <= r2) px(cx + dx, cy + dy, on);
}
void ring(int cx, int cy, int r, bool on = true) {   // centred circle (Bresenham)
  int x = r, y = 0, e = 1 - r;
  while (x >= y) {
    px(cx + x, cy + y, on); px(cx - x, cy + y, on); px(cx + x, cy - y, on); px(cx - x, cy - y, on);
    px(cx + y, cy + x, on); px(cx - y, cy + x, on); px(cx + y, cy - x, on); px(cx - y, cy - x, on);
    y++;
    if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
  }
}

// image from rows ('#' lit, '.' black); scale 1 or 2; centre x = cx, top edge = y0
void blit(const char* const* rows, int cx, int y0, int scale = 1) {
  int h = 0, w = (int)strlen(rows[0]);
  while (rows[h]) h++;
  int x0 = cx - w * scale / 2;
  for (int r = 0; r < h; r++)
    for (int c = 0; c < w; c++)
      for (int a = 0; a < scale; a++) for (int b = 0; b < scale; b++)
        px(x0 + c * scale + a, y0 + r * scale + b, rows[r][c] == '#');
}

const char* const CAT[] = {          // cat head 17 x 14
  ".##...........##.", ".###.........###.", ".####.......####.", ".###############.",
  "#################", "#################", "####..#####..####", "####..#####..####",
  "#################", "########.########", "#######.#.#######", ".###############.",
  "..#############..", "...###########...", nullptr};
const char* const MOUSE[] = {        // mouse 12 x 7, looks left
  ".##.........", ".###........", "##########..", "#.#########.", "##########.#", ".########..#", "..#.#.......", nullptr};

void bigStar(int cx, int cy, int r, bool full) {   // four-point star (filled / outline only), the same as in the Hens game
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

// bone: centre, angle, half length; thick body + two knobs at each end
void drawBone(float cx, float cy, float deg, float half) {
  float c = cosf(deg * 0.0174533f), s = sinf(deg * 0.0174533f);
  fline(cx - c * half, cy - s * half, cx + c * half, cy + s * half);
  fline(cx - c * half - s, cy - s * half + c, cx + c * half - s, cy + s * half + c);
  for (int e = -1; e <= 1; e += 2)
    for (int k = -1; k <= 1; k += 2)
      disc((int)lroundf(cx + c * half * e - s * 1.5f * k), (int)lroundf(cy + s * half * e + c * 1.5f * k), 1.5f);
}

void drawHudBone(int x, int y, bool full) {   // 7 x 3: collected = bone, waiting = dots (placeholder)
  static const char* const A[] = {"##...##", ".#####.", "##...##"};
  static const char* const B[] = {".......", "#.#.#.#", "......."};
  const char* const* r = full ? A : B;
  for (int j = 0; j < 3; j++) for (int i = 0; i < 7; i++) px(x + i, y + j, r[j][i] == '#');
}

void sparkle(int cx, int cy, int ph) {        // sparkle: a plus that pulses
  int r = ph % 3;
  px(cx, cy);
  if (r) { px(cx - 1, cy); px(cx + 1, cy); px(cx, cy - 1); px(cx, cy + 1); }
  if (r == 2) { px(cx - 2, cy); px(cx + 2, cy); px(cx, cy - 2); px(cx, cy + 2); }
}

// Cat head: centre x = cx, top edge = y0, scale 1 / 2; mood 0 = eyes open (blink), 1 = closed, 2 = happy (^ ^)
void drawCatFace(int cx, int y0, int s, int mood, bool blink) {
  blit(CAT, cx, y0, s);
  int x0 = cx - 17 * s / 2;
  auto sp = [&](int c, int r, bool on) { for (int a = 0; a < s; a++) for (int b = 0; b < s; b++) px(x0 + c * s + a, y0 + r * s + b, on); };
  if (mood || blink) for (int e = 0; e < 2; e++) for (int c = 3; c <= 6; c++) for (int r = 6; r <= 7; r++) sp(c + e * 7, r, true);   // cover the eyes
  if (mood == 1 || (mood == 0 && blink)) for (int e = 0; e < 2; e++) { sp(4 + e * 7, 7, false); sp(5 + e * 7, 7, false); }
  if (mood == 2) for (int e = 0; e < 2; e++) { sp(4 + e * 7, 6, false); sp(5 + e * 7, 6, false); sp(3 + e * 7, 7, false); sp(6 + e * 7, 7, false); }
  for (int w = 0; w < 3; w++) {                                       // whiskers
    fline(x0 - s, y0 + 9 * s, x0 - 6 * s, y0 + (7 + 2 * w) * s);
    fline(x0 + 17 * s, y0 + 9 * s, x0 + 22 * s, y0 + (7 + 2 * w) * s);
  }
}

void drawPot(int i) {
  int cx = (int)POTS[i][0], cy = (int)POTS[i][1];
  bool up = potHit[i] > 0;
  int r = 7 + (up ? 2 : 0), top = cy - r;
  ring(cx, cy, r);
  hline(cx - r + 2, cx + r - 2, cy - r * 4 / 7);                      // lid
  px(cx - 1, top - 1); px(cx, top - 2); px(cx + 1, top - 1);          // knob
  for (int k = 1; k <= 3; k++) { px(cx - r - k, cy); px(cx + r + k, cy); }   // handles
  px(cx - r - 3, cy + 1); px(cx + r + 3, cy + 1);
  if (up) { sparkle(cx - r - 3, top - 1, 2); sparkle(cx + r + 3, top - 1, 2); }
}

void drawFlipper(int k) {
  const Flip& f = fl[k];
  float ca = cosf(f.a), sa = sinf(f.a);
  int n = (int)fLen;
  for (int i = 0; i <= n; i++) {
    float t = (float)i / n;
    disc((int)lroundf(f.px + f.s * fLen * ca * t), (int)lroundf(f.py + fLen * sa * t), FLIP_R0 + (FLIP_R1 - FLIP_R0) * t + 0.15f);
  }
  px((int)lroundf(f.px), (int)lroundf(f.py), false);                  // pivot = black dot
}

void drawCat() {
  int cx = 58;
  drawCatFace(cx, 14, 1, catAnim > 0 ? 1 : 0, blinkT > 0 && blinkT < 4);
  if (catAnim > 0) {                                                  // the paw comes down through the roof and bats
    int reach = catAnim >= 8 ? 4 : catAnim >= 6 ? 10 : catAnim >= 3 ? 6 : 2;
    for (int y = 27; y < 29 + reach; y++) { px(cx - 1, y); px(cx, y); px(cx + 1, y); }
    disc(cx, 30 + reach, 3.2f); px(cx - 1, 30 + reach, false); px(cx + 1, 30 + reach, false); px(cx, 31 + reach, false);
  }
}

void drawBall() {
  int x = (int)lroundf(bx), y = (int)lroundf(by);
  disc(x, y, 4.0f, false);
  disc(x, y, 3.3f, true);
}

void drawTable() {
  clipTop = HUD_H; gy = HUD_H - camI;
  // walls
  for (int i = 0; i < nseg; i++) {
    const Seg& s = segs[i];
    if (s.kind == K_SLING && slingHit[s.id] > 0) {   // kicked edge: thicker (1 px outwards, i.e. up from the triangle)
      int ox = (int)lroundf(s.nx), oy = (int)lroundf(s.ny);
      if (oy > 0) { ox = -ox; oy = -oy; }
      fline(s.ax + ox, s.ay + oy, s.bx + ox, s.by + oy);
    }
    fline(s.ax, s.ay, s.bx, s.by);
  }
  // bottom edge of the table (drain): dashed line
  for (int x = 4; x <= 112; x += 4) { px(x, (int)TH - 1); px(x + 1, (int)TH - 1); }
  // spring: head under the ball (at rest on the floor) and a zigzag down
  int head = mode == BM_LANE ? (int)lroundf(by + BALL_R + 0.5f) : (int)LANE_FLOOR;
  hline((int)LANE_X - 5, (int)LANE_X + 5, head);
  for (int y = head + 1, k = 0; y < (int)TH - 1; y += 2, k++) { line((int)LANE_X + (k & 1 ? 3 : -3), y, (int)LANE_X + (k & 1 ? -3 : 3), y + 1); }
  // cat, pots, centre post, mouse
  drawCat();
  for (int i = 0; i < 3; i++) drawPot(i);
  if (L->post) ring((int)(MIRROR / 2), 212, 2);
  if (L->mouse) {
    bool right = mouseDir > 0;
    int w = (int)strlen(MOUSE[0]), x0 = (int)mouseX - w / 2, y0 = (int)MOUSE_Y - 3;
    for (int r = 0; MOUSE[r]; r++) for (int c = 0; c < w; c++) px(x0 + c, y0 + r, MOUSE[r][right ? w - 1 - c : c] == '#');
    if ((tick / 3) & 1) { px(x0 + (right ? w - 3 : 2), y0 + 7); px(x0 + (right ? w - 5 : 4), y0 + 7); }   // legs
  }
  // bones (blink after a bad ending)
  for (int i = 0; i < nBones; i++) {
    if (!bone[i].on) continue;
    if (ended && !phaseWin && (endTick / 6) % 2) continue;
    drawBone(bone[i].x, bone[i].y, atan2f(bone[i].by - bone[i].ay, bone[i].bx - bone[i].ax) * 57.29578f, BONE_HALF);
  }
  // flippers + ball
  drawFlipper(0); drawFlipper(1);
  if (ended && !phaseWin) {                       // after the drain the ball sadly rolls away to the right
    int x = (int)bx + (endTick < 6 ? 0 : (endTick - 6) * 3);
    if (x < 134 && endTick <= 60) { disc(x, (int)DRAIN_Y, 4.0f, false); disc(x, (int)DRAIN_Y, 3.3f); }
  } else if (mode != BM_WAIT) drawBall();
}

void drawHud() {
  clipTop = 0; gy = 0;
  for (int y = 0; y < HUD_H; y++) hline(0, 127, y, false);
  hline(0, 127, HUD_H - 1);
  for (int i = 0; i < ballsLeftN && i < 5; i++) {   // remaining balls: small dots
    int x = 2 + i * 6;
    px(x + 1, 1); px(x + 2, 1); for (int d = 0; d < 4; d++) { px(x + d, 2); px(x + d, 3); } px(x + 1, 4); px(x + 2, 4);
  }
  int x0 = 128 - 9 * nBones;                      // row of bones on the right, collected ones filled
  for (int i = 0; i < nBones; i++) drawHudBone(x0 + 9 * i, 2, i < got && !(i == got - 1 && nFly > 0 && fly[nFly - 1].t <= 10));
  for (int i = 0; i < nFly; i++) {                // a collected bone flies into the row
    const FlyBone& f = fly[i];
    if (f.t > 10) continue;
    float k = f.t / 10.0f;
    int tx = x0 + 9 * f.slot + 3, ty = 3;
    int x = (int)lroundf(f.x + (tx - f.x) * k), y = (int)lroundf(f.y + (ty - f.y) * k);
    if (y < 2) y = 2;
    for (int j = -2; j <= 2; j++) for (int a = -4; a <= 4; a++) px(x + a, y + j, false);
    drawHudBone(x - 3, y - 1, true);
  }
}

void drawWinScene() {
  clipTop = 0; gy = 0;
  memset(fb, 0, 2048);
  if (endTick > 8) for (int i = 0; i < 3; i++) {  // stars: earned ones are filled and blink, the others only outline
    bool gotS = i < starN && endTick > 8 + (i + 1) * 12;
    int cx = 24 + i * 40, cy = 32 - (gotS && (endTick / 6 + i) % 4 == 0 ? 2 : 0);
    bigStar(cx, cy, 10, gotS);
  }
  int n = nBones, step = n > 6 ? 14 : 18;         // all bones in a row
  for (int i = 0; i < n; i++) {
    int cx = 64 + (int)((i - (n - 1) / 2.0f) * step), cy = 62 - (((endTick / 5) + i) % 6 == 0 ? 2 : 0);
    drawBone((float)cx, (float)cy, 0, 5);
  }
  drawCatFace(64, 82 - ((endTick / 6) % 4 == 0 ? 2 : 0), 2, 2, false);   // happy cat (2x)
  static const int SP[4][2] = {{12, 78}, {116, 74}, {16, 108}, {112, 112}};
  for (int i = 0; i < 4; i++) sparkle(SP[i][0], SP[i][1], endTick / 4 + i);
}

}  // namespace

void draw(uint8_t* buf) {
  fb = buf;
  memset(buf, 0, 2048);
  if (ended && phaseWin) { drawWinScene(); drawHud(); return; }
  drawTable();
  drawHud();
}

}  // namespace pinball
