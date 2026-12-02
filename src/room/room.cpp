#include "room/room.h"
#include "room/gfx.h"
#include "room/pet_free.h"
#include "sprites/ui/pl_room.h"
#include "core/pet_state.h"

namespace {

void hl(int x0, int x1, int y) { u8g2.drawHLine(x0, y, x1 - x0 + 1); }
void vl(int x, int y0, int y1) { u8g2.drawVLine(x, y0, y1 - y0 + 1); }
void fr(int x0, int y0, int x1, int y1) { u8g2.drawFrame(x0, y0, x1 - x0 + 1, y1 - y0 + 1); }
void ln(int x0, int y0, int x1, int y1) { u8g2.drawLine(x0, y0, x1, y1); }
void px_(int x, int y) { u8g2.drawPixel(x, y); }

// Furniture: images from Pixellab (pl_room.h, the outline is lit). Everything stands on the floor (image bottom = y 122), positions are the same for
// all stages (a stage only adds pieces). The characters are drawn over the furniture (halo).
constexpr int FLOOR = 122;

void spr(const unsigned char* bits, int w, int h, int x, int y, bool halo = true) {
  gfxSprite(bits, w, h, 0, x, y, false, halo);
}
void onFloor(const unsigned char* bits, int w, int h, int x, bool halo = true) { spr(bits, w, h, x, FLOOR - h + 1, halo); }

// The door is drawn by code (the Pixellab image PL_DOOR was 57 px tall = lower than the dog): frame, two panels, handle
constexpr int DOOR_W = 28, DOOR_H = 72;
void door(bool open) {
  const int x = 1, y = FLOOR - DOOR_H + 1;
  fr(x, y, x + DOOR_W - 1, FLOOR);
  if (open) {                                // open: door jambs + dark opening, dots outside
    fr(x + 3, y + 3, x + DOOR_W - 4, FLOOR);
    for (int yy = y + 8; yy < FLOOR - 2; yy += 6) px_(x + DOOR_W / 2, yy);
    return;
  }
  const int mid = y + DOOR_H * 11 / 20;      // handle height
  fr(x + 4, y + 4, x + DOOR_W - 7, mid - 3);
  fr(x + 4, mid + 3, x + DOOR_W - 7, FLOOR - 4);
  u8g2.drawCircle(x + DOOR_W - 4, mid, 1);
}

// The window is higher than the characters' heads (they reach roughly y 60) so it does not interfere with them; top right is free (the paws are in the middle)
void window(bool night) {
  if (night) spr(PL_WINDOW_NIGHT_bits, PL_WINDOW_NIGHT_W, PL_WINDOW_NIGHT_H, 128 - PL_WINDOW_NIGHT_W - 1, 14, false);
  else spr(PL_WINDOW_bits, PL_WINDOW_W, PL_WINDOW_H, 128 - PL_WINDOW_W - 2, 16, false);
}

void stove() { onFloor(PL_STOVE_bits, PL_STOVE_W, PL_STOVE_H, 31, false); }
void bed() { onFloor(PL_BED_bits, PL_BED_W, PL_BED_H, 127 - PL_BED_W, false); }
void table() { onFloor(PL_TABLE_bits, PL_TABLE_W, PL_TABLE_H, 71, false); }
void catChair() { onFloor(PL_CHAIR_bits, PL_CHAIR_W, PL_CHAIR_H, 51, false); }
void shelfWithPots() { spr(PL_SHELF_bits, PL_SHELF_W, PL_SHELF_H, 0, 22, false); }   // above the door (the pots start at y 51)
void picture() { spr(PL_PICTURE_bits, PL_PICTURE_W, PL_PICTURE_H, 52, 24, false); }

// Shelf with finds from walks (under the window, above the bed): 4 pieces in a row, a second row below from the fifth find
void finds(int n) {
  n = min(n, FINDS_SHOWN);
  for (int row = 0; row * 4 < n; row++) {
    int y = 77 + row * 12;
    hl(91, 125, y);
    px_(93, y + 1); px_(123, y + 1);
    for (int i = row * 4; i < min(n, row * 4 + 4); i++) drawFind(i, 96 + (i % 4) * 8, y - 1);
  }
}

}  // namespace

void roomDraw(int stage, uint8_t flags) {
  hl(0, 127, 123);                         // floor
  for (int x = 4; x < 128; x += 16) hl(x, x + 5, 126);   // planks
  door(flags & ROOM_DOOR_OPEN);
  window(flags & ROOM_NIGHT);
  if (flags & ROOM_EMPTY) return;
  if (stage >= 2) { stove(); table(); bed(); }
  if (stage >= 3) { shelfWithPots(); picture(); catChair(); }
  finds(pet.finds);
}

int roomSleepX(int stage) { (void)stage; return BED_SPOT_X - 8; }   // anchor of the lying character; the cat sleeps next to it on the left (CAT_SLEEP_X)
int roomPoopX(int i) { return POOP_SLOTS[constrain(i, 0, 2)]; }
