// Preview and test of the "Pinball" minigame (Flipr) on the PC with an autoplayer and physics tests:
//   g++ -O2 -std=c++17 -Wall -Itools/sand_proto -Isrc tools/host/pinball_host.cpp src/games/pinball/pinball_core.cpp -o /tmp/pinball_host
//   /tmp/pinball_host stats level games [seed0 = 1] [miss = 0.12] [tilt = 30]   whole games with the player, prints the result, time, bones, lost balls
//   /tmp/pinball_host dump out.bin level seed every [max_ticks] frames every Nth tick of one game with the player (+ the end)
//   /tmp/pinball_host trace level seed every [miss]           text: ball position, bones and balls every Nth tick (looking for problems)
//   /tmp/pinball_host rest level games                        where the ball lies longest (cells of 8 px): looking for places where it settles
//   /tmp/pinball_host view out.bin level                      3 frames: the whole table from the top to the bottom (ball parked in the lane)
//   /tmp/pinball_host scenes out.bin level                    a fixed set of previews: spring, pots, flippers, win, bad ending
//   /tmp/pinball_host launch                                   spring test: tap / half / full tension, does the ball get into the playfield?
//   /tmp/pinball_host test                                     test: the ball does not pass a swinging flipper, a held flipper holds the ball
// Table: env PB_TABLE=0..3 (kitchen, garden, pond, winter; default 0, -1 = random).
// The frames (2048 B one after another) are converted by: python3 tools/host/road_view.py in.bin out.png 3 4
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "games/pinball/pinball_core.h"

using namespace pinball;
static int g_table = getenv("PB_TABLE") ? atoi(getenv("PB_TABLE")) : 0;   // table (env PB_TABLE, -1 = random)

namespace {

// Autoplayer: shoots with the spring, raises the flipper when the ball lands on it (with human imprecision: delay, sometimes misses).
struct Bot {
  int plungerHold = 0, plungerT = 0, holdL = 0, holdR = 0, cool[2] = {0, 0}, restT = 0;
  uint32_t r;
  float miss;                                    // probability that the flipper misses
  explicit Bot(uint32_t seed, float m) : r(seed * 2654435761u + 12345), miss(m) {}
  uint32_t rnd() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
  float fr(float a, float b) { return a + (b - a) * (float)(rnd() & 0xFFFF) / 65535.0f; }
  void act(bool& L, bool& R, bool& P) {
    L = R = P = false;
    BallMode m = ballMode();
    if (m == BM_LANE) {
      if (plungerHold == 0) plungerHold = 2 + rnd() % 18;
      if (plungerT < plungerHold) { P = true; plungerT++; }
      else { plungerHold = 0; plungerT = 0; }
      return;
    }
    plungerHold = plungerT = 0;
    if (m != BM_PLAY) return;
    float x = ballX(), y = ballY(), vy = ballVY();
    float spd = hypotf(ballVX(), ballVY());
    restT = spd < 12 ? restT + 1 : 0;                // the ball is lying (in the cradle / between the flippers): shoot it after a moment
    for (int s = 0; s < 2; s++) {
      float px, py, tx, ty; flipperGeom(s, px, py, tx, ty);
      int& hold = s ? holdR : holdL;
      if (cool[s] > 0) cool[s]--;
      // hit window: the ball above the flipper, falling or at rest, within the x range of the flipper
      float lo = fminf(px, tx) - 3, hi = fmaxf(px, tx) + 3;
      float trig = py - 11 + fr(-6, 6);
      if (hold == 0 && cool[s] == 0 && x > lo && x < hi && y > trig && y < py + 5 && vy > -30 && (spd > 25 || restT > 12)) {
        if ((float)(rnd() % 1000) / 1000.0f >= miss) hold = 6 + rnd() % 5;
        cool[s] = 10;
      }
    }
    if (holdL > 0) { L = true; holdL--; }
    if (holdR > 0) { R = true; holdR--; }
  }
};

void dump(FILE* f) { uint8_t b[2048]; draw(b); fwrite(b, 1, 2048, f); }

int g_tilt = 30;                                 // tilt amplitude in the test (g * 256); robustness test: 128 and more

struct Result { bool win; int ticks, bones, total, lost, stars; bool timeout; uint32_t ev; };
int g_left[8];                                   // how many games ended with bone i still on the table (stats)

Result play(int level, uint32_t seed, float miss, FILE* f = nullptr, int every = 0, int maxTicks = 54000) {
  init(level, seed, g_table);
  Bot bot(seed, miss);
  uint32_t all = 0;
  int t = 0;
  for (; t < maxTicks && !finished(); t++) {
    bool L, R, P; bot.act(L, R, P);
    // weak tilt: an occasional small nudge
    int tx = ((t / 20) % 3 == 0 ? g_tilt : (t / 20) % 3 == 1 ? -g_tilt : 0) * ((t / 60) % 2 ? 1 : -1);
    all |= step(L, R, P, tx);
    float x = ballX(), y = ballY(), vx = ballVX(), vy = ballVY();
    if (std::isnan(x) || std::isnan(y) || std::isnan(vx) || std::isnan(vy)) { printf("NaN at the ball, tick %d\n", t); exit(2); }
    if (!debugInside(x, y)) { printf("ball outside the table (%.1f, %.1f), tick %d, level %d seed %u\n", x, y, t, level, seed); exit(2); }
    if (f && every && t % every == 0) dump(f);
  }
  if (f) dump(f);
  for (int i = 0; i < bonesTotal() && i < 8; i++) { float bx, by; if (boneInfo(i, bx, by)) g_left[i]++; }
  return {won(), t, bonesTotal() - bonesLeft(), bonesTotal(), ballsLost(), stars(), !finished(), all};
}

// --- tests ---
// Flipper + ball: drop the ball from above at various x and times relative to the flipper swing; the ball must not end up under the flipper
// (i.e. between the axis and the tip, under the segment).
int testFlipperPass(bool swinging) {
  int bad = 0, n = 0;
  for (int lvl = 0; lvl < 5; lvl += 2) {
    for (int side = 0; side < 2; side++) {
      for (float dx = 1; dx <= 17; dx += 1.0f) {
        for (int delay = 0; delay < 14; delay += 1) {
          for (float vy0 : {0.0f, 150.0f, 300.0f}) {
            if (!swinging && delay > 0) continue;   // the held test is enough once per position
            init(lvl, 7, g_table);
            float px, py, tx, ty; flipperGeom(side, px, py, tx, ty);
            float sgn = side ? -1.0f : 1.0f;
            float x0 = px + sgn * dx, y0 = py - 13;
            bool L = false, R = false;
            bool crossed = false, prevInR = false, prevAbove = false;
            for (int t = 0; t < 90; t++) {
              if (t == 0) debugBall(x0, y0, 0, vy0);   // swinging: the flipper rises at time 'delay'; otherwise it is held from the start
              bool press = swinging ? t >= delay : true;
              if (side == 0) L = press; else R = press;
              step(L, R, false, 0);
              float qx, qy, qtx, qty; flipperGeom(side, qx, qy, qtx, qty);
              // pass-through = in the previous tick the ball was above the flipper segment (within the x range), now it is below it (going around the tip does not count)
              float lo = fminf(qx, qtx), hi = fmaxf(qx, qtx);
              bool inR = ballX() > lo + 1 && ballX() < hi - 1, above = false;
              if (inR) { float k = (ballX() - qx) / (qtx - qx); above = ballY() < qy + k * (qty - qy); }
              if (prevInR && prevAbove && inR && !above && ballY() > qy - 2) crossed = true;
              prevInR = inR; prevAbove = above;
              if (ballMode() != BM_PLAY) break;
            }
            n++;
            if (crossed) { bad++; if (bad < 6) printf("  PASS-THROUGH: level %d side %d dx %.0f delay %d vy0 %.0f\n", lvl, side, dx, delay, vy0); }
          }
        }
      }
    }
  }
  printf("%s: %d attempts, %d pass-throughs of the flipper\n", swinging ? "swinging flipper" : "held flipper", n, bad);
  return bad;
}

// A held raised flipper catches the ball: drop the ball from above onto the raised left flipper, after 1 s it should rest by the axis
int testCradle() {
  int held = 0, n = 0;
  for (int lvl = 0; lvl < 5; lvl += 2) {
    for (float dx = 4; dx <= 14; dx += 2) {
      init(lvl, 5, g_table);
      float px, py, tx, ty; flipperGeom(0, px, py, tx, ty);
      for (int t = 0; t < 12; t++) step(true, false, false, 0);   // flipper up
      debugBall(px + dx, py - 13, 0, 0);
      float maxSp = 0; bool ok = true;
      for (int t = 0; t < 45; t++) {
        step(true, false, false, 0);
        if (ballMode() != BM_PLAY) { ok = false; break; }
        if (t > 30) maxSp = fmaxf(maxSp, hypotf(ballVX(), ballVY()));
      }
      float bx2 = ballX(), by2 = ballY();
      flipperGeom(0, px, py, tx, ty);
      bool near = bx2 < tx && bx2 > px - 14 && by2 < py + 8 && by2 > py - 20;
      n++;
      if (ok && near && maxSp < 20) held++;
      else printf("  does not hold: level %d dx %.0f end (%.1f, %.1f) speed %.1f ok %d\n", lvl, dx, bx2, by2, maxSp, ok);
    }
  }
  printf("held flipper: ball held %d of %d\n", held, n);
  return n - held;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "usage: see the header of the file\n"); return 1; }
  std::string cmd = argv[1];
  if (cmd == "stats" && argc >= 4) {
    int level = atoi(argv[2]), games = atoi(argv[3]);
    uint32_t seed0 = argc > 4 ? (uint32_t)atoi(argv[4]) : 1;
    float miss = argc > 5 ? (float)atof(argv[5]) : 0.12f;
    if (argc > 6) g_tilt = atoi(argv[6]);
    int wins = 0, timeouts = 0, minT = 1 << 30, maxT = 0; double sumT = 0, sumLost = 0, sumBones = 0, sumStars = 0;
    uint32_t all = 0;
    for (int g = 0; g < games; g++) {
      Result r = play(level, seed0 + g, miss);
      wins += r.win; timeouts += r.timeout;
      double sec = r.ticks * TICK_MS / 1000.0;
      sumT += sec; sumLost += r.lost; sumBones += r.bones; sumStars += r.stars; all |= r.ev;
      minT = r.ticks < minT ? r.ticks : minT; maxT = r.ticks > maxT ? r.ticks : maxT;
      if (r.timeout) printf("  TIME LIMIT: seed %u\n", seed0 + g);
    }
    printf("level %d: %d games, wins %d (%.0f %%), mean %.0f s (min %.0f, max %.0f), bones %.1f, lost balls %.1f, stars %.2f, limit %d, events 0x%x\n",
           level, games, wins, 100.0 * wins / games, sumT / games, minT * TICK_MS / 1000.0, maxT * TICK_MS / 1000.0,
           sumBones / games, sumLost / games, sumStars / games, timeouts, all);
    printf("  bones left at the end (by index):");
    for (int i = 0; i < 8; i++) printf(" %d", g_left[i]);
    printf("\n");
    return 0;
  }
  if (cmd == "dump" && argc >= 6) {
    FILE* f = fopen(argv[2], "wb");
    Result r = play(atoi(argv[3]), (uint32_t)atoi(argv[4]), 0.12f, f, atoi(argv[5]), argc > 6 ? atoi(argv[6]) : 54000);
    fclose(f);
    printf("%s, %.1f s, bones %d/%d, lost %d, stars %d\n", r.win ? "win" : "loss", r.ticks * TICK_MS / 1000.0, r.bones, r.total, r.lost, r.stars);
    return 0;
  }
  if (cmd == "rest" && argc >= 4) {
    int level = atoi(argv[2]), games = atoi(argv[3]);
    static int cell[40][20];
    for (int g = 0; g < games; g++) {
      init(level, 100 + g, g_table);
      Bot bot(100 + g, 0.12f);
      for (int t = 0; t < 54000 && !finished(); t++) {
        bool L, R, P; bot.act(L, R, P);
        step(L, R, P, 0);
        if (ballMode() == BM_PLAY && hypotf(ballVX(), ballVY()) < 10 && ballX() > 0 && ballY() > 0) cell[(int)(ballY() / 8)][(int)(ballX() / 8)]++;
      }
    }
    for (int k = 0; k < 10; k++) {
      int bi = 0, bj = 0, bv = 0;
      for (int i = 0; i < 40; i++) for (int j = 0; j < 20; j++) if (cell[i][j] > bv) { bv = cell[i][j]; bi = i; bj = j; }
      if (!bv) break;
      printf("rest in cell x %d..%d y %d..%d: %d ticks\n", bj * 8, bj * 8 + 7, bi * 8, bi * 8 + 7, bv);
      cell[bi][bj] = 0;
    }
    return 0;
  }
  if (cmd == "trace" && argc >= 5) {
    int level = atoi(argv[2]), every = atoi(argv[4]);
    uint32_t seed = (uint32_t)atoi(argv[3]);
    init(level, seed, g_table);
    Bot bot(seed, argc > 5 ? (float)atof(argv[5]) : 0.12f);
    for (int t = 0; t < 54000 && !finished(); t++) {
      bool L, R, P; bot.act(L, R, P);
      uint32_t ev = step(L, R, P, 0);
      if (t % every == 0 || (ev & (EV_DRAIN | EV_SAVED | EV_BONE | EV_PAW)))
        printf("t%5d %4.0fs mode %d ball (%5.1f,%5.1f) v (%4.0f,%4.0f) bones %d balls %d%s%s%s%s\n", t, t * TICK_MS / 1000.0, (int)ballMode(), ballX(), ballY(), ballVX(), ballVY(),
               bonesLeft(), ballsLeft(), ev & EV_DRAIN ? " DRAIN" : "", ev & EV_SAVED ? " SAVED" : "", ev & EV_BONE ? " BONE" : "", ev & EV_PAW ? " PAW" : "");
    }
    return 0;
  }
  if (cmd == "view" && argc >= 4) {                       // the table from top to bottom: 3 frames (camera at the top, middle, bottom)
    FILE* f = fopen(argv[2], "wb");
    init(atoi(argv[3]), 3, g_table);
    const float Y[3] = {20, 130, 215};
    for (float y : Y) { for (int i = 0; i < 40; i++) { debugBall(122, y, 0, 0); step(false, false, false, 0); } dump(f); }
    fclose(f);
    return 0;
  }
  if (cmd == "scenes" && argc >= 4) {
    FILE* f = fopen(argv[2], "wb");
    int level = atoi(argv[3]);
    init(level, 3, g_table);
    for (int i = 0; i < 3; i++) step(false, false, false, 0);
    dump(f);                                              // 0: the ball in the spring channel
    for (int i = 0; i < 12; i++) step(false, false, true, 0);
    dump(f);                                              // 1: the spring tensioned
    for (int i = 0; i < 40; i++) { debugBall(50, 88, 0, 0); step(false, false, false, 0); }
    dump(f);                                              // 2: the ball between the pots
    for (int i = 0; i < 40; i++) { debugBall(44, 40, 0, 0); step(false, false, false, 0); }
    dump(f);                                              // 3: the ball by the cat (before the swat)
    for (int i = 0; i < 8; i++) { debugBall(58, 33, 0, 0); step(false, false, false, 0); }
    dump(f);                                              // 4: the swat
    for (int i = 0; i < 4; i++) step(false, false, false, 0);
    dump(f);                                              // 5: the paw down
    for (int i = 0; i < 40; i++) { debugBall(40, 190, 0, 0); step(true, false, false, 0); }
    dump(f);                                              // 6: at the flippers, left raised
    for (int i = 0; i < 30; i++) { debugBall(60, 205, 0, 0); step(false, false, false, 0); }
    dump(f);                                              // 7: at the flippers at rest
    init(level, 3, g_table);
    debugEnd(true);
    for (int i = 0; i < 80; i++) step(false, false, false, 0);
    dump(f);                                              // 8: win
    init(level, 3, g_table);
    for (int i = 0; i < 4; i++) { debugBall(58, 232, 0, 0); step(false, false, false, 0); }
    // bad ending: forcibly use up the balls
    for (int b = 0; b < 10 && !won(); b++) { debugBall(58, 232, 0, 0); step(false, false, false, 0); if (ballsLeft() <= 0) break; for (int w = 0; w < 30; w++) step(false, false, false, 0); }
    if (ballsLeft() > 0) debugEnd(false);
    for (int i = 0; i < 20; i++) step(false, false, false, 0);
    dump(f);                                              // 9: bad ending, the ball rolls away
    for (int i = 0; i < 40; i++) step(false, false, false, 0);
    dump(f);                                              // 10: the camera moves up
    for (int i = 0; i < 50; i++) step(false, false, false, 0);
    dump(f);                                              // 11: the bones at the top blink
    fclose(f);
    printf("done\n");
    return 0;
  }
  if (cmd == "launch") {
    int bad = 0;
    for (int hold : {1, 2, 5, 10, 21, 30}) {
      int ok = 0, n = 0; float maxTop = 999;
      for (uint32_t seed = 1; seed <= 40; seed++) {
        init(0, seed, g_table);
        for (int t = 0; t < 3; t++) step(false, false, false, 0);
        for (int t = 0; t < hold; t++) step(false, false, true, 0);
        step(false, false, false, 0);
        bool in = false;
        for (int t = 0; t < 90 && ballMode() == BM_PLAY; t++) { step(false, false, false, 0); if (ballX() < 105 && ballY() < 80) in = true; if (ballY() < maxTop) maxTop = ballY(); }
        n++; ok += in;
      }
      printf("held %2d ticks: %d of %d got into the playfield\n", hold, ok, n);
      if (ok < n) bad++;
    }
    return bad ? 1 : 0;
  }
  if (cmd == "test") {
    int bad = testFlipperPass(true) + testFlipperPass(false) + testCradle();
    printf(bad ? "TESTS FAILED (%d)\n" : "tests OK\n", bad);
    return bad ? 1 : 0;
  }
  fprintf(stderr, "unknown command\n");
  return 1;
}
