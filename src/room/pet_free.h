#pragma once
// Free behaviour of the dog in the house (formerly "pet mode" in main.cpp): walks, stops, turns at the wall, scratches,
// drops onto all fours and sniffs / takes a few steps / gallops. Frames face left, they are mirrored to the right.
#include <Arduino.h>

struct Anim {
  const unsigned char* bits;
  int w, h;
  int frames;      // number of frames of the segment
  uint32_t ms;     // frame length
  int loops;       // how many times the segment plays (unused for walking)
  int first;       // first frame of the segment in the bits array
  bool rev;        // play segments backwards
  int cx;          // x of the body centre in the sprite (anchor: body centre = px)
};

// Segments:
//   DROP  = DOGDOWN (upright -> on all fours, v3), HOLD = last frame, RISE = DROP reversed
//   QDOWN/QSNIFFING/QUP = DOGQSNIFF 0..3 / 4..8 (loop) / 9..12 (four-legged dog only, the body stands still)
//   QUAD = walking on all fours, GALLOP = gallop, TURN = turn in place, SCRATCH = scratching the back of the head
//   LIE / LIEUP = lying down from the four-legged stance and back (DOGLIE), SITDOWN / SITHOLD / SITUP = sit (DOGSIT),
//   LSLEEP = sleeps (breathing), LSICK = lies sick (shivers, pants), QEATDOWN / QEATLOOP / QEATUP = eats from the bowl on all fours
//   (the bowl is in the sprite, see drawBowlSprite), BONEIN / BONELOOP / BONEOUT = gnaws a bone upright, SHY = looks around shyly,
//   SADSIT / SADHOLD = sits sadly (whole / loop 4..9), SADIDLE = stands sadly, YAWN = yawn, STRETCH = stretch (on all fours),
//   ROLL = rolling, TAILCHASE3/4 = tail chase, QSCRATCH = scratching while sitting, GRIMACE = "yuck" after medicine, BARK = barking (0..10),
//   FETCH = fetch (bend down to the ball on the floor and take it in the mouth; the ball is in frames 1..12 in the sprite, bottom left),
//   WBUNDLE = walk with a bundle on a stick (upright)
//   LIEHOLD = lies (last frame of LIE; before the display turns off: DROP -> STRETCH -> LIE -> LIEHOLD,
//   after waking LIEHOLD -> LIEUP -> STRETCH -> RISE)
//   PAW = offers a paw (sits, raises the front paw and lowers it; starts and ends in the SITHOLD pose)
enum Mode { WALK, IDLE, DROP, HOLD, RISE, QUAD, GALLOP, TURN, QDOWN, QSNIFFING, QUP, SCRATCH,
            LIE, LIEUP, SITDOWN, SITHOLD, SITUP, LSLEEP, LSICK, QEATDOWN, QEATLOOP, QEATUP, BONEIN, BONELOOP, BONEOUT, SHY, PAW,
            SADSIT, SADHOLD, SADIDLE, YAWN, STRETCH, ROLL, TAILCHASE3, TAILCHASE4, QSCRATCH, GRIMACE, BARK, FETCH, WBUNDLE,
            LOOKBACK, WAVE, DANCEJIG, DANCETWIST, FSITDOWN, FSITHOLD, FBOOK, FBOOKEND, FSITUP, LIEHOLD, BOOKREAD, BOOKPAGE, BOOKPAGEB,
            SNEEZE, FLY, SNIFFAIR, WARMPAWS, PILLOW, PILLOWB, ROLLBALL, FDOZE, FDRAW, FDRAWLOOP, FDRAWEND,
            HANDSTAND, JOYJUMP, JUGGLE, STICK, TIPTOE, WHISTLE,
            FLYLOOK, FLYSNAP, FLYEAT,     // fly interlude (huntStep)
            TC3LOOP, TC3OUT, TC4LOOP, TC4OUT,
            WAVEB, WAVEC, WAVED,
            TWISTLOOP, TWISTOUT,
            HUNTWALK };   // fly: walk with the head following the fly (DOGWALKLOOK)   // twist: DANCETWIST = intro 0..5, loop 6..13, return 5..0   // more waves (review 2026-11-17), alternate randomly with WAVE   // tail chase: TAILCHASE3/4 = intro (standing -> starts to spin), LOOP = spinning, OUT = back to standing
extern const Anim ANIMS[];

constexpr int FLOOR_Y = 122;                // dog's feet (bottom of the sprite); the room floor is one row lower

void freeInit(int stage);                   // the dog stands in the middle and waits
void freeSetStage(int stage);
void freeStep();                            // one step of animation / movement
void freeDraw();                            // draws the dog (with halo) into u8g2
uint32_t freeStepMs();                      // length of the current frame
void freeForce(int m);                     // debug: switch to mode m right away (index in Mode)
void freeResume();
void freeLieDown();                         // idle: as soon as possible stretch and lie down (ends in LIEHOLD)
bool freeLying();                           // already lying (LIEHOLD) => the display may turn off
void freeWakeUp();                          // the display lit up: lies for a moment, gets up and stretches (or cancels the lying down)   // after a scene: keep walking from this position
int  freePx();
int  freeDir();
void freeSetPos(int px, int dir);
// Interlude "fly": a fly arrives in the room (sound SND_FLY), the child controls it by tilting the box (BMI160) and the dog chases it;
// when it flies past its muzzle, it snaps - it eats a caught one (a bit of joy), otherwise the fly leaves after HUNT_MS.
bool freeHuntStart();                       // false = not possible now (the dog is not walking, accelerometer missing)
bool freeHunting();
void freeHuntToMouth();                     // debug (serial W): the fly goes to the dog's muzzle right away

// Frame of segment m: frame 0..frames-1 (rev is respected); bodyX = x of the body centre; floor = y of the sprite bottom
void drawAnim(Mode m, int frame, int bodyX, int floor, bool facingRight, bool halo = true);
// Crown of the head in the frame (topmost lit row in the front part of the sprite) in display coordinates; for the thought bubble
void animHead(Mode m, int frame, int bodyX, int floor, bool facingRight, int* hx, int* hy);
void freeHead(int* hx, int* hy);            // the same for the current frame of the free dog

// Joint moments with the cat (2026-11-24): a visit (he walks to her and waves / sits down next to her), a ball game (they roll it
// to each other), mimicking (when the cat performs something by herself, the dog joins in).
void freeCatIdle(int clip);                 // the cat stood up by herself and performs the clip CAT_IDLES[clip]: the dog may mimic her
void freeBallFromCat();                     // the cat has caught the ball: in the ball game she sends it back
void freeSocialNow(int kind);               // debug (serial H<n>): at the next stop a joint moment (0 random, 1 wave, 2 sit down, 3 ball)
