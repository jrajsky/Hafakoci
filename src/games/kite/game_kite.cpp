// Minigame "Kite" (Drak) - see game_kite.h. Only the firmware wrapper here: tilt from the BMI160, buttons, sounds, level progression.

#include "games/kite/game_kite.h"
#include <U8g2lib.h>
#include <Wire.h>
#include <math.h>
#include "core/pins.h"
#include "core/sound.h"
#include "core/fast_send.h"
#include "core/accel.h"
#include "games/game_prog.h"
#include "games/game_stats.h"
#include "room/celebrate.h"

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;

namespace {

float tx0, ty0, txF, tyF;                    // tilt zero and smoothed tilt (g)
int zeroN;                                   // how many more reads to average into the zero
uint32_t allSince, midSince;
bool ended, celOn;
uint32_t winAt;                              // when the kite reached the sun (0 = not yet)
constexpr uint32_t WIN_SUN_MS = 1800;        // the laughing sun shows this long, then the celebration
int lastResult;
GameStats stats;

bool btn(int i) { return digitalRead(PIN_BTN[i]) == LOW; }
void setClock(uint32_t hz) { u8g2.setBusClock(hz); Wire.setClock(hz); }
void zero() { zeroN = 6; tx0 = ty0 = 0; }

void readTilt() {
  float ax, ay;
  if (!accelReadG(ax, ay)) return;
  float tx = ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay, ty = ACC_DOWN[0] * ax + ACC_DOWN[1] * ay;
  if (zeroN > 0) {                           // zero = how the child holds the box at the start
    tx0 += tx / 6; ty0 += ty / 6;
    if (--zeroN == 0) { txF = tx0; tyF = ty0; }
    return;
  }
  txF += 0.4f * (tx - txF); tyF += 0.4f * (ty - tyF);
}

}  // namespace

void kiteStart() {
  lastResult = 0; allSince = midSince = 0; ended = false; celOn = false; winAt = 0;
  txF = tyF = 0;
  zero();
  if (!accelOk()) Serial.println("Kite: accelerometer not found, buttons 1 / 3 = left / right");
  kite::init(progLevel(GM_KITE), micros());
  stats.reset(millis());
  setClock(800000);
  soundPlay(SND_GO);
}

int kiteResult() { return lastResult; }

bool kiteTick(uint8_t) {
  bool b[3] = {btn(0), btn(1), btn(2)};
  uint32_t now = millis();
  if (b[0] && b[1] && b[2]) {                // all three ~1 s = exit
    if (!allSince) allSince = now;
    else if (now - allSince >= 1000) { soundPlay(SND_CLICK); setClock(400000); return false; }
  } else allSince = 0;
  if (b[1] && !b[0] && !b[2]) {              // middle ~1 s = zero the tilt
    if (!midSince) midSince = now;
    else if (now - midSince >= 1000 && zeroN == 0) { zero(); soundPlay(SND_TURN); midSince = now; }
  } else midSince = 0;

  while (Serial.available()) {               // debugging (D / P = display preview is handled by main.cpp)
    int c = Serial.read();
    if (c == 'g') kite::debugEnd();
    else if (c == 'n') { kite::init(progLevel(GM_KITE), micros()); ended = celOn = false; winAt = 0; }
    else if (c == 't') Serial.printf("Kite: tilt (%.2f, %.2f) zero (%.2f, %.2f)\n", txF, tyF, tx0, ty0);
  }

  readTilt();
  bool all3 = b[0] && b[1] && b[2];
  int tx = zeroN ? 0 : (int)((txF - tx0) * 256);
  bool dive = (b[0] || b[2]) && !all3;                            // 1 or 3 = pull in the string (kite sinks)
  if (!accelOk()) { tx = b[0] && !b[2] ? -70 : b[2] && !b[0] ? 70 : 0; dive = false; }   // without the accelerometer: 1 / 3 = left / right

  uint32_t m0 = micros();
  uint32_t ev = kite::step(tx, dive);
  uint32_t m1 = micros();
  if (ev & kite::EV_WIN) soundPlay(SND_WIN);
  else if (ev & kite::EV_FALL) soundPlay(SND_BAD);
  else if (ev & (kite::EV_SNAG | kite::EV_WIRE)) soundPlay(SND_SPLAT);
  else if (ev & kite::EV_BIRD) soundPlay(SND_STUMBLE);
  else if (ev & kite::EV_BOW) soundPlay(SND_CATCH);
  else if (ev & kite::EV_RAIN) soundPlay(SND_SCRATCH);
  else if (ev & kite::EV_RELAUNCH) soundPlay(SND_HOP);
  else if (ev & kite::EV_LIFT) soundPlay(SND_UP);
  if ((ev & kite::EV_WIN) && !ended) {
    ended = true;
    lastResult = 2;
    int falls = kite::falls();
    progAdjust(GM_KITE, (falls <= 1 && kite::bowsGot() == kite::bowsTotal()) ? 1 : falls >= 4 ? -1 : 0);
    Serial.printf("Kite: end, stars %d, falls %d, bows %d/%d\n", kite::stars(), falls, kite::bowsGot(), kite::bowsTotal());
  }

  if (kite::ending() && !winAt) winAt = now;
  if (winAt && now - winAt >= WIN_SUN_MS) {   // after the sun: the dog and the cat celebrate on the ground (celebrate.cpp)
    uint32_t t = now - winAt - WIN_SUN_MS;
    if (!celOn) { celOn = true; celRoll(); soundPlay(SND_PARTY); }
    u8g2.clearBuffer();
    celScene(t / CEL_FRAME_MS);
    fastSendBuffer(u8g2.getBufferPtr());
    if (t >= CEL_SCENE_MS) { if (!ended) lastResult = 2; setClock(400000); return false; }
    return true;
  }
  kite::draw(u8g2.getBufferPtr());
  uint32_t m2 = micros();
  fastSendBuffer(u8g2.getBufferPtr());
  stats.add("Kite", now, m1 - m0, m2 - m1, micros() - m2);
  if (kite::finished()) {
    if (!ended) lastResult = 2;              // debug end
    setClock(400000);
    return false;
  }
  return true;
}

void iconKite(int cx, int cy, int t) {       // kite with a wavy tail (~14 x 28 px), the tail waves with t
  int ty = cy - 13;
  int X[4] = {cx, cx + 7, cx, cx - 7}, Y[4] = {ty, ty + 6, ty + 15, ty + 6};
  for (int i = 0; i < 4; i++) u8g2.drawLine(X[i], Y[i], X[(i + 1) & 3], Y[(i + 1) & 3]);
  u8g2.drawLine(X[0], Y[0], X[2], Y[2]);
  u8g2.drawLine(X[1], Y[1], X[3], Y[3]);
  int px0 = cx, py0 = Y[2];
  for (int i = 1; i <= 6; i++) {
    int x = cx + (int)(sinf((i + t * 0.6f) * 0.9f) * 3.0f), y = Y[2] + i * 2;
    u8g2.drawLine(px0, py0, x, y);
    px0 = x; py0 = y;
    if (i % 3 == 2) {                        // bows on the tail
      u8g2.drawPixel(x - 2, y - 1); u8g2.drawPixel(x - 2, y + 1); u8g2.drawPixel(x + 2, y - 1); u8g2.drawPixel(x + 2, y + 1);
      u8g2.drawPixel(x - 1, y); u8g2.drawPixel(x + 1, y);
    }
  }
}
