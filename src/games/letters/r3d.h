// Small 3D engine for a 1-bit 128x128 display (SH1107 page layout: byte = 8 vertical pixels, index = (y>>3)*128 + x, bit = y&7).
// No Arduino and no float in drawing (can also be built on the host, see tools/host/road3d_host.cpp). Fixed point:
//  - world / camera in cm (int32), 16-bit angles (65536 = full circle), Q14 matrices
//  - projection to Q4 pixels (1/16 px), convex polygons filled by a scanline algorithm with a pattern (Bayer dithering = shade)
//  - hidden surface: painter's algorithm (order given by the caller), back faces are discarded, polygons are clipped by the near plane
//  - models: low-poly meshes (V3/Face/Edge) assembled at run time with bXxx() "builders"; a face has a normal (lighting) and a material
#pragma once
#include <stdint.h>

namespace r3d {

constexpr int SCR = 128;
typedef uint16_t Ang;                          // 65536 = 360 degrees

int sinq(Ang a);                               // Q14
int cosq(Ang a);

struct Mat3 { int32_t m[9]; };                 // row-major, Q14, v' = M v
Mat3 matIdent();
Mat3 matRotY(Ang a);                           // rotation about the vertical axis (forward = (sin a, cos a) in the x,z plane)
Mat3 matRotX(Ang a);                           // pitch: positive angle = nose down
Mat3 matRotZ(Ang a);                           // roll to the side
Mat3 matMul(const Mat3& a, const Mat3& b);     // a*b (b first, then a)

// --- meshes ---------------------------------------------------------------------------------------
struct V3 { int16_t x, y, z; };
struct Face { uint8_t n, mat; uint8_t v[8]; int8_t nx, ny, nz; };      // normal Q7 pointing out of the solid
struct Edge { uint8_t a, b, face, col; };      // "imprint" on a face (bricks, letter): drawn only when the face is visible. col: 0 black, 1 white, +2 = thick
struct Mesh { const V3* v; const Face* f; const Edge* e; uint8_t nv, nf, ne; };

// materials: range of the grey level (0 black .. 16 white) by lighting + outline colour (0 none, 1 white, 2 black)
enum Mat : uint8_t {
  M_LEAF, M_LEAF_D, M_TRUNK, M_HOUSE, M_ROOF, M_BRICK, M_DOG, M_DARK, M_WHITE, M_BLACK, M_COIN, M_WOOD, M_HAY, M_MOUNT,
  M_DOOR, M_FLOWER, M_STONE, M_COUNT
};

// --- builder (one mesh = bBegin ... bEnd; model coordinates in cm, x right, y up, z forward) ---------------
void bBegin();
int  bVert(int x, int y, int z);
void bFace(const uint8_t* idx, int n, uint8_t mat, int hx, int hy, int hz);   // hx..hz = a point inside the solid (orients the normal)
void bEdge(int a, int b, int face, int col);
int  bFaceCount();
Mesh bEnd();
void bBox(int cx, int cy, int cz, int sx, int sy, int sz, uint8_t mat);                  // centred box
void bFrustum(int cx, int cy, int cz, int r0, int r1, int h, int sides, uint8_t mat, int axis = 1, bool capBottom = false);
                                                                                           // truncated cone / cylinder (sides<=8; faces 0..sides-1 = side, then top and (capBottom) bottom base); axis 1 = vertical (base at cy), 2 = horizontal along z (centred, top = z+)
void bBipyramid(int cx, int cy, int cz, int r, int hTop, int hBot, int sides, uint8_t mat);   // tree / bush crown
void bGable(int cx, int cy, int cz, int w, int h, int l, uint8_t mat, bool ridgeX = false);   // gable roof: base w x l at cy, ridge along z (ridgeX = along x)
void bQuad(int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int x3, int y3, int z3, uint8_t mat, int hx, int hy, int hz);

// --- drawing -----------------------------------------------------------------------------------
void begin(uint8_t* buf);                      // target buffer (not cleared)
void setCamera(int32_t x, int32_t y, int32_t z, Ang yaw, int horizon, int focal);
void tiltCamera(Ang pitch, Ang roll);          // after setCamera: pitch (+ = nose down) and roll (+ = image counter-clockwise)
void clear(bool white = false);
void fillRows(int y0, int y1, int level);     // horizontal band of the screen (0 black .. 16 white)
// model->world = matrix `model` (Q14) + offset w*, scale Q8 (256 = 1:1)
void drawMesh(const Mesh& m, const Mat3& model, int32_t wx, int32_t wy, int32_t wz, int scale = 256);
void drawPolyW(const int32_t (*pts)[3], int n, int level, int outline);   // planar polygon in world coordinates (ground)
void drawLineW(const int32_t* a, const int32_t* b, int col);               // col as in Edge
void drawDiscW(int32_t cx, int32_t cy, int32_t cz, int r, int level);       // horizontal disc (shadow) in the world
bool projectW(int32_t wx, int32_t wy, int32_t wz, int& sx, int& sy, int32_t& z);   // world point -> pixel + depth (false = behind the camera)
int32_t depthOf(int32_t wx, int32_t wy, int32_t wz);   // depth of a point in camera space (ordering parts)
int  lastFaces();                              // number of polygons drawn in the last frame (measurement)

}  // namespace r3d
