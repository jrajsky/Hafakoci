// Prototype of "Dig" (Kopani) variant 1: block digging with falling rocks and a mole.
// Core without dependencies on Arduino / u8g2: logic in 33 ms steps + drawing into a 2048 B buffer (SH1107 page layout,
// the same as u8g2.getBufferPtr()), so it can be moved to the firmware unchanged.
#pragma once
#include <stdint.h>

namespace digcore {

constexpr int GW = 8, GH = 38, B = 16;        // grid of 16x16 px blocks (8 columns = the whole display width)
constexpr int TICK_MS = 33;

enum : uint32_t {                              // events from a step (the firmware makes sounds from them)
  EV_DIG = 1, EV_BONE = 2, EV_THUD = 4, EV_HIT = 8, EV_STEAL = 16, EV_SQUASH = 32, EV_WIN = 64, EV_BONK = 128, EV_WOBBLE = 256, EV_PUSH = 512
};

void init(uint32_t seed);
uint32_t step(bool L, bool D, bool R);         // one simulation step, returns the event mask
void draw(uint8_t* fb);
void autopilot(bool& L, bool& D, bool& R);
bool won();
int bones();
int bonesTotal();
int stars();                                   // 1-3 by bones
void dumpAscii();                              // debugging: map to stdout

}  // namespace digcore
