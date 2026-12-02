#pragma once
// The room at rest ("ROOM"): room + free dog behaviour (LIVING phase), sad at the door (WARNING) or an empty room (EMPTY).
// Draws the background, poop, the call icon and the battery voltage.
#include <Arduino.h>

// Anchors (body centre) of the new cat sprites; raw faces left (rawLeft = true in gfxActor)
constexpr int CAT_SWEEP_CX = 34, CAT_SLEEP_CX = 29;   // = KOCICKA*_CX of the new cat
constexpr int CAT_SLEEP_X = 40;        // where the cat sleeps at night (left of the dog)
constexpr int CAT_CHAIR_X = 62, CAT_CHAIR_SEAT = 8;   // stage 3: body x of the cat on the chair, seat height above the floor

enum Need : uint8_t { NEED_NONE, NEED_SICK, NEED_HUNGER, NEED_POOP, NEED_JOY, NEED_WALK };   // WALK = wants out (no beeping)

void homeInit();                       // after loading the state: the dog starts walking
void homeStep();                       // one step (movement, animation)
void homeDraw();                       // draws and sends the whole image
// The cat is in the room in every stage (2026-11-24): stages 1-2 sit on the floor by the stove (CAT_FLOOR_X, facing right into the
// room), stage 3 on the chair (CAT_CHAIR_X, facing left). Now and then she stands up and performs something; she and the dog react to each other.
constexpr int CAT_FLOOR_X = 34;
bool homeCatOnChair();                 // the cat sits at rest (on the chair / on the floor) and can react to the dog
int  homeCatX();                       // body x of the cat (chair / floor spot by stage)
bool homeCatRight();                   // the cat faces right (on the floor) / left (on the chair)
bool homeCatFacing(int dogPx, int dogDir);   // the dog stands in front of the cat and looks at her
void homeCatWave();                    // the cat stands up and waves (answer to WAVE)
void homeCatCatch();                   // the ball rolled to the cat: she catches it (CATSITSWAT from frame 3)
void homeCatDance(bool twist);         // the cat stands up and dances with the dog (twist / ballet)
void homeCatReact(int clip);           // the cat stands up and imitates the dog (clip in CAT_IDLES: 0 reads, 3 stretches, 4 washes)
void homeHeartPop(int x);              // a heart flies up above the characters (joint moment of the dog and the cat)
void homeFlyNow();                     // debugging: the fly (interlude) arrives at once
void catForce(int clip);               // debugging: the cat stands up at once and plays an idle clip (-1 = random, the dog may imitate it)
uint32_t homeStepMs();                 // step length by phase
void homeSetBattery(uint32_t mv, bool low, bool charging);   // last battery measurement; low = blinking low battery icon
void homeDrawBatteryGauge(int cx, int y);   // battery with 5 segments (+ a plug while charging), 37x8 centred on cx, top edge y (menu only)
Need homeNeed();                       // what the dog needs right now (the most urgent)
void homeCallTick();                   // call sound when it needs something (called every second)

// Shared drawing for scenes (without clearBuffer / sendBuffer)
void homeDrawWarning(int t);           // sad at the door: dog, cat, bundle, clouds
void homeDrawSleepers(int t, bool night);   // sleeping dog and cat + Zzz (room with the night window)
void homeDrawCatSleep(int frame);      // cat by the wall: frame of the sleeping clip (0 = standing ... 18 = asleep)
void homeDrawBackground(uint8_t flags);// room by stage + poop
void homeDrawNeedIcon(int t, int hx, int hy, int dir, int minTop = 1);   // thought bubble (cloud + small circles) above the head (hx, hy = crown, dir = where it looks); the top edge of the cloud at least minTop
void homeDrawWalkTrail(int cx, int y, int steps, int blinkFrom, int t, bool walking);   // walk indicator: trail 68x13 (top edge y), a small dog walks to the flag; blinks from blinkFrom steps
extern void (*homeOverlay)();               // debugging: drawing over the room before sending (nullptr = nothing)
