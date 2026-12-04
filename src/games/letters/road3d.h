// Letters (Pismenka): hybrid. Road, ground and mountains are real 3D (r3d engine): the track is a 3D path (curves = heading change, hills = height), the camera
// rides behind the dog; scenery, letters, walls and gates are 2D sprites from the original game (billboards projected by the camera) and the dog is a 2D sprite
// (drawn by game_road3d.cpp). Everything is drawn with the painter's algorithm from the farthest segment, so a hill hides what is behind the crest.
// World units: road 2x1020, segment 200 (from the sprite sizes).
#pragma once
#include <stdint.h>
#include "games/letters/r3d.h"

constexpr int R3_WORD_LEN = 6;                 // longest word (PEJSEK); the real length = r3WordLen()
constexpr int R3_SEG = 200;                    // segment length (world units as in the 2D Letters game)
constexpr int R3_ROAD_HALF = 1020;             // road half-width; lane centres = +-R3_ROAD_HALF/2
constexpr int R3_LANE_C = R3_ROAD_HALF / 2;
constexpr int R3_POS_SEG = R3_SEG * 16;        // one segment unit in Q4

struct R3State {
  int32_t pos;        // dog position on the track (Q4 cm)
  int32_t playerX;    // dog lateral position (cm from the road centre)
};

struct R3View {
  uint32_t ms;        // time (mill blade animation)
  int32_t gateSeg;    // absolute number of the segment with the gate, -1 = none
  uint8_t gateStyle;  // 0 START, 1 FINISH
};

void r3Seed(uint32_t seed);
void r3Init(R3State& s);                                    // builds the track and models (the model only the first time)
void r3Advance(R3State& s, int32_t dPosQ4);
void r3Render(uint8_t* buf, const R3State& s, const R3View& v);

int  r3Collect(R3State& s, bool airborne);                  // bits: 0..5 = collected word slot, 8 = new round, 9 = bone collected, 10 = obstacle, 11 = missed bone
void r3SetWord(const char* w);                              // word to collect (letters from ROAD_LETTER_CHARS, 's' = S with caron, at most R3_WORD_LEN); before r3Init
int  r3WordLen();
void r3Spawn(const R3State& s, uint8_t filledMask);         // called every frame: assign letters to the rows in view
int  r3ObstacleAhead(const R3State& s, int maxAhead, int& lane, int& ahead);   // 0 nothing, 1 long wall, 2 short (lane -1/+1)
int  r3NextLetterLane(const R3State& s);                    // -1 left, +1 right, 0 none
void r3ClearAhead(const R3State& s, int segs, uint32_t ms);   // finish: no more letters / obstacles; the visible ones sink into the road from ms on (ms as R3View.ms)
int  r3SegAhead(const R3State& s, int ahead);               // ABSOLUTE number of the segment `ahead` in front of the dog
const char* r3Word();
int  r3TrackSegs();
int  r3DebugEvent(int fromAbs, int& row, int& obst);   // debugging on the host
