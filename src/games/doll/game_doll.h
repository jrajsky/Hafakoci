#pragma once
// Minigame "Panenka" (Doll) (chapter "O panence, ktera tence plakala"): the doll sits in the room, cries and shows in a bubble the toy
// she wants. The dog walks around the room (buttons 1 / 3) and rummages in hiding places (button 2); each holds a toy, junk or nothing.
// A toy the doll does not want right now crawls back - it pays to remember what is where (memory game). The dog carries the right toy
// by himself. Levels: more hiding places and toys, a room wider than the display, on the way the dog starts playing with a toy (shake the box),
// a mouse carries toys, darkness with a flashlight (tilt). All three buttons 1 s = leave.
#include <Arduino.h>

constexpr uint32_t DOLL_TICK_MS = 50;

void dollStart();
bool dollTick(uint8_t pressed);   // step + draw; false = end (including the final scene)
int dollResult();                 // 0 aborted, 2 the doll laughs (no bad ending)
void iconDoll(int cx, int cy, int t);
