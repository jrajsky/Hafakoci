#pragma once
// Icon menu without text: a grid of tiles, 3 per row, 3 rows visible (9 tiles); more items (max MENU_MAX_ITEMS) scroll
// by rows, the selected tile is always visible, a small triangle at the top / bottom edge shows that another row lies that way.
// Button A (1) = next, B (2) = pick, C (3) = back; without a press for MENU_IDLE_MS the menu closes (MENU_TIMEOUT).
#include <Arduino.h>

struct MenuItem {
  void (*icon)(int cx, int cy, int t);   // draws around the tile centre
  int id;                                // returned on pick
  uint8_t pips;                          // 0 = nothing, otherwise difficulty level + 1 (pips under the icon, see game_prog.h)
};

enum MenuResult { MENU_NONE, MENU_PICK, MENU_BACK, MENU_TIMEOUT };

constexpr uint32_t MENU_TICK_MS = 50;
constexpr int MENU_MAX_ITEMS = 15;          // 5 rows of 3

void menuOpen(const MenuItem* items, int n, int sel = 0);   // items are copied; the selection starts at item sel
MenuResult menuTick(uint8_t pressed, int* pickedId);   // draws and evaluates the presses
void iconSpeaker(int cx, int cy, int t);       // speaker (sound on / off)
