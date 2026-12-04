// Minigame "Pinball" (Pinball) - see game_pinball.h. Only the firmware wrapper here: buttons (held), tilt from the BMI160, sounds, level progress
// and the reward (the dog gnawing a bone after a win).

#include "games/pinball/game_pinball.h"
#include <U8g2lib.h>
#include <math.h>
#include <Wire.h>
#include "core/pins.h"
#include "core/sound.h"
#include "core/fast_send.h"
#include "core/accel.h"
#include "games/game_prog.h"
#include "games/game_stats.h"
#include "room/gfx.h"
#include "room/celebrate.h"

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;

namespace {

constexpr float TILT_EMA = 0.4f;             // tilt smoothing
constexpr float TILT_DRIFT = 0.04f;          // while the ball waits, the tilt zero slowly drifts to how the box is currently held

float tx0, txF;                              // tilt zero and smoothed tilt (g)
int zeroN;                                   // how many readings are still to be averaged into the zero
uint32_t allSince, goodSince, lastSnd[4];
bool armed[3], ended, good;
int lastResult;
GameStats stats;

bool btn(int i) { return digitalRead(PIN_BTN[i]) == LOW; }
void setClock(uint32_t hz) { u8g2.setBusClock(hz); Wire.setClock(hz); }

void readTilt() {
  float ax, ay;
  if (!accelReadG(ax, ay)) return;
  float tx = ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay;
  if (zeroN > 0) {                           // zero = how the child holds the box at the start
    tx0 += tx / 6;
    if (--zeroN == 0) txF = tx0;
    return;
  }
  txF += TILT_EMA * (tx - txF);
}

// Sound by the most important event; repeating ones (flipper, wall, pot, slingshot) are throttled so it does not rattle
void playEvents(uint32_t ev, uint32_t now) {
  if (ev & pinball::EV_WIN) { soundPlay(SND_WIN); return; }
  if (ev & pinball::EV_LOSE) { soundPlay(SND_LOSE); return; }
  if (ev & pinball::EV_DRAIN) { soundPlay(SND_STUMBLE); return; }
  if (ev & pinball::EV_SAVED) { soundPlay(SND_TURN); return; }
  if (ev & pinball::EV_BONE) { soundPlay(SND_LETTER); return; }
  if (ev & pinball::EV_PAW) { soundPlay(SND_SCRATCH); return; }
  if (ev & pinball::EV_LAUNCH) { soundPlay(SND_UP); return; }
  if ((ev & pinball::EV_BUMPER) && now - lastSnd[0] > 90) { lastSnd[0] = now; soundPlay(SND_CATCH); return; }
  if ((ev & pinball::EV_SLING) && now - lastSnd[1] > 90) { lastSnd[1] = now; soundPlay(SND_JUMP); return; }
  if ((ev & pinball::EV_FLIPPER) && now - lastSnd[2] > 120) { lastSnd[2] = now; soundPlay(SND_HOP); return; }
  if ((ev & pinball::EV_WALL) && now - lastSnd[3] > 220) { lastSnd[3] = now; soundPlay(SND_CLICK); }
}

void endGame() {                             // once after the game ends: result and difficulty shift
  ended = true;
  int s = pinball::stars();
  lastResult = pinball::won() ? 2 : 1;
  progAdjust(GM_PINBALL, pinball::won() ? (s == 3 ? 1 : 0) : -1);
  Serial.printf("Pinball: end, %s, stars %d\n", pinball::won() ? "win" : "out of balls", s);
}

int lastTable = -1;                          // the previous game's table: the next game picks another one

void newGame(int table = -1) {
  if (table < 0) {
    table = (int)(micros() % pinball::N_TABLES);
    if (table == lastTable) table = (table + 1 + (int)(micros() >> 4) % (pinball::N_TABLES - 1)) % pinball::N_TABLES;
  }
  lastTable = table;
  pinball::init(progLevel(GM_PINBALL), micros(), table);
  ended = false; good = false; lastResult = 0;
  Serial.printf("Pinball: level %d, table %d\n", progLevel(GM_PINBALL), table);
}

// Reward after a win: the shared celebration (celebrate.cpp), the dog gnaws the won bone in it
void drawGood(uint32_t now) {
  celScene((now - goodSince) / CEL_FRAME_MS, 122, true);
}

}  // namespace

void pinballStart() {
  allSince = goodSince = 0;
  for (uint32_t& l : lastSnd) l = 0;
  for (bool& a : armed) a = false;           // a button held from the games menu is not a command until released
  txF = tx0 = 0; zeroN = 6;
  if (!accelOk()) Serial.println("Pinball: accelerometer not found, no nudging by tilt");
  newGame();
  stats.reset(millis());
  setClock(800000);
  soundPlay(SND_GO);
}

int pinballResult() { return lastResult; }

bool pinballTick(uint8_t) {
  bool b[3] = {btn(0), btn(1), btn(2)};
  uint32_t now = millis();
  if (b[0] && b[1] && b[2]) {                // all three ~1 s = leave
    if (!allSince) allSince = now;
    else if (now - allSince >= 1000) { soundPlay(SND_CLICK); setClock(400000); return false; }
  } else allSince = 0;
  for (int i = 0; i < 3; i++) { if (!b[i]) armed[i] = true; if (!armed[i]) b[i] = false; }

  while (Serial.available()) {               // debug (D / P = display preview is handled by main.cpp)
    int c = Serial.read();
    if (c == 'g') pinball::debugEnd(true);
    else if (c == 'b') pinball::debugEnd(false);
    else if (c == 'n') newGame();
    else if (c == 'm') newGame((pinball::table() + 1) % pinball::N_TABLES);   // next table
    else if (c == 't') Serial.printf("Pinball: tilt %.2f zero %.2f, ball (%.0f, %.0f), bones %d, balls %d\n", txF, tx0, pinball::ballX(), pinball::ballY(), pinball::bonesLeft(), pinball::ballsLeft());
  }

  if (good) {                                // reward after a win
    if (now - goodSince >= CEL_SCENE_MS) { setClock(400000); return false; }
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);
    drawGood(now);
    fastSendBuffer(u8g2.getBufferPtr());
    return true;
  }

  readTilt();
  if (zeroN == 0 && pinball::ballMode() != pinball::BM_PLAY) tx0 += TILT_DRIFT * (txF - tx0);
  int tx = zeroN ? 0 : (int)((txF - tx0) * 256);
  if (!accelOk()) tx = 0;

  uint32_t m0 = micros();
  uint32_t ev = pinball::step(b[0], b[2], b[1], tx);
  uint32_t m1 = micros();
  playEvents(ev, now);
  if (!ended && pinball::over()) endGame();

  pinball::draw(u8g2.getBufferPtr());
  uint32_t m2 = micros();
  fastSendBuffer(u8g2.getBufferPtr());
  stats.add("Pinball", now, m1 - m0, m2 - m1, micros() - m2);
  if (pinball::finished()) {
    if (pinball::won()) { good = true; goodSince = now; celRoll(); soundPlay(SND_PARTY); }
    else { setClock(400000); return false; }
  }
  return true;
}

// Icon for the games menu (~24 x 24): a pot, a ball and two flippers, one of them goes up
void iconPinball(int cx, int cy, int t) {
  auto thick = [&](int x0, int y0, int x1, int y1) {
    u8g2.drawLine(x0, y0, x1, y1); u8g2.drawLine(x0, y0 + 1, x1, y1 + 1); u8g2.drawLine(x0, y0 - 1, x1, y1 - 1);
    u8g2.drawDisc(x0, y0, 1); u8g2.drawDisc(x1, y1, 1);
  };
  int ph = (t / 8) % 4;
  bool upL = ph == 0, upR = ph == 2;
  u8g2.drawVLine(cx - 12, cy - 11, 13); u8g2.drawVLine(cx + 12, cy - 11, 13);       // walls and slopes to the flippers
  u8g2.drawLine(cx - 12, cy + 2, cx - 6, cy + 7); u8g2.drawLine(cx + 12, cy + 2, cx + 6, cy + 7);
  thick(cx - 6, cy + 8, cx - 1, upL ? cy + 4 : cy + 11);
  thick(cx + 6, cy + 8, cx + 1, upR ? cy + 4 : cy + 11);
  u8g2.drawCircle(cx - 2, cy - 5, 4);                                              // pot
  u8g2.drawHLine(cx - 4, cy - 6, 5);
  int by = cy - 3 + (int)(5 * (1 - fabsf(((t % 24) - 12) / 12.0f)));               // the ball bounces beside the pot
  u8g2.drawDisc(cx + 7, by - 4, 2);
}
