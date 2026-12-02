#include "room/celebrate.h"
#include "room/gfx.h"
#include "sprites/dog/dog_cel_pump.h"       // dog: raises fists alternately
#include "sprites/dog/dog_cel_clap.h"       // dog: claps
#include "sprites/dog/dog_cel_hips.h"       // dog: hands on hips, swivels the hips
#include "sprites/cat/cat_cel_clap.h"      // cat: claps (side view, 2026-11-24; from the front she looked like the old model)
#include "sprites/cat/cat_cel_arms.h"      // cat: cheers with arms up (side view)

namespace {
struct Clip { const unsigned char* bits; uint8_t w, h, frames, cx; };
const Clip DOG[] = {
  { DOGCELPUMP_bits, DOGCELPUMP_W, DOGCELPUMP_H, DOGCELPUMP_FRAMES, DOGCELPUMP_CX },
  { DOGCELCLAP_bits, DOGCELCLAP_W, DOGCELCLAP_H, DOGCELCLAP_FRAMES, DOGCELCLAP_CX },
  { DOGCELHIPS_bits, DOGCELHIPS_W, DOGCELHIPS_H, DOGCELHIPS_FRAMES, DOGCELHIPS_CX },
};
const Clip CAT[] = {
  { CATCELCLAP_bits,  CATCELCLAP_W,  CATCELCLAP_H,  CATCELCLAP_FRAMES,  CATCELCLAP_CX },
  { CATCELARMS_bits,  CATCELARMS_W,  CATCELARMS_H,  CATCELARMS_FRAMES,  CATCELARMS_CX },
};
constexpr int N_DOG = sizeof DOG / sizeof DOG[0], N_CAT = sizeof CAT / sizeof CAT[0];
uint8_t dogSel = 0, catSel = 0, lastDog = 255, lastCat = 255;

void draw(const Clip& c, int k, int bodyX, int floorY) {
  gfxSprite(c.bits, c.w, c.h, k % c.frames, bodyX - c.cx, floorY - c.h + 1, false, true);
}
void drawSide(const Clip& c, int k, int bodyX, int floorY) {   // the cat clips are side views (face left): the cat stands left of the dog, turn her towards him
  gfxActor(c.bits, c.w, c.h, k % c.frames, c.cx, bodyX, floorY, true, true);
}
}  // namespace

void celRoll() {                            // a different clip than last time
  do dogSel = random(N_DOG); while (N_DOG > 1 && dogSel == lastDog);
  do catSel = random(N_CAT); while (N_CAT > 1 && catSel == lastCat);
  lastDog = dogSel; lastCat = catSel;
}
int celDogFrames() { return DOG[dogSel].frames; }
int celCatFrames() { return CAT[catSel].frames; }
int celDogH() { return DOG[dogSel].h; }
int celCatH() { return CAT[catSel].h; }
void celDogDraw(int k, int bodyX, int floorY) { draw(DOG[dogSel], k, bodyX, floorY); }
void celCatDraw(int k, int bodyX, int floorY) { drawSide(CAT[catSel], k, bodyX, floorY); }
