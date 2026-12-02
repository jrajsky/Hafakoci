// 2D physics of boxes - Box2D-lite port. See phys2d.h.
// Based on Box2D-Lite (https://github.com/erincatto/box2d-lite):
//
// MIT License
//
// Copyright (c) 2019 Erin Catto
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
#pragma GCC optimize("O2")
#include "games/tower/phys2d.h"

namespace phys {

namespace {

inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y}; }
inline Vec operator-(Vec a) { return {-a.x, -a.y}; }
inline Vec operator*(float s, Vec a) { return {s * a.x, s * a.y}; }
inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y; }
inline float cross(Vec a, Vec b) { return a.x * b.y - a.y * b.x; }
inline Vec crossSV(float s, Vec a) { return {-s * a.y, s * a.x}; }
inline Vec crossVS(Vec a, float s) { return {s * a.y, -s * a.x}; }
inline float fabsf_(float a) { return a < 0 ? -a : a; }
inline float rot_mod(float r) { const float h = 1.5707963f; return r - roundf(r / h) * h; }   // into <-pi/4, pi/4>

struct Mat {                                    // rotation: col1 = body x axis, col2 = body y axis
  Vec c1, c2;
  explicit Mat(float a) { float c = cosf(a), s = sinf(a); c1 = {c, s}; c2 = {-s, c}; }
  Mat(Vec a, Vec b) : c1(a), c2(b) {}
  Mat transpose() const { return Mat({c1.x, c2.x}, {c1.y, c2.y}); }
  Vec operator*(Vec v) const { return {c1.x * v.x + c2.x * v.y, c1.y * v.x + c2.y * v.y}; }
  Mat operator*(const Mat& m) const { return Mat(*this * m.c1, *this * m.c2); }
  Mat abs() const { return Mat({fabsf_(c1.x), fabsf_(c1.y)}, {fabsf_(c2.x), fabsf_(c2.y)}); }
};

enum Axis { FACE_A_X, FACE_A_Y, FACE_B_X, FACE_B_Y };
enum { NO_EDGE = 0, EDGE1, EDGE2, EDGE3, EDGE4 };

union Feature {
  struct { uint8_t inEdge1, outEdge1, inEdge2, outEdge2; } e;
  uint32_t value;
};

struct ClipVertex { Vec v; Feature fp; };

void flip(Feature& fp) {
  uint8_t t = fp.e.inEdge1; fp.e.inEdge1 = fp.e.inEdge2; fp.e.inEdge2 = t;
  t = fp.e.outEdge1; fp.e.outEdge1 = fp.e.outEdge2; fp.e.outEdge2 = t;
}

int clipSegmentToLine(ClipVertex vOut[2], ClipVertex vIn[2], Vec normal, float offset, uint8_t clipEdge) {
  int numOut = 0;
  float d0 = dot(normal, vIn[0].v) - offset;
  float d1 = dot(normal, vIn[1].v) - offset;
  if (d0 <= 0.0f) vOut[numOut++] = vIn[0];
  if (d1 <= 0.0f) vOut[numOut++] = vIn[1];
  if (d0 * d1 < 0.0f) {
    float interp = d0 / (d0 - d1);
    vOut[numOut].v = vIn[0].v + interp * (vIn[1].v - vIn[0].v);
    if (d0 > 0.0f) {
      vOut[numOut].fp = vIn[0].fp;
      vOut[numOut].fp.e.inEdge1 = clipEdge;
      vOut[numOut].fp.e.inEdge2 = NO_EDGE;
    } else {
      vOut[numOut].fp = vIn[1].fp;
      vOut[numOut].fp.e.outEdge1 = clipEdge;
      vOut[numOut].fp.e.outEdge2 = NO_EDGE;
    }
    ++numOut;
  }
  return numOut;
}

void computeIncidentEdge(ClipVertex c[2], Vec h, Vec pos, const Mat& rot, Vec normal) {
  Mat rotT = rot.transpose();
  Vec n = -(rotT * normal);
  Vec nAbs = {fabsf_(n.x), fabsf_(n.y)};
  c[0].fp.value = c[1].fp.value = 0;
  if (nAbs.x > nAbs.y) {
    if (n.x > 0.0f) {
      c[0].v = {h.x, -h.y}; c[0].fp.e.inEdge2 = EDGE3; c[0].fp.e.outEdge2 = EDGE4;
      c[1].v = {h.x, h.y};  c[1].fp.e.inEdge2 = EDGE4; c[1].fp.e.outEdge2 = EDGE1;
    } else {
      c[0].v = {-h.x, h.y};  c[0].fp.e.inEdge2 = EDGE1; c[0].fp.e.outEdge2 = EDGE2;
      c[1].v = {-h.x, -h.y}; c[1].fp.e.inEdge2 = EDGE2; c[1].fp.e.outEdge2 = EDGE3;
    }
  } else {
    if (n.y > 0.0f) {
      c[0].v = {h.x, h.y};  c[0].fp.e.inEdge2 = EDGE4; c[0].fp.e.outEdge2 = EDGE1;
      c[1].v = {-h.x, h.y}; c[1].fp.e.inEdge2 = EDGE1; c[1].fp.e.outEdge2 = EDGE2;
    } else {
      c[0].v = {-h.x, -h.y}; c[0].fp.e.inEdge2 = EDGE2; c[0].fp.e.outEdge2 = EDGE3;
      c[1].v = {h.x, -h.y};  c[1].fp.e.inEdge2 = EDGE3; c[1].fp.e.outEdge2 = EDGE4;
    }
  }
  c[0].v = pos + rot * c[0].v;
  c[1].v = pos + rot * c[1].v;
}

int collide(Contact* contacts, const Body& A, const Body& B) {
  Vec hA = 0.5f * A.size, hB = 0.5f * B.size;
  Mat rotA(A.rot), rotB(B.rot);
  Mat rotAT = rotA.transpose(), rotBT = rotB.transpose();
  Vec dp = B.pos - A.pos;
  Vec dA = rotAT * dp, dB = rotBT * dp;
  Mat C = rotAT * rotB;
  Mat absC = C.abs();
  Mat absCT = absC.transpose();

  Vec absdA = {fabsf_(dA.x), fabsf_(dA.y)}, absdB = {fabsf_(dB.x), fabsf_(dB.y)};
  Vec faceA = absdA - hA - absC * hB;
  if (faceA.x > 0.0f || faceA.y > 0.0f) return 0;
  Vec faceB = absdB - absCT * hA - hB;
  if (faceB.x > 0.0f || faceB.y > 0.0f) return 0;

  Axis axis = FACE_A_X;
  float separation = faceA.x;
  Vec normal = dA.x > 0.0f ? rotA.c1 : -rotA.c1;
  const float relativeTol = 0.95f, absoluteTol = 0.01f;
  if (faceA.y > relativeTol * separation + absoluteTol * hA.y) {
    axis = FACE_A_Y; separation = faceA.y; normal = dA.y > 0.0f ? rotA.c2 : -rotA.c2;
  }
  if (faceB.x > relativeTol * separation + absoluteTol * hB.x) {
    axis = FACE_B_X; separation = faceB.x; normal = dB.x > 0.0f ? rotB.c1 : -rotB.c1;
  }
  if (faceB.y > relativeTol * separation + absoluteTol * hB.y) {
    axis = FACE_B_Y; separation = faceB.y; normal = dB.y > 0.0f ? rotB.c2 : -rotB.c2;
  }

  Vec frontNormal, sideNormal;
  ClipVertex incident[2];
  float front, negSide, posSide;
  uint8_t negEdge, posEdge;
  switch (axis) {
    case FACE_A_X: {
      frontNormal = normal; front = dot(A.pos, frontNormal) + hA.x;
      sideNormal = rotA.c2; float side = dot(A.pos, sideNormal);
      negSide = -side + hA.y; posSide = side + hA.y; negEdge = EDGE3; posEdge = EDGE1;
      computeIncidentEdge(incident, hB, B.pos, rotB, frontNormal);
      break;
    }
    case FACE_A_Y: {
      frontNormal = normal; front = dot(A.pos, frontNormal) + hA.y;
      sideNormal = rotA.c1; float side = dot(A.pos, sideNormal);
      negSide = -side + hA.x; posSide = side + hA.x; negEdge = EDGE2; posEdge = EDGE4;
      computeIncidentEdge(incident, hB, B.pos, rotB, frontNormal);
      break;
    }
    case FACE_B_X: {
      frontNormal = -normal; front = dot(B.pos, frontNormal) + hB.x;
      sideNormal = rotB.c2; float side = dot(B.pos, sideNormal);
      negSide = -side + hB.y; posSide = side + hB.y; negEdge = EDGE3; posEdge = EDGE1;
      computeIncidentEdge(incident, hA, A.pos, rotA, frontNormal);
      break;
    }
    default: {
      frontNormal = -normal; front = dot(B.pos, frontNormal) + hB.y;
      sideNormal = rotB.c1; float side = dot(B.pos, sideNormal);
      negSide = -side + hB.x; posSide = side + hB.x; negEdge = EDGE2; posEdge = EDGE4;
      computeIncidentEdge(incident, hA, A.pos, rotA, frontNormal);
      break;
    }
  }

  ClipVertex clip1[2], clip2[2];
  if (clipSegmentToLine(clip1, incident, -sideNormal, negSide, negEdge) < 2) return 0;
  if (clipSegmentToLine(clip2, clip1, sideNormal, posSide, posEdge) < 2) return 0;

  int n = 0;
  for (int i = 0; i < 2; ++i) {
    float sep = dot(frontNormal, clip2[i].v) - front;
    if (sep <= 0) {
      contacts[n].separation = sep;
      contacts[n].normal = normal;
      contacts[n].pos = clip2[i].v - sep * frontNormal;
      contacts[n].feature = clip2[i].fp.value;
      if (axis == FACE_B_X || axis == FACE_B_Y) { Feature f; f.value = contacts[n].feature; flip(f); contacts[n].feature = f.value; }
      contacts[n].Pn = contacts[n].Pt = contacts[n].Pnb = 0;
      ++n;
    }
  }
  return n;
}

void preStep(Arbiter& a, Body* bodies, float invDt, float allowedPenetration, float biasFactor) {
  Body &b1 = bodies[a.a], &b2 = bodies[a.b];
  for (int i = 0; i < a.n; ++i) {
    Contact& c = a.c[i];
    Vec r1 = c.pos - b1.pos, r2 = c.pos - b2.pos;
    float rn1 = dot(r1, c.normal), rn2 = dot(r2, c.normal);
    float kNormal = b1.invMass + b2.invMass + b1.invI * (dot(r1, r1) - rn1 * rn1) + b2.invI * (dot(r2, r2) - rn2 * rn2);
    c.massNormal = 1.0f / kNormal;
    Vec tangent = crossVS(c.normal, 1.0f);
    float rt1 = dot(r1, tangent), rt2 = dot(r2, tangent);
    float kTangent = b1.invMass + b2.invMass + b1.invI * (dot(r1, r1) - rt1 * rt1) + b2.invI * (dot(r2, r2) - rt2 * rt2);
    c.massTangent = 1.0f / kTangent;
    float pen = c.separation + allowedPenetration;
    c.bias = -biasFactor * invDt * (pen < 0 ? pen : 0);
    Vec P = c.Pn * c.normal + c.Pt * tangent;            // warm start
    b1.vel = b1.vel - b1.invMass * P; b1.angVel -= b1.invI * cross(r1, P);
    b2.vel = b2.vel + b2.invMass * P; b2.angVel += b2.invI * cross(r2, P);
  }
}

void applyImpulse(Arbiter& a, Body* bodies) {
  Body &b1 = bodies[a.a], &b2 = bodies[a.b];
  for (int i = 0; i < a.n; ++i) {
    Contact& c = a.c[i];
    c.r1 = c.pos - b1.pos; c.r2 = c.pos - b2.pos;
    Vec dv = b2.vel + crossSV(b2.angVel, c.r2) - b1.vel - crossSV(b1.angVel, c.r1);
    float vn = dot(dv, c.normal);
    float dPn = c.massNormal * (-vn + c.bias);
    float Pn0 = c.Pn;
    c.Pn = Pn0 + dPn > 0 ? Pn0 + dPn : 0;
    dPn = c.Pn - Pn0;
    Vec Pn = dPn * c.normal;
    b1.vel = b1.vel - b1.invMass * Pn; b1.angVel -= b1.invI * cross(c.r1, Pn);
    b2.vel = b2.vel + b2.invMass * Pn; b2.angVel += b2.invI * cross(c.r2, Pn);

    dv = b2.vel + crossSV(b2.angVel, c.r2) - b1.vel - crossSV(b1.angVel, c.r1);
    Vec tangent = crossVS(c.normal, 1.0f);
    float vt = dot(dv, tangent);
    float dPt = c.massTangent * (-vt);
    float maxPt = a.friction * c.Pn;
    float old = c.Pt;
    float np = old + dPt;
    c.Pt = np < -maxPt ? -maxPt : np > maxPt ? maxPt : np;
    dPt = c.Pt - old;
    Vec Pt = dPt * tangent;
    b1.vel = b1.vel - b1.invMass * Pt; b1.angVel -= b1.invI * cross(c.r1, Pt);
    b2.vel = b2.vel + b2.invMass * Pt; b2.angVel += b2.invI * cross(c.r2, Pt);
  }
}

}  // namespace

void Body::set(Vec sz, float m) {
  size = sz; mass = m;
  if (m < 1e8f) { invMass = 1.0f / m; I = m * (sz.x * sz.x + sz.y * sz.y) / 12.0f; invI = 1.0f / I; }
  else { invMass = 0; I = 1e30f; invI = 0; }
}

int World::add(Vec pos, Vec size, float mass, float friction, uint8_t kind) {
  int i = -1;
  for (int k = 0; k < nBody; k++) if (!body[k].alive) { i = k; break; }
  if (i < 0) { if (nBody >= MAX_BODIES) return -1; i = nBody++; }
  Body& b = body[i];
  b.pos = pos; b.vel = {0, 0}; b.rot = 0; b.angVel = 0;
  b.friction = friction; b.kind = kind; b.alive = true; b.restT = 0; b.unstableT = 0; b.life = 0; b.asleep = false;
  b.set(size, mass);
  return i;
}

void World::remove(int i) {
  body[i].alive = false;
  for (int k = 0; k < nArb;) {
    if (arb[k].a == i || arb[k].b == i) arb[k] = arb[--nArb]; else k++;
  }
}

void World::step(float dt) {
  float invDt = dt > 0 ? 1.0f / dt : 0;

  // coarse pair tests + arbiter rebuild (keeps the impulses by contact "feature")
  for (int i = 0; i < nBody; i++) {
    if (!body[i].alive) continue;
    for (int j = i + 1; j < nBody; j++) {
      if (!body[j].alive || (body[i].invMass == 0 && body[j].invMass == 0)) continue;
      Body &bi = body[i], &bj = body[j];
      if ((bi.asleep || bi.invMass == 0) && (bj.asleep || bj.invMass == 0)) continue;     // both at rest: the arbiter stays unchanged
      float dx = bj.pos.x - bi.pos.x, dy = bj.pos.y - bi.pos.y;
      float rr = 0.5f * (fabsf_(bi.size.x) + fabsf_(bi.size.y) + fabsf_(bj.size.x) + fabsf_(bj.size.y));
      int k = -1;
      for (int q = 0; q < nArb; q++) if (arb[q].a == i && arb[q].b == j) { k = q; break; }
      Contact nc[2];
      int nn = (dx * dx + dy * dy < rr * rr) ? collide(nc, bi, bj) : 0;
      if (nn > 0) {
        if (k < 0) { if (nArb >= MAX_ARBITERS) continue; k = nArb++; arb[k].a = i; arb[k].b = j; arb[k].n = 0; }
        Arbiter& a = arb[k];
        Contact merged[2];
        for (int m = 0; m < nn; m++) {
          merged[m] = nc[m];
          for (int o = 0; o < a.n; o++)
            if (a.c[o].feature == nc[m].feature) { merged[m].Pn = a.c[o].Pn; merged[m].Pt = a.c[o].Pt; merged[m].Pnb = a.c[o].Pnb; break; }
        }
        for (int m = 0; m < nn; m++) a.c[m] = merged[m];
        a.n = nn;
        a.friction = sqrtf(bi.friction * bj.friction);
      } else if (k >= 0) {
        arb[k] = arb[--nArb];
      }
    }
  }

  // islands (connected contacts of dynamic bodies): an island is either all awake or all asleep; a touch of an awake body wakes the whole island
  uint8_t par[MAX_BODIES];
  for (int i = 0; i < nBody; i++) par[i] = i;
  auto find = [&](int x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; };
  for (int q = 0; q < nArb; q++)
    if (arb[q].n && body[arb[q].a].invMass != 0 && body[arb[q].b].invMass != 0) par[find(arb[q].a)] = find(arb[q].b);
  bool awakeIsland[MAX_BODIES] = {};
  for (int i = 0; i < nBody; i++) if (body[i].alive && body[i].invMass != 0 && !body[i].asleep) awakeIsland[find(i)] = true;
  for (int i = 0; i < nBody; i++)
    if (body[i].alive && body[i].asleep && awakeIsland[find(i)]) { body[i].asleep = false; body[i].restT = 0; }

  const float ld = 1.0f - linDamp * dt, ad = 1.0f - angDamp * dt;
  for (int i = 0; i < nBody; i++) {
    Body& b = body[i];
    if (!b.alive || b.invMass == 0 || b.asleep) continue;
    b.vel = ld * (b.vel + dt * gravity);
    b.angVel *= ad;
  }
  auto idle = [&](const Arbiter& a) {
    const Body &x = body[a.a], &y = body[a.b];
    return (x.asleep || x.invMass == 0) && (y.asleep || y.invMass == 0);
  };
  for (int i = 0; i < nArb; i++) if (!idle(arb[i])) preStep(arb[i], body, invDt, allowedPen, biasFactor);
  for (int it = 0; it < iterations; it++)
    for (int i = 0; i < nArb; i++) if (!idle(arb[i])) applyImpulse(arb[i], body);
  for (int i = 0; i < nBody; i++) {
    Body& b = body[i];
    if (!b.alive) continue;
    if (b.invMass != 0 && !b.asleep) {
      float v2 = b.vel.x * b.vel.x + b.vel.y * b.vel.y;
      if (v2 > maxSpeed * maxSpeed) { float k = maxSpeed / sqrtf(v2); b.vel.x *= k; b.vel.y *= k; v2 = maxSpeed * maxSpeed; }
      // angle from the nearest horizontal / vertical position: a tilted box "hangs on a corner" and must neither fall asleep nor hang (unrealistic);
      // when it almost stands tilted, it gets a nudge towards lying flat
      float rm = rot_mod(b.rot);
      bool flat = fabsf_(rm) < 0.2f, slow = v2 < restV * restV && fabsf_(b.angVel) < restW;
      if (restV > 0 && slow && flat) b.restT += dt; else b.restT = 0;
      if (restV > 0 && slow && !flat) {
        b.unstableT += dt;
        if (b.unstableT > 0.25f) { b.angVel += rm > 0 ? -0.9f : 0.9f; b.unstableT = 0; }
      } else b.unstableT = 0;
    }
    b.pos = b.pos + dt * b.vel;
    b.rot += dt * b.angVel;
  }

  // sleeping: an island whose bodies all touch and have stood still long enough starts to sleep
  bool blocked[MAX_BODIES] = {};
  bool touch[MAX_BODIES] = {};
  for (int q = 0; q < nArb; q++) if (arb[q].n) { touch[arb[q].a] = true; touch[arb[q].b] = true; }
  for (int i = 0; i < nBody; i++) {
    const Body& b = body[i];
    if (!b.alive || b.invMass == 0) continue;
    if (!touch[i] || (!b.asleep && b.restT < restTime)) blocked[find(i)] = true;
  }
  for (int i = 0; i < nBody; i++) {
    Body& b = body[i];
    if (b.alive && b.invMass != 0 && !b.asleep && !blocked[find(i)]) { b.asleep = true; b.vel = {0, 0}; b.angVel = 0; }
  }
}

}  // namespace phys
