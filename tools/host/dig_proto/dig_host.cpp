// Host prototype of Dig (Kopani, variant 1). Build:
//   g++ -O2 -std=c++17 -Itools/dig_proto -Isrc tools/host/dig_proto/dig_host.cpp tools/host/dig_proto/dig_core.cpp -o /tmp/dig_host
// Usage:
//   dig_host play [seed]                 play in the terminal (window 128x66 characters = full blocks, smaller = Braille 64x33): a / s / d or arrows, r = new map, p = autopilot, q = quit
//   dig_host auto out.bin [seed] [every] autopilot, a frame every Nth step (2048 B, read with tools/host/road_view.py out.bin out.png 2 8)
//   dig_host keys out.bin seed every "D30 R12 .20 L8"   script: key + number of steps (. = nothing)
//   dig_host map [seed]                  prints the map
#include "dig_core.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <time.h>

using namespace digcore;

static void evPrint(uint32_t ev, int t) {
  static const char* N[] = {"dig", "BONE", "thud", "HIT", "THEFT", "MOLE BURIED", "WIN", "bonk", "wobble", "push"};
  for (int i = 1; i < 10; i++) if (i != 7 && i != 3 - 3 && (ev >> i & 1)) fprintf(stderr, "t=%.1fs %s (bones %d)\n", t * TICK_MS / 1000.0, N[i], bones());
}

static int play(uint32_t seed) {
  termios old, raw;
  tcgetattr(0, &old); raw = old;
  raw.c_lflag &= ~(ICANON | ECHO);
  tcsetattr(0, TCSANOW, &raw);
  fcntl(0, F_SETFL, fcntl(0, F_GETFL) | O_NONBLOCK);
  printf("\x1b[?1049h\x1b[?7l\x1b[2J\x1b[?25l");
  init(seed);
  uint8_t fb[2048];
  int hold[3] = {0, 0, 0};
  bool ap = false, run = true;
  std::string out;
  while (run) {
    char buf[64];
    int n = read(0, buf, sizeof buf);
    for (int i = 0; i < n; i++) {
      char c = buf[i];
      if (c == 27 && i + 2 < n && buf[i + 1] == '[') { c = buf[i + 2] == 'D' ? 'a' : buf[i + 2] == 'B' ? 's' : buf[i + 2] == 'C' ? 'd' : 0; i += 2; }
      if (c == 'q') run = false;
      else if (c == 'r') init(++seed);
      else if (c == 'p') ap = !ap;
      else if (c == 'a') { hold[0] = 6; hold[1] = hold[2] = 0; }      // the terminal does not send key release: holding = repeated characters
      else if (c == 's') { hold[1] = 6; hold[0] = hold[2] = 0; }
      else if (c == 'd') { hold[2] = 6; hold[0] = hold[1] = 0; }
    }
    bool L = hold[0] > 0, D = hold[1] > 0, R = hold[2] > 0;
    for (int& h : hold) if (h > 0) h--;
    if (ap) autopilot(L, D, R);
    step(L, D, R);
    draw(fb);
    winsize ws{};
    ioctl(1, TIOCGWINSZ, &ws);
    bool big = ws.ws_col >= 128 && ws.ws_row >= 66;      // small window: Braille (64x32 characters, 1 character = 2x4 px)
    auto P = [&](int x, int y) { return fb[(y >> 3) * 128 + x] >> (y & 7) & 1; };
    out = "\x1b[H";
    if (big) {
      for (int r = 0; r < 64; r++) {
        for (int x = 0; x < 128; x++) {
          bool a = P(x, r * 2), b = P(x, r * 2 + 1);
          out += a ? (b ? "\u2588" : "\u2580") : (b ? "\u2584" : " ");
        }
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
    char st[160];
    snprintf(st, sizeof st, "bones %d/%d seed %u %s [a s d/arrows, r new, p auto, q quit]\x1b[K\x1b[J", bones(), bonesTotal(), seed, won() ? "WIN!" : "    ");
    out += st;
    fwrite(out.data(), 1, out.size(), stdout); fflush(stdout);
    timespec ts{0, TICK_MS * 1000000L};
    nanosleep(&ts, nullptr);
  }
  printf("\x1b[?25h\x1b[?7h\x1b[?1049l");
  tcsetattr(0, TCSANOW, &old);
  return 0;
}

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "play";
  if (!strcmp(mode, "play")) return play(argc > 2 ? atoi(argv[2]) : (uint32_t)time(nullptr));
  if (!strcmp(mode, "map")) { init(argc > 2 ? atoi(argv[2]) : 1); dumpAscii(); return 0; }
  if (argc < 3) { fprintf(stderr, "see the comment at the top of the file\n"); return 1; }
  FILE* f = fopen(argv[2], "wb");
  uint32_t seed = argc > 3 ? atoi(argv[3]) : 1;
  int every = argc > 4 ? atoi(argv[4]) : 15;
  init(seed);
  uint8_t fb[2048];
  int t = 0;
  auto frame = [&]() { draw(fb); fwrite(fb, 1, 2048, f); };
  if (!strcmp(mode, "auto")) {
    for (; t < 6000 && !won(); t++) {
      bool L, D, R;
      autopilot(L, D, R);
      evPrint(step(L, D, R), t);
      if (t % every == 0) frame();
    }
    for (int i = 0; i < 8; i++) step(0, 0, 0);
    frame();
    fprintf(stderr, "end: %s in %.1f s, bones %d/%d, reward %d\n", won() ? "win" : "NOT FINISHED", t * TICK_MS / 1000.0, bones(), bonesTotal(), stars());
  } else {
    const char* s = argc > 5 ? argv[5] : "";
    while (*s) {
      while (*s == ' ') s++;
      if (!*s) break;
      char k = *s++;
      int n = strtol(s, (char**)&s, 10);
      for (int i = 0; i < n; i++, t++) {
        evPrint(step(k == 'L', k == 'D', k == 'R'), t);
        if (t % every == 0) frame();
      }
    }
    frame();
  }
  fclose(f);
  return 0;
}
