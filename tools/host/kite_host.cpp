// Preview of the "Kite" minigame (Drak) on the PC with an autoplayer (stays in rising streams, hops from one to the next, collects
// the bows beside them; it does not avoid birds, sinking streams and rain). Checks that the level can be finished, and frames for checking the look.
//   g++ -O2 -std=c++17 -Wall -Itools/sand_proto -Isrc tools/host/kite_host.cpp src/games/kite/kite_core.cpp -o /tmp/kite_host
//   /tmp/kite_host level seed [mode = auto] [out.bin from to every]
// mode: auto = autoplayer, none = no input (the kite should hang low, it cannot be won without tilting).
// from/to/every = range of steps (33 ms) and how often to save a frame; the frames are converted by tools/host/road_view.py out.bin out.png 3 4.
// The environment variable KITE_TRACE=1 prints the state every second. Prints the time to the end, bows, falls and stars; return code 0 = won, 1 = not finished (within the 400 s limit).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "games/kite/kite_core.h"

using namespace kite;

namespace {

float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

struct Ctl { int tx; bool dive; };
float dbgTx, dbgTy;

// Autoplayer: picks the highest rising stream that can be reached from the current height and stays on its axis;
// when a bow is a little above it, it flies out for it and returns.
Ctl autoPlay(const View& v) {
  if (v.mode != 0) return {0, false};
  int best = -1, fb = -1;
  for (int i = 0; i < v.nSt; i++) {
    if (v.sDir[i] <= 0) continue;
    float dist = fabsf(v.sX[i] - v.kx), margin = 8 + dist * v.sinkN / 25.0f;
    if (v.ky < v.sY0[i] && (fb < 0 || dist < fabsf(v.sX[fb] - v.kx)) && v.ky > v.sY1[i]) fb = i;
    bool inside = dist < v.sHalf[i];
    if (!v.sOn[i] || (!inside && v.sLeft[i] < 3.0f) || v.ky > v.sY0[i] - margin || v.ky < v.sY1[i] + 3) continue;
    if (best < 0 || v.sY1[i] < v.sY1[best]) best = i;
  }
  if (best < 0) best = fb;
  static int held = -1, heldT = 0;             // hold the chosen stream for a while (so it does not flicker between two)
  if (held >= 0 && held < v.nSt && heldT > 0 && v.sOn[held] && v.ky < v.sY0[held] - 4 && v.ky > v.sY1[held] + 3) { best = held; heldT--; }
  else { held = best; heldT = 45; }
  float tgx = best >= 0 ? v.sX[best] : v.kx;
  bool dive = false;
  int bw = -1;
  for (int i = 0; i < v.nBows; i++) if (!v.bowGot[i] && (bw < 0 || v.bowY[i] > v.bowY[bw])) bw = i;
  if (bw >= 0) {
    float dist = fabsf(v.bowX[bw] - v.kx), above = v.bowY[bw] - v.ky;
    if (dist < 70 && above > 2 + dist * v.sinkN / 35.0f && above < 34) { tgx = v.bowX[bw]; dive = dist < 9 && above > 10; }
  }
  if (v.tree && v.ky > v.crownY - 45) tgx = fminf(tgx, v.treeX - 32);
  dbgTx = tgx; dbgTy = best >= 0 ? v.sY1[best] : 0;
  // tilt: PD controller for the horizontal position, the wind is compensated
  float ades = clampf(3.0f * (tgx - v.kx) - 3.2f * v.vx, -60, 60);
  float tf = clampf((ades - 1.4f * (20.0f * v.wind - v.vx)) / 70.0f, -1, 1);
  int tx = fabsf(tf) < 0.03f ? 0 : (int)((tf > 0 ? 1 : -1) * (12 + fabsf(tf) * 68));
  return {tx, dive};
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) { fprintf(stderr, "usage: kite_host level seed [auto|none] [out.bin from to every]\n"); return 1; }
  int level = atoi(argv[1]);
  uint32_t seed = (uint32_t)atoi(argv[2]);
  const char* mode = argc > 3 ? argv[3] : "auto";
  FILE* f = argc > 7 ? fopen(argv[4], "wb") : nullptr;
  int from = argc > 7 ? atoi(argv[5]) : 0, to = argc > 7 ? atoi(argv[6]) : 0, every = argc > 7 ? atoi(argv[7]) : 1;
  init(level, seed);
  uint8_t buf[2048];
  if (getenv("KITE_TRACE")) {                  // stream listing: direction, centre at the kite height, bottom and top (world y)
    View v; view(v);
    for (int i = 0; i < v.nSt; i++) printf("stream %2d: %s x=%.0f y %.0f..%.0f width %.0f\n", i, v.sDir[i] > 0 ? "rises" : "sinks", v.sX[i], v.sY0[i], v.sY1[i], v.sHalf[i] * 2);
  }
  int t = 0, nBird = 0, nWire = 0, nSnag = 0, nRain = 0;
  uint32_t all = 0;
  int limit = 400 * 1000 / TICK_MS;
  float minY = 1e9f, maxY = -1e9f;
  for (; t < limit && !finished(); t++) {
    View v;
    view(v);
    Ctl c{0, false};
    if (!strcmp(mode, "auto")) c = autoPlay(v);
    uint32_t ev = step(c.tx, c.dive);
    all |= ev;
    nBird += !!(ev & EV_BIRD); nWire += !!(ev & EV_WIRE); nSnag += !!(ev & EV_SNAG); nRain += !!(ev & EV_RAIN);
    view(v);
    if (getenv("KITE_TRACE") && t % 30 == 0) printf("t=%5.1f k=(%.0f,%.0f) v=(%.0f,%.0f) len=%.0f hand=%.0f mode=%d tx=%d dive=%d ev=%x got=%d tgt=(%.0f,%.0f)\n", t * 0.033, v.kx, v.ky, v.vx, v.vy, v.len, v.hx, v.mode, c.tx, c.dive, ev, bowsGot(), dbgTx, dbgTy);
    if (std::isnan(v.kx) || std::isnan(v.ky)) { printf("NaN in the kite!\n"); return 2; }
    if (v.ky < minY) minY = v.ky;
    if (v.ky > maxY) maxY = v.ky;
    if (f && t >= from && t <= to && (t - from) % every == 0) { draw(buf); fwrite(buf, 1, 2048, f); }
  }
  if (f) { draw(buf); fwrite(buf, 1, 2048, f); fclose(f); }
  bool won = finished();
  printf("level %d seed %d [%s]: %s after %.1f s, bows %d/%d, falls %d, stars %d | birds %d, wire %d, tree %d, rain %d | kite y %.0f..%.0f\n",
         level, (int)seed, mode, won ? "WIN" : "NOT FINISHED", t * TICK_MS / 1000.0, bowsGot(), bowsTotal(), falls(), stars(), nBird, nWire, nSnag, nRain, minY, maxY);
  return won ? 0 : 1;
}
