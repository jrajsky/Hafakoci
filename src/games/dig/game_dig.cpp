// Minigame "Dig" (Kopani) in the "Presypani" version - see game_dig.h. Only the firmware wrapper here: buttons, accelerometer -> sand falling direction,
// fixed simulation step, sounds, level progression and the final scene. The game itself is in sand_core.cpp.

#include "games/dig/game_dig.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Preferences.h>
#include "games/game_prog.h"
#include <math.h>
#include "core/pins.h"
#include "core/sound.h"
#include "room/gfx.h"
#include "core/accel.h"
#include "games/dig/sand_core.h"
#include "sprites/ui/pl_gameicons.h"
#include "sprites/dog/dog_bone.h"

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;

namespace {

constexpr int LEVELS_PER_GAME = 3;           // reward and end after this many levels
constexpr uint32_t GOOD_MS = 4800, WIN_MS = 1200;
constexpr float TILT_EMA = 0.35f;            // accelerometer smoothing

enum Phase : uint8_t { D_PLAY, D_WIN, D_GOOD };

Phase phase;
int level, wonCount, lastResult, forceTilt, dbgKey, tgx, tgy;
float gxF, gyF;
uint32_t lastMs, simAcc, phaseStart, dbgFrame;
bool armed, dumpFrames;

bool btn(int i) { return digitalRead(PIN_BTN[i]) == LOW; }

void setClock(uint32_t hz) {
  u8g2.setBusClock(hz);
  Wire.setClock(hz);
}

void saveLevel() {
  Preferences p;
  if (p.begin("dig", false)) { p.putUChar("lvl", (uint8_t)level); p.end(); }
  progSet(GM_DIG, level * PROG_LEVELS / sandcore::levels());   // shared difficulty indicator (dots in the menu)
}

void startLevel() {
  sandcore::init(level);
  phase = D_PLAY; simAcc = 0; lastMs = millis();
}

// Sand falling direction from the accelerometer (in the display plane: + right / down); box lying flat = sand stays
void readTilt() {
  float ax, ay;
  if (accelReadG(ax, ay)) {
    float tx = ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay, ty = ACC_DOWN[0] * ax + ACC_DOWN[1] * ay;
    gxF += TILT_EMA * (tx - gxF); gyF += TILT_EMA * (ty - gyF);
  }
  if (forceTilt == -1) { tgx = tgy = 0; }
  else if (forceTilt >= 0) { tgx = (int)lroundf(sinf(forceTilt * 0.785398f) * 256); tgy = (int)lroundf(cosf(forceTilt * 0.785398f) * 256); }
  else { tgx = (int)(gxF * 256); tgy = (int)(gyF * 256); }
}

void drawGood(uint32_t now) {
  int k = (now - phaseStart) / 110;
  int f = k < 5 ? k : 5 + (k - 5) % 12;
  gfxSprite(DOGBONE_bits, DOGBONE_W, DOGBONE_H, f, 64 - 24, 123 - DOGBONE_H + 1, false);
  u8g2.drawHLine(0, 123, 128);
  for (int i = 0; i < wonCount && i < 3; i++) {
    int cx = 64 + (i * 2 - (min(wonCount, 3) - 1)) * 14;
    drawBoneFloor(cx, 30 + ((k + i) % 4 == 0 ? -1 : 0));
  }
  drawSparkle(18 + (k & 3) * 2, 56, k);
  drawSparkle(110 - (k & 3) * 2, 60, k + 2);
}

void dumpFrame() {
  const uint8_t* b = u8g2.getBufferPtr();
  Serial.print("FB ");
  for (int i = 0; i < 2048; i++) Serial.printf("%02x", b[i]);
  Serial.println();
}

}  // namespace

void digStart() {
  lastResult = 0; wonCount = 0; forceTilt = -2; dbgKey = 0; dumpFrames = false; dbgFrame = 0;
  armed = false;                             // a button held from the games menu is not a command
  gxF = 0; gyF = 1;
  if (!accelOk()) Serial.println("Dig: accelerometer not found, sand only falls down");
  Preferences p;
  level = 0;
  if (p.begin("dig", false)) { level = p.getUChar("lvl", 0); p.end(); }
  if (level >= sandcore::levels()) level = 0;
  progSet(GM_DIG, level * PROG_LEVELS / sandcore::levels());
  setClock(800000);
  startLevel();
  soundPlay(SND_GO);
}

int digResult() { return lastResult; }

bool digTick(uint8_t) {
  static uint32_t allSince = 0, midSince = 0;
  bool b1 = btn(0), b2 = btn(1), b3 = btn(2);
  uint32_t now = millis();
  if (b1 && b2 && b3) {                      // all three ~1 s = quit
    if (!allSince) allSince = now;
    else if (now - allSince >= 1000) { allSince = 0; soundPlay(SND_CLICK); setClock(400000); lastResult = wonCount ? 2 : 0; return false; }
  } else allSince = 0;
  if (!b1 && !b2 && !b3) armed = true;
  if (!armed) b1 = b2 = b3 = false;
  if (b2 && !b1 && !b3 && phase == D_PLAY) {  // middle ~1 s = restart the level
    if (!midSince) midSince = now;
    else if (now - midSince >= 1000) { midSince = 0; armed = false; soundPlay(SND_TURN); startLevel(); }
  } else midSince = 0;

  while (Serial.available()) {               // debugging
    int c = Serial.read();
    if (c == 'n') { level = (level + 1) % sandcore::levels(); startLevel(); Serial.printf("Dig: level %d\n", level + 1); }
    else if (c == 'r') startLevel();
    else if (c == 'w') { if (phase == D_PLAY) { phase = D_WIN; phaseStart = now; wonCount++; soundPlay(SND_WIN); } }
    else if (c == 'f') { forceTilt = forceTilt < -1 ? 0 : forceTilt >= 7 ? -1 : forceTilt + 1; Serial.printf("Dig: forced direction %d\n", forceTilt); }
    else if (c == 'x') forceTilt = -2;
    else if (c == 'h') dbgKey = 1;
    else if (c == 'l') dbgKey = 2;
    else if (c == 'k') dbgKey = 0;
    else if (c == 'D') dumpFrames = !dumpFrames;
    else if (c == 'P') dbgFrame = 0xFFFFFFFFu;
    else if (c == 't') Serial.printf("Dig: level %d, tilt g=(%.2f, %.2f) forced %d, dog %d,%d\n", level + 1, gxF, gyF, forceTilt, sandcore::dogX(), sandcore::dogY());
  }

  uint32_t dtMs = now - lastMs;
  lastMs = now;
  if (dtMs > 100) dtMs = 100;

  if (phase == D_PLAY) {
    readTilt();
    simAcc += dtMs;
    for (int n = 0; simAcc >= (uint32_t)sandcore::TICK_MS && n < 3; n++) {
      simAcc -= sandcore::TICK_MS;
      bool L = dbgKey ? dbgKey == 1 : b1, R = dbgKey ? dbgKey == 2 : b3;
      uint32_t ev = sandcore::step(L, R, tgx, tgy);
      if (ev & sandcore::EV_MOLE) soundPlay(SND_SPLAT);
      if (ev & sandcore::EV_BUMP) soundPlay(SND_STUMBLE);
      if (ev & sandcore::EV_SAND) soundPlay(SND_SCRATCH);
      if (ev & sandcore::EV_WIN) {
        wonCount++;
        level = (level + 1) % sandcore::levels();
        saveLevel();
        Serial.printf("Dig: bone, next level %d (in this game %d)\n", level + 1, wonCount);
        phase = D_WIN; phaseStart = now; soundPlay(SND_WIN);
        break;
      }
    }
  } else if (phase == D_WIN) {
    sandcore::step(false, false, 0, 0);      // only the frame blinking
    if (now - phaseStart >= WIN_MS) {
      if (wonCount >= LEVELS_PER_GAME) { phase = D_GOOD; phaseStart = now; soundPlay(SND_PARTY); }
      else startLevel();
    }
  } else if (now - phaseStart >= GOOD_MS) {
    setClock(400000);
    lastResult = 2;
    return false;
  }

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  if (phase == D_GOOD) drawGood(now);
  else sandcore::draw(u8g2.getBufferPtr());
  if (dumpFrames || dbgFrame == 0xFFFFFFFFu) {
    static uint32_t fr = 0;
    if (dbgFrame == 0xFFFFFFFFu || ++fr % 20 == 0) { dumpFrame(); dbgFrame = 0; }
  }
  u8g2.sendBuffer();
  return true;
}

// Icon for the games menu: a bone peeking out of a pile of earth
void iconDig(int cx, int cy, int t) {                   // Pixellab (see assets/README.md, games menu icons)
  (void)t;
  gfxSprite(PL_GDIG_bits, PL_GDIG_W, PL_GDIG_H, 0, cx - PL_GDIG_W / 2, cy - PL_GDIG_H / 2, false, false);
}
