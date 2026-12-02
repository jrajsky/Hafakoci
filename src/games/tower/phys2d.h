#pragma once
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
// Small 2D physics engine for boxes (Box2D-lite port): rectangle-rectangle collision with edge clipping, accumulated impulses,
// warm starting, friction. World units (1 unit = a few px, the game decides). The y axis points DOWN (like on the display),
// gravity is positive in y. Static body = invMass 0.
#include <stdint.h>
#include <math.h>

namespace phys {

struct Vec { float x, y; };

struct Body {
  Vec pos, vel;
  float rot, angVel;                 // angle (rad) and angular velocity
  Vec size;                          // width, height
  float friction, mass, invMass, I, invI;
  float restT;                       // how long the body has been at rest (s)
  float unstableT;                   // how long it has stood tilted and almost still (s): after a while it gets "helped" to fall
  float life;                        // free field for the game (e.g. time lying on the floor)
  bool alive, asleep;                // asleep = at rest (not simulated until something touches it)
  uint8_t kind;                      // for the game (appearance)
  void set(Vec sz, float m);         // m >= 1e8 = static
};

constexpr int MAX_BODIES = 16;
constexpr int MAX_ARBITERS = 64;

struct Contact {
  Vec pos, normal, r1, r2;
  float separation, Pn, Pt, Pnb, massNormal, massTangent, bias;
  uint32_t feature;
};

struct Arbiter {
  uint8_t a, b;
  int n;
  Contact c[2];
  float friction;
};

struct World {
  Body body[MAX_BODIES];
  int nBody = 0;
  Arbiter arb[MAX_ARBITERS];
  int nArb = 0;
  Vec gravity = {0, 12};
  int iterations = 4;
  float linDamp = 0.8f, angDamp = 3.0f;     // damping (1/s) of velocity and rotation: calms the jitter
  float biasFactor = 0.1f, allowedPen = 0.05f;   // penetration correction (Baumgarte) and allowed penetration
  float maxSpeed = 12.0f;              // body speed cap (units/s): softer impact
  float restV = 0.3f, restW = 0.3f, restTime = 0.5f;   // below this (speed, rotation) for restTime a touching body is "at rest" and stops completely

  void clear() { nBody = 0; nArb = 0; }
  int add(Vec pos, Vec size, float mass, float friction = 0.6f, uint8_t kind = 0);   // returns the index, -1 = full
  void remove(int i);                // marks as dead (alive = false) and drops the arbiters
  void step(float dt);
};

}  // namespace phys
