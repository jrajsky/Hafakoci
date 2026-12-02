#include "games/game_prog.h"
#include <Preferences.h>
#include "room/gfx.h"

namespace {
uint8_t lvl[GM_N];
const char* key(int g) { static char k[4] = "l0"; k[1] = (char)(g < 10 ? '0' + g : 'a' + g - 10); return k; }   // 0..9, from 10 the letters a, b, ... (keys 0..9 unchanged)
}

void progLoad() {
  Preferences p;
  // Migration 2026-11-16: the "Let" demo (index 6) was removed, the games after it shifted by 1 (l7..la -> l6..l9)
  if (p.begin("games", false)) {
    if (p.getUChar("v", 0) < 1) {
      for (int g = 6; g <= 9; g++) p.putUChar(key(g), p.getUChar(key(g + 1), 0));
      p.remove("la");
      p.putUChar("v", 1);
    }
    p.end();
  }
  if (!p.begin("games", true)) return;        // does not exist yet: all zeros
  for (int g = 0; g < GM_N; g++) lvl[g] = min<int>(p.getUChar(key(g), 0), PROG_LEVELS - 1);
  p.end();
}

int progLevel(int g) { return g >= 0 && g < GM_N ? lvl[g] : 0; }

void progSet(int g, int level) {
  if (g < 0 || g >= GM_N) return;
  level = constrain(level, 0, PROG_LEVELS - 1);
  if (level == lvl[g]) return;
  lvl[g] = (uint8_t)level;
  Preferences p;
  if (p.begin("games", false)) { p.putUChar(key(g), lvl[g]); p.end(); }
  Serial.printf("game %d: level %d\n", g, level + 1);
}

void progAdjust(int g, int delta) { progSet(g, progLevel(g) + delta); }

void progDrawPips(int cx, int y, int level) {
  constexpr int W = 3, GAP = 2, TOTAL = PROG_LEVELS * W + (PROG_LEVELS - 1) * GAP;
  int x0 = cx - TOTAL / 2;
  u8g2.setDrawColor(0);
  u8g2.drawBox(x0 - 1, y - 1, TOTAL + 2, W + 2);
  u8g2.setDrawColor(1);
  for (int i = 0; i < PROG_LEVELS; i++) {
    int x = x0 + i * (W + GAP);
    if (i <= level) u8g2.drawBox(x, y, W, W); else u8g2.drawPixel(x + 1, y + 1);
  }
}

void progDrawCard(void (*icon)(int, int, int), int level, int blink, int t) {
  constexpr int W = 11, GAP = 6, TOTAL = PROG_LEVELS * W + (PROG_LEVELS - 1) * GAP, Y = 88;
  icon(64, 46, t);
  int x0 = 64 - TOTAL / 2;
  for (int i = 0; i < PROG_LEVELS; i++) {
    int x = x0 + i * (W + GAP);
    bool full = i <= level;
    if (i == blink && (t & 1)) full = !full;
    if (full) u8g2.drawRBox(x, Y, W, W, 2); else u8g2.drawRFrame(x, Y, W, W, 2);
  }
}
