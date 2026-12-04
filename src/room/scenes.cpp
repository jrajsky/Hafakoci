#include "room/scenes.h"
#include "room/gfx.h"
#include "room/home.h"
#include "room/room.h"
#include "room/pet_free.h"
#include "core/pet_state.h"
#include "core/sound.h"
#include "core/timekeeper.h"
#include "sprites/dog/dog_walk.h"
#include "sprites/dog/dog_down.h"
#include "room/celebrate.h"
#include "core/energy.h"
#include "sprites/dog/dog_bowl.h"
#include "sprites/cat/cat_walk.h"
#include "sprites/cat/cat_hello.h"
#include "sprites/cat/cat_sweep.h"
#include "sprites/cat/cat_nose.h"
#include "sprites/cat/cat_sleep.h"
#include "sprites/cat/cat_sad.h"
#include "sprites/cat/cat_unpack.h"
#include "sprites/cat/cat_box_v4.h"
#include "sprites/cat/cat_box_v5.h"
#include "sprites/cat/cat_openbox.h"
#include "sprites/cat/cat_spoon.h"

namespace {

SceneId cur = SC_ARRIVE;
int t = 0;                                  // scene step (SCENE_MS)
uint32_t nowEp = 0;
int dogX, face;                             // dog position and direction at the start of the scene (face +1 right)
int standX, n0;                             // feeding / cleaning

inline int sgn(int v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
inline int ticksToFrame(int ticks, uint32_t ms) { return (int)((uint32_t)ticks * SCENE_MS / ms); }
inline int ticksOf(int frames, uint32_t ms) { return (int)((uint32_t)frames * ms / SCENE_MS); }          // length of a segment of `frames` frames
inline int ticksOf(Mode m, int loops = 1) { return ticksOf(ANIMS[m].frames * loops, ANIMS[m].ms); }
inline int animFrame(Mode m, int ticks) { return ticksToFrame(ticks, ANIMS[m].ms) % ANIMS[m].frames; }
inline int animFrameClamp(Mode m, int ticks) { return min(ticksToFrame(ticks, ANIMS[m].ms), ANIMS[m].frames - 1); }

// Cat clips from the 2026-11-13 batch face left (like the dog): rawLeft = true, faceRight = where the cat looks
inline void catSprite(const unsigned char* bits, int w, int h, int frame, int cx, int x, bool faceRight) {
  gfxActor(bits, w, h, frame, cx, x, FLOOR_Y, true, faceRight);
}

void begin(uint8_t flags = 0) {             // base of every frame: room + poop
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  homeDrawBackground(flags);
}
void finish() { u8g2.sendBuffer(); }

void heartsRising(int x, int y, int k) {    // k = how many steps since the start of the effect
  for (int i = 0; i < 2; i++) {
    int yy = y - k - i * 9;
    if (yy < y - 28) continue;
    drawHeart(x - 5 + i * 9 - (i ? 0 : 3), yy, 2);
  }
}

// --- Arrival and leaving (leaving = arrival reversed) ---
constexpr int ENT_LEN = 76;
int entDogX(int tt) { return tt < 6 ? DOOR_CX : tt < 34 ? DOOR_CX + (tt - 6) * 2 : DOOR_CX + 56; }
int entCatX(int tt) { return tt < 14 ? DOOR_CX : tt < 29 ? DOOR_CX + (tt - 14) * 2 : tt < 48 ? 45 : tt < 63 ? 45 - (tt - 48) * 2 : DOOR_CX; }

void carriedBundle(int bodyX, bool right, int ta) {      // bundle on a stick over the shoulder, bobs slightly
  drawBundleCarried(bodyX, right, FLOOR_Y - 58 - (ta / 2) % 2);
}

bool sEntrance(bool reverse) {
  int ta = t;
  int tt = reverse ? ENT_LEN - 1 - ta : ta;
  int ttn = reverse ? ENT_LEN - 1 - (ta + 1) : ta + 1;
  begin((tt >= 2 && tt < 66) ? ROOM_DOOR_OPEN : 0);
  if (pet.phase == PH_EMPTY || true) {}
  // cat
  bool catVis = tt >= 14 && tt < 64;
  if (catVis) {
    int x = entCatX(tt), dx_ = entCatX(ttn) - x;
    static bool catRight = true;
    if (dx_) catRight = dx_ > 0;
    if (dx_) gfxActor(CATWALK_bits, CATWALK_W, CATWALK_H, (ta / 2) % CATWALK_FRAMES, CATWALK_CX, x, FLOOR_Y, false, catRight);
    else {
      int wave = (tt >= 34 && tt < 48) ? ((ta - 34) * CATHELLO_FRAMES / 12) % CATHELLO_FRAMES : 0;
      gfxActor(CATHELLO_bits, CATHELLO_W, CATHELLO_H, wave, CATHELLO_CX, x, FLOOR_Y, false, !reverse || catRight);
    }
  }
  // dog
  if (tt >= 4) {
    int x = entDogX(tt), dx_ = entDogX(ttn) - x;
    static bool dogRight = true;
    if (dx_) dogRight = dx_ > 0; else dogRight = !reverse;
    int dogEnd = entDogX(34);
    if (tt < 38) drawAnim(WBUNDLE, dx_ ? animFrame(WBUNDLE, ta) : 0, x, FLOOR_Y, dogRight);       // walk with a bundle on a stick
    else drawAnim(IDLE, animFrame(IDLE, ta), x, FLOOR_Y, dogRight);
    if (tt >= 38 && tt < 57) drawBundle(dogEnd - 24, FLOOR_Y - 8);
    else if (tt < 62) drawSparkle(dogEnd - 18, FLOOR_Y - 8 - (tt - 57) * 2, tt);
  }
  finish();
  if (++t >= ENT_LEN) {
    if (!reverse) { petArrive(nowEp); freeInit(pet.stage); freeSetPos(entDogX(34), 1); freeResume(); }
    else { petLeave(nowEp); }
    return false;
  }
  if (t == 3 || t == 66) soundPlay(SND_CLICK);
  if (!reverse && t == 38) soundPlay(SND_HOP);
  return true;
}

// --- Warning ---
bool sWarnEnter() {
  constexpr int LEN = 64;
  begin((t >= 6 && t < 46) ? ROOM_DOOR_OPEN : 0);
  const int target = 80;
  int dd = abs(dogX - target), walkT = (dd + 2) / 3;
  int tSit = walkT + ticksOf(DROP), tSad = tSit + ticksOf(SITDOWN);
  if (t < walkT) drawAnim(WALK, animFrame(WALK, t), dogX + sgn(target - dogX) * min(dd, t * 3), FLOOR_Y, target > dogX);
  else if (t < tSit) drawAnim(DROP, animFrameClamp(DROP, t - walkT), target, FLOOR_Y, false);
  else if (t < tSad) drawAnim(SITDOWN, animFrameClamp(SITDOWN, t - tSit), target, FLOOR_Y, false);
  else drawAnim(SADHOLD, animFrame(SADHOLD, t - tSad), target, FLOOR_Y, false);
  if (t >= 8) {
    int cx = min(DOOR_CX + (t - 8) * 2, 28);
    if (cx < 28) {                                                   // the cat walks with the bundle on a stick (stick drawn by code, keeps its shape)
      gfxActor(CATWALK_bits, CATWALK_W, CATWALK_H, (t / 2) % CATWALK_FRAMES, CATWALK_CX, cx, FLOOR_Y, false, true);
      carriedBundle(cx, true, t);
    }
    else {
      int f = ticksToFrame(t - 8 - (28 - DOOR_CX) / 2, 140);
      catSprite(CATSAD_bits, CATSAD_W, CATSAD_H, f < 6 ? f : 6 + (f - 6) % 6, CATSAD_CX, cx, true);
      drawBundle(40, FLOOR_Y - 8);
    }
  }
  if (t > 40) { drawCloud(28, FLOOR_Y - 70, t / 3); drawCloud(66, FLOOR_Y - 52, t / 3 + 2); }
  finish();
  return ++t < LEN;
}

bool sUnpack() {
  constexpr int LEN = 66;
  constexpr int T0 = 10;                                       // the cat unpacks the bundle (CATUNPACK includes the bundle on the floor)
  const int tUnpackEnd = T0 + ticksOf(CATUNPACK_FRAMES, 100);
  begin((t >= 24 && t < 56) ? ROOM_DOOR_OPEN : 0);
  if (t < T0) homeDrawWarning(t / 3);
  else {
    if (t < tUnpackEnd) catSprite(CATUNPACK_bits, CATUNPACK_W, CATUNPACK_H, min(ticksToFrame(t - T0, 100), CATUNPACK_FRAMES - 1), CATUNPACK_CX, 29, true);
    int tJump = T0 + 6;
    if (t >= tJump) {
      celDogDraw(ticksToFrame(t - tJump, 90), 80, FLOOR_Y);
    } else drawAnim(SADHOLD, animFrame(SADHOLD, t), 80, FLOOR_Y, false);
    if (t >= tUnpackEnd) {
      int cx = 28 - (t - tUnpackEnd) * 2;
      if (cx > DOOR_CX) gfxActor(CATWALK_bits, CATWALK_W, CATWALK_H, (t / 2) % CATWALK_FRAMES, CATWALK_CX, cx, FLOOR_Y, false, false);
    }
    if (t >= T0 + 8 && t < T0 + 26) drawSparkle(46, FLOOR_Y - 26 - (t - T0 - 8) / 2, t);
  }
  finish();
  if (t == 12) soundPlay(SND_CATCH);
  if (++t >= LEN) { petUnpack(); freeSetPos(80, 1); freeResume(); return false; }
  return true;
}

// --- New furniture ---
bool sStageUp() {
  constexpr int LEN = 92;
  static bool alt = false;                                      // the two box-carrying clips alternate
  if (t == 0) alt = !alt;
  int newStage = pet.stage + 1;
  const int tOpen = 26, tOpenEnd = tOpen + ticksOf(CATOPENBOX_FRAMES, 100);
  const int tShow = tOpenEnd + 4;                               // new furniture appears from the box
  bool placed = t >= tShow;
  begin((t >= 2 && t < LEN - 8) ? ROOM_DOOR_OPEN : 0);
  if (placed) { u8g2.clearBuffer(); roomDraw(newStage, (t >= 2 && t < LEN - 8) ? ROOM_DOOR_OPEN : 0); }
  int catX = t < tOpen ? DOOR_CX + max(0, t - 4) * 2 : t < tShow + 8 ? 59 : max(DOOR_CX, 59 - (t - tShow - 8) * 2);
  if (t >= 4 && catX > DOOR_CX + 1) {
    if (t < tOpen) {
      if (alt) catSprite(CATBOX4_bits, CATBOX4_W, CATBOX4_H, ticksToFrame(t, 100) % CATBOX4_FRAMES, CATBOX4_CX, catX, true);
      else catSprite(CATBOX5_bits, CATBOX5_W, CATBOX5_H, ticksToFrame(t, 100) % CATBOX5_FRAMES, CATBOX5_CX, catX, true);
    } else if (t < tShow) {
      catSprite(CATOPENBOX_bits, CATOPENBOX_W, CATOPENBOX_H, min(ticksToFrame(t - tOpen, 100), CATOPENBOX_FRAMES - 1), CATOPENBOX_CX, catX, true);
    } else if (t < tShow + 8) {
      gfxActor(CATHELLO_bits, CATHELLO_W, CATHELLO_H, ((t - tShow) / 2) % CATHELLO_FRAMES, CATHELLO_CX, catX, FLOOR_Y, false, true);
    } else {
      gfxActor(CATWALK_bits, CATWALK_W, CATWALK_H, (t / 2) % CATWALK_FRAMES, CATWALK_CX, catX, FLOOR_Y, false, false);
    }
  }
  if (t >= tShow - 6 && t < tShow + 12) drawSparkle(73, FLOOR_Y - 14 - (t - tShow + 6), t);
  if (t >= tShow) celDogDraw(ticksToFrame(t - tShow, 90), 98, FLOOR_Y);
  else drawAnim(IDLE, animFrame(IDLE, t), 98, FLOOR_Y, false);
  finish();
  if (t == tShow) soundPlay(SND_WIN);
  if (++t >= LEN) { petStageUp(); freeSetStage(pet.stage); freeSetPos(98, -1); freeResume(); return false; }
  return true;
}
// --- Feeding ---
void feedStart(bool snack) {
  dogX = constrain(freePx(), 20, 108);
  face = freeDir();
  standX = snack ? dogX : constrain(dogX + face * 24, 46, 94);   // the bowl in the sprite is 19..30 px in front of the body centre
}

bool sFeed(bool snack) {
  constexpr int WALK_T = 8, END_T = 12;
  const Mode mIn = snack ? BONEIN : QEATDOWN, mMid = snack ? BONELOOP : QEATLOOP, mOut = snack ? BONEOUT : QEATUP;
  int dist = abs(standX - dogX);
  int walkTicks = snack ? 0 : min(WALK_T, (dist + 2) / 3);
  int tDrop = 3 + walkTicks;
  int tIn = tDrop + (snack ? 0 : ticksOf(DROP));
  int tMid = tIn + ticksOf(mIn), tOut = tMid + ticksOf(mMid, snack ? 2 : 4);
  int tRise = tOut + ticksOf(mOut), tEnd = tRise + (snack ? 0 : ticksOf(RISE)), tLen = tEnd + END_T;
  begin();
  bool right = face > 0;
  if (!snack && t >= 2) drawBowlSprite(standX, FLOOR_Y, right, t < tIn + 2 ? 1 : 0);
  int x = standX;
  if (t < 3) { x = dogX; drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, right); }
  else if (t < tDrop) { x = dogX + face * min(dist, (t - 3) * 3); drawAnim(WALK, animFrame(WALK, t), x, FLOOR_Y, right); }
  else if (t < tIn) drawAnim(DROP, animFrameClamp(DROP, t - tDrop), x, FLOOR_Y, right);
  else if (t < tMid) drawAnim(mIn, animFrameClamp(mIn, t - tIn), x, FLOOR_Y, right);
  else if (t < tOut) drawAnim(mMid, animFrame(mMid, t - tMid), x, FLOOR_Y, right);
  else if (t < tRise) drawAnim(mOut, animFrameClamp(mOut, t - tOut), x, FLOOR_Y, right);
  else if (t < tEnd) drawAnim(RISE, animFrameClamp(RISE, t - tRise), x, FLOOR_Y, right);
  else { drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, right); heartsRising(x, FLOOR_Y - 66, t - tEnd); }
  finish();
  if (t == tMid) soundPlay(SND_SNIFF);
  if (t == tEnd || (snack && t == tRise + ticksOf(mOut))) soundPlay(SND_CATCH);
  if (++t >= tLen) {
    petFeed(snack, nowEp);
    freeSetPos(standX, face);
    freeResume();
    return false;
  }
  return true;
}

// --- Cleaning ---
// The cat walks to the poop, holds her nose (the first time), sweeps (the broom is long: she stands CLEAN_REACH px from the poop) and leaves.
constexpr int CLEAN_REACH = 30, NOSE_T = 32, SWEEP_T = 29, SWEEP_POOF = 21, CAT_SWEEP_DROP = 5;
int  cleanCatX(int i) { int p = roomPoopX(i); return p + CLEAN_REACH <= 118 ? p + CLEAN_REACH : p - CLEAN_REACH; }
bool cleanFaceRight(int i) { return cleanCatX(i) < roomPoopX(i); }

struct CleanPose { int x; bool right; int kind; int k; int cleaned; };   // kind 0 walk, 1 nose, 2 sweeping, 3 leaving done (k = ticks after leaving)
// Timeline of cleaning: for tick tt returns the cat's position; total = length of the whole cleaning
CleanPose cleanPose(int tt, int n, int* total) {
  CleanPose r = {DOOR_CX, true, 0, 0, 0};
  bool found = false;
  int pos = DOOR_CX, sum = 0;
  auto walk = [&](int target, int speed) {
    int w = (abs(target - pos) + speed - 1) / speed;
    if (!found && tt < w) { r.x = pos + (target > pos ? 1 : -1) * tt * speed; r.right = target > pos; r.kind = 0; found = true; }
    if (!found) tt -= w;
    sum += w; pos = target;
  };
  for (int i = 0; i < n; i++) {
    walk(cleanCatX(i), 2);
    if (i == 0) {
      if (!found && tt < NOSE_T) { r = {pos, cleanFaceRight(i), 1, tt, 0}; found = true; }
      if (!found) tt -= NOSE_T;
      sum += NOSE_T;
    }
    if (!found && tt < SWEEP_T) { r = {pos, cleanFaceRight(i), 2, tt, i}; found = true; }
    if (!found) tt -= SWEEP_T;
    sum += SWEEP_T;
    if (!found) r.cleaned = i + 1;
  }
  walk(DOOR_CX, 3);
  if (!found) { r = {DOOR_CX, false, 3, tt, n}; found = true; }
  sum += 22;
  if (total) *total = sum;
  return r;
}

bool sClean() {
  int n = n0;
  if (n == 0) return false;
  int dx = 112;                                                        // the dog stands sideways so he does not overlap the cat
  int total;
  CleanPose c = cleanPose(t, n, &total);
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  roomDraw(pet.stage, (c.kind == 3 && c.k >= 1) || t < 3 ? 0 : ROOM_DOOR_OPEN);
  for (int i = c.cleaned; i < n; i++) {                                // a cleaned poop is not drawn, a swept one vanishes in the middle of sweeping
    if (c.kind == 2 && i == c.cleaned && c.k >= SWEEP_POOF) continue;
    drawPoop(roomPoopX(i), FLOOR_Y);
    if (i == c.cleaned) {                                              // flies and smell
      for (int k = 0; k < 3; k++) {
        int a = (t * 5 + k * 40) % 120;
        u8g2.drawPixel(roomPoopX(i) + (int)(8 * cos(a * 0.0523f)), FLOOR_Y - 14 + (int)(5 * sin(a * 0.0523f * 2)));
      }
      drawNoseWave(roomPoopX(i), FLOOR_Y - 12, t);
    }
  }
  // the dog watches and hops after the cleaning
  if (c.kind == 3 && c.k < 21) celDogDraw(ticksToFrame(c.k, 90), dx, FLOOR_Y);
  else drawAnim(IDLE, animFrame(IDLE, t), dx, FLOOR_Y, false);
  // cat
  if (c.kind == 0) gfxActor(CATWALK_bits, CATWALK_W, CATWALK_H, (t / 2) % CATWALK_FRAMES, CATWALK_CX, c.x, FLOOR_Y, false, c.right);
  else if (c.kind == 1) {                                              // holds her nose: 0..6, holds, back
    int up = ticksToFrame(NOSE_T, 1) ;                                 // (only for readability: segment lengths below)
    (void)up;
    int f;
    if (c.k < 12) f = min(ticksToFrame(c.k, 120), CATNOSE_FRAMES - 1);
    else if (c.k < 20) f = CATNOSE_FRAMES - 1 - ((c.k / 3) & 1);   // holds (moves slightly)
    else f = max(0, CATNOSE_FRAMES - 1 - ticksToFrame(c.k - 20, 120));
    gfxActor(CATNOSE_bits, CATNOSE_W, CATNOSE_H, f, CATNOSE_CX, c.x, FLOOR_Y, true, c.right);
  } else if (c.kind == 2) {                                            // sweeping: 0..4 takes out the broom, 5..15 sweeps
    int f = c.k < 7 ? ticksToFrame(c.k, 100) : 5 + ticksToFrame(c.k - 7, 100) % 11;
    // the feet are 6 px above the bottom in the sprite (other cat clips 1 px; below them is only the end of the broom) -> 5 px lower
    gfxActor(CATSWEEP_bits, CATSWEEP_W, CATSWEEP_H, min(f, CATSWEEP_FRAMES - 1), CAT_SWEEP_CX, c.x, FLOOR_Y + CAT_SWEEP_DROP, true, c.right);
  }
  if (c.kind == 2 && c.k == SWEEP_POOF) soundPlay(SND_SCRATCH);
  if (c.kind == 3 && c.k < 6) drawSparkle(c.x + 14, FLOOR_Y - 8, c.k);
  finish();
  if (++t >= total) { petCleanAll(); soundPlay(SND_WIN); freeSetPos(dx, -1); freeResume(); return false; }
  return true;
}

// --- Medicine ---
// The sick dog lies; he gets up, the cat holds out a spoon (CATSPOON), the dog grimaces "yuck" (GRIMACE) and either hops, or
// (a dose remains) lies down again. The cat stands on the side where there is more room next to the dog and looks at him.
bool sMed() {
  constexpr int LYING_T = 6, PAUSE_T = 6, JUMP_T = 22;
  int x = constrain(freePx(), 34, 94);
  bool stillSick = pet.sickDoses > 1;
  bool right = x <= 64;                                          // the dog looks right, the cat is on its right
  int catX = right ? x + 36 : x - 36;
  int tUp = LYING_T, tRise = tUp + ticksOf(LIEUP), tHold = tRise + ticksOf(RISE);
  int tBleh = tHold + ticksOf(CATSPOON_FRAMES, 120), tPause = tBleh + ticksOf(GRIMACE), tAfter = tPause + PAUSE_T;
  int tLie = tAfter + ticksOf(DROP), tEnd = tAfter + (stillSick ? ticksOf(DROP) + ticksOf(LIE) : JUMP_T);
  begin();
  if (t < tUp) drawAnim(LSICK, animFrame(LSICK, t), x, FLOOR_Y, right);
  else if (t < tRise) drawAnim(LIEUP, animFrameClamp(LIEUP, t - tUp), x, FLOOR_Y, right);
  else if (t < tRise + ticksOf(RISE)) drawAnim(RISE, animFrameClamp(RISE, t - tRise), x, FLOOR_Y, right);
  else if (t < tBleh) drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, right);
  else if (t < tPause) drawAnim(GRIMACE, animFrameClamp(GRIMACE, t - tBleh), x, FLOOR_Y, right);
  else if (t < tAfter) drawAnim(GRIMACE, ANIMS[GRIMACE].frames - 1, x, FLOOR_Y, right);
  else if (stillSick) {
    if (t < tLie) drawAnim(DROP, animFrameClamp(DROP, t - tAfter), x, FLOOR_Y, right);
    else drawAnim(LIE, animFrameClamp(LIE, t - tLie), x, FLOOR_Y, right);
  } else celDogDraw(ticksToFrame(t - tAfter, 90), x, FLOOR_Y);
  if (t >= tRise + ticksOf(RISE) && t < tPause)                  // the cat holds out the spoon (after handing it over she stays in the last frame)
    catSprite(CATSPOON_bits, CATSPOON_W, CATSPOON_H, min(ticksToFrame(t - tRise - ticksOf(RISE), 120), CATSPOON_FRAMES - 1), CATSPOON_CX, catX, !right);
  if (t == tBleh) soundPlay(SND_BAD);
  finish();
  if (++t >= tEnd) { petMedicine(); freeSetPos(x, right ? 1 : -1); freeResume(); return false; }
  return true;
}

// --- Sleep ---
// The dog walks to the bed and lies down; the cat comes in through the door and curls up on the left. Then waiting for the display to go off.
constexpr int CAT_SLEEP_T0 = 4;
bool sBed(bool autoSleep, bool nap = false) {
  int target = roomSleepX(pet.stage);
  int dist = abs(target - dogX);
  int walkT = (dist + 2) / 3;
  int tDrop = 2 + walkT, tLie = tDrop + ticksOf(DROP), tLying = tLie + ticksOf(LIE);
  int tStretch = nap ? ticksOf(STRETCH) : 0;                  // nap: after lying down it also stretches (like when going dark through inactivity)
  tLying += tStretch;
  int catWalk = (CAT_SLEEP_X - DOOR_CX + 1) / 2, tCat = CAT_SLEEP_T0 + catWalk;     // the cat has arrived
  int tCatDone = tCat + ticksOf(CATSLEEP_FRAMES, 110);
  int tDark = max(tLying + (int)BED_DARK_AFTER_TICKS, tCatDone + 20);
  uint8_t flags = t >= tDrop ? ROOM_NIGHT : 0;
  if (t >= 2 && t < tCat + 3) flags |= ROOM_DOOR_OPEN;
  begin(flags);
  bool right = target > dogX;
  if (t < 2) drawAnim(IDLE, animFrame(IDLE, t), dogX, FLOOR_Y, face > 0);
  else if (t < tDrop) drawAnim(WALK, animFrame(WALK, t), dogX + sgn(target - dogX) * min(dist, (t - 2) * 3), FLOOR_Y, right);
  else if (t < tLie) drawAnim(DROP, animFrameClamp(DROP, t - tDrop), target, FLOOR_Y, dist ? right : face > 0);
  else if (t < tLie + tStretch) drawAnim(STRETCH, animFrameClamp(STRETCH, t - tLie), target, FLOOR_Y, dist ? right : face > 0);
  else if (t < tLying) drawAnim(LIE, animFrameClamp(LIE, t - tLie - tStretch), target, FLOOR_Y, dist ? right : face > 0);
  else { drawAnim(LSLEEP, (t / 3) % ANIMS[LSLEEP].frames, target, FLOOR_Y, dist ? right : face > 0); drawZzz(target + 6, FLOOR_Y - 26, t); }
  if (t >= CAT_SLEEP_T0 && t < tCat) gfxActor(CATWALK_bits, CATWALK_W, CATWALK_H, (t / 2) % CATWALK_FRAMES, CATWALK_CX, DOOR_CX + (t - CAT_SLEEP_T0) * 2, FLOOR_Y, false, true);
  else if (t >= tCat) {
    homeDrawCatSleep(ticksToFrame(t - tCat, 110));
    if (t >= tCatDone) drawZzz(CAT_SLEEP_X + 6, FLOOR_Y - 26, t + 5);
  }
  (void)autoSleep;
  finish();
  if (t == tDrop) soundPlay(SND_DOWN);
  if (++t >= tDark) { if (!autoSleep && !nap) petPutToBed(nowEp); freeSetPos(target, 1); return false; }
  return true;
}

// Nap: after a game at 0 % energy the dog yawns (YAWN), walks to the bed, lies down, stretches and falls asleep (sBed); then the display goes off
bool napYawned = false;
bool sNap() {
  const int tYawn = ticksOf(YAWN) + 4;
  if (!napYawned) {
    begin();
    drawAnim(YAWN, animFrameClamp(YAWN, t), dogX, FLOOR_Y, face > 0);
    finish();
    if (t == 0) soundPlay(SND_BAD);
    if (++t >= tYawn) { napYawned = true; t = 0; }
    return true;
  }
  return sBed(false, true);
}

// Greeting: the dog and the cat rejoice (celebrate.cpp), hearts rise at the top; after a nap (nap) a joy bonus on top
// and with a small chance a find on the shelf, after an ordinary break only a little joy
bool sGreet(bool nap) {
  static bool find0;
  constexpr int LEN = 60, T_FIND = 30;
  if (t == 0) find0 = nap && (int)(esp_random() % 100) < NAP_FIND_PCT;
  begin();
  if (find0 && t >= T_FIND) { drawFind(pet.finds, 96, FLOOR_Y); drawSparkle(96, FLOOR_Y - 14, t); }
  if (celPair()) celPairDraw(ticksToFrame(t, 90), 30, 64, FLOOR_Y);
  else { celCatDraw(ticksToFrame(t, 90), 30, FLOOR_Y); celDogDraw(ticksToFrame(t, 90), 64, FLOOR_Y); }
  heartsRising(64, FLOOR_Y - 70, t / 2);
  finish();
  if (t == 0) soundPlay(SND_PARTY);
  if (find0 && t == T_FIND) soundPlay(SND_WIN);
  if (++t >= LEN) {
    if (find0 && pet.finds < 60000) pet.finds++;
    petAddJoy(nap ? NAP_JOY : BREAK_JOY);
    energyGreetDone();
    freeSetPos(64, 1);
    freeResume();
    return false;
  }
  return true;
}

// Morning: the dog gets up, stretches (STRETCH), yawns (YAWN), the cat gets up and leaves through the door
bool sWake() {
  int spot = roomSleepX(pet.stage);
  int tRise = ticksOf(LIEUP), tStretch = tRise + ticksOf(STRETCH), tIdle = tStretch + ticksOf(RISE), tYawn = tIdle + ticksOf(YAWN);
  int tCatUp = ticksOf(CATSLEEP_FRAMES, 110), catWalk = (CAT_SLEEP_X - DOOR_CX + 1) / 2;
  int tLen = max(tYawn + 10, tCatUp + catWalk + 4);
  begin(t >= tCatUp && t < tCatUp + catWalk + 3 ? ROOM_DOOR_OPEN : 0);
  if (t < tRise) drawAnim(LIEUP, animFrameClamp(LIEUP, t), spot, FLOOR_Y, false);
  else if (t < tStretch) drawAnim(STRETCH, animFrameClamp(STRETCH, t - tRise), spot, FLOOR_Y, false);
  else if (t < tIdle) drawAnim(RISE, animFrameClamp(RISE, t - tStretch), spot, FLOOR_Y, false);
  else if (t < tYawn) drawAnim(YAWN, animFrameClamp(YAWN, t - tIdle), spot, FLOOR_Y, false);
  else drawAnim(IDLE, animFrame(IDLE, t), spot, FLOOR_Y, false);
  if (t < tCatUp) homeDrawCatSleep(CATSLEEP_FRAMES - 1 - min(ticksToFrame(t, 110), CATSLEEP_FRAMES - 1));
  else if (t < tCatUp + catWalk) gfxActor(CATWALK_bits, CATWALK_W, CATWALK_H, (t / 2) % CATWALK_FRAMES, CATWALK_CX, CAT_SLEEP_X - (t - tCatUp) * 2, FLOOR_Y, false, false);
  finish();
  if (t == 0) soundPlay(SND_UP);
  if (++t >= tLen) { freeSetPos(spot, -1); freeResume(); return false; }
  return true;
}

// --- Tricks ---
bool sTrick(int idx) {
  int x = constrain(freePx(), 40, 90);
  begin();
  bool right = face > 0;
  if (idx == 2) {
    // fetch: the ball flies, the dog runs for it, takes it at the ball (FETCH, the ball is in frames 1..12 in the sprite) and brings it back
    constexpr int FETCH_BALL = 20;                       // the ball is about this many px in front of the body centre in the FETCH sprite
    int tLand = 12;
    int bx = constrain(x + face * 70, 30, 110);          // where the ball lands
    int gx = bx - face * FETCH_BALL;                     // where the dog stops
    int dist = abs(gx - x);
    int run = (dist + 4) / 5;
    int tDrop = tLand, tGo = tDrop + ticksOf(DROP), tPick = tGo + run, tBack = tPick + ticksOf(FETCH), tRise = tBack + run, tEnd = tRise + ticksOf(RISE);
    if (t < tLand) {
      float k = (float)t / tLand;
      drawBall(x + (int)((bx - x) * k), FLOOR_Y - 40 - (int)(40 * 4 * k * (1 - k)) + (int)(34 * k), 3);
    } else if (t < tPick || (t < tBack && ticksToFrame(t - tPick, 100) < 1)) drawBall(bx, FLOOR_Y - 4, 3);
    if (t < tDrop) drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, right);
    else if (t < tGo) drawAnim(DROP, animFrameClamp(DROP, t - tDrop), x, FLOOR_Y, right);
    else if (t < tPick) drawAnim(GALLOP, animFrame(GALLOP, t), x + face * min(dist, (t - tGo) * 5), FLOOR_Y, right);
    else if (t < tBack) drawAnim(FETCH, animFrameClamp(FETCH, t - tPick), gx, FLOOR_Y, right);
    else if (t < tRise) {
      int bxp = gx - face * min(dist, (t - tBack) * 5);
      drawAnim(GALLOP, animFrame(GALLOP, t), bxp, FLOOR_Y, !right);
      drawBall(bxp - face * 30, FLOOR_Y - 24, 3);
    } else if (t < tEnd) drawAnim(RISE, animFrameClamp(RISE, t - tRise), x, FLOOR_Y, !right);
    else { drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, !right); drawSparkle(x, FLOOR_Y - 70, t); }
    finish();
    if (++t >= tEnd + 10) goto done;
    return true;
  }
  {
    // sit (0) / lie down (1): on all fours, sit or lie down, hold a while, back up
    const bool sit = idx == 0 || idx == 3, paw = idx == 3;
    int tDown = 3, tPose = tDown + ticksOf(DROP);
    int tHold = tPose + ticksOf(sit ? SITDOWN : LIE);
    int tUp = tHold + (paw ? ticksOf(PAW) : sit ? ticksOf(SITHOLD, 2) : 20), tRise = tUp + ticksOf(sit ? SITUP : LIEUP);
    int tEnd = tRise + ticksOf(RISE), tLen = tEnd + 12;
    if (t < tDown) drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, right);
    else if (t < tPose) drawAnim(DROP, animFrameClamp(DROP, t - tDown), x, FLOOR_Y, right);
    else if (t < tHold) drawAnim(sit ? SITDOWN : LIE, animFrameClamp(sit ? SITDOWN : LIE, t - tPose), x, FLOOR_Y, right);
    else if (t < tUp) drawAnim(paw ? PAW : sit ? SITHOLD : LIE, paw ? animFrameClamp(PAW, t - tHold) : sit ? animFrame(SITHOLD, t - tHold) : ANIMS[LIE].frames - 1, x, FLOOR_Y, right);
    else if (t < tRise) drawAnim(sit ? SITUP : LIEUP, animFrameClamp(sit ? SITUP : LIEUP, t - tUp), x, FLOOR_Y, right);
    else if (t < tEnd) drawAnim(RISE, animFrameClamp(RISE, t - tRise), x, FLOOR_Y, right);
    else { drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, right); drawSparkle(x + 18, FLOOR_Y - 60, t); }
    finish();
    if (t == tHold) soundPlay(SND_CATCH);
    if (++t < tLen) return true;
  }
done:
  if (petTrickKnown(idx)) petAddJoy(JOY_SHOW); else petTrainTrick(idx);
  soundPlay(SND_WIN);
  freeSetPos(x, face);
  freeResume();
  return false;
}

// Refusal: a full dog grimaces at the food (GRIMACE), one tired from training yawns (YAWN). The state does not change.
bool sRefuse(int kind) {                      // 0 bowl, 1 bone, 2 tired
  const Mode m = kind == 2 ? YAWN : GRIMACE;
  constexpr int T0 = 6;
  int x = constrain(freePx(), 34, 94);
  bool right = face > 0;
  int tEnd = T0 + ticksOf(m), tLen = tEnd + 8;
  begin();
  if (kind == 0 && t >= 2) drawBowlSprite(x, FLOOR_Y, right, 1);
  if (kind == 1 && t >= 2) drawBoneFloor(x + face * 26, FLOOR_Y);
  if (t < T0) drawAnim(IDLE, animFrame(IDLE, t), x, FLOOR_Y, right);
  else drawAnim(m, animFrameClamp(m, t - T0), x, FLOOR_Y, right);
  finish();
  if (t == T0) soundPlay(SND_BAD);
  if (++t >= tLen) { freeSetPos(x, face); freeResume(); return false; }
  return true;
}

bool sWalkReward() {
  // walk reward: new paws accumulate at the top, the dog lies down and rolls on its back (ROLL), hearts rise above it;
  // when the daily goal is met it finally puts down a find (bone / ball / stick) which then lies on the shelf
  static int seen0, new0;
  static bool find0;
  if (t == 0) { seen0 = pet.pawsSeen; new0 = petWalkPawsNew(); find0 = petWalkGoalNew(); }
  constexpr int PAW_T = 6;                                        // a new paw every this many steps
  const int tDrop = 2, tRoll = tDrop + ticksOf(DROP), tRollEnd = tRoll + ticksOf(ROLL), tUp = tRollEnd + ticksOf(RISE);
  const int tFind = max(tUp, PAW_T * (new0 + 1)), LEN = tFind + (find0 ? 30 : 10);
  begin();
  int shown = seen0 + min(new0, t / PAW_T);
  homeDrawWalkTrail(64, 1, shown * PAW_STEPS, seen0 * PAW_STEPS, t / 3, shown < seen0 + new0);
  if (find0 && t >= tFind) {
    drawFind(pet.finds, 96, FLOOR_Y);
    drawSparkle(96, FLOOR_Y - 14, t);
  }
  if (t < tDrop) drawAnim(IDLE, animFrame(IDLE, t), 64, FLOOR_Y, true);
  else if (t < tRoll) drawAnim(DROP, animFrameClamp(DROP, t - tDrop), 64, FLOOR_Y, true);
  else if (t < tRollEnd) drawAnim(ROLL, animFrameClamp(ROLL, t - tRoll), 64, FLOOR_Y, true);
  else if (t < tUp) drawAnim(RISE, animFrameClamp(RISE, t - tRollEnd), 64, FLOOR_Y, true);
  else drawAnim(IDLE, animFrame(IDLE, t), 64, FLOOR_Y, true);
  heartsRising(64, FLOOR_Y - 70, t / 2);
  finish();
  if (t == 0) soundPlay(SND_PARTY);
  if (t > 0 && t % PAW_T == 0 && t / PAW_T <= new0) soundPlay(SND_CATCH);
  if (find0 && t == tFind) soundPlay(SND_WIN);
  if (++t >= LEN) { petWalkReward(); freeSetPos(64, 1); freeResume(); return false; }
  return true;
}

// --- Status ---
bool sStatus(uint8_t pressed) {
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  iconBowl(20, 16, 0);
  drawHearts(52, 12, pet.hunger);
  iconBall(20, 44, 0);
  drawHearts(52, 40, pet.joy);
  if (pet.sickDoses) iconSick(112, 16, 0);
  if (pet.poops) drawPoop(112, 52);
  homeDrawWalkTrail(64, 62, petPaws() * PAW_STEPS, pet.pawsSeen * PAW_STEPS, t / 4, false);
  for (int i = 0; i < 3; i++) {                                       // stage: door, little bed, picture (not reached = dot)
    int cx = 36 + i * 28;
    if (i >= pet.stage) { u8g2.drawDisc(cx, 92, 1); continue; }
    if (i == 0) { u8g2.drawFrame(cx - 4, 85, 9, 14); u8g2.drawPixel(cx + 2, 92); }
    else if (i == 1) {
      u8g2.drawHLine(cx - 7, 95, 15); u8g2.drawVLine(cx - 7, 87, 12); u8g2.drawVLine(cx + 7, 92, 7);
      u8g2.drawFrame(cx - 6, 91, 13, 4); u8g2.drawBox(cx - 5, 89, 4, 2);
    } else {
      u8g2.drawFrame(cx - 6, 86, 13, 11);
      u8g2.drawLine(cx - 4, 94, cx - 1, 90); u8g2.drawLine(cx - 1, 90, cx + 2, 94); u8g2.drawPixel(cx + 3, 89);
    }
  }
  if (pet.stage >= 2) {
    void (*ic[N_TRICKS])(int, int, int) = {iconTrickSit, iconTrickLie, iconTrickFetch, iconTrickPaw};
    for (int i = 0; i < N_TRICKS; i++) {
      if (!petTrickAvailable(i)) continue;
      int cx = 20 + i * 29;
      ic[i](cx, 112, 0);
      for (int k = 0; k < TRICK_SESSIONS; k++) {
        if (k < pet.tricks[i]) u8g2.drawBox(cx - 7 + k * 5, 124, 3, 3); else u8g2.drawPixel(cx - 6 + k * 5, 125);
      }
    }
  }
  u8g2.sendBuffer();
  if (t > 2 && pressed) return false;
  t++;
  return true;
}

}  // namespace

SceneId sceneCurrent() { return cur; }

void sceneStart(SceneId id, uint32_t nowEpoch) {
  cur = id;
  t = 0;
  celRoll();
  nowEp = nowEpoch;
  dogX = constrain(freePx(), 20, 108);
  face = freeDir();
  n0 = pet.poops;
  if (id == SC_FEED_BOWL || id == SC_FEED_BONE) feedStart(id == SC_FEED_BONE);
  if (id == SC_STATUS) soundPlay(SND_SELECT);
  napYawned = false;
}

bool sceneTick(uint8_t pressed) {
  switch (cur) {
    case SC_ARRIVE:      return sEntrance(false);
    case SC_LEAVE:       return sEntrance(true);
    case SC_WARN_ENTER:  return sWarnEnter();
    case SC_UNPACK:      return sUnpack();
    case SC_STAGEUP:     return sStageUp();
    case SC_FEED_BOWL:   return sFeed(false);
    case SC_FEED_BONE:   return sFeed(true);
    case SC_CLEAN:       return sClean();
    case SC_MED:         return sMed();
    case SC_BED:         return sBed(false);
    case SC_BED_AUTO:    return sBed(true);
    case SC_WAKE:        return sWake();
    case SC_TRICK0:      return sTrick(0);
    case SC_TRICK1:      return sTrick(1);
    case SC_TRICK2:      return sTrick(2);
    case SC_TRICK3:      return sTrick(3);
    case SC_WALK_REWARD: return sWalkReward();
    case SC_STATUS:      return sStatus(pressed);
    case SC_REFUSE_BOWL: return sRefuse(0);
    case SC_REFUSE_BONE: return sRefuse(1);
    case SC_TIRED:       return sRefuse(2);
    case SC_NAP:         return sNap();
    case SC_GREET:       return sGreet(false);
    case SC_GREET_NAP:   return sGreet(true);
    default:             return false;
  }
}
