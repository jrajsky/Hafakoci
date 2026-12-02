#include "room/home.h"
#include "sprites/ui/walk_paw.h"
#include "room/gfx.h"
#include "room/room.h"
#include "room/pet_free.h"
#include "core/pet_state.h"
#include "core/battery.h"
#include "core/sound.h"
#include "sprites/dog/dog_down.h"
#include "sprites/dog/dog_small_walk.h"
#include "sprites/cat/cat_hello.h"
#include "sprites/cat/cat_sad.h"
#include "sprites/cat/cat_sleep.h"
#include "sprites/cat/cat_sit_v2.h"
#include "sprites/cat/cat_standup.h"      // the cat stands up from the chair (reversed = sits down); idle animations 2026-11-13, see assets/README.md
#include "sprites/cat/cat_read.h"
#include "sprites/cat/cat_ballet_a.h"        // ballet (2026-11-24, replaced the dance in which she swirled her own tail like a ribbon)
#include "sprites/cat/cat_ballet_b.h"
#include "sprites/cat/cat_ballet_d.h"
#include "sprites/cat/cat_dance_twist.h"
#include "sprites/cat/cat_stretch3.h"
#include "sprites/cat/cat_wash3.h"
#include "sprites/cat/cat_sitfloor.h"
#include "sprites/cat/cat_wave.h"          // the cat stands up from the chair and waves to the dog (2026-11-20)
#include "sprites/cat/cat_sitwave.h"       // the cat on the chair reacts to the dog (2026-11-14)
#include "sprites/cat/cat_sitswat.h"

namespace {
uint32_t batMv = 0;
bool batLow = false;
bool batChg = false;
uint32_t lastCallMs = 0;
uint32_t frameNo = 0;
}

void homeInit() {
  freeInit(pet.stage);
}

uint32_t homeStepMs() {
  if (pet.phase == PH_LIVING) return pet.sickDoses ? ANIMS[LSICK].ms : freeStepMs();
  return 120;
}

void homeSetBattery(uint32_t mv, bool low, bool charging) { batMv = mv; batLow = low; batChg = charging; }

// Battery gauge at the top of the menu (no text, the child cannot read): a battery 23x8 with 5 segments of 20 %, while charging a plug with a cable
// is pushed into the positive pole on the right and the next segment lights up and goes out (like on a phone); 37x8 in total
void homeDrawBatteryGauge(int cx, int y) {
  if (!batMv && !batChg) return;
  const int x = cx - 18;
  u8g2.drawFrame(x, y, 23, 8);                                   // body
  u8g2.drawBox(x + 23, y + 2, 2, 4);                             // positive pole
  int segs = batMv >= BAT_NONE_MV ? (batteryPercent(batMv) + 19) / 20 : 0;   // 1..20 % = 1 segment
  if (batChg && segs < 5 && (millis() / 500) % 2) segs++;        // charging: the next segment blinks
  for (int i = 0; i < segs; i++) u8g2.drawBox(x + 2 + i * 4, y + 2, 3, 4);
  if (!batChg) return;
  u8g2.drawHLine(x + 26, y + 2, 3);                              // plug: two prongs to the pole,
  u8g2.drawHLine(x + 26, y + 5, 3);
  u8g2.drawRBox(x + 29, y, 5, 8, 1);                             // body,
  u8g2.drawBox(x + 34, y + 3, 3, 2);                             // cable
}

static void drawBattery() {                  // room: only on a low battery a battery with a plug blinks top left (the child's "charge me")
  if (!batMv || !batLow) return;
  u8g2.setDrawColor(0);
  u8g2.drawBox(1, 0, 29, 12);
  u8g2.setDrawColor(1);
  drawPlugBattery(3, 2, 1, frameNo / 3);
}

Need homeNeed() {
  if (pet.phase == PH_EMPTY) return NEED_NONE;
  bool warn = pet.phase == PH_WARNING;       // by the door with the bundle: the bubble shows what is still missing for unpacking (petNeedsOk)
  if (pet.sickDoses) return NEED_SICK;
  if (warn ? pet.hunger < OK_HUNGER_PTS : pet.hunger <= CALL_HUNGER_PTS) return NEED_HUNGER;
  if (pet.poops) return NEED_POOP;
  if (warn ? pet.joy == 0 : pet.joy <= CALL_JOY_PTS) return NEED_JOY;
  if (!warn && pet.pendingPoops && pet.poopTimer <= WALK_CALL_S) return NEED_WALK;
  return NEED_NONE;
}

void homeCallTick() {
  Need n = homeNeed();
  if (n == NEED_NONE || n == NEED_WALK) { lastCallMs = millis(); return; }
  if (millis() - lastCallMs >= CALL_BEEP_MS) { lastCallMs = millis(); soundPlay(SND_CALL); }
}

// Thought bubble (2026-11-24, before it a frame with a tail in the top right corner): a cloud of overlapping discs above the
// dog's head and three circles down to the crown (large by the cloud, small by the head) = the comic "thinking". On appearing the
// circles pop up one by one from the head and then the cloud. The cloud follows the head smoothly (at most THINK_STEP px per frame) so it does not jerk.
struct Puff { int8_t x, y, r; };
constexpr Puff PUFFS[] = {{-11, -2, 6}, {-4, -8, 7}, {5, -8, 7}, {12, -2, 6}, {9, 6, 6}, {0, 7, 6}, {-9, 6, 6}, {0, 0, 9}};
constexpr int CLOUD_TOP = -16, CLOUD_BOT = 14, CLOUD_HW = 19;    // cloud edges relative to the centre (including outline and rim)
constexpr int THINK_GAP = 20, THINK_FWD = 8, THINK_STEP = 2;     // gap crown -> bottom of the cloud, forward shift, smoothness
struct Dot { uint8_t d, r; };
// thin rings (1 px): distance from the crown, radius; 2026-11-24 variant B of 6 chosen (3 thick circles were too much)
constexpr Dot DOTS[] = {{5, 1}, {11, 2}};
constexpr int N_DOTS = sizeof DOTS / sizeof DOTS[0];

static int stepToward(int cur, int want, int step) { return cur + constrain(want - cur, -step, step); }

void homeDrawNeedIcon(int t, int hx, int hy, int dir, int minTop) {
  static Need shown = NEED_NONE;
  static int t0 = 0, cx = -1, cy = -1;
  Need n = homeNeed();
  if (n != shown) { shown = n; t0 = t; cx = -1; }
  if (n == NEED_NONE) return;
  int wantX = constrain(hx + dir * THINK_FWD, CLOUD_HW + 1, 126 - CLOUD_HW);
  int wantY = max(max(1, minTop) - CLOUD_TOP, hy - THINK_GAP - CLOUD_BOT);
  if (cx < 0) { cx = wantX; cy = wantY; }
  else { cx = stepToward(cx, wantX, THINK_STEP + 1); cy = stepToward(cy, wantY, THINK_STEP); }
  int age = t - t0;                                          // popping up: circles one by one, then the cloud
  // circles on the line from the crown to the bottom of the cloud; when the gap is short (cloud pushed down) the farther ones are left out
  int bx = cx - dir * 3, by = cy + CLOUD_BOT + 1;
  int dx = bx - hx, dy = by - (hy - 1), len = max(1, (int)lroundf(sqrtf((float)(dx * dx + dy * dy))));
  int px[N_DOTS], py[N_DOTS], nd = 0;
  for (const Dot& d : DOTS) {
    if (nd > age || d.d + d.r + 2 > len) break;
    px[nd] = hx + dx * d.d / len; py[nd] = hy - 1 + dy * d.d / len; nd++;
  }
  u8g2.setDrawColor(0);                                      // dark rims first (the inside is dark), then white rings
  for (int i = 0; i < nd; i++) u8g2.drawDisc(px[i], py[i], DOTS[i].r + 1);
  u8g2.setDrawColor(1);
  for (int i = 0; i < nd; i++) u8g2.drawCircle(px[i], py[i], DOTS[i].r);
  if (age < N_DOTS) return;
  u8g2.setDrawColor(0);
  for (const Puff& p : PUFFS) u8g2.drawDisc(cx + p.x, cy + p.y, p.r + 2);   // rim
  u8g2.setDrawColor(1);
  for (const Puff& p : PUFFS) u8g2.drawDisc(cx + p.x, cy + p.y, p.r + 1);   // outline
  u8g2.setDrawColor(0);
  for (const Puff& p : PUFFS) u8g2.drawDisc(cx + p.x, cy + p.y, p.r);       // inside
  u8g2.setDrawColor(1);
  // symbol inside (the icons are ~28 px, here halved using own drawing)
  switch (n) {
    case NEED_HUNGER:                                          // bowl
      u8g2.drawHLine(cx - 8, cy - 1, 17);
      u8g2.drawLine(cx - 8, cy - 1, cx - 5, cy + 5);
      u8g2.drawLine(cx + 8, cy - 1, cx + 5, cy + 5);
      u8g2.drawHLine(cx - 5, cy + 5, 11);
      for (int x = -4; x <= 4; x += 2) u8g2.drawPixel(cx + x, cy - 3 - ((x / 2) & 1));
      break;
    case NEED_POOP:   drawPoop(cx, cy + 6); break;
    case NEED_SICK:                                            // cross
      u8g2.drawBox(cx - 2, cy - 8, 5, 16);
      u8g2.drawBox(cx - 8, cy - 2, 17, 5);
      break;
    case NEED_JOY: drawBall(cx, cy, 6); break;
    case NEED_WALK: {                                          // paw + below it how many steps to the next paw are done
      drawPawBig(cx, cy - 2);
      int fill = (pet.stepsToday % PAW_STEPS) * 17 / PAW_STEPS;
      u8g2.drawFrame(cx - 9, cy + 7, 19, 4);
      if (fill) u8g2.drawBox(cx - 8, cy + 8, fill, 2);
      break;
    }
    default: break;
  }
}

// Walk indicator = a row of 5 paws (one per PAW_STEPS steps): not yet walked = "ghost" (checkerboard), the current one fills from the bottom with
// steps, finished = solid paw; five solid paws = daily goal. No dog or trail (2026-11-22: the trail with a dog confused).
// Shape = the Pixellab paw shrunk to 1 bit (assets/walk_paw/paw24.png -> src/sprites/ui/walk_paw.h, tools/sprites/walk_paw_icon.py). Finished paws
// blink from blinkFrom steps (new, not yet seen); walking is unused (kept because of the callers).
constexpr int TRAIL_PITCH = 19, TRAIL_W = TRAIL_PITCH * 5, TRAIL_H = WALK_PAW_H;
static void drawPawIcon(int cx, int cy, int fillRows) {   // cx, cy = centre; fillRows = how many rows from the bottom are solid (0 = ghost, H = whole)
  for (int r = 0; r < WALK_PAW_H; r++)
    for (int c = 0; c < WALK_PAW_W; c++)
      if (WALK_PAW_ROWS[r] & (1u << (WALK_PAW_W - 1 - c))) {
        int px = cx - WALK_PAW_W / 2 + c, py = cy - WALK_PAW_H / 2 + r;
        if (r >= WALK_PAW_H - fillRows || ((px + py) & 1) == 0) u8g2.drawPixel(px, py);
      }
}
void homeDrawWalkTrail(int cx, int y, int steps, int blinkFrom, int t, bool walking) {
  (void)walking;
  const int total = PAW_STEPS * WALK_PAWS;
  steps = constrain(steps, 0, total);
  const int x0 = cx - TRAIL_W / 2, cy = y + TRAIL_H / 2;
  u8g2.setDrawColor(0);
  u8g2.drawBox(x0 - 1, y - 1, TRAIL_W + 2, TRAIL_H + 2);
  u8g2.setDrawColor(1);
  for (int i = 0; i < WALK_PAWS; i++) {
    const int sx = x0 + TRAIL_PITCH / 2 + i * TRAIL_PITCH;
    const int from = i * PAW_STEPS;
    if (steps >= from + PAW_STEPS) {                      // finished = solid paw (newly seen blinks)
      if (!(from + PAW_STEPS > blinkFrom && (t & 1))) drawPawIcon(sx, cy, WALK_PAW_H);
    } else {                                              // ghost, the current one fills from the bottom
      drawPawIcon(sx, cy, steps > from ? 1 + (steps - from) * (WALK_PAW_H - 1) / PAW_STEPS : 0);
    }
  }
  u8g2.setDrawColor(1);
}

// Room: the step indicator shows only when the dog asks for a walk (NEED_WALK bubble) or the child is walking right now (new steps in the last
// WALK_SHOW_MS); otherwise it is not visible (2026-11-22). The sound on completing a paw stays.
constexpr uint32_t WALK_SHOW_MS = 10000;
uint16_t stepsShown = 0xFFFF;                  // 0xFFFF = not known yet (the first call only remembers the state)
uint32_t stepsMovedMs = 0;                     // 0 = no new steps since the start
bool homeDrawStepBar(int cx, int y) {        // true = the indicator is visible (the thought bubble must stay below it)
  uint32_t now = millis();
  if (pet.stepsToday != stepsShown) {
    if (stepsShown != 0xFFFF && pet.stepsToday > stepsShown) {
      stepsMovedMs = now;
      if (pet.stepsToday / PAW_STEPS > stepsShown / PAW_STEPS && pet.stepsToday / PAW_STEPS <= WALK_PAWS) soundPlay(SND_LETTER, 5);   // next paw finished
    }
    stepsShown = pet.stepsToday;
  }
  bool walking = stepsMovedMs && now - stepsMovedMs < WALK_SHOW_MS;
  if (!walking && homeNeed() != NEED_WALK) return false;
  homeDrawWalkTrail(cx, y, pet.stepsToday, pet.stepsToday, 0, walking);
  return true;
}

void homeDrawBackground(uint8_t flags) {
  bool empty = pet.phase == PH_EMPTY;
  roomDraw(pet.stage, flags | (empty ? ROOM_EMPTY : 0));
  if (pet.phase != PH_EMPTY) for (int i = 0; i < pet.poops; i++) drawPoop(roomPoopX(i), FLOOR_Y);
}

void homeDrawWarning(int t) {
  // the dog sits sadly (the head droops) and the cat stands sadly next to the bundle; clouds above them
  drawAnim(SADHOLD, (t / 2) % ANIMS[SADHOLD].frames, 80, FLOOR_Y, false);
  gfxActor(CATSAD_bits, CATSAD_W, CATSAD_H, 6 + (t / 2) % 6, CATSAD_CX, 28, FLOOR_Y, true, true);
  drawBundle(40, FLOOR_Y - 8);
  drawCloud(28, FLOOR_Y - 70, t);
  if (homeNeed() == NEED_NONE) drawCloud(66, FLOOR_Y - 52, t + 2);   // otherwise above the dog is the thought bubble with what is missing
}

void homeDrawCatSleep(int frame) {
  if (frame >= CATSLEEP_FRAMES) {                                       // lay down: breathing = the last 4 frames back and forth
    int ph = ((frame - CATSLEEP_FRAMES) / 3) % 6;
    frame = CATSLEEP_FRAMES - 1 - (ph < 4 ? ph : 6 - ph);
  }
  gfxActor(CATSLEEP_bits, CATSLEEP_W, CATSLEEP_H, constrain(frame, 0, CATSLEEP_FRAMES - 1), CAT_SLEEP_CX, CAT_SLEEP_X, FLOOR_Y, true, false);
}

void homeDrawSleepers(int t, bool night) {
  (void)night;
  int x = roomSleepX(pet.stage);
  drawAnim(LSLEEP, (t / 2) % ANIMS[LSLEEP].frames, x, FLOOR_Y, false);
  homeDrawCatSleep(CATSLEEP_FRAMES + t / 2);
  drawZzz(x + 6, FLOOR_Y - 26, t);
  drawZzz(CAT_SLEEP_X + 6, FLOOR_Y - 26, t + 5);
}

extern bool idleOff;                        // main.cpp: display off by idle
uint32_t nextFlyMs = 0;                     // when the fly arrives next (interlude, see pet_free.h)
void homeFlyNow() { nextFlyMs = 1; }        // debugging (serial Z): the fly as soon as the dog walks

void homeStep() {
  if (pet.phase == PH_LIVING && !pet.sickDoses) {
    uint32_t now = millis();
    if (!nextFlyMs) nextFlyMs = now + random(FLY_MIN_S, FLY_MAX_S) * 1000UL;
    if (now > nextFlyMs && !idleOff && freeHuntStart()) nextFlyMs = now + random(FLY_MIN_S, FLY_MAX_S) * 1000UL;
    freeStep();
  }
}

// The cat sits (CATSIT2, wags her tail and purrs): stage 3 on the chair, 1-2 on the floor by the stove (homeCatX / homeCatRight)

// Now and then (CAT_REST_MIN..MAX ms) she stands up (CATSTANDUP, the feet go from the seat to the floor: CAT_UP_DY..0), performs one idle
// animation and sits down again (CATSTANDUP reversed). The cx of each clip is aligned to the last frame of standing up (1:1 match).
constexpr uint32_t CAT_REST_MIN = 40000, CAT_REST_MAX = 90000;
constexpr int CAT_UP_CX = CATSTANDUP_CX, CAT_UP_DX = 4, CAT_UP_MS = 110;   // DX: the sitting position in the clip is 4 px beside the standing one
struct CatClip { const unsigned char* bits; uint8_t w, h, n, cx; uint16_t ms; bool pingpong; };
const CatClip CAT_IDLES[] = {
  { CATREAD_bits,         CATREAD_W,         CATREAD_H,         CATREAD_FRAMES,         CATREAD_CX, 130, true },   // takes out a book, reads, puts it away
  { CATBALLETA_bits,      CATBALLETA_W,      CATBALLETA_H,      CATBALLETA_FRAMES,      CATBALLETA_CX, 110, false },  // ballet (the variant is chosen in BALLETS, ends standing)
  { CATDANCETWIST_bits,   CATDANCETWIST_W,   CATDANCETWIST_H,   CATDANCETWIST_FRAMES,   CATDANCETWIST_CX, 100, true },  // twist (ping-pong in the header)
  { CATSTRETCH3_bits,     CATSTRETCH3_W,     CATSTRETCH3_H,     CATSTRETCH3_FRAMES,     CATSTRETCH3_CX, 110, true },  // stretch
  { CATWASH3_bits,        CATWASH3_W,        CATWASH3_H,        CATWASH3_FRAMES,        CATWASH3_CX, 110, true },  // washing with a paw
  { CATSITFLOOR_bits,     CATSITFLOOR_W,     CATSITFLOOR_H,     CATSITFLOOR_FRAMES,     CATSITFLOOR_CX, 120, true },   // sits down on the floor and stands up again
  { CATWAVE_bits,         CATWAVE_W,         CATWAVE_H,         CATWAVE_FRAMES,         CATWAVE_CX, 110, true },   // waves (the last one = answer to the dog's waving, homeCatWave)
};
constexpr int N_CAT_IDLES = sizeof CAT_IDLES / sizeof CAT_IDLES[0];
// Ballet (CAT_IDLES[1]) has 3 approved variants: they start and end standing, play only forward; random at each dance
const CatClip BALLETS[] = {
  { CATBALLETA_bits, CATBALLETA_W, CATBALLETA_H, CATBALLETA_FRAMES, CATBALLETA_CX, 110, false },   // arms in an arc, passe
  { CATBALLETB_bits, CATBALLETB_W, CATBALLETB_H, CATBALLETB_FRAMES, CATBALLETB_CX, 110, false },   // arabesque
  { CATBALLETD_bits, CATBALLETD_W, CATBALLETD_H, CATBALLETD_FRAMES, CATBALLETD_CX, 110, false },   // arms above the head, swaying
};
int catBallet = 0;
enum CatAct : uint8_t { CAT_CHAIR, CAT_UP, CAT_IDLE, CAT_DOWN, CAT_SEAT };   // SEAT = a seated clip on the chair (waves / catches the ball)
// Seated clips: start = CATSIT2 frame 0 (cx aligned), drawn on the seat like CATSIT2
const CatClip CAT_SEATED[] = {
  { CATSITWAVE_bits, CATSITWAVE_W, CATSITWAVE_H, CATSITWAVE_FRAMES, CATSITWAVE_CX, 110, false },   // waves
  { CATSITSWAT_bits, CATSITSWAT_W, CATSITSWAT_H, CATSITSWAT_FRAMES, CATSITSWAT_CX, 120, false },   // catches the ball (from frame 3)
};
int seatClip = 0, seatFirst = 0;
CatAct catAct = CAT_CHAIR;
uint32_t catT0, catNext;
int catClip;

bool catReactive = false;                  // the current clip is a reaction to the dog (the dog does not imitate it, a heart pops up)

void catSet(CatAct a, uint32_t now) { catAct = a; catT0 = now; }

// Place and direction by stage: 3 = on the chair (faces left), 1-2 = on the floor by the stove (faces right into the room)
int  homeCatX() { return pet.stage >= 3 ? CAT_CHAIR_X : CAT_FLOOR_X; }
bool homeCatRight() { return pet.stage < 3; }
static int catSeatH() { return pet.stage >= 3 ? CAT_CHAIR_SEAT : 0; }

bool homeCatOnChair() { return pet.phase == PH_LIVING && catAct == CAT_CHAIR; }
bool homeCatFacing(int dogPx, int dogDir) {
  if (!homeCatOnChair()) return false;
  return homeCatRight() ? dogDir < 0 && dogPx >= homeCatX() + 20 : dogDir > 0 && dogPx <= homeCatX() - 20;
}
static void catSeat(int clip, int first, uint32_t delay) { seatClip = clip; seatFirst = first; catSet(CAT_SEAT, millis() + delay); }
static void catStart(int clip, bool reactive) {   // stand up and perform a clip (-1 = random)
  catClip = clip >= 0 && clip < N_CAT_IDLES ? clip : -1;
  catReactive = reactive;
  catNext = 0;
  if (catAct == CAT_CHAIR) catSet(CAT_UP, millis());
}
void homeCatWave() { if (homeCatOnChair()) catStart(N_CAT_IDLES - 1, true); }   // waving while seated failed: the cat stands up, waves and sits down
void homeCatCatch() { if (homeCatOnChair()) catSeat(1, 3, 0); }
void homeCatDance(bool twist) { if (homeCatOnChair()) catStart(twist ? 2 : 1, true); }
void homeCatReact(int clip) { if (homeCatOnChair()) catStart(clip, true); }
void catForce(int clip) { catStart(clip, false); }   // debugging (serial C<n>): as if she stood up by herself (the dog may imitate her)

// Heart above the characters: flies up and rises for HEART_MS
constexpr uint32_t HEART_MS = 1600;
int heartX = 0;
uint32_t heartT0 = 0;
void homeHeartPop(int x) {
  if (heartT0 && millis() - heartT0 < HEART_MS) return;    // one heart at a time
  heartX = constrain(x, 8, 119); heartT0 = millis();
  soundPlay(SND_CATCH, 7);
}
static void drawHeartPop() {
  if (!heartT0) return;
  uint32_t el = millis() - heartT0;
  if (el >= HEART_MS) { heartT0 = 0; return; }
  int y = 50 - (int)(el / 70);
  u8g2.setDrawColor(0);
  u8g2.drawBox(heartX - 5, y - 1, 11, 10);
  u8g2.setDrawColor(1);
  drawHeart(heartX - 4, y, 2);
}

void drawCat(uint32_t now) {               // the cat sits (chair / floor) / stands up / idle / sits down
  const int X = homeCatX(), SEAT = catSeatH();
  const bool R = homeCatRight();
  if (!catNext) catNext = now + random(CAT_REST_MIN, CAT_REST_MAX);
  int f = (now - catT0) / CAT_UP_MS;
  if (catAct == CAT_CHAIR && (int32_t)(now - catNext) >= 0 && catNext > 1) { catClip = -1; catReactive = false; catSet(CAT_UP, now); f = 0; }
  if (catAct == CAT_UP && f >= CATSTANDUP_FRAMES) {
    if (catClip < 0) catClip = random(N_CAT_IDLES - 1);     // by herself she does not wave (waving is an answer)
    if (catReactive) homeHeartPop((X + freePx()) / 2);      // she joined the dog
    else freeCatIdle(catClip);                              // she stood up by herself: the dog may imitate her
    catBallet = random(sizeof BALLETS / sizeof BALLETS[0]);
    catSet(CAT_IDLE, now); f = 0;
  }
  if (catAct == CAT_IDLE) {
    const CatClip& c = catClip == 1 ? BALLETS[catBallet] : CAT_IDLES[catClip];
    int reps = catClip == 1 ? 2 : 1;                         // ballet: starts and ends standing, dances twice (it would be too short otherwise)
    int len = (c.pingpong ? 2 * c.n - 1 : c.n) * reps;
    int k = (now - catT0) / c.ms;
    if (k >= len) { catSet(CAT_DOWN, now); f = 0; }
    else {
      if (!c.pingpong) k %= c.n;
      int fr = k < c.n ? k : 2 * c.n - 2 - k;
      gfxActor(c.bits, c.w, c.h, fr, c.cx, X, FLOOR_Y, true, R, true);
      return;
    }
  }
  if (catAct == CAT_DOWN && f >= CATSTANDUP_FRAMES) { catSet(CAT_CHAIR, now); catNext = now + random(CAT_REST_MIN, CAT_REST_MAX); }
  if (catAct == CAT_SEAT && (int32_t)(now - catT0) >= 0) {
    const CatClip& c = CAT_SEATED[seatClip];
    int fr = seatFirst + (now - catT0) / c.ms;
    if (fr < c.n) {
      gfxActor(c.bits, c.w, c.h, fr, c.cx, X, FLOOR_Y - SEAT, true, R, true);
      return;
    }
    catSet(CAT_CHAIR, now);
    if (seatClip == 1) freeBallFromCat();                     // she caught the ball: the ball game can continue (she sends it back)
    if (catNext && (int32_t)(catNext - now) < 15000) catNext = now + 15000;  // do not stand up right after (the ball game can continue)
  }
  if (catAct == CAT_UP || catAct == CAT_DOWN) {
    int fr = catAct == CAT_UP ? f : CATSTANDUP_FRAMES - 1 - f;
    int last = CATSTANDUP_FRAMES - 1;
    int floorY = FLOOR_Y - SEAT * (last - fr) / last;                         // smoothly from the seat to the floor
    int dx = (R ? 1 : -1) * CAT_UP_DX * (last - fr) / last;                   // and from the sitting x smoothly to the standing x
    gfxActor(CATSTANDUP_bits, CATSTANDUP_W, CATSTANDUP_H, fr, CAT_UP_CX, X + dx, floorY, true, R, true);
    return;
  }
  gfxActor(CATSIT2_bits, CATSIT2_W, CATSIT2_H, (frameNo / 2) % CATSIT2_FRAMES, CATSIT2_CX, X, FLOOR_Y - SEAT, true, R);
}

void (*homeOverlay)() = nullptr;            // debugging: drawn over the room right before sending (e.g. the brightness demo)

void homeDraw() {
  frameNo++;
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  homeDrawBackground(0);
  if (pet.phase == PH_LIVING) drawCat(millis());
  int hx, hy;
  if (pet.phase == PH_LIVING) {
    if (pet.sickDoses) {                               // the sick dog lies and shakes
      int f = (int)(frameNo % ANIMS[LSICK].frames);
      drawAnim(LSICK, f, freePx(), FLOOR_Y, freeDir() > 0);
      animHead(LSICK, f, freePx(), FLOOR_Y, freeDir() > 0, &hx, &hy);
    } else {
      freeDraw();
      freeHead(&hx, &hy);
    }
    drawHeartPop();
    bool bar = homeDrawStepBar(64, 1);                 // today's walk (only when asking for a walk / walking)
    homeDrawNeedIcon(frameNo / 3, hx, hy, freeDir(), bar ? 21 : 1);
  } else if (pet.phase == PH_WARNING) {
    int t = frameNo / 3;
    homeDrawWarning(t);
    animHead(SADHOLD, (t / 2) % ANIMS[SADHOLD].frames, 80, FLOOR_Y, false, &hx, &hy);   // as in homeDrawWarning
    homeDrawNeedIcon(t, hx, hy, -1);
  }
  drawBattery();
  if (homeOverlay) homeOverlay();
  u8g2.sendBuffer();
}
