#pragma once
// Core of the minigame "Hens" (Slepice; herding hens into the coop): yard seen from above, the dog walks by the tilt of the box, hens are a
// flock (stay together, peck, run from the dog; a slow dog pushes them ahead, a fast one or a bark scatters them).
// Goal = all in the coop on the right. No Arduino (also builds on a PC: tools/host/hens_host.cpp). Buffer = 2048 B (SH1107 pages).
#include <stdint.h>

namespace hens {

constexpr int TICK_MS = 33;
enum : uint32_t { EV_BARK = 1, EV_IN = 2, EV_PANIC = 4, EV_FOX = 8, EV_TAKEN = 16, EV_SAVED = 32, EV_WIN = 64, EV_LOSE = 128 };

void init(int level, uint32_t seed);           // level 0..4
uint32_t step(int tx, int ty, bool bark);      // one TICK_MS step; tilt in g * 256 (+ = right / down), bark = button press
void draw(uint8_t* buf);
bool finished();                               // the final scene has finished
int stars();                                   // after the end: 0 = the fox took too many hens (bad ending), 1..3 stars
void debugEnd(bool win);                       // debugging: end immediately
// for the autoplayer on the PC
int henCount();
bool henOut(int i, float& x, float& y);
void gatePos(float& x, float& y);
void dogPos(float& x, float& y);

}  // namespace hens
