#pragma once
// Minigame "Klubicko" (Yarn): the dog brings the cat a ball of yarn on a tray (= the device), the child tilts it to roll the ball through a maze
// (room plan seen from above) to the cat. A thread trails behind the ball. The ball unwinds (shrinks) as it rolls; when it is fully unwound it is a loss (sad cat, new maze). Puddles slow it down, at stage 3 there are also mouse holes (the ball
// returns to the start). No time limit, no lives. Button 1 = new maze, 2 = zero the tilt (however the child holds the device),
// all three held for 1 s = leave. Chip axes control: see ACC_RIGHT / ACC_DOWN in pins.h.
#include <Arduino.h>

constexpr uint32_t YARN_TICK_MS = 33;   // length of one game step (physics uses real elapsed time)

void yarnStart();
bool yarnTick(uint8_t pressed);         // step + draw; false = the game (including the final scene) has ended
int yarnResult();                       // 0 aborted without a win, 2 at least one maze finished (the game has no bad ending)
void iconYarn(int cx, int cy, int t);     // icon for the games menu
