#pragma once
// Minigame "Dig" (Kopani) in the "Presypani" version (2026-11-13): a sand puzzle controlled by tilting the box (BMI160). The dog does not dig, he only walks
// through corridors (button 1 / 3 = left / right); tilting pours sand (2x2 px particles) that fills a hole, makes a ramp, lifts the dog,
// buries the earthworm (it burrows away) or, the other way round, covers the bone. Logic, levels and drawing are in src/games/dig/sand_core.cpp (no Arduino, can also be played on a PC:
// tools/host/sand_host.cpp including the level solver). Button 2 held 1 s = restart the level, all three 1 s = quit.
// After LEVELS_PER_GAME levels a reward (dog with a bone); the level reached is stored in NVS.
// Serial: 'n' next level, 'r' again, 'w' win the level, 't' print the tilt, 'f' force a sand direction (cycles: -1 stands, 0 down, 1 down-right ... 7 down-left) and 'x' back to the sensor,
// 'h' / 'l' hold left / right and 'k' release, 'D' continuous frame dump, 'P' one frame.
#include <Arduino.h>

void digStart();
bool digTick(uint8_t pressed);          // step + drawing; false = the game (including the final scene) has ended
int digResult();                        // 0 aborted, 2 at least one bone
void iconDig(int cx, int cy, int t);    // icon for the games menu
