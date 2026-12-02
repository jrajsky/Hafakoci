#pragma once
#include <stdint.h>

// The dog's energy: tiredness from minigames and the nap (design docs/design-main-loop.md part 7).
// Only minigames drain it, otherwise it recovers; at 0 % the dog goes to sleep after the game (nap).
// Implementation src/core/energy.cpp, constants in tuning.h.

int  energyPct();      // 0..100
bool energyTired();    // below TIRED_PCT: yawning in the room, a sleepy ball in the menu
bool napActive();      // the dog is napping right now (no games or menu)

void energyLoad();                 // from NVS (in setup() after petLoad())
void energyTick(bool playing);     // once per second: drains in a minigame, otherwise recovers; controls the NVS write
void energySet(int pct);           // debugging (E<n>) and the morning recovery
void energySave();                 // save at once (before switching off)
void energyMorning();              // morning waking after the night: full energy, end of the nap

bool energyNapDue();               // energy 0 and the nap has not started yet: after the game start the "goes to sleep" scene
void energyNapStart();             // the going-to-sleep scene ended, the nap begins
bool energyNapRunning();           // the nap is running (energy has not reached 100 % yet)
bool energyNapDone();              // the nap ended (100 %), the dog waits for the first press
void energyNapEnd();               // waking (first press after the nap) or a transition into the night

void energyGameEnded();            // a minigame ended (for the weaker greeting after a break)
bool energyBreakGreetDue();        // BREAK_GREET_MIN has passed since the last minigame and there was at least one game since the last greeting
void energyGreetDone();            // the greeting took place
