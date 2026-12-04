// Minigame "Hens" (Slepice) - see game_hens.h. Only the firmware wrapper here: tilt from the BMI160, buttons, sounds, level progression.

#include "games/hens/game_hens.h"
#include <U8g2lib.h>
#include <Wire.h>
#include "core/pins.h"
#include "core/sound.h"
#include "core/fast_send.h"
#include "core/accel.h"
#include "games/game_prog.h"
#include "room/celebrate.h"

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;

namespace {

float tx0, ty0, txF, tyF;                    // tilt zero and smoothed tilt (g)
int zeroN;                                   // how many readings are still to be averaged into the zero
uint32_t allSince, midSince;
bool armed, prevBtn[3], ended, celOn;
uint32_t winAt;                              // when the hens were all in (0 = not won yet)
constexpr uint32_t WIN_GATE_MS = 1500;       // the closed gate shows this long, then the celebration
int lastResult;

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

void hensStart() {
  lastResult = 0; allSince = midSince = 0; armed = false; ended = false; celOn = false; winAt = 0;
  for (bool& b : prevBtn) b = true;          // a button held from the games menu is not a bark
  txF = tyF = 0;
  zero();
  if (!accelOk()) Serial.println("Hens: accelerometer not found, buttons 1 / 3 = left / right, 2 = bark");
  hens::init(progLevel(GM_HENS), micros());
  setClock(800000);
  soundPlay(SND_GO);
}

int hensResult() { return lastResult; }

bool hensTick(uint8_t) {
  bool b[3] = {btn(0), btn(1), btn(2)};
  uint32_t now = millis();
  if (b[0] && b[1] && b[2]) {                // all three ~1 s = quit
    if (!allSince) allSince = now;
    else if (now - allSince >= 1000) { soundPlay(SND_CLICK); setClock(400000); return false; }
  } else allSince = 0;
  if (b[1] && !b[0] && !b[2]) {              // middle ~1 s = zero the tilt
    if (!midSince) midSince = now;
    else if (now - midSince >= 1000 && zeroN == 0) { zero(); soundPlay(SND_TURN); midSince = now; }
  } else midSince = 0;
  bool press = false;
  for (int i = 0; i < 3; i++) { if (b[i] && !prevBtn[i]) press = true; prevBtn[i] = b[i]; }

  while (Serial.available()) {               // debugging (D / P = display preview is handled by main.cpp)
    int c = Serial.read();
    if (c == 'g') { hens::debugEnd(true); if (!winAt) winAt = millis(); }
    else if (c == 'b') hens::debugEnd(false);
    else if (c == 'n') { hens::init(progLevel(GM_HENS), micros()); ended = celOn = false; winAt = 0; }
    else if (c == 't') Serial.printf("Hens: tilt (%.2f, %.2f) zero (%.2f, %.2f)\n", txF, tyF, tx0, ty0);
  }

  readTilt();
  int tx = zeroN ? 0 : (int)((txF - tx0) * 256), ty = zeroN ? 0 : (int)((tyF - ty0) * 256);
  bool bark = press;
  if (!accelOk()) { tx = b[0] ? -60 : b[2] ? 60 : 0; bark = b[1] && press; }

  uint32_t ev = hens::step(tx, ty, bark);
  if (ev & hens::EV_WIN) soundPlay(SND_WIN);
  else if (ev & hens::EV_LOSE) soundPlay(SND_LOSE);
  else if (ev & hens::EV_TAKEN) soundPlay(SND_BAD);
  else if (ev & hens::EV_FOX) soundPlay(SND_CALL);
  else if (ev & hens::EV_SAVED) soundPlay(SND_HOP);
  else if (ev & hens::EV_IN) soundPlay(SND_CATCH);
  else if (ev & hens::EV_BARK) soundPlay(SND_BARK);
  else if (ev & hens::EV_PANIC) soundPlay(SND_SCRATCH);
  if ((ev & (hens::EV_WIN | hens::EV_LOSE)) && !ended) {
    ended = true;
    int s = hens::stars();
    lastResult = s ? 2 : 1;
    if (ev & hens::EV_WIN) winAt = now;
    progAdjust(GM_HENS, s == 3 ? 1 : s == 0 ? -1 : 0);
    Serial.printf("Hens: end, stars %d\n", s);
  }

  if (winAt && now - winAt >= WIN_GATE_MS) {  // after the gate closes: the dog and the cat celebrate (celebrate.cpp)
    uint32_t t = now - winAt - WIN_GATE_MS;
    if (!celOn) { celOn = true; celRoll(); soundPlay(SND_PARTY); }
    u8g2.clearBuffer();
    celScene(t / CEL_FRAME_MS);
    fastSendBuffer(u8g2.getBufferPtr());
    if (t >= CEL_SCENE_MS) { if (!ended) lastResult = 2; setClock(400000); return false; }
    return true;
  }
  hens::draw(u8g2.getBufferPtr());
  fastSendBuffer(u8g2.getBufferPtr());
  if (hens::finished() && !winAt) {
    if (!ended) lastResult = hens::stars() ? 2 : 1;   // debug end
    setClock(400000);
    return false;
  }
  return true;
}

void iconHen(int cx, int cy, int t) {        // hen (2x enlarged from the game image), pecks now and then
  static const char* const A[] = {"..##.......", ".####....#.", "##.##...##.", ".####..###.", "..########.", "..########.", "..#######..", "...#####...", "....#.#....", "...##.##..."};
  int dy = (t / 4) % 6 == 0 ? 1 : 0;
  for (int r = 0; r < 10; r++)
    for (int c = 0; c < 11; c++)
      if (A[r][c] == '#') u8g2.drawBox(cx - 11 + c * 2, cy - 10 + r * 2 + (r < 4 ? dy : 0), 2, 2);
}
