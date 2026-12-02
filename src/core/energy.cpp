#include "core/energy.h"
#include "core/tuning.h"
#include "core/timekeeper.h"
#include <Preferences.h>
#include <math.h>

// The dog's energy 0..100 % (float): only minigames drain it, otherwise it recovers. Stored in NVS (namespace "energy"),
// after a restart the recovery for the time switched off is computed from the clock. Nap = the napOn flag (also in NVS).
namespace {

constexpr float DRAIN_PER_S   = 100.0f / (PLAY_DRAIN_MIN * 60.0f);    // % per second of playing
constexpr float RECOVER_PER_S = 100.0f / (NAP_RECOVER_MIN * 60.0f);   // % per second outside games
constexpr int   SAVE_STEP     = 5;                                    // write to NVS after a change by this many percent

float energy = 100;
bool napOn = false;
uint32_t lastMs = 0;
uint32_t savedEpoch = 0;                     // time of the last save (0 = unknown); the recovery after a restart is counted from it
float sinceLoadS = 0;                        // seconds elapsed since loading (already counted by the tick)
bool creditPending = false;
int savedStep = 20;
uint32_t lastGameEndMs = 0;
bool gameSinceGreet = false;

void save() {
  Preferences p;
  p.begin("energy", false);
  p.putFloat("e", energy);
  p.putBool("nap", napOn);
  savedEpoch = timeValid() ? timeNow() : 0;
  p.putUInt("t", savedEpoch);
  p.end();
  savedStep = (int)energy / SAVE_STEP;
}

}  // namespace

void energyLoad() {
  energy = 100; napOn = false; creditPending = false;
  if (NAP_OFF) return;
  Preferences p;
  p.begin("energy", true);
  energy = constrain(p.getFloat("e", 100), 0.0f, 100.0f);
  napOn = p.getBool("nap", false);
  savedEpoch = p.getUInt("t", 0);
  p.end();
  creditPending = savedEpoch != 0;
  savedStep = (int)energy / SAVE_STEP;
  lastMs = millis();
  sinceLoadS = 0;
  Serial.printf("Energy: %d %%%s\n", energyPct(), napOn ? ", nap" : "");
}

int energyPct() { return NAP_OFF ? 100 : (int)ceilf(energy); }
bool energyTired() { return !NAP_OFF && energyPct() < TIRED_PCT; }
bool napActive() { return !NAP_OFF && napOn; }

void energyTick(bool playing) {
  if (NAP_OFF) return;
  uint32_t now = millis();
  float dt = (now - lastMs) / 1000.0f;
  lastMs = now;
  if (dt > 10) dt = 10;                      // safeguard against a jump (a long blocking operation)
  sinceLoadS += dt;
  if (playing) energy = max(0.0f, energy - dt * DRAIN_PER_S);
  else energy = min(100.0f, energy + dt * RECOVER_PER_S);
  if (creditPending && timeValid()) {        // recovery for the time the box was switched off (as soon as the time is known)
    creditPending = false;
    uint32_t t = timeNow();
    if (t > savedEpoch) {
      float extra = (float)(t - savedEpoch) - sinceLoadS;
      if (extra > 0) energy = min(100.0f, energy + extra * RECOVER_PER_S);
    }
  }
  if ((int)energy / SAVE_STEP != savedStep) save();
}

void energySet(int pct) {
  energy = constrain(pct, 0, 100);
  save();
}

void energySave() { if (!NAP_OFF) save(); }

void energyMorning() {
  if (NAP_OFF) return;
  energy = 100;
  napOn = false;
  save();
}

bool energyNapDue() { return !NAP_OFF && !napOn && energyPct() == 0; }
void energyNapStart() { if (!NAP_OFF) { napOn = true; save(); } }
bool energyNapRunning() { return napActive() && energy < 100; }
bool energyNapDone() { return napActive() && energy >= 100; }
void energyNapEnd() { if (napOn) { napOn = false; save(); } }

void energyGameEnded() {
  lastGameEndMs = millis();
  if (!lastGameEndMs) lastGameEndMs = 1;
  gameSinceGreet = true;
  energySave();
}

bool energyBreakGreetDue() {
  return !NAP_OFF && gameSinceGreet && lastGameEndMs && millis() - lastGameEndMs > BREAK_GREET_MIN * 60000UL;
}

void energyGreetDone() { gameSinceGreet = false; }
