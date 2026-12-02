// Host test of the box physics: a tower of 6 boxes, another one falls from above; measures how long it takes everything to settle (speed < 0.3)
// and how large the jitter is after 1 s. For tuning the World parameters (iterations, damping, bias).
// g++ -O2 -std=c++17 -Isrc tools/host/phys_host.cpp src/games/tower/phys2d.cpp -o phys_host
#include <cstdio>
#include <cstdlib>
#include "games/tower/phys2d.h"
using namespace phys;

struct Cfg { const char* name; int it; float dt, ld, ad, maxS, rv, rw, bf, ap; };

static float settle(const Cfg& c, float drop, int seed, float* wob) {
  srand(seed);
  World w; w.iterations = c.it; w.linDamp = c.ld; w.angDamp = c.ad; w.maxSpeed = c.maxS; w.restV = c.rv; w.restW = c.rw;
  w.biasFactor = c.bf; w.allowedPen = c.ap; w.gravity = {0, 12};
  w.add({9, 15}, {5.5f, 1.0f}, 1e9f, 0.7f);
  float top = 14.5f;
  for (int i = 0; i < 6; i++) { float h = 0.9f + (rand() % 7) * 0.1f, wd = 2.4f + (rand() % 12) * 0.1f; w.add({9 + ((rand() % 7) - 3) * 0.08f, top - h / 2}, {wd, h}, wd * h, 0.6f); top -= h; }
  for (int s = 0; s < (int)(2 / c.dt); s++) w.step(c.dt);                      // settle
  float h = 0.9f + (rand() % 7) * 0.1f, wd = 2.4f + (rand() % 12) * 0.1f;
  w.add({9.0f + ((rand() % 5) - 2) * 0.08f, top - drop}, {wd, h}, wd * h, 0.6f);
  float last = 0, maxMove = 0;
  for (int s = 0; s < (int)(8 / c.dt); s++) {
    w.step(c.dt);
    float mv = 0;
    for (int i = 1; i < w.nBody; i++) { const Body& b = w.body[i]; if (!b.alive || b.pos.y > 16) continue; float v = fabsf(b.vel.x) + fabsf(b.vel.y) + 0.5f * fabsf(b.angVel); if (v > mv) mv = v; }
    if (mv > 0.3f) last = (s + 1) * c.dt;
    if (s * c.dt > 1.0f && mv > maxMove) maxMove = mv;
  }
  *wob = maxMove;
  return last;
}

int main() {
  Cfg cfg[] = {
    {"original 4it",            4, 1 / 45.f, 0, 0, 1e9f, 0, 0, 0.2f, 0.01f},
    {"new default (game)",     4, 1 / 45.f, 0.8f, 3, 12, 0.3f, 0.3f, 0.1f, 0.05f},
  };
  for (auto& c : cfg) {
    float sum = 0, wsum = 0, worst = 0;
    const int N = 12;
    for (int sd = 1; sd <= N; sd++) { float wob; float t = settle(c, 6, sd, &wob); sum += t; wsum += wob; if (t > worst) worst = t; }
    {                                                                      // overhang: a box with its centre 0.3 units beyond the edge of the board MUST fall
      World w; w.iterations = c.it; w.linDamp = c.ld; w.angDamp = c.ad; w.maxSpeed = c.maxS; w.restV = c.rv; w.restW = c.rw;
      w.biasFactor = c.bf; w.allowedPen = c.ap; w.gravity = {0, 12};
      w.add({9, 15}, {5.5f, 1.0f}, 1e9f, 0.7f);
      w.add({9 + 2.75f + 0.3f, 14.0f}, {2.0f, 1.0f}, 2.0f, 0.6f);
      for (int s = 0; s < 8 * 45; s++) w.step(c.dt);
      printf("  overhang: y=%.1f (%s)\n", w.body[1].pos.y, w.body[1].pos.y > 16 ? "fell" : "STAYED HANGING");
    }
    printf("%-24s settling: mean %.2f s, worst %.2f s, jitter after 1 s: %.2f\n", c.name, sum / N, worst, wsum / N);
  }
}
