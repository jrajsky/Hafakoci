#pragma once
// Minigame "Flipr" (Pinball) (core pinball_core.cpp): pinball for the dog and the cat. Button 1 / 3 held = left / right flipper, button 2 =
// spring (hold = tension, release = shoot; a tap is enough), tilting the box gently nudges the ball, all three for 1 s = leave.
// Collect all the bones = win (the dog gnaws a bone), when the balls run out = bad ending. Levels: more bones, fewer balls, no post,
// a mouse on the table, shorter flippers and bones hidden behind the pots.
#include <Arduino.h>
#include "games/pinball/pinball_core.h"

constexpr uint32_t PINBALL_TICK_MS = pinball::TICK_MS;

void pinballStart();
bool pinballTick(uint8_t pressed);  // step + draw; false = end (including the final scene)
int pinballResult();                // 0 aborted, 1 bad ending (out of balls), 2 all bones collected
void iconPinball(int cx, int cy, int t);
