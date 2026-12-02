#pragma once
// Minigame "Myti podlahy" (Scrub) (version 2026-11-16, scrubbing): the box lies on the table and the child scrubs with it like with a rag. The screen always
// shows one stain and its shape says how to scrub: horizontal / vertical / diagonal streak = back and forth in that direction, ring = circles,
// cross = both directions. The position of the box cannot be measured, only the kind of motion is recognised (scrub_core.cpp). Levels: more stains, rings,
// dried mud (only strong scrubbing), smearing by a wrong motion, diagonal directions and crosses, cat paw prints. All three buttons 1 s = leave.
// The original version with particle water on tilt (wash_core) is in git history (commit 51cff9e).
#include <Arduino.h>

constexpr uint32_t SCRUB_TICK_MS = 33;

void scrubStart();
bool scrubTick(uint8_t pressed);  // step + draw; false = end (including the final scene)
int scrubResult();                // 0 aborted, 2 floor clean (no bad ending)
void iconScrub(int cx, int cy, int t);
