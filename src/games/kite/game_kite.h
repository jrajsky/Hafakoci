#pragma once
// Minigame "Kite" ("Drak", core kite_core.cpp): the dog holds the kite string, the child guides the kite up to the sun (the cat watches from the ground). The kite rises only in
// rising streams (arrows up), elsewhere it slowly sinks, sinking streams and rain push it down. Box tilt = the kite is pulled
// sideways, button 1 / 3 held = pull the string (kite sinks), middle held for 1 s = zero the tilt, all three for
// 1 s = exit. Bows beside the streams = stars. Levels: narrower and leaning streams, gusts, birds, swaying and pulsing streams,
// sinking streams between them, rain cloud, tree.
#include <Arduino.h>
#include "games/kite/kite_core.h"

constexpr uint32_t KITE_TICK_MS = kite::TICK_MS;

void kiteStart();
bool kiteTick(uint8_t pressed);  // step + drawing; false = over (including the final scene)
int kiteResult();                // 0 aborted, 2 kite at the sun
void iconKite(int cx, int cy, int t);
