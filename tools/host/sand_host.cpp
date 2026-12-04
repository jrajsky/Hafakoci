// Host prototype of "Dig" (Presypani). Build:
//   g++ -O2 -std=c++17 -Itools/sand_proto -Isrc tools/host/sand_host.cpp src/games/dig/sand_core.cpp -o /tmp/sand_host   (the game core is src/games/dig/sand_core.cpp, the same as in the firmware)
// Usage:
//   sand_host play [level]      a / d = dog left / right, arrows left / right = tilt the box by 15 deg, arrow down = straighten,
//                                r = again, n = next level, q = quit
//   sand_host solve [level] [depth]   solver: checks that the level can be finished and prints the solution
//   sand_host nosand [level] [depth]  the same with all sand removed: must NOT find a solution (the level needs the sand)
//   sand_host keys out.bin level every "script"   script: L8 R8 (walk), > < (tilt by 45 deg), } { (by 15 deg), | (straighten), _ (lay flat), .30 (wait); frames -> tools/host/road_view.py
#include "games/dig/sand_core.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <time.h>
#include <math.h>

static void grav(int deg, int& gx, int& gy) { gx = (int)lround(sin(deg * M_PI / 180) * 256); gy = (int)lround(cos(deg * M_PI / 180) * 256); }

using namespace sandcore;

static int play(int level) {
  termios old, raw;
  tcgetattr(0, &old); raw = old;
  raw.c_lflag &= ~(ICANON | ECHO);
  tcsetattr(0, TCSANOW, &raw);
  fcntl(0, F_SETFL, fcntl(0, F_GETFL) | O_NONBLOCK);
  printf("\x1b[?1049h\x1b[?7l\x1b[2J\x1b[?25l");
  init(level);
  uint8_t fb[2048];
  int hold[2] = {0, 0}, tilt = 0, winT = 0;
  bool run = true;
  std::string out;
  while (run) {
    char buf[64];
    int n = read(0, buf, sizeof buf);
    for (int i = 0; i < n; i++) {
      char c = buf[i];
      if (c == 27 && i + 2 < n && buf[i + 1] == '[') { c = buf[i + 2] == 'D' ? '<' : buf[i + 2] == 'C' ? '>' : buf[i + 2] == 'B' ? '|' : 0; i += 2; }
      if (c == 'q') run = false;
      else if (c == 'r') { init(level); tilt = 0; }
      else if (c == 'n') { init(++level); tilt = 0; }
      else if (c == '<') tilt = (tilt + 345) % 360;    // tilt by 15 deg; left = the sand flows left
      else if (c == '>') tilt = (tilt + 15) % 360;
      else if (c == '|') tilt = 0;
      else if (c == 'a') { hold[0] = 6; hold[1] = 0; }
      else if (c == 'd') { hold[1] = 6; hold[0] = 0; }
    }
    bool L = hold[0] > 0, R = hold[1] > 0;
    for (int& h : hold) if (h > 0) h--;
    int gx, gy; grav(tilt, gx, gy);
    step(L, R, gx, gy);
    if (won() && ++winT > 60) { init(++level); tilt = 0; winT = 0; }
    draw(fb);
    winsize ws{};
    ioctl(1, TIOCGWINSZ, &ws);
    bool big = ws.ws_col >= 128 && ws.ws_row >= 66;
    auto P = [&](int x, int y) { return fb[(y >> 3) * 128 + x] >> (y & 7) & 1; };
    out = "\x1b[H";
    if (big) {
      for (int r = 0; r < 64; r++) {
        for (int x = 0; x < 128; x++) { bool a = P(x, r * 2), b = P(x, r * 2 + 1); out += a ? (b ? "█" : "▀") : (b ? "▄" : " "); }
        out += "\x1b[K\n";
      }
    } else {
      static const uint8_t DOT[4][2] = {{1, 8}, {2, 16}, {4, 32}, {64, 128}};
      for (int r = 0; r < 32; r++) {
        for (int c = 0; c < 64; c++) {
          int m = 0;
          for (int j = 0; j < 4; j++) for (int i = 0; i < 2; i++) if (P(c * 2 + i, r * 4 + j)) m |= DOT[j][i];
          out += (char)0xE2; out += (char)(0xA0 + (m >> 6)); out += (char)(0x80 + (m & 63));
        }
        out += "\x1b[K\n";
      }
    }
    char st[200];
    snprintf(st, sizeof st, "level %d/%d  tilt %d deg  %s\x1b[K\n[a d dog | arrows <- -> tilt by 15 deg, down straighten | r again, n next, q quit]\x1b[K\x1b[J",
             level % levels() + 1, levels(), tilt > 180 ? tilt - 360 : tilt, won() ? "BONE!" : "");
    out += st;
    fwrite(out.data(), 1, out.size(), stdout); fflush(stdout);
    timespec ts{0, TICK_MS * 1000000L};
    nanosleep(&ts, nullptr);
  }
  printf("\x1b[?25h\x1b[?7h\x1b[?1049l");
  tcsetattr(0, TCSANOW, &old);
  return 0;
}

// Solver: breadth-first search for a sequence of macro actions (tilt for 50 steps + straighten, walk left / right until it stops).
// Prints the shortest solution as a script for the keys mode. Not finding one does not mean the level is impossible (the player has finer control).
#include <vector>
#include <unordered_set>
static bool macro(int a) {                     // 0..6 tilts, 7 walk left, 8 right
  static const int TILT[7] = {45, 315, 90, 270, 135, 225, 180};
  if (a < 7) {
    int gx, gy; grav(TILT[a], gx, gy);
    for (int i = 0; i < 130; i++) { step(0, 0, gx, gy); if (won()) return true; }
    for (int i = 0; i < 50; i++) { step(0, 0, 0, 256); if (won()) return true; }
  } else {
    int still = 0, lx = -1, ly = -1;
    for (int i = 0; i < 220 && still < 25; i++) {
      step(a == 7, a == 8, 0, 256); if (won()) return true;
      if (dogX() == lx && dogY() == ly) still++; else still = 0;
      lx = dogX(); ly = dogY();
    }
  }
  return false;
}
static int solve(int level, int maxDepth, bool noSand = false) {
  static const char* NAME[9] = {"> .130 < .50", "< .130 > .50", "> > .130 < < .50", "< < .130 > > .50", "> > > .130 < < < .50", "< < < .130 > > > .50", "> > > > .130 | .50", "L220", "R220"};
  struct Node { std::vector<uint8_t> snap; std::string path; int depth; bool tilted; };
  std::vector<Node> q;
  std::unordered_set<uint32_t> seen;
  init(level);
  Node n0{std::vector<uint8_t>(snapSize()), "", 0, false};
  save(n0.snap.data());
  if (noSand) {                                // the grid is the first member of the snapshot (64x64 cells, 2 = sand): take all sand away
    for (int i = 0; i < 64 * 64; i++) if (n0.snap[i] == 2) n0.snap[i] = 0;
    load(n0.snap.data());
  }
  q.push_back(n0); seen.insert(stateKey());
  for (size_t h = 0; h < q.size() && q.size() < 6000; h++) {
    Node cur = q[h];
    if (cur.depth >= maxDepth) continue;
    for (int a = 0; a < 9; a++) {
      load(cur.snap.data());
      bool w = macro(a);
      std::string path = cur.path + (cur.path.empty() ? "" : " ") + NAME[a];
      if (w && noSand) { printf("level %d: SOLVABLE WITHOUT SAND: \"%s\"\n", level + 1, path.c_str()); return cur.depth + 1; }
      if (w) { printf("level %d: solution in %d steps%s: \"%s\"\n", level + 1, cur.depth + 1, (cur.tilted || a < 7) ? "" : " (WITHOUT SAND!)", path.c_str()); return cur.depth + 1; }
      if (!seen.insert(stateKey()).second) continue;
      Node nn{std::vector<uint8_t>(snapSize()), path, cur.depth + 1, cur.tilted || a < 7};
      save(nn.snap.data()); q.push_back(nn);
    }
  }
  if (noSand) { printf("level %d: without sand unsolvable, ok (%zu states)\n", level + 1, q.size()); return 0; }
  printf("level %d: solution NOT FOUND (%zu states)\n", level + 1, q.size());
  return 0;
}

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "play";
  if (!strcmp(mode, "solve")) {
    int from = argc > 2 ? atoi(argv[2]) - 1 : 0, to = argc > 2 ? from + 1 : levels();
    for (int l = from; l < to; l++) solve(l, argc > 3 ? atoi(argv[3]) : 6);
    return 0;
  }
  if (!strcmp(mode, "nosand")) {               // the level must not be solvable when its sand is removed
    int from = argc > 2 ? atoi(argv[2]) - 1 : 0, to = argc > 2 ? from + 1 : levels();
    for (int l = from; l < to; l++) solve(l, argc > 3 ? atoi(argv[3]) : 4, true);
    return 0;
  }
  if (!strcmp(mode, "play")) return play(argc > 2 ? atoi(argv[2]) - 1 : 0);
  if (argc < 6) { fprintf(stderr, "see the comment at the top of the file\n"); return 1; }
  FILE* f = fopen(argv[2], "wb");
  int every = atoi(argv[4]), t = 0, tilt = 0;
  bool flat = false;
  init(atoi(argv[3]) - 1);
  uint8_t fb[2048];
  auto frame = [&]() { draw(fb); fwrite(fb, 1, 2048, f); };
  const char* s = argv[5];
  while (*s) {
    while (*s == ' ') s++;
    if (!*s) break;
    char k = *s++;
    if (k == '>') { tilt = (tilt + 45) % 360; continue; }
    if (k == '<') { tilt = (tilt + 315) % 360; continue; }
    if (k == '}') { tilt = (tilt + 15) % 360; continue; }
    if (k == '{') { tilt = (tilt + 345) % 360; continue; }
    if (k == '|') { tilt = 0; flat = false; continue; }
    if (k == '_') { flat = true; continue; }
    int n = strtol(s, (char**)&s, 10);
    for (int i = 0; i < n && !won(); i++, t++) {
      int gx, gy; grav(tilt, gx, gy);
      if (flat) gx = gy = 0;
      uint32_t ev = step(k == 'L', k == 'R', gx, gy);
      if (ev & EV_WIN) fprintf(stderr, "t=%.1fs BONE\n", t * TICK_MS / 1000.0);
      if (ev & EV_MOLE) fprintf(stderr, "t=%.1fs mole buried\n", t * TICK_MS / 1000.0);
      if (ev & EV_BUMP) fprintf(stderr, "t=%.1fs mole pushed the dog away\n", t * TICK_MS / 1000.0);
      if (t % every == 0) frame();
    }
  }
  frame();
  fclose(f);
  fprintf(stderr, "end t=%.1fs: %s\n", t * TICK_MS / 1000.0, won() ? "win" : "no bone");
  return 0;
}
