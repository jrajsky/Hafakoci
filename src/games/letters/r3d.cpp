// Small 3D engine - see r3d.h
#pragma GCC optimize("O2")
#include "games/letters/r3d.h"
#include <math.h>
#include <string.h>

namespace r3d {

// --- trigonometry and matrices -------------------------------------------------------------------------
static int16_t SIN_TAB[1025];
static bool tabReady = false;
static void initTab() {
  for (int i = 0; i <= 1024; i++) SIN_TAB[i] = (int16_t)lroundf(sinf(6.2831853f * i / 1024.0f) * 16384.0f);
  tabReady = true;
}
int sinq(Ang a) {
  if (!tabReady) initTab();
  int i = a >> 6, f = a & 63;
  int s0 = SIN_TAB[i], s1 = SIN_TAB[i + 1];
  return s0 + (((s1 - s0) * f) >> 6);
}
int cosq(Ang a) { return sinq((Ang)(a + 16384)); }

Mat3 matIdent() { Mat3 r = {{16384, 0, 0, 0, 16384, 0, 0, 0, 16384}}; return r; }
Mat3 matRotY(Ang a) { int c = cosq(a), s = sinq(a); Mat3 r = {{c, 0, s, 0, 16384, 0, -s, 0, c}}; return r; }
Mat3 matRotX(Ang a) { int c = cosq(a), s = sinq(a); Mat3 r = {{16384, 0, 0, 0, c, -s, 0, s, c}}; return r; }
Mat3 matRotZ(Ang a) { int c = cosq(a), s = sinq(a); Mat3 r = {{c, -s, 0, s, c, 0, 0, 0, 16384}}; return r; }
Mat3 matMul(const Mat3& a, const Mat3& b) {
  Mat3 r;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
      r.m[i * 3 + j] = (a.m[i * 3] * b.m[j] + a.m[i * 3 + 1] * b.m[3 + j] + a.m[i * 3 + 2] * b.m[6 + j]) >> 14;
  return r;
}

// --- materials ----------------------------------------------------------------------------------------
struct MatDef { uint8_t lo, hi, outline; };
static const MatDef MATS[M_COUNT] = {
  /* M_LEAF   */ {3, 11, 1},
  /* M_LEAF_D */ {1, 8, 1},
  /* M_TRUNK  */ {2, 7, 1},
  /* M_HOUSE  */ {9, 16, 2},
  /* M_ROOF   */ {2, 8, 1},
  /* M_BRICK  */ {5, 11, 1},
  /* M_DOG    */ {9, 16, 2},
  /* M_DARK   */ {0, 2, 1},
  /* M_WHITE  */ {16, 16, 2},
  /* M_BLACK  */ {0, 0, 1},
  /* M_COIN   */ {12, 16, 2},
  /* M_WOOD   */ {5, 11, 1},
  /* M_HAY    */ {8, 14, 1},
  /* M_MOUNT  */ {1, 9, 0},
  /* M_DOOR   */ {0, 3, 1},
  /* M_FLOWER */ {6, 12, 1},
  /* M_STONE  */ {5, 12, 1},
};

// Bayer 4x4: the pixel is lit if threshold < level (0..16). Pattern rows as 8-bit (nibbles repeated) for x&7.
static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static uint8_t PAT[17][4];
static bool patReady = false;
static void initPat() {
  for (int l = 0; l <= 16; l++)
    for (int y = 0; y < 4; y++) {
      uint8_t nib = 0;
      for (int x = 0; x < 4; x++) if (BAYER[y * 4 + x] < l) nib |= (uint8_t)(1 << x);
      PAT[l][y] = (uint8_t)(nib | (nib << 4));
    }
  patReady = true;
}

// --- camera and target ---------------------------------------------------------------------------------------
static uint8_t* g_buf;
static struct { int32_t x, y, z; Ang yaw; int hz, f; Mat3 rot; } g_cam;
static int g_faces;
constexpr int32_t NEAR_Z = 100;
constexpr int8_t LIGHT[3] = {-57, 95, -63};     // direction to the light in camera space (from the left, top, behind)

static void spanFill(int y, int xa, int xb, int level);
void begin(uint8_t* buf) { g_buf = buf; g_faces = 0; if (!patReady) initPat(); }
int lastFaces() { return g_faces; }
void clear(bool white) { memset(g_buf, white ? 0xFF : 0, SCR * SCR / 8); }

void fillRows(int y0, int y1, int level) {
  if (!patReady) initPat();
  for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < SCR; y++) spanFill(y, 0, SCR - 1, level);
}

void setCamera(int32_t x, int32_t y, int32_t z, Ang yaw, int horizon, int focal) {
  g_cam.x = x; g_cam.y = y; g_cam.z = z; g_cam.yaw = yaw; g_cam.hz = horizon; g_cam.f = focal;
  g_cam.rot = matRotY((Ang)(0 - yaw));
}

void tiltCamera(Ang pitch, Ang roll) {
  g_cam.rot = matMul(matRotZ(roll), matMul(matRotX(pitch), g_cam.rot));
}

// --- rasterization ------------------------------------------------------------------------------------------
struct P2 { int32_t x, y; };                     // Q4

static void spanFill(int y, int xa, int xb, int level) {
  if (xa < 0) xa = 0;
  if (xb > SCR - 1) xb = SCR - 1;
  if (xa > xb) return;
  uint8_t* p = g_buf + (y >> 3) * SCR;
  uint8_t m = (uint8_t)(1 << (y & 7));
  if (level <= 0) { uint8_t nm = (uint8_t)~m; for (int x = xa; x <= xb; x++) p[x] &= nm; }
  else if (level >= 16) { for (int x = xa; x <= xb; x++) p[x] |= m; }
  else {
    uint8_t pr = PAT[level][y & 3], nm = (uint8_t)~m;
    for (int x = xa; x <= xb; x++) { if ((pr >> (x & 7)) & 1) p[x] |= m; else p[x] &= nm; }
  }
}

static void fillPoly(const P2* p, int n, int level) {
  struct E { int32_t y0, y1, x, slope; };            // x, slope: Q8 pixels (slope = x shift per row)
  E e[12]; int ne = 0;
  int32_t ymin = p[0].y, ymax = p[0].y;
  for (int i = 0; i < n; i++) {
    const P2& a = p[i]; const P2& b = p[(i + 1) % n];
    if (a.y < ymin) ymin = a.y;
    if (a.y > ymax) ymax = a.y;
  }
  int r0 = (ymin + 7) >> 4, r1 = ((ymax + 7) >> 4) - 1;
  if (r1 < 0 || r0 > SCR - 1 || r1 < r0) return;
  if (r0 < 0) r0 = 0;
  if (r1 > SCR - 1) r1 = SCR - 1;
  int32_t yc0 = r0 * 16 + 8;
  for (int i = 0; i < n; i++) {
    const P2& a = p[i]; const P2& b = p[(i + 1) % n];
    if (a.y == b.y) continue;
    const P2& t = a.y < b.y ? a : b; const P2& u = a.y < b.y ? b : a;
    int32_t dx = u.x - t.x, dy = u.y - t.y;
    int32_t sl;                                       // Q8 px per row = dx(Q4) * 16 (px->Q8 per row: 16 Q4 units of y) / dy -> dx*256/dy
    if (dx > -8000000 && dx < 8000000) sl = dx * 256 / dy; else sl = (int32_t)((int64_t)dx * 256 / dy);
    // x in Q8 pixels at the middle of the first row
    int32_t dyc = yc0 - t.y;                          // can be negative (the edge starts below the first row)
    int32_t x = t.x * 16 + (int32_t)((int64_t)sl * dyc / 16);
    e[ne++] = {t.y, u.y, x, sl};
  }
  for (int r = r0; r <= r1; r++) {
    int32_t yc = r * 16 + 8;
    int32_t xl = 0x7fffffff, xr = -0x7fffffff;
    for (int k = 0; k < ne; k++) {
      E& ed = e[k];
      if (yc >= ed.y0 && yc < ed.y1) {
        if (ed.x < xl) xl = ed.x;
        if (ed.x > xr) xr = ed.x;
      }
      ed.x += ed.slope;
    }
    if (xl > xr) continue;
    spanFill(r, (xl + 127) >> 8, ((xr + 127) >> 8) - 1, level);
  }
}

static void lineDraw(int x0, int y0, int x1, int y1, bool white) {
  auto code = [](int x, int y) { return (x < 0) | ((x > 127) << 1) | ((y < 0) << 2) | ((y > 127) << 3); };
  int c0 = code(x0, y0), c1 = code(x1, y1);
  for (int guard = 0; guard < 8; guard++) {
    if (!(c0 | c1)) break;
    if (c0 & c1) return;
    int co = c0 ? c0 : c1; int x, y;
    int64_t dx = x1 - x0, dy = y1 - y0;
    if (co & 8)      { y = 127; x = x0 + (int)(dx * (127 - y0) / dy); }
    else if (co & 4) { y = 0;   x = x0 + (int)(dx * (0 - y0) / dy); }
    else if (co & 2) { x = 127; y = y0 + (int)(dy * (127 - x0) / dx); }
    else             { x = 0;   y = y0 + (int)(dy * (0 - x0) / dx); }
    if (co == c0) { x0 = x; y0 = y; c0 = code(x0, y0); } else { x1 = x; y1 = y; c1 = code(x1, y1); }
  }
  if (c0 | c1) return;
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
  int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    uint8_t* p = g_buf + (y0 >> 3) * SCR + x0; uint8_t m = (uint8_t)(1 << (y0 & 7));
    if (white) *p |= m; else *p &= (uint8_t)~m;
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static inline void lineQ4(const P2& a, const P2& b, int col) {
  bool white = col & 1, thick = col & 2;
  if (a.x > (1 << 24) || a.x < -(1 << 24) || b.x > (1 << 24) || b.x < -(1 << 24)) return;
  lineDraw(a.x >> 4, a.y >> 4, b.x >> 4, b.y >> 4, white);
  if (thick) lineDraw((a.x >> 4) + 1, a.y >> 4, (b.x >> 4) + 1, b.y >> 4, white);
}

// clip by the near plane (Sutherland-Hodgman); out has room for n+1 points
static int clipNear(const int32_t (*in)[3], int n, int32_t (*out)[3]) {
  int m = 0;
  for (int i = 0; i < n; i++) {
    const int32_t* a = in[i]; const int32_t* b = in[(i + 1) % n];
    bool ain = a[2] >= NEAR_Z, bin = b[2] >= NEAR_Z;
    if (ain) { out[m][0] = a[0]; out[m][1] = a[1]; out[m][2] = a[2]; m++; }
    if (ain != bin) {
      int32_t dz = b[2] - a[2], t = NEAR_Z - a[2];
      out[m][0] = a[0] + (int32_t)((int64_t)(b[0] - a[0]) * t / dz);
      out[m][1] = a[1] + (int32_t)((int64_t)(b[1] - a[1]) * t / dz);
      out[m][2] = NEAR_Z; m++;
    }
  }
  return m;
}

static inline P2 project(const int32_t* c) {
  int32_t fq = g_cam.f * 16;
  P2 p;
  p.x = 64 * 16 + c[0] * fq / c[2];            // |c| << 1e6 cm, so 32 bits are enough
  p.y = g_cam.hz * 16 - c[1] * fq / c[2];
  return p;
}

// polygon in camera space: clip, projection, fill, outline
static void emitPoly(const int32_t (*cam)[3], int n, int level, int outline) {
  int32_t cl[11][3];
  int m = clipNear(cam, n, cl);
  if (m < 3) return;
  P2 sp[11];
  for (int i = 0; i < m; i++) sp[i] = project(cl[i]);
  fillPoly(sp, m, level);
  g_faces++;
  if (outline) for (int i = 0; i < m; i++) lineQ4(sp[i], sp[(i + 1) % m], outline == 1 ? 1 : 0);
}

static void emitLine(const int32_t* a, const int32_t* b, int col) {
  int32_t pa[3] = {a[0], a[1], a[2]}, pb[3] = {b[0], b[1], b[2]};
  if (pa[2] < NEAR_Z && pb[2] < NEAR_Z) return;
  if (pa[2] < NEAR_Z || pb[2] < NEAR_Z) {
    int32_t* in = pa[2] < NEAR_Z ? pa : pb; const int32_t* out = pa[2] < NEAR_Z ? pb : pa;
    int32_t dz = out[2] - in[2], t = NEAR_Z - in[2];
    in[0] += (int32_t)((int64_t)(out[0] - in[0]) * t / dz);
    in[1] += (int32_t)((int64_t)(out[1] - in[1]) * t / dz);
    in[2] = NEAR_Z;
  }
  lineQ4(project(pa), project(pb), col);
}

static inline void toCam(const int32_t* w, int32_t* c) {
  int32_t dx = w[0] - g_cam.x, dy = w[1] - g_cam.y, dz = w[2] - g_cam.z;
  const int32_t* r = g_cam.rot.m;
  c[0] = (int32_t)(((int64_t)r[0] * dx + (int64_t)r[1] * dy + (int64_t)r[2] * dz) >> 14);
  c[1] = (int32_t)(((int64_t)r[3] * dx + (int64_t)r[4] * dy + (int64_t)r[5] * dz) >> 14);
  c[2] = (int32_t)(((int64_t)r[6] * dx + (int64_t)r[7] * dy + (int64_t)r[8] * dz) >> 14);
}

int32_t depthOf(int32_t wx, int32_t wy, int32_t wz) {
  const int32_t* r = g_cam.rot.m;
  int64_t dx = wx - g_cam.x, dy = wy - g_cam.y, dz = wz - g_cam.z;
  return (int32_t)((r[6] * dx + r[7] * dy + r[8] * dz) >> 14);
}

bool projectW(int32_t wx, int32_t wy, int32_t wz, int& sx, int& sy, int32_t& z) {
  int32_t w[3] = {wx, wy, wz}, c[3];
  toCam(w, c);
  if (c[2] < NEAR_Z) return false;
  z = c[2];
  P2 q = project(c);
  sx = q.x >> 4; sy = q.y >> 4;
  return true;
}

void drawPolyW(const int32_t (*pts)[3], int n, int level, int outline) {
  int32_t cam[8][3];
  if (n > 8) n = 8;
  for (int i = 0; i < n; i++) toCam(pts[i], cam[i]);
  emitPoly(cam, n, level, outline);
}

void drawLineW(const int32_t* a, const int32_t* b, int col) {
  int32_t ca[3], cb[3];
  toCam(a, ca); toCam(b, cb);
  emitLine(ca, cb, col);
}

void drawDiscW(int32_t cx, int32_t cy, int32_t cz, int r, int level) {
  static const int16_t COS8[8] = {16384, 11585, 0, -11585, -16384, -11585, 0, 11585};
  static const int16_t SIN8[8] = {0, 11585, 16384, 11585, 0, -11585, -16384, -11585};
  int32_t pts[8][3];
  for (int i = 0; i < 8; i++) { pts[i][0] = cx + ((r * COS8[i]) >> 14); pts[i][1] = cy; pts[i][2] = cz + ((r * SIN8[i]) >> 14); }
  drawPolyW(pts, 8, level, 0);
}

// --- mesh drawing ----------------------------------------------------------------------------------------
void drawMesh(const Mesh& mesh, const Mat3& model, int32_t wx, int32_t wy, int32_t wz, int scale) {
  static int32_t tv[256][3];
  Mat3 A = matMul(g_cam.rot, model);
  int64_t dx = wx - g_cam.x, dy = wy - g_cam.y, dz = wz - g_cam.z;
  const int32_t* r = g_cam.rot.m;
  int32_t tcx = (int32_t)((r[0] * dx + r[1] * dy + r[2] * dz) >> 14);
  int32_t tcy = (int32_t)((r[3] * dx + r[4] * dy + r[5] * dz) >> 14);
  int32_t tcz = (int32_t)((r[6] * dx + r[7] * dy + r[8] * dz) >> 14);
  const int32_t* a = A.m;
  for (int i = 0; i < mesh.nv; i++) {
    int32_t x = (mesh.v[i].x * scale) >> 8, y = (mesh.v[i].y * scale) >> 8, z = (mesh.v[i].z * scale) >> 8;
    tv[i][0] = ((a[0] * x + a[1] * y + a[2] * z) >> 14) + tcx;
    tv[i][1] = ((a[3] * x + a[4] * y + a[5] * z) >> 14) + tcy;
    tv[i][2] = ((a[6] * x + a[7] * y + a[8] * z) >> 14) + tcz;
  }
  for (int fi = 0; fi < mesh.nf; fi++) {
    const Face& f = mesh.f[fi];
    int32_t nx = (a[0] * f.nx + a[1] * f.ny + a[2] * f.nz) >> 14;
    int32_t ny = (a[3] * f.nx + a[4] * f.ny + a[5] * f.nz) >> 14;
    int32_t nz = (a[6] * f.nx + a[7] * f.ny + a[8] * f.nz) >> 14;
    const int32_t* v0 = tv[f.v[0]];
    if (nx * v0[0] + ny * v0[1] + nz * v0[2] >= 0) continue;          // back face
    const MatDef& md = MATS[f.mat];
    int d = (nx * LIGHT[0] + ny * LIGHT[1] + nz * LIGHT[2]) >> 7;       // -127..127
    if (d < -40) d = -40;
    int level = md.lo + ((md.hi - md.lo) * (d + 40)) / 167;
    int32_t cam[8][3];
    for (int k = 0; k < f.n; k++) { cam[k][0] = tv[f.v[k]][0]; cam[k][1] = tv[f.v[k]][1]; cam[k][2] = tv[f.v[k]][2]; }
    emitPoly(cam, f.n, level, md.outline);
    for (int ei = 0; ei < mesh.ne; ei++) {
      const Edge& e = mesh.e[ei];
      if (e.face == fi) emitLine(tv[e.a], tv[e.b], e.col);
    }
  }
}

// --- builder ----------------------------------------------------------------------------------------------------
constexpr int VMAX = 1500, FMAX = 800, EMAX = 400;
static V3 vpool[VMAX];
static Face fpool[FMAX];
static Edge epool[EMAX];
static int nV = 0, nF = 0, nE = 0, sV = 0, sF = 0, sE = 0;

void bBegin() { sV = nV; sF = nF; sE = nE; }
int bVert(int x, int y, int z) {
  if (nV >= VMAX) return sV;
  vpool[nV] = {(int16_t)x, (int16_t)y, (int16_t)z};
  return nV++ - sV;
}
void bFace(const uint8_t* idx, int n, uint8_t mat, int hx, int hy, int hz) {
  if (nF >= FMAX || n < 3 || n > 8) return;
  Face& f = fpool[nF];
  f.n = (uint8_t)n; f.mat = mat;
  float nx = 0, ny = 0, nz = 0, cx = 0, cy = 0, cz = 0;
  for (int i = 0; i < n; i++) {
    f.v[i] = idx[i];
    const V3& a = vpool[sV + idx[i]]; const V3& b = vpool[sV + idx[(i + 1) % n]];
    nx += (float)(a.y - b.y) * (a.z + b.z);
    ny += (float)(a.z - b.z) * (a.x + b.x);
    nz += (float)(a.x - b.x) * (a.y + b.y);
    cx += a.x; cy += a.y; cz += a.z;
  }
  cx /= n; cy /= n; cz /= n;
  float len = sqrtf(nx * nx + ny * ny + nz * nz);
  if (len < 1e-3f) { f.nx = f.ny = f.nz = 0; nF++; return; }
  nx /= len; ny /= len; nz /= len;
  if (nx * (cx - hx) + ny * (cy - hy) + nz * (cz - hz) < 0) { nx = -nx; ny = -ny; nz = -nz; }
  f.nx = (int8_t)lroundf(nx * 127); f.ny = (int8_t)lroundf(ny * 127); f.nz = (int8_t)lroundf(nz * 127);
  nF++;
}
void bEdge(int a, int b, int face, int col) {
  if (nE >= EMAX) return;
  epool[nE++] = {(uint8_t)a, (uint8_t)b, (uint8_t)face, (uint8_t)col};
}
int bFaceCount() { return nF - sF; }
Mesh bEnd() {
  Mesh m;
  m.v = vpool + sV; m.f = fpool + sF; m.e = epool + sE;
  m.nv = (uint8_t)(nV - sV); m.nf = (uint8_t)(nF - sF); m.ne = (uint8_t)(nE - sE);
  return m;
}

void bQuad(int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int x3, int y3, int z3, uint8_t mat, int hx, int hy, int hz) {
  uint8_t i[4] = {(uint8_t)bVert(x0, y0, z0), (uint8_t)bVert(x1, y1, z1), (uint8_t)bVert(x2, y2, z2), (uint8_t)bVert(x3, y3, z3)};
  bFace(i, 4, mat, hx, hy, hz);
}

void bBox(int cx, int cy, int cz, int sx, int sy, int sz, uint8_t mat) {
  int x0 = cx - sx / 2, x1 = cx + sx / 2, y0 = cy - sy / 2, y1 = cy + sy / 2, z0 = cz - sz / 2, z1 = cz + sz / 2;
  uint8_t v[8];
  for (int i = 0; i < 8; i++) v[i] = (uint8_t)bVert(i & 1 ? x1 : x0, i & 2 ? y1 : y0, i & 4 ? z1 : z0);
  const uint8_t F[6][4] = {{0, 2, 6, 4}, {1, 5, 7, 3}, {0, 4, 5, 1}, {2, 3, 7, 6}, {0, 1, 3, 2}, {4, 6, 7, 5}};   // -x +x -y +y -z +z
  for (int i = 0; i < 6; i++) {
    uint8_t idx[4] = {v[F[i][0]], v[F[i][1]], v[F[i][2]], v[F[i][3]]};
    bFace(idx, 4, mat, cx, cy, cz);
  }
}

void bFrustum(int cx, int cy, int cz, int r0, int r1, int h, int sides, uint8_t mat, int axis, bool capBottom) {
  if (sides > 8) sides = 8;
  float a0 = sides == 4 ? 0.7853982f : 0.0f;
  uint8_t bot[8], top[8]; uint8_t apex = 0;
  auto pt = [&](int k, int r, bool upper, int& x, int& y, int& z) {
    float a = a0 + 6.2831853f * k / sides;
    int u = (int)lroundf(cosf(a) * r), w = (int)lroundf(sinf(a) * r);
    if (axis == 1) { x = cx + u; z = cz + w; y = cy + (upper ? h : 0); }
    else           { x = cx + u; y = cy + w; z = cz + (upper ? h / 2 : -h / 2); }
  };
  int x, y, z;
  for (int k = 0; k < sides; k++) { pt(k, r0, false, x, y, z); bot[k] = (uint8_t)bVert(x, y, z); }
  if (r1 > 0) for (int k = 0; k < sides; k++) { pt(k, r1, true, x, y, z); top[k] = (uint8_t)bVert(x, y, z); }
  else { pt(0, 0, true, x, y, z); apex = (uint8_t)bVert(x, y, z); }
  int hx = cx, hy = axis == 1 ? cy + h / 2 : cy, hz = cz;
  for (int k = 0; k < sides; k++) {
    int k2 = (k + 1) % sides;
    if (r1 > 0) { uint8_t idx[4] = {bot[k], bot[k2], top[k2], top[k]}; bFace(idx, 4, mat, hx, hy, hz); }
    else        { uint8_t idx[3] = {bot[k], bot[k2], apex}; bFace(idx, 3, mat, hx, hy, hz); }
  }
  if (r1 > 0) bFace(top, sides, mat, hx, hy, hz);
  if (capBottom) bFace(bot, sides, mat, hx, hy, hz);
}

void bBipyramid(int cx, int cy, int cz, int r, int hTop, int hBot, int sides, uint8_t mat) {
  if (sides > 8) sides = 8;
  uint8_t ring[8];
  for (int k = 0; k < sides; k++) {
    float a = 0.5235988f + 6.2831853f * k / sides;
    ring[k] = (uint8_t)bVert(cx + (int)lroundf(cosf(a) * r), cy, cz + (int)lroundf(sinf(a) * r));
  }
  uint8_t t = (uint8_t)bVert(cx, cy + hTop, cz);
  uint8_t b = hBot > 0 ? (uint8_t)bVert(cx, cy - hBot, cz) : 0;
  for (int k = 0; k < sides; k++) {
    int k2 = (k + 1) % sides;
    uint8_t i1[3] = {ring[k], ring[k2], t};
    bFace(i1, 3, mat, cx, cy, cz);
    if (hBot > 0) { uint8_t i2[3] = {ring[k2], ring[k], b}; bFace(i2, 3, mat, cx, cy, cz); }
  }
}

void bGable(int cx, int cy, int cz, int w, int h, int l, uint8_t mat, bool ridgeX) {
  int x0 = cx - w / 2, x1 = cx + w / 2, z0 = cz - l / 2, z1 = cz + l / 2;
  uint8_t a = (uint8_t)bVert(x0, cy, z0), b = (uint8_t)bVert(x1, cy, z0), c = (uint8_t)bVert(x1, cy, z1), d = (uint8_t)bVert(x0, cy, z1);
  uint8_t r0, r1;
  int hx = cx, hy = cy + h / 3, hz = cz;
  if (!ridgeX) {
    r0 = (uint8_t)bVert(cx, cy + h, z0); r1 = (uint8_t)bVert(cx, cy + h, z1);
    { uint8_t i[4] = {a, d, r1, r0}; bFace(i, 4, mat, hx, hy, hz); }       // left slope
    { uint8_t i[4] = {b, r0, r1, c}; bFace(i, 4, mat, hx, hy, hz); }       // right slope
    { uint8_t i[3] = {a, r0, b}; bFace(i, 3, mat, hx, hy, hz); }           // front
    { uint8_t i[3] = {d, c, r1}; bFace(i, 3, mat, hx, hy, hz); }           // rear gable
  } else {
    r0 = (uint8_t)bVert(x0, cy + h, cz); r1 = (uint8_t)bVert(x1, cy + h, cz);
    { uint8_t i[4] = {a, b, r1, r0}; bFace(i, 4, mat, hx, hy, hz); }       // front slope (z-)
    { uint8_t i[4] = {d, r0, r1, c}; bFace(i, 4, mat, hx, hy, hz); }       // rear slope (z+)
    { uint8_t i[3] = {a, r0, d}; bFace(i, 3, mat, hx, hy, hz); }           // left gable
    { uint8_t i[3] = {b, c, r1}; bFace(i, 3, mat, hx, hy, hz); }           // right gable
  }
}

}  // namespace r3d
