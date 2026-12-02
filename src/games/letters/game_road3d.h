#pragma once
// Minigame "Letters" (Pismenka, see game_road3d.cpp). Buttons 1 / 3 = lane left / right, 2 = jump.
#include <Arduino.h>

void road3dStart();
bool road3dTick();      // one frame (no fixed step); false = the game has ended
int road3dResult();     // 0 aborted, 2 word completed
