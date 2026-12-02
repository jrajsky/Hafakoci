#include "room/gfx.h"
#include "core/pet_state.h"
#include "core/tuning.h"
#include "sprites/ui/pl_gfx.h"
#include <math.h>

void drawXBMFlip(int x, int y, int w, int h, const unsigned char* bits, bool flip) {
  const int rowBytes = (w + 7) / 8;
  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      uint8_t b = pgm_read_byte(bits + j * rowBytes + (i >> 3));
      if (b & (1 << (i & 7))) u8g2.drawPixel(x + (flip ? w - 1 - i : i), y + j);
    }
  }
}

void gfxSprite(const unsigned char* bits, int w, int h, int frame, int x, int y, bool flip, bool halo) {
  const int rb = (w + 7) / 8;
  const unsigned char* f = bits + frame * rb * h;
  if (halo) {
    u8g2.setDrawColor(0);
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++)
        if (pgm_read_byte(f + j * rb + (i >> 3)) & (1 << (i & 7))) u8g2.drawBox(x + (flip ? w - 1 - i : i) - 1, y + j - 1, 3, 3);
    u8g2.setDrawColor(1);
  }
  drawXBMFlip(x, y, w, h, f, flip);
}

void gfxPic(const char* const* rows, int n, int x, int y) {
  for (int j = 0; j < n; j++)
    for (int i = 0; rows[j][i]; i++)
      if (rows[j][i] == '#') u8g2.drawPixel(x + i, y + j);
}

void gfxPicHalo(const char* const* rows, int n, int x, int y) {
  u8g2.setDrawColor(0);
  for (int j = 0; j < n; j++)
    for (int i = 0; rows[j][i]; i++)
      if (rows[j][i] == '#') u8g2.drawBox(x + i - 1, y + j - 1, 3, 3);
  u8g2.setDrawColor(1);
  gfxPic(rows, n, x, y);
}

// --- hearts ---
static const char* const HEART_FULL[] = {".###.###.", "#########", "#########", "#########", ".#######.", "..#####..", "...###...", "....#...."};
static const char* const HEART_EMPTY[] = {".###.###.", "#...#...#", "#.......#", "#.......#", ".#.....#.", "..#...#..", "...#.#...", "....#...."};

void drawHeart(int x, int y, int fill) {
  if (fill >= 2) { gfxPic(HEART_FULL, 8, x, y); return; }
  gfxPic(HEART_EMPTY, 8, x, y);
  if (fill == 1)                                                  // left half filled
    for (int j = 0; j < 8; j++) for (int i = 0; i < 5; i++) if (HEART_FULL[j][i] == '#') u8g2.drawPixel(x + i, y + j);
}

void drawHearts(int x, int y, int pts) {
  for (int i = 0; i < HEARTS; i++) {
    int rest = pts - i * PTS_PER_HEART;
    drawHeart(x + i * 11, y, rest >= PTS_PER_HEART ? 2 : rest >= PTS_PER_HEART / 2 ? 1 : 0);
  }
}

// --- objects on the floor ---
static const char* const POOP[] = {
  ".....##....", "....####...", "...######..", "..########.", ".##.####.##", "####.##.####", "############", ".##########."};

void drawPoop(int cx, int floorY) {                               // poop from Pixellab (with flies), bottom at floorY
  gfxSprite(PL_POOP_bits, PL_POOP_W, PL_POOP_H, 0, cx - PL_POOP_W / 2, floorY - PL_POOP_H + 1, false, true);
}

void drawBowlFloor(int cx, int floorY, int food) {
  u8g2.setDrawColor(0);
  u8g2.drawBox(cx - 9, floorY - 9, 19, 10);
  u8g2.setDrawColor(1);
  u8g2.drawHLine(cx - 8, floorY - 7, 17);                         // rim
  u8g2.drawLine(cx - 8, floorY - 7, cx - 6, floorY - 1);
  u8g2.drawLine(cx + 8, floorY - 7, cx + 6, floorY - 1);
  u8g2.drawHLine(cx - 6, floorY - 1, 13);
  if (food >= 1) { u8g2.drawHLine(cx - 6, floorY - 8, 13); }
  if (food >= 2) { u8g2.drawHLine(cx - 4, floorY - 9, 9); }
  if (food >= 3) { u8g2.drawPixel(cx - 2, floorY - 10); u8g2.drawPixel(cx + 1, floorY - 10); }
}

void drawBoneFloor(int cx, int floorY) {
  u8g2.setDrawColor(0);
  u8g2.drawBox(cx - 10, floorY - 7, 21, 8);
  u8g2.setDrawColor(1);
  u8g2.drawBox(cx - 6, floorY - 4, 13, 3);
  u8g2.drawDisc(cx - 8, floorY - 5, 2);
  u8g2.drawDisc(cx - 8, floorY - 1, 2);
  u8g2.drawDisc(cx + 8, floorY - 5, 2);
  u8g2.drawDisc(cx + 8, floorY - 1, 2);
}

void drawBall(int cx, int cy, int r) {
  u8g2.setDrawColor(0);
  u8g2.drawDisc(cx, cy, r + 1);
  u8g2.setDrawColor(1);
  u8g2.drawCircle(cx, cy, r);
  u8g2.drawLine(cx - r + 1, cy - 1, cx + r - 1, cy - 1);          // seam
  u8g2.drawPixel(cx - 1, cy + r / 2);
}

void drawZzz(int x, int y, int t) {                                // Zzz from Pixellab, bottom-left corner (x, y+5), slowly bobs
  int o = (t / 4) % 3;
  gfxSprite(PL_ZZZ_bits, PL_ZZZ_W, PL_ZZZ_H, 0, x, y + 5 - PL_ZZZ_H - o, false, false);
}

void drawSparkle(int cx, int cy, int t) {                         // sparkle from Pixellab, blinks
  if (t % 4 >= 3) return;
  gfxSprite(PL_SPARKLE_bits, PL_SPARKLE_W, PL_SPARKLE_H, 0, cx - PL_SPARKLE_W / 2, cy - PL_SPARKLE_H / 2, false, false);
}

void drawCloud(int cx, int cy, int t) {                           // sad cloud with drops (Pixellab)
  (void)t;
  gfxSprite(PL_CLOUD_bits, PL_CLOUD_W, PL_CLOUD_H, 0, cx - PL_CLOUD_W / 2, cy - PL_CLOUD_H / 2, false, true);
}

void drawBundle(int x, int y) {                                   // bundle on a stick (Pixellab); x, y = top-left corner
  gfxSprite(PL_BUNDLE_bits, PL_BUNDLE_W, PL_BUNDLE_H, 0, x, y, false, true);
}

void drawBundleCarried(int bodyX, bool faceRight, int y) {         // bundle over the shoulder: the stick in front, the bundle behind the back
  gfxSprite(PL_BUNDLE_bits, PL_BUNDLE_W, PL_BUNDLE_H, 0, faceRight ? bodyX - 3 : bodyX - PL_BUNDLE_W + 4, y, faceRight, true);
}

void drawBox(int x, int bottomY) {                                 // cardboard box (Pixellab)
  gfxSprite(PL_BOX_bits, PL_BOX_W, PL_BOX_H, 0, x, bottomY - PL_BOX_H + 1, false, true);
}

void drawNoseWave(int cx, int cy, int t) {                        // smell above the poop (Pixellab)
  gfxSprite(PL_SMELL_bits, PL_SMELL_W, PL_SMELL_H, 0, cx - PL_SMELL_W / 2, cy - PL_SMELL_H - ((t / 3) & 1), false, false);
}

// --- menu icons: pictures from Pixellab (outline lit), icon centre = (cx, cy) ---
static void plIcon(const unsigned char* b, int w, int h, int cx, int cy) { gfxSprite(b, w, h, 0, cx - w / 2, cy - h / 2, false, false); }

static void tileFrame(int cx, int cy) { (void)cx; (void)cy; }

void iconBowl(int cx, int cy, int t) { (void)t; plIcon(PL_BOWL_bits, PL_BOWL_W, PL_BOWL_H, cx, cy); }

void iconBone(int cx, int cy, int t) { (void)t; plIcon(PL_BONE_bits, PL_BONE_W, PL_BONE_H, cx, cy); }

void iconBall(int cx, int cy, int t) { (void)t; plIcon(PL_BALL_bits, PL_BALL_W, PL_BALL_H, cx, cy); }

// Sleepy ball (games menu when the dog is tired): the same ball, shifted a bit left and down, a small "z" and a bigger "Z" top right;
// the bigger Z slowly bobs. The Z is made of lines (no font). Fits in the tile like iconBall (22x22 + difficulty dots under the icon).
static void tinyZ(int x, int y, int s, bool thick) {              // top-left corner, size s x s
  u8g2.drawHLine(x, y, s);
  u8g2.drawHLine(x, y + s - 1, s);
  u8g2.drawLine(x + s - 1, y, x, y + s - 1);
  if (thick) u8g2.drawLine(x + s - 2, y, x, y + s - 2);
}

void iconBallSleepy(int cx, int cy, int t) {
  plIcon(PL_BALL_bits, PL_BALL_W, PL_BALL_H, cx - 4, cy + 1);     // ball x cx-15..cx+6, y cy-10..cy+11
  tinyZ(cx + 9, cy - 3, 4, false);                                // small z
  tinyZ(cx + 11, cy - 11 - ((t / 4) & 1), 6, true);               // bigger Z (x up to cx+16, y from cy-12)
}

// Cleaning: stinky poop with flies (Pixellab clean_stink, 2026-11-24) = the same as the dog shows in the thought bubble; formerly a shovel
void iconClean(int cx, int cy, int t) { (void)t; plIcon(PL_CLEAN_bits, PL_CLEAN_W, PL_CLEAN_H, cx, cy); }

void iconMedicine(int cx, int cy, int t) { (void)t; plIcon(PL_MEDICINE_bits, PL_MEDICINE_W, PL_MEDICINE_H, cx, cy); }

// Medicine with a pause between doses: while waiting the bottle is "switched off" (checkerboard) and an indicator fills below it
void iconMedicineWait(int cx, int cy, int t) {
  if (pet.medWait == 0) { iconMedicine(cx, cy, t); return; }
  iconMedicine(cx, cy - 6, t);
  u8g2.setDrawColor(0);
  for (int y = cy - 18; y <= cy + 6; y++)
    for (int x = cx - 9; x <= cx + 9; x++)
      if ((x + y) & 1) u8g2.drawPixel(x, y);
  u8g2.setDrawColor(1);
  const int w = 28, x0 = cx - w / 2, y0 = cy + 12;                   // indicator: fills as the pause elapses
  u8g2.drawRFrame(x0, y0, w, 7, 2);
  int fill = (int)((uint32_t)(w - 4) * (MED_GAP_S - min<uint32_t>(pet.medWait, MED_GAP_S)) / MED_GAP_S);
  if (fill > 0) u8g2.drawBox(x0 + 2, y0 + 2, fill, 3);
}

void iconMoon(int cx, int cy, int t) { (void)t; plIcon(PL_MOON_bits, PL_MOON_W, PL_MOON_H, cx, cy); }

void iconHeartBig(int cx, int cy, int t) { (void)t; plIcon(PL_HEART_bits, PL_HEART_W, PL_HEART_H, cx, cy); }

void iconSick(int cx, int cy, int t) { (void)t; plIcon(PL_SICK_bits, PL_SICK_W, PL_SICK_H, cx, cy); }

// Tricks: pictures from Pixellab. Learned tricks are drawn SOLID (outer outline lit, fill lit, inner lines dark),
// unlearned only as an outline; the paw is a paw print drawn by code.
static void plIconSolid(const unsigned char* b, int w, int h, int cx, int cy) {
  constexpr int MW = 40, MH = 40;
  if (w > MW || h > MH) { plIcon(b, w, h, cx, cy); return; }
  static uint8_t g[MH + 2][MW + 2];                          // 0 dark inside, 1 lit (outline), 2 outer background
  static uint16_t stk[(MW + 2) * (MH + 2)];
  const int rb = (w + 7) / 8, gw = w + 2, gh = h + 2;
  for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) g[y][x] = 0;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      if (pgm_read_byte(b + y * rb + (x >> 3)) & (1 << (x & 7))) g[y + 1][x + 1] = 1;
  int sp = 0;
  stk[sp++] = 0; g[0][0] = 2;                                // flood fill of the outer background from the corner (the border is always dark)
  while (sp) {
    int v = stk[--sp], x = v % gw, y = v / gw;
    const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; k++) {
      int nx = x + dx[k], ny = y + dy[k];
      if (nx < 0 || ny < 0 || nx >= gw || ny >= gh || g[ny][nx] != 0) continue;
      g[ny][nx] = 2; stk[sp++] = ny * gw + nx;
    }
  }
  for (int y = 1; y <= h; y++)
    for (int x = 1; x <= w; x++) {
      bool on;
      if (g[y][x] == 2) continue;
      if (g[y][x] == 0) on = true;                           // closed fill
      else {                                                 // outline: lit only when it borders the outside
        on = false;
        for (int dy = -1; dy <= 1 && !on; dy++) for (int dx = -1; dx <= 1; dx++) if (g[y + dy][x + dx] == 2) { on = true; break; }
      }
      if (on) u8g2.drawPixel(cx - w / 2 + x - 1, cy - h / 2 + y - 1);
    }
}

// An unlearned trick that was already trained today is dimmed (checkerboard) = not any more today
static void trickDim(int i, int cx, int cy) {
  if (petTrickKnown(i) || !petTrickTrainedToday(i)) return;
  u8g2.setDrawColor(0);
  for (int y = cy - 17; y <= cy + 17; y++)
    for (int x = cx - 17; x <= cx + 17; x++)
      if ((x + y) & 1) u8g2.drawPixel(x, y);
  u8g2.setDrawColor(1);
}

static void trickIcon(int i, const unsigned char* b, int w, int h, int cx, int cy, bool dim = true) {
  if (petTrickKnown(i)) plIconSolid(b, w, h, cx, cy); else plIcon(b, w, h, cx, cy);
  if (dim) trickDim(i, cx, cy);
}

void iconTrickSit(int cx, int cy, int t) { (void)t; trickIcon(0, PL_SIT_bits, PL_SIT_W, PL_SIT_H, cx, cy); }

void iconTrickLie(int cx, int cy, int t) { (void)t; trickIcon(1, PL_LIE_bits, PL_LIE_W, PL_LIE_H, cx, cy); }

void iconTrickFetch(int cx, int cy, int t) { (void)t; trickIcon(2, PL_FETCH_bits, PL_FETCH_W, PL_FETCH_H, cx, cy); }

void iconTrickPaw(int cx, int cy, int t) {                         // paw print: pad + 4 toes; solid = knows it
  (void)t;
  const bool solid = petTrickKnown(3);
  static const int8_t TOE[4][2] = {{-10, -2}, {-4, -8}, {4, -8}, {10, -2}};
  for (auto& o : TOE) { if (solid) u8g2.drawFilledEllipse(cx + o[0], cy + o[1], 3, 4); else u8g2.drawEllipse(cx + o[0], cy + o[1], 3, 4); }
  if (solid) u8g2.drawFilledEllipse(cx, cy + 6, 9, 7); else u8g2.drawEllipse(cx, cy + 6, 9, 7);
  trickDim(3, cx, cy);
}

// Paw 11x10 (centre cx, top edge cy - 5): two toes on top, two on the sides, a pad with a notch at the bottom.
// solid = walked (solid), otherwise only an outline of the same shape (formerly 4 dots + an oval = looked like a face, 2026-11-17)
void drawPaw(int cx, int cy, bool solid) {
  static const uint16_t PAW[10] = {   // bit 10 = left column
    0b00011011000, 0b00111011100, 0b00111011100, 0b10010001001, 0b11000000011,
    0b11001110011, 0b00011111000, 0b00111111100, 0b00111111100, 0b00011011000 };
  auto on = [&](int x, int y) { return x >= 0 && x < 11 && y >= 0 && y < 10 && ((PAW[y] >> (10 - x)) & 1); };
  for (int y = 0; y < 10; y++)
    for (int x = 0; x < 11; x++)
      if (on(x, y) && (solid || !on(x - 1, y) || !on(x + 1, y) || !on(x, y - 1) || !on(x, y + 1)))
        u8g2.drawPixel(cx - 5 + x, cy - 5 + y);
}

void drawPawBig(int cx, int cy) {
  static const int8_t TOE[4][2] = {{-6, -1}, {-2, -5}, {2, -5}, {6, -1}};
  for (auto& o : TOE) u8g2.drawDisc(cx + o[0], cy + o[1], 1);
  u8g2.drawFilledEllipse(cx, cy + 3, 5, 3);
}

void drawFind(int kind, int cx, int by) {
  switch (kind % 3) {
    case 0:                                                           // bone
      u8g2.drawBox(cx - 2, by - 2, 5, 2);
      u8g2.drawBox(cx - 4, by - 3, 2, 4);
      u8g2.drawBox(cx + 3, by - 3, 2, 4);
      break;
    case 1:                                                           // ball
      u8g2.drawCircle(cx, by - 3, 3);
      u8g2.drawPixel(cx - 1, by - 4);
      break;
    default:                                                          // stick with a twig
      u8g2.drawLine(cx - 4, by, cx + 4, by - 5);
      u8g2.drawLine(cx - 4, by - 1, cx + 4, by - 6);
      u8g2.drawLine(cx, by - 3, cx - 1, by - 6);
      break;
  }
}

void iconTricks(int cx, int cy, int t) {                            // "tricks" tile: sitting dog + a star
  (void)t;
  trickIcon(0, PL_SIT_bits, PL_SIT_W, PL_SIT_H, cx - 5, cy + 2, false);
  drawSparkle(cx + 9, cy - 7, t);
}

void gfxActor(const unsigned char* bits, int w, int h, int frame, int cx, int bodyX, int floor, bool rawLeft, bool faceRight, bool halo) {
  bool flip = rawLeft ? faceRight : !faceRight;
  int x = bodyX - (flip ? w - 1 - cx : cx);
  gfxSprite(bits, w, h, frame, x, floor - h + 1, flip, halo);
}

// Bowl from DOGQEAT (12x8 cutout from the last frame, in the sprite from the 4th frame): the same place relative to the dog as in the sprite.
// bodyX = dog's body centre, floor = y of the feet, food > 0 = poured granules
void drawBowlSprite(int bodyX, int floor, bool faceRight, int food) {
  static const char* const B[] = {
    "............", "..########..", ".#..........", "..#########.", "..#########.", "..########..", "...#######..", "............"};
  int x = faceRight ? bodyX + 19 : bodyX - 30;
  int y = floor - 7;
  for (int r = 0; r < 8; r++)
    for (int c = 0; c < 12; c++)
      if (B[r][faceRight ? 11 - c : c] == '#') u8g2.drawPixel(x + c, y + r);
  if (food > 0) for (int i = 0; i < 4; i++) u8g2.drawPixel(x + 3 + i * 2, y + 1 - (i & 1));
}

// Empty battery and next to it a plug with a cable ("charge me"). s = scale (1 = 25x8 px), t = phase: the last bar in the battery blinks
void drawPlugBattery(int x, int y, int s, int t) {
  const int w = 14 * s, h = 8 * s, lw = s > 1 ? 2 : 1, cy = y + h / 2;
  for (int i = 0; i < lw; i++) u8g2.drawFrame(x + i, y + i, w - 2 * i, h - 2 * i);   // body
  u8g2.drawBox(x + w, cy - s, s, 2 * s);                                               // positive pole
  if (t % 2 == 0) u8g2.drawBox(x + lw + s, y + lw + s, 2 * s, h - 2 * (lw + s));        // last bar
  const int px = x + w + 2 * s;                                                        // the plug points its pins at the pole
  u8g2.drawBox(px, cy - 2 * s, 2 * s, lw);                                             // two pins
  u8g2.drawBox(px, cy + 2 * s - lw, 2 * s, lw);
  u8g2.drawBox(px + 2 * s, cy - 3 * s, 4 * s, 6 * s);                                  // plug body
  u8g2.drawBox(px + 6 * s, cy - lw / 2, 3 * s, lw);                                    // cable
}
