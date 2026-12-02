#include "core/pet_state.h"
#include "core/timekeeper.h"
#include <Preferences.h>

PetState pet;

namespace {

constexpr uint8_t STATE_VERSION = 3;
PetState saved;                              // what is in NVS (we write only on change)
uint32_t lastSaveEpoch = 0;
bool hasSaved = false;
bool napFreeze = false;                      // nap: neglect is not counted (see petNapFreeze)

void defaults() {
  memset(&pet, 0, sizeof(pet));
  pet.version = STATE_VERSION;
  pet.stage = 1;
  pet.phase = PH_EMPTY;
}

void fillNeeds() {
  pet.hunger = 3 * PTS_PER_HEART;
  pet.joy = 3 * PTS_PER_HEART;
}

uint32_t randRange(uint32_t a, uint32_t b) { return a + esp_random() % (b - a + 1); }

void makeSick() {
  pet.sickDoses = (esp_random() % 2) ? 2 : 1;
  pet.medWait = 0;
}

void evaluateDay() {                         // at falling asleep: a good day = never neglect and at least one act of care
  if ((pet.dayFlags & DAY_CARED) && !(pet.dayFlags & DAY_BAD)) {
    if (pet.goodDays < 255) pet.goodDays++;
    if (pet.stage < 3 && pet.goodDays >= DAYS_TO_STAGE[pet.stage - 1]) pet.stageUpPending = 1;
  }
  // walk: paws the child has not seen yet wait for the scene even overnight (DAY_STALE), otherwise the day is reset
  uint8_t keep = 0;
  if (petWalkPawsNew() > 0) keep = DAY_STALE | (pet.dayFlags & DAY_GOAL);
  else { pet.stepsToday = 0; pet.pawsSeen = 0; }
  pet.dayFlags = keep;
  pet.trainedToday = 0;
}

void tickAwake(uint32_t dt, uint8_t& ev) {   // dt seconds of awake time
  pet.hungerAcc += dt;
  if (pet.hungerAcc >= HUNGER_SEC_PER_PT) {
    uint32_t n = pet.hungerAcc / HUNGER_SEC_PER_PT;
    pet.hungerAcc %= HUNGER_SEC_PER_PT;
    pet.hunger -= min<uint32_t>(pet.hunger, n);
  }
  if (pet.hunger == 0) pet.hungerAcc = 0;
  pet.joyAcc += dt;
  if (pet.joyAcc >= JOY_SEC_PER_PT) {
    uint32_t n = pet.joyAcc / JOY_SEC_PER_PT;
    pet.joyAcc %= JOY_SEC_PER_PT;
    pet.joy -= min<uint32_t>(pet.joy, n);
  }
  if (pet.joy == 0) pet.joyAcc = 0;

  if (pet.pendingPoops > 0) {
    if (pet.poopTimer <= dt) {
      if (pet.poops < POOP_MAX) pet.poops++;
      pet.pendingPoops--;
      pet.poopTimer = pet.pendingPoops ? randRange(POOP_DELAY_MIN_S, POOP_DELAY_MAX_S) : 0;
      ev |= EV_POOP;
    } else pet.poopTimer -= dt;
  }
  if (pet.poops > 0) {
    pet.poopAge += dt;
    if (pet.poopAge >= POOP_SICK_AFTER_S) {
      pet.poopAge = 0;
      if (!pet.sickDoses) { makeSick(); ev |= EV_SICK; }
    }
  } else pet.poopAge = 0;
  pet.medWait = pet.medWait > dt ? pet.medWait - dt : 0;

  if (petNeglected()) {
    if (!napFreeze) {                        // during a nap neglect does not grow and does not spoil the day (does not trigger the warning)
      pet.neglectSec += dt;
      pet.dayFlags |= DAY_BAD;
    }
  } else pet.neglectSec = 0;
}

void saveNow() {
  Preferences p;
  p.begin("pet", false);
  p.putBytes("state", &pet, sizeof(pet));
  p.end();
  saved = pet;
  hasSaved = true;
  lastSaveEpoch = timeValid() ? timeNow() : 0;
}

}  // namespace

// State version 1 (3 tricks); converted on load so the dog is not lost after an update.
// Version 2 has the same layout as version 3, only four fields had a different meaning (overfeeding, steps): those are zeroed.
struct PetStateV1 {
  uint8_t version, stage, phase, hunger, joy, poops, pendingPoops, sickDoses, overfed;
  uint8_t tricks[3];
  uint8_t goodDays, dayFlags, stageUpPending, walkRewardPending, leaveDue;
  uint16_t hungerAcc, joyAcc, lastStepCnt, stepsPending;
  uint32_t poopTimer, poopAge, medWait, neglectSec, lastTick, sleepSince, goneSince;
};

void petLoad() {
  Preferences p;
  p.begin("pet", true);
  size_t n = p.getBytesLength("state");
  PetState tmp;
  PetStateV1 old;
  if (n == sizeof(tmp) && p.getBytes("state", &tmp, sizeof(tmp)) == sizeof(tmp) && (tmp.version == STATE_VERSION || tmp.version == 2)) {
    pet = tmp;
    if (tmp.version == 2) {                     // conversion from version 2; the new format is written at the next save
      pet.version = STATE_VERSION;
      pet.trainedToday = 0; pet.pawsSeen = 0; pet.stepsToday = 0; pet.finds = 0;
      pet.dayFlags &= DAY_BAD | DAY_CARED;
    } else {
      saved = tmp;
      hasSaved = true;
    }
  } else if (n == sizeof(old) && p.getBytes("state", &old, sizeof(old)) == sizeof(old) && old.version == 1) {
    memset(&pet, 0, sizeof(pet));
    pet.version = STATE_VERSION;
    pet.stage = old.stage; pet.phase = old.phase; pet.hunger = old.hunger; pet.joy = old.joy;
    pet.poops = old.poops; pet.pendingPoops = old.pendingPoops; pet.sickDoses = old.sickDoses;
    for (int i = 0; i < 3; i++) pet.tricks[i] = old.tricks[i];
    pet.goodDays = old.goodDays; pet.dayFlags = old.dayFlags & (DAY_BAD | DAY_CARED); pet.stageUpPending = old.stageUpPending;
    pet.leaveDue = old.leaveDue;
    pet.hungerAcc = old.hungerAcc; pet.joyAcc = old.joyAcc;
    pet.poopTimer = old.poopTimer; pet.poopAge = old.poopAge; pet.medWait = old.medWait; pet.neglectSec = old.neglectSec;
    pet.lastTick = old.lastTick; pet.sleepSince = old.sleepSince; pet.goneSince = old.goneSince;
    hasSaved = false;                           // the new format is written at the next save
  } else defaults();
  p.end();
}

void petSave(bool force) {
  if (hasSaved && memcmp(&saved, &pet, sizeof(pet)) == 0) return;
  uint32_t now = timeValid() ? timeNow() : 0;
  if (!force && now && now - lastSaveEpoch < SAVE_PERIOD_S) return;
  saveNow();
}

void petResetAll() {
  Preferences p;
  p.begin("pet", false);
  p.clear();
  p.end();
  hasSaved = false;
  defaults();
}

bool petNeglected() {
  return pet.hunger == 0 || pet.joy == 0 || pet.poops >= NEGLECT_POOPS || pet.sickDoses > 0;
}

bool petNeedsOk() {
  return pet.hunger >= OK_HUNGER_PTS && pet.poops == 0 && pet.sickDoses == 0 && pet.joy > 0;
}

bool petFull() { return pet.hunger >= FULL_PTS; }
bool petPlayBlocked() { return pet.sickDoses > 0 || pet.hunger < OK_HUNGER_PTS; }

void petNapFreeze(bool on) { napFreeze = on; }

bool petAsleep(uint32_t now) { return !NIGHT_OFF && pet.sleepSince && now < wakeTimeAfter(pet.sleepSince); }

uint8_t petUpdate(uint32_t now) {
  uint8_t ev = 0;
  if (pet.lastTick == 0 || now < pet.lastTick) { pet.lastTick = now; return 0; }
  if (now - pet.lastTick > CATCHUP_MAX_S) pet.lastTick = now - CATCHUP_MAX_S;
  uint32_t t = pet.lastTick;
  while (t < now) {
    if (pet.phase == PH_EMPTY) { t = now; break; }          // nothing happens in an empty house
    if (pet.sleepSince) {
      uint32_t w = wakeTimeAfter(pet.sleepSince);
      if (NIGHT_OFF || w <= now) { t = max(t, w); pet.sleepSince = 0; ev |= EV_WAKE; continue; }
      t = now;
      break;
    }
    if (isNightTime(t)) {                                    // end of the window: falls asleep by itself
      pet.sleepSince = t;
      pet.joy -= min<int>(pet.joy, AUTO_SLEEP_JOY_PENALTY);
      evaluateDay();
      ev |= EV_AUTOSLEEP;
      continue;
    }
    uint32_t step = min<uint32_t>(60, now - t);
    if (NIGHT_OFF && wakeTimeAfter(t) <= t + step) evaluateDay();   // without night the day is closed at wake time
    tickAwake(step, ev);
    t += step;
    if (pet.phase == PH_LIVING && pet.neglectSec >= WARN_AFTER_S) { pet.phase = PH_WARNING; ev |= EV_WARNING; }
    if (pet.phase == PH_WARNING && pet.neglectSec >= GONE_AFTER_S && !pet.leaveDue) { pet.leaveDue = 1; ev |= EV_GONE; }
  }
  pet.lastTick = now;
  if (ev & ~(EV_POOP)) petSave(true); else petSave(false);
  return ev;
}

bool petTrickKnown(int i) { return pet.tricks[i] >= TRICK_SESSIONS; }
bool petTrickAvailable(int i) { return pet.stage >= TRICK_MIN_STAGE[i]; }
bool petTrickTrainedToday(int i) { return pet.trainedToday & (1 << i); }

void petFeed(bool snack, uint32_t now) {
  pet.hunger = min<int>(NEED_MAX, pet.hunger + (snack ? SNACK_PTS : MEAL_PTS));   // a full dog refuses food already in the menu (petFull)
  pet.hungerAcc = 0;
  if (snack) pet.joy = min<int>(NEED_MAX, pet.joy + SNACK_JOY);
  if (pet.pendingPoops < 2) {
    pet.pendingPoops++;
    if (pet.pendingPoops == 1) pet.poopTimer = randRange(POOP_DELAY_MIN_S, POOP_DELAY_MAX_S);
  }
  pet.dayFlags |= DAY_CARED;
  petSave(true);
}

void petCleanAll() {
  pet.poops = 0;
  pet.poopAge = 0;
  pet.dayFlags |= DAY_CARED;
  petSave(true);
}

void petMedicine() {
  if (pet.sickDoses) pet.sickDoses--;
  pet.medWait = pet.sickDoses ? MED_GAP_S : 0;
  pet.dayFlags |= DAY_CARED;
  petSave(true);
}

void petAddJoy(int pts) {
  pet.joy = constrain(pet.joy + pts, 0, NEED_MAX);
  pet.joyAcc = 0;
  pet.dayFlags |= DAY_CARED;
  petSave(true);
}

void petTrainTrick(int i) {
  if (pet.tricks[i] < TRICK_SESSIONS) pet.tricks[i]++;
  pet.trainedToday |= 1 << i;
  petAddJoy(JOY_TRAIN);
}

void petPutToBed(uint32_t now) {
  pet.sleepSince = now;
  evaluateDay();
  petSave(true);
}

void petArrive(uint32_t now) {
  PetState old = pet;                         // stage, tricks and finds stay from before (petLeave lowered the stage)
  defaults();
  pet.stage = constrain(old.stage, 1, 3);
  memcpy(pet.tricks, old.tricks, sizeof(pet.tricks));
  pet.finds = old.finds;
  pet.phase = PH_LIVING;
  fillNeeds();
  pet.lastTick = now;
  pet.dayFlags = DAY_CARED;
  petSave(true);
}

void petLeave(uint32_t now) {
  PetState old = pet;
  defaults();
  pet.stage = max(1, old.stage - 1);          // they lose one stage, not everything
  memcpy(pet.tricks, old.tricks, sizeof(pet.tricks));
  pet.finds = old.finds;
  pet.goneSince = now ? now : 1;
  pet.lastTick = now;
  petSave(true);
}

void petUnpack() {
  pet.phase = PH_LIVING;
  pet.neglectSec = 0;
  petSave(true);
}

void petStageUp() {
  if (pet.stage < 3) pet.stage++;
  pet.goodDays = 0;
  pet.stageUpPending = 0;
  petSave(true);
}

void petAddSteps(uint16_t delta) {
  if (pet.dayFlags & DAY_STALE) return;       // yesterday's paws still wait for the scene
  int before = pet.stepsToday / PAW_STEPS;
  pet.stepsToday = min<uint32_t>(60000, (uint32_t)pet.stepsToday + delta);
  for (int k = pet.stepsToday / PAW_STEPS - before; k > 0 && pet.pendingPoops; k--) {   // walked: the poop stayed outside
    pet.pendingPoops--;
    pet.poopTimer = pet.pendingPoops ? randRange(POOP_DELAY_MIN_S, POOP_DELAY_MAX_S) : 0;
  }
}

int petPaws() { return min<int>(WALK_PAWS, pet.stepsToday / PAW_STEPS); }
int petWalkPawsNew() { return max(0, petPaws() - pet.pawsSeen); }
bool petWalkGoalNew() { return petPaws() >= WALK_PAWS && !(pet.dayFlags & DAY_GOAL); }

void petWalkReward() {
  int n = petWalkPawsNew();
  pet.pawsSeen += n;
  if (petWalkGoalNew()) {
    pet.dayFlags |= DAY_GOAL;
    if (pet.finds < 60000) pet.finds++;
    pet.trainedToday = 0;                     // after a proper walk each trick can be trained once more
  }
  if (pet.dayFlags & DAY_STALE) {             // paws from yesterday: after the scene today's counting starts
    pet.dayFlags &= ~(DAY_STALE | DAY_GOAL);
    pet.stepsToday = 0;
    pet.pawsSeen = 0;
  }
  petAddJoy(n * JOY_PAW);
}

const char* petDump() {
  static char buf[320];
  snprintf(buf, sizeof(buf),
           "stage %u phase %u hunger %u joy %u poops %u(+%u) sickness %u (medicine pause %lus) tricks %u/%u/%u/%u days %u neglect %lus asleep %lu last %lu steps %u (seen %u paws) finds %u",
           pet.stage, pet.phase, pet.hunger, pet.joy, pet.poops, pet.pendingPoops, pet.sickDoses, (unsigned long)pet.medWait,
           pet.tricks[0], pet.tricks[1], pet.tricks[2], pet.tricks[3], pet.goodDays,
           (unsigned long)pet.neglectSec, (unsigned long)pet.sleepSince, (unsigned long)pet.lastTick, pet.stepsToday, pet.pawsSeen, pet.finds);
  return buf;
}
