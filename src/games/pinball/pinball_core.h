#pragma once
// Core of the minigame "Flipr" (Pinball): table 128 x 234 px, the camera follows it from top to bottom. The ball is shot from the lane on the right,
// bounces off the pots (bumpers), bones (targets, collect all = win), slingshots and flippers; the cat at the top bats it back with a paw.
// No text or numbers on the screen. No Arduino (also builds on a PC: tools/host/pinball_host.cpp). Buffer = 2048 B (SH1107 pages).
#include <stdint.h>

namespace pinball {

constexpr int TICK_MS = 33;
enum : uint32_t {
  EV_LAUNCH = 1, EV_FLIPPER = 2, EV_WALL = 4, EV_BUMPER = 8, EV_BONE = 16, EV_SLING = 32,
  EV_PAW = 64, EV_DRAIN = 128, EV_SAVED = 256, EV_WIN = 512, EV_LOSE = 1024
};
enum BallMode { BM_WAIT = 0, BM_LANE = 1, BM_PLAY = 2 };   // waits for the next ball / on the spring / in play

constexpr int N_TABLES = 4;                                // kitchen, garden, pond, winter
void init(int level, uint32_t seed, int table = -1);       // level 0..4, table 0..N_TABLES-1 (-1 = random from the seed)
int table();                                               // the table of the current game
int tables();
// One TICK_MS step: left / right = held flipper buttons, plunger = held spring button, tx = tilt of the box horizontally
// in g * 256 (+ = right), only gently nudges the ball.
uint32_t step(bool left, bool right, bool plunger, int tx);
void draw(uint8_t* buf);
bool over();                                               // the game has ended (the final scene is running)
bool finished();                                           // the final scene has finished
bool won();
int stars();                                               // after the end: 0 = bad ending, 1..3 stars
void debugEnd(bool win);                                   // debug: end immediately

// --- for the autoplayer and tests on a PC ---
float ballX(); float ballY(); float ballVX(); float ballVY();
BallMode ballMode();
int ballsLeft(); int ballsLost(); int bonesLeft(); int bonesTotal();
int ticks();
float chargeNow();                                         // spring tension 0..1
void flipperGeom(int side, float& px, float& py, float& tx, float& ty);   // side 0 = left, 1 = right; tip at the current angle
bool flipperIsUp(int side);
bool boneInfo(int i, float& x, float& y);                  // false = already collected
float camY();
void debugBall(float x, float y, float vx, float vy);      // test: ball straight into play
bool debugInside(float x, float y);                        // test: is the point inside the table (did not escape)

}  // namespace pinball
