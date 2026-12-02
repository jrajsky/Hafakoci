#include "room/menu.h"
#include "room/gfx.h"
#include "core/sound.h"
#include "core/tuning.h"
#include "sprites/ui/pl_gfx.h"
#include "room/home.h"
#include "games/game_prog.h"

namespace {
constexpr int MENU_TILE = 38, MENU_GAP = 3, MENU_COLS = 3;   // tile 38x38; 3 rows = 120 px, a row is left at the top for the battery status
constexpr int MENU_TOP = 8;
constexpr int VIS_ROWS = 3;                                  // visible rows; more items = scrolling by rows
constexpr int ROW_H = MENU_TILE + MENU_GAP;                  // shift by one row in px
MenuItem items[MENU_MAX_ITEMS];
int nItems = 0, sel = 0, topRow = 0;   // topRow = first visible row (scroll target)
int scrollY = 0;                       // actual shift in px, smoothly approaches topRow * ROW_H
uint32_t lastPress = 0, frameNo = 0;
}

void iconSpeaker(int cx, int cy, int t) {                   // speaker from Pixellab; muted = waves crossed out
  (void)t;
  gfxSprite(PL_SPEAKER_bits, PL_SPEAKER_W, PL_SPEAKER_H, 0, cx - PL_SPEAKER_W / 2, cy - PL_SPEAKER_H / 2, false, false);
  if (!soundEnabled()) {
    u8g2.setDrawColor(0);
    u8g2.drawBox(cx + 3, cy - 11, 13, 22);                // erases only the waves; the speaker cone ends at cx + 1
    u8g2.setDrawColor(1);
    for (int k = -1; k <= 1; k += 2) {
      u8g2.drawLine(cx + 5 + k, cy - 8, cx + 14 + k, cy + 8);
      u8g2.drawLine(cx + 5 + k, cy + 8, cx + 14 + k, cy - 8);
    }
  }
}

// The selected tile must be in the visible window of rows
static void scrollToSel() {
  int row = sel / MENU_COLS, rows = (nItems + MENU_COLS - 1) / MENU_COLS;
  if (row < topRow) topRow = row;
  if (row > topRow + VIS_ROWS - 1) topRow = row - (VIS_ROWS - 1);
  topRow = constrain(topRow, 0, max(0, rows - VIS_ROWS));
}

static void drawTile(int i, int y, int midX2);

// Small triangle (width 5, height 3) with the apex up (up) or down; cx = centre, y = top row
static void scrollMark(int cx, int y, bool up) {
  for (int k = 0; k < 3; k++) u8g2.drawHLine(cx - (up ? k : 2 - k), y + k, up ? 2 * k + 1 : 5 - 2 * k);
}

void menuOpen(const MenuItem* it, int n, int first) {
  nItems = min(n, MENU_MAX_ITEMS);
  for (int i = 0; i < nItems; i++) items[i] = it[i];
  sel = constrain(first, 0, max(0, nItems - 1));
  topRow = 0;
  scrollToSel();
  scrollY = topRow * ROW_H;                                   // no animation on opening
  lastPress = millis();
  frameNo = 0;
}

MenuResult menuTick(uint8_t p, int* pickedId) {
  uint32_t now = millis();
  if (p) lastPress = now;
  if (p & 0b001) { sel = (sel + 1) % nItems; scrollToSel(); soundPlay(SND_CLICK); }
  if (p & 0b100) { soundPlay(SND_CLICK); return MENU_BACK; }
  if (p & 0b010) { soundPlay(SND_SELECT); *pickedId = items[sel].id; return MENU_PICK; }
  if (now - lastPress > MENU_IDLE_MS) return MENU_TIMEOUT;

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  frameNo++;
  int allRows = (nItems + MENU_COLS - 1) / MENU_COLS, rows = min(allRows, VIS_ROWS);
  bool scroll = allRows > VIS_ROWS;
  int midX2 = scroll ? 124 : 128;                          // when scrolling, room on the right is left for the triangle
  int y0 = MENU_TOP + (128 - MENU_TOP - (rows * MENU_TILE + (rows - 1) * MENU_GAP)) / 2;
  int d = topRow * ROW_H - scrollY;                         // smooth scrolling: each step covers half of the remaining distance
  if (d) scrollY += d / 2 ? d / 2 : (d > 0 ? 1 : -1);
  // u8g2 has 8-bit coordinates: a negative y wraps to the bottom of the display (lines across the full height). A row sticking out
  // above the display is therefore first drawn SHIFT px lower and the image is then shifted up in the buffer by SHIFT / 8 pages.
  constexpr int SHIFT = 40;
  bool shifted = false;
  for (int pass = 0; pass < 2; pass++) {
    u8g2.setClipWindow(0, pass ? MENU_TOP : MENU_TOP + SHIFT, 128, 128);          // edge rows are clipped, the battery stays
    for (int i = 0; i < nItems; i++) {
      int row = i / MENU_COLS, y = y0 + row * ROW_H - scrollY;
      if (y + MENU_TILE <= MENU_TOP || y >= 128 || (y < 0) == (pass == 1)) continue;   // off screen / belongs to the other pass
      if (!pass) { y += SHIFT; shifted = true; }
      drawTile(i, y, midX2);
    }
    if (!pass && shifted) {                                 // shift up by SHIFT rows (full buffer: 16 pages of 128 B)
      uint8_t* b = u8g2.getBufferPtr();
      memmove(b, b + SHIFT / 8 * 128, (16 - SHIFT / 8) * 128);
      memset(b + (16 - SHIFT / 8) * 128, 0, SHIFT / 8 * 128);
    }
  }
  u8g2.setMaxClipWindow();
  homeDrawBatteryGauge(64, 0);
  if (topRow > 0) scrollMark(125, 10, true);              // more rows above / below
  if (topRow + VIS_ROWS < allRows) scrollMark(125, 123, false);
  u8g2.sendBuffer();
  return MENU_NONE;
}

// One menu tile: top edge y, the row centred in the width midX2
static void drawTile(int i, int y, int midX2) {
  int row = i / MENU_COLS, inRow = min(MENU_COLS, nItems - row * MENU_COLS);
  int x0 = (midX2 - (inRow * MENU_TILE + (inRow - 1) * MENU_GAP)) / 2;            // the row is centred
  int x = x0 + (i % MENU_COLS) * (MENU_TILE + MENU_GAP);
  int cx = x + MENU_TILE / 2, cy = y + MENU_TILE / 2;
  int t = frameNo / 5;                                    // ~4x per second
  if (i == sel) {
    u8g2.drawRFrame(x, y, MENU_TILE, MENU_TILE, 7);
    u8g2.drawRFrame(x + 1, y + 1, MENU_TILE - 2, MENU_TILE - 2, 6);
    cy += (t & 1) ? -1 : 0;                               // the selected icon bounces
  }
  if (items[i].pips) cy -= 2;                             // games: icon higher, difficulty pips under it
  items[i].icon(cx, cy, t);
  if (items[i].pips) progDrawPips(x + MENU_TILE / 2, y + MENU_TILE - 6, items[i].pips - 1);
}
