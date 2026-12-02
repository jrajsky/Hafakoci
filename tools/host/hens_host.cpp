// Preview of the "Hens" minigame (Slepice) on the PC with an autoplayer (herds the farthest hen to the gate):
//   g++ -O2 -std=c++17 -Itools/sand_proto -Isrc tools/host/hens_host.cpp src/games/hens/hens_core.cpp -o /tmp/hens_host
//   /tmp/hens_host out.bin level seed every [speed px/s = 28] [bark every N steps = 0]
// The frames are converted by tools/host/road_view.py. Prints the time to the end and the stars (checks that the level can be finished).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "games/hens/hens_core.h"

int main(int argc, char** argv) {
  if (argc < 5) { fprintf(stderr, "usage: hens_host out.bin level seed every [speed] [bark]\n"); return 1; }
  FILE* f = fopen(argv[1], "wb");
  int level = atoi(argv[2]), every = atoi(argv[4]), barkN = argc > 6 ? atoi(argv[6]) : 0;
  float speed = argc > 5 ? atof(argv[5]) : 28;
  hens::init(level, (uint32_t)atoi(argv[3]));
  uint8_t buf[2048];
  int t = 0; uint32_t all = 0;
  for (; t < 9000 && !hens::finished(); t++) {
    float gx, gy, dx, dy; hens::gatePos(gx, gy); hens::dogPos(dx, dy);
    int best = -1; float bd = -1, bx = 0, by = 0;
    for (int i = 0; i < hens::henCount(); i++) { float x, y; if (hens::henOut(i, x, y)) { float d = hypotf(x - gx, y - gy); if (d > bd) { bd = d; best = i; bx = x; by = y; } } }
    int tx = 0, ty = 0;
    if (best >= 0) {
      float ux = bx - gx, uy = by - gy, ul = hypotf(ux, uy);
      float px = bx + ux / ul * 16, py = by + uy / ul * 16;          // the spot behind the hen (seen from the gate)
      float along = ((dx - bx) * ux + (dy - by) * uy) / ul, side = ((dx - bx) * -uy + (dy - by) * ux) / ul;
      if (along < 8) { float sg = side >= 0 ? 1 : -1; px = bx - uy / ul * 24 * sg + ux / ul * 6; py = by + ux / ul * 24 * sg + uy / ul * 6; }   // first go around the hen
      float vx = px - dx, vy = py - dy, vl = hypotf(vx, vy);
      float sp = vl > 12 ? speed : speed * 0.5f;
      if (vl > 1) { tx = (int)(vx / vl * sp / 190 * 256 + (vx > 0 ? 9 : -9)); ty = (int)(vy / vl * sp / 190 * 256 + (vy > 0 ? 9 : -9)); }
    }
    all |= hens::step(tx, ty, barkN && t % barkN == barkN - 1);
    if (t % every == 0) { hens::draw(buf); fwrite(buf, 1, 2048, f); }
  }
  hens::draw(buf); fwrite(buf, 1, 2048, f);
  fclose(f);
  printf("level %d: end after %.1f s, stars %d, events 0x%x\n", level, t * hens::TICK_MS / 1000.0, hens::stars(), all);
}
