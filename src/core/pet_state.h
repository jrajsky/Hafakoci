#pragma once
// Model of the dog: needs, poop, sickness, tricks, stage, story. The simulation runs in minutes of awake time,
// after a restart / waking the elapsed time is computed from the clock (night does not count). Saved to NVS only on change.
#include <Arduino.h>
#include "core/tuning.h"

enum Phase : uint8_t {
  PH_EMPTY,        // empty house (before the first arrival / after leaving)
  PH_LIVING,       // they live here
  PH_WARNING,      // they sit sadly by the door with the bundle
};

enum PetEvent : uint8_t {   // what happened during the catch-up (bits)
  EV_AUTOSLEEP = 1,   // the dog fell asleep by itself (end of the window)
  EV_WAKE      = 2,   // morning wake-up
  EV_WARNING   = 4,   // the warning started
  EV_GONE      = 8,   // they left
  EV_POOP      = 16,
  EV_SICK      = 32,
};

constexpr int N_TRICKS = 4;                         // 0 sit, 1 lie down (stage 2), 2 fetch (stage 3), 3 paw (stage 2)
constexpr int TRICK_MIN_STAGE[N_TRICKS] = {2, 2, 3, 2};

struct PetState {
  uint8_t  version;
  uint8_t  stage;                  // 1..3
  uint8_t  phase;                  // Phase
  uint8_t  hunger, joy;            // points 0..NEED_MAX
  uint8_t  poops, pendingPoops;    // poop on the floor / the one that is still to appear
  uint8_t  sickDoses;              // 0 = healthy, otherwise remaining doses
  uint8_t  trainedToday;           // bits of tricks already trained today (each only once a day)
  uint8_t  tricks[N_TRICKS];       // trainings 0..TRICK_SESSIONS (= knows it)
  uint8_t  goodDays;
  uint8_t  dayFlags;               // DAY_BAD / DAY_CARED
  uint8_t  stageUpPending;
  uint8_t  pawsSeen;               // this many of today's paws the child has already seen in the walk scene
  uint8_t  leaveDue;               // neglect reached leaving: they leave as soon as the child looks at them (scene SC_LEAVE)
  uint16_t hungerAcc, joyAcc;      // remainder of seconds until the next point
  uint16_t stepsToday;             // steps since morning (paws = stepsToday / PAW_STEPS)
  uint16_t finds;                  // finds from walks (shelf in the room)
  uint32_t poopTimer, poopAge, medWait;
  uint32_t neglectSec;
  uint32_t lastTick;               // epoch up to which the state is caught up (0 = never)
  uint32_t sleepSince;             // epoch of going to sleep (0 = awake)
  uint32_t goneSince;              // epoch of leaving (0 = they have never come yet)
};

constexpr uint8_t DAY_BAD = 1, DAY_CARED = 2;
constexpr uint8_t DAY_GOAL = 4;                    // the find for the daily walk goal has already been handed over
constexpr uint8_t DAY_STALE = 8;                   // the paws are from yesterday and wait for the scene (new steps are not counted for now)

extern PetState pet;

void petLoad();                                  // from NVS (or the default state)
uint8_t petUpdate(uint32_t now);                 // catch-up to the moment now; returns PetEvent bits
void petSave(bool force);                        // force = immediately, otherwise only after SAVE_PERIOD_S
void petResetAll();                              // erases the state (fresh start, including NVS)

void petNapFreeze(bool on);                      // nap (energy.cpp): needs keep dropping, but neglect is not counted (no warning)
bool petAsleep(uint32_t now);                    // asleep (after falling asleep until morning)
bool petNeglected();                             // current neglect (hunger / joy 0, poop, sickness)
bool petNeedsOk();                               // the bundle can be unpacked
bool petTrickKnown(int i);
bool petTrickAvailable(int i);                   // unlocked by the stage
bool petTrickTrainedToday(int i);                // already trained today (next training tomorrow or after a completed walk)
bool petFull();                                  // full: refuses food
bool petPlayBlocked();                           // sick or hungry: does not play and does not train
int  petPaws();                                  // today's paws 0..WALK_PAWS
int  petWalkPawsNew();                           // paws the child has not seen yet
bool petWalkGoalNew();                           // the walk scene hands over a find (daily goal reached and not handed over yet)
void petWalkReward();                            // end of the walk scene: joy for the new paws, possibly a find

// child's actions (each saves and sets DAY_CARED)
void petFeed(bool snack, uint32_t now);
void petCleanAll();
void petMedicine();
void petAddJoy(int pts);
void petTrainTrick(int i);
void petPutToBed(uint32_t now);
void petArrive(uint32_t now);                    // arrival: full needs; stage, tricks and finds stay from before
void petLeave(uint32_t now);                     // leaving: empty house, stage one lower, tricks and finds stay
void petUnpack();                                // warning cancelled
void petStageUp();
void petAddSteps(uint16_t delta);                // steps from the BMI160: paws; a whole paw settles a pending poop outside

const char* petDump();                           // text for the serial printout
