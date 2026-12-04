#pragma once
// Core of the "Kite" minigame ("Drak"): the dog holds the kite string, the child guides the kite up to the sun (the cat watches from the ground). The kite does not rise by itself: only
// a rising air stream carries it (arrows floating up), in neutral air it slowly sinks and a sinking stream (arrows down) or rain
// pushes it down. Box tilt = the kite is pulled sideways; the streams chain in a zigzag up to the sun. The dog lets the string out by himself,
// button 1 / 3 held = pull in (kite sinks). The world is narrow (128 px) and tall (by level), the camera follows the kite vertically.
// Bows lie beside the streams and decide the stars. No Arduino (also compiled on the PC: tools/host/kite_host.cpp). Buffer = 2048 B.
#include <stdint.h>

namespace kite {

constexpr int TICK_MS = 33;
enum : uint32_t { EV_BOW = 1, EV_BIRD = 2, EV_FALL = 4, EV_SNAG = 8, EV_WIRE = 16, EV_RAIN = 32, EV_RELAUNCH = 64, EV_WIN = 128, EV_LIFT = 256 };   // EV_RAIN = rain and sinking stream

void init(int level, uint32_t seed);           // level 0..4
uint32_t step(int tx, bool dive);              // one TICK_MS step; tilt in g * 256 (+ = right), dive = pull in the string
void draw(uint8_t* buf);
bool ending();                                 // the kite reached the sun (final scene running)
bool finished();                               // the final scene has finished
int stars();                                   // after the end: 1..3
int falls();                                   // how many times the kite fell to the ground
int bowsGot();
int bowsTotal();
void debugEnd();                               // debugging: end at once (all bows collected)

// for the automatic player on the PC
struct View {
  float kx, ky, vx, vy, hx, hy, len, wind, camY;
  int mode;                                    // 0 flying, 1 falling (tumble), 2 lying on the ground
  float groundY, worldH, dogMaxX;
  int nBows; float bowX[8], bowY[8]; bool bowGot[8];
  float cloudX, cloudY;
  int nBirds; float birdX[4], birdY[4], birdV[4];
  bool rain; float rainX, rainY, rainLen, rainHalf, rainV;
  float sinkN, cushH;                          // sinking in neutral air, height of the ground cushion
  int nSt; float sX[28], sY0[28], sY1[28], sHalf[28]; int8_t sDir[28]; bool sOn[28]; float sLeft[28];   // streams: centre at the kite height, bottom, top
  bool wire; float wireY, wireX0, wireX1;
  bool tree; float treeX, crownY;
};
void view(View& v);

}  // namespace kite
