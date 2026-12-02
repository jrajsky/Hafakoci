#pragma once
// Minigame "Hens" (Slepice; core hens_core.cpp): the dog herds hens into the coop. Tilting the box = where the dog goes (slowly =
// hens walk ahead of him, fast = they scatter), any button = bark (scares the hens, chases the fox),
// middle button held 1 s = zero the tilt, all three 1 s = quit. Levels: more hens, narrower gate, chicks, bush and puddle, fox.
#include <Arduino.h>
#include "games/hens/hens_core.h"

constexpr uint32_t HENS_TICK_MS = hens::TICK_MS;

void hensStart();
bool hensTick(uint8_t pressed);  // step + drawing; false = end (including the final scene)
int hensResult();                // 0 aborted, 1 the fox took hens, 2 all home
void iconHen(int cx, int cy, int t);
