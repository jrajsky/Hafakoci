#include "room/celebrate.h"
#include "room/gfx.h"
#include "sprites/dog/dog_cel_pump.h"       // dog: raises fists alternately
#include "sprites/dog/dog_cel_clap.h"       // dog: claps
#include "sprites/dog/dog_cel_hips.h"       // dog: hands on hips, swivels the hips
#include "sprites/dog/dog_cel_wave2.h"      // dog (side view, faces left): both paws up, waves them
#include "sprites/cat/cat_cel_clap.h"      // cat: claps (side view, 2026-11-24; from the front she looked like the old model)
#include "sprites/cat/cat_cel_arms.h"      // cat: cheers with arms up (side view)
#include "sprites/pair/pair_cel_cheer.h"    // together (cat left facing right, dog right facing left): both throw their arms up
#include "sprites/pair/pair_cel_hug.h"      // together: hug and sway
#include "sprites/pair/pair_cel_sway.h"     // together: hold paws and sway
// round 2 (2026-12-04): big jumps / flips / lifts, all on a 132 px canvas (cx = canvas x 66)
#include "sprites/dog/dog_bone.h"               // the dog gnaws the won bone (old reward, kept 2026-12-04)
#include "sprites/dog/dog_cel_bone.h"           // tosses a bone and catches it like a trophy
#include "sprites/dog/dog_cel_flip.h"           // backflip, lands with the arms up
#include "sprites/dog/dog_cel_spin.h"           // spins with the arms out, cheers
#include "sprites/cat/cat_cel_clapbounce.h"     // bounces on her toes, claps overhead
#include "sprites/cat/cat_cel_dance.h"          // wild dance, arms overhead
#include "sprites/cat/cat_cel_heels.h"          // heel click jump
#include "sprites/cat/cat_cel_jump.h"           // leaps with the arms and the tail up
#include "sprites/cat/cat_cel_leap.h"           // ballet split leap, then cheers
#include "sprites/cat/cat_cel_pirouette.h"      // pirouette on tiptoes
#include "sprites/cat/cat_cel_yarn.h"           // tosses the yarn ball and catches it like a trophy
#include "sprites/pair/pair_cel_bellybump.h"    // bump bellies in the air
#include "sprites/pair/pair_cel_catch.h"        // she jumps into his arms, he swings her
#include "sprites/pair/pair_cel_confetti.h"     // he throws confetti, she spins under it
#include "sprites/pair/pair_cel_fists.h"        // he punches the air, she hops and claps
#include "sprites/pair/pair_cel_flipdog.h"      // he does a backflip, she claps overhead
#include "sprites/pair/pair_cel_hugjump.h"      // hug and jump in the hug
#include "sprites/pair/pair_cel_jump.h"         // leap one after the other (she leaps like a cat)
#include "sprites/pair/pair_cel_leapfrog.h"     // she vaults over his back
#include "sprites/pair/pair_cel_lift.h"         // he lifts her above his head
#include "sprites/pair/pair_cel_shoulders.h"    // arms round the shoulders, hop and wave
#include "sprites/pair/pair_cel_spin.h"         // she pirouettes, he spins and cheers
#include "sprites/pair/pair_cel_swing.h"        // he swings her round by the paws
#include "sprites/pair/pair_cel_twirl.h"        // she twirls under his raised paw

namespace {
struct Clip { const unsigned char* bits; uint8_t w, h, frames, cx; };
const Clip DOG[] = {
  { DOGCELPUMP_bits, DOGCELPUMP_W, DOGCELPUMP_H, DOGCELPUMP_FRAMES, DOGCELPUMP_CX },
  { DOGCELCLAP_bits, DOGCELCLAP_W, DOGCELCLAP_H, DOGCELCLAP_FRAMES, DOGCELCLAP_CX },
  { DOGCELHIPS_bits, DOGCELHIPS_W, DOGCELHIPS_H, DOGCELHIPS_FRAMES, DOGCELHIPS_CX },
  { DOGCELWAVE2_bits, DOGCELWAVE2_W, DOGCELWAVE2_H, DOGCELWAVE2_FRAMES, DOGCELWAVE2_CX },
  { DOGCELBONE_bits, DOGCELBONE_W, DOGCELBONE_H, DOGCELBONE_FRAMES, DOGCELBONE_CX },
  { DOGCELFLIP_bits, DOGCELFLIP_W, DOGCELFLIP_H, DOGCELFLIP_FRAMES, DOGCELFLIP_CX },
  { DOGCELSPIN_bits, DOGCELSPIN_W, DOGCELSPIN_H, DOGCELSPIN_FRAMES, DOGCELSPIN_CX },
};
const Clip CAT[] = {
  { CATCELCLAP_bits,  CATCELCLAP_W,  CATCELCLAP_H,  CATCELCLAP_FRAMES,  CATCELCLAP_CX },
  { CATCELARMS_bits,  CATCELARMS_W,  CATCELARMS_H,  CATCELARMS_FRAMES,  CATCELARMS_CX },
  { CATCELCLAPBOUNCE_bits, CATCELCLAPBOUNCE_W, CATCELCLAPBOUNCE_H, CATCELCLAPBOUNCE_FRAMES, CATCELCLAPBOUNCE_CX },
  { CATCELDANCE_bits, CATCELDANCE_W, CATCELDANCE_H, CATCELDANCE_FRAMES, CATCELDANCE_CX },
  { CATCELHEELS_bits, CATCELHEELS_W, CATCELHEELS_H, CATCELHEELS_FRAMES, CATCELHEELS_CX },
  { CATCELJUMP_bits, CATCELJUMP_W, CATCELJUMP_H, CATCELJUMP_FRAMES, CATCELJUMP_CX },
  { CATCELLEAP_bits, CATCELLEAP_W, CATCELLEAP_H, CATCELLEAP_FRAMES, CATCELLEAP_CX },
  { CATCELPIROUETTE_bits, CATCELPIROUETTE_W, CATCELPIROUETTE_H, CATCELPIROUETTE_FRAMES, CATCELPIROUETTE_CX },
  { CATCELYARN_bits, CATCELYARN_W, CATCELYARN_H, CATCELYARN_FRAMES, CATCELYARN_CX },
};
const Clip PAIR[] = {                       // cx = centre between the two bodies (canvas x 66 of the 132 px Pixellab frame)
  { PAIRCELCHEER_bits, PAIRCELCHEER_W, PAIRCELCHEER_H, PAIRCELCHEER_FRAMES, PAIRCELCHEER_CX },
  { PAIRCELHUG_bits,   PAIRCELHUG_W,   PAIRCELHUG_H,   PAIRCELHUG_FRAMES,   PAIRCELHUG_CX },
  { PAIRCELSWAY_bits,  PAIRCELSWAY_W,  PAIRCELSWAY_H,  PAIRCELSWAY_FRAMES,  PAIRCELSWAY_CX },
  { PAIRCELBELLYBUMP_bits, PAIRCELBELLYBUMP_W, PAIRCELBELLYBUMP_H, PAIRCELBELLYBUMP_FRAMES, PAIRCELBELLYBUMP_CX },
  { PAIRCELCATCH_bits, PAIRCELCATCH_W, PAIRCELCATCH_H, PAIRCELCATCH_FRAMES, PAIRCELCATCH_CX },
  { PAIRCELCONFETTI_bits, PAIRCELCONFETTI_W, PAIRCELCONFETTI_H, PAIRCELCONFETTI_FRAMES, PAIRCELCONFETTI_CX },
  { PAIRCELFISTS_bits, PAIRCELFISTS_W, PAIRCELFISTS_H, PAIRCELFISTS_FRAMES, PAIRCELFISTS_CX },
  { PAIRCELFLIPDOG_bits, PAIRCELFLIPDOG_W, PAIRCELFLIPDOG_H, PAIRCELFLIPDOG_FRAMES, PAIRCELFLIPDOG_CX },
  { PAIRCELHUGJUMP_bits, PAIRCELHUGJUMP_W, PAIRCELHUGJUMP_H, PAIRCELHUGJUMP_FRAMES, PAIRCELHUGJUMP_CX },
  { PAIRCELJUMP_bits, PAIRCELJUMP_W, PAIRCELJUMP_H, PAIRCELJUMP_FRAMES, PAIRCELJUMP_CX },
  { PAIRCELLEAPFROG_bits, PAIRCELLEAPFROG_W, PAIRCELLEAPFROG_H, PAIRCELLEAPFROG_FRAMES, PAIRCELLEAPFROG_CX },
  { PAIRCELLIFT_bits, PAIRCELLIFT_W, PAIRCELLIFT_H, PAIRCELLIFT_FRAMES, PAIRCELLIFT_CX },
  { PAIRCELSHOULDERS_bits, PAIRCELSHOULDERS_W, PAIRCELSHOULDERS_H, PAIRCELSHOULDERS_FRAMES, PAIRCELSHOULDERS_CX },
  { PAIRCELSPIN_bits, PAIRCELSPIN_W, PAIRCELSPIN_H, PAIRCELSPIN_FRAMES, PAIRCELSPIN_CX },
  { PAIRCELSWING_bits, PAIRCELSWING_W, PAIRCELSWING_H, PAIRCELSWING_FRAMES, PAIRCELSWING_CX },
  { PAIRCELTWIRL_bits, PAIRCELTWIRL_W, PAIRCELTWIRL_H, PAIRCELTWIRL_FRAMES, PAIRCELTWIRL_CX },
};
constexpr int N_DOG = sizeof DOG / sizeof DOG[0], N_CAT = sizeof CAT / sizeof CAT[0], N_PAIR = sizeof PAIR / sizeof PAIR[0];
constexpr int PAIR_PCT = 50;                // how often a scene with both of them uses a joint clip
uint8_t dogSel = 0, catSel = 0, pairSel = 0, lastDog = 255, lastCat = 255, lastPair = 255;
bool pairOn = false;

void draw(const Clip& c, int k, int bodyX, int floorY) {   // front views and the dog's side views (face left = towards the cat on his left)
  gfxSprite(c.bits, c.w, c.h, k % c.frames, bodyX - c.cx, floorY - c.h + 1, false, true);
}
void drawSide(const Clip& c, int k, int bodyX, int floorY) {   // the cat clips are side views (face left): the cat stands left of the dog, turn her towards him
  gfxActor(c.bits, c.w, c.h, k % c.frames, c.cx, bodyX, floorY, true, true);
}
}  // namespace

void celRoll() {                            // a different clip than last time
  do dogSel = random(N_DOG); while (N_DOG > 1 && dogSel == lastDog);
  do catSel = random(N_CAT); while (N_CAT > 1 && catSel == lastCat);
  do pairSel = random(N_PAIR); while (N_PAIR > 1 && pairSel == lastPair);
  pairOn = random(100) < PAIR_PCT;
  if (pairOn) lastPair = pairSel;
  lastDog = dogSel; lastCat = catSel;
}
bool celPair() { return pairOn; }
void celPairDraw(int k, int catX, int dogX, int floorY) { draw(PAIR[pairSel], k, (catX + dogX) / 2, floorY); }
int celDogFrames() { return DOG[dogSel].frames; }
int celCatFrames() { return CAT[catSel].frames; }
int celDogH() { return DOG[dogSel].h; }
int celCatH() { return CAT[catSel].h; }
void celDogDraw(int k, int bodyX, int floorY) { draw(DOG[dogSel], k, bodyX, floorY); }
void celCatDraw(int k, int bodyX, int floorY) { drawSide(CAT[catSel], k, bodyX, floorY); }

void celScene(int k, int floorY, bool bone) {
  constexpr int CAT_X = 34, DOG_X = 94, BONE_CX = 24;   // BONE_CX = body centre in DOGBONE
  if (pairOn) celPairDraw(k, CAT_X, DOG_X, floorY);
  else {
    celCatDraw(k, CAT_X, floorY);
    if (bone) gfxSprite(DOGBONE_bits, DOGBONE_W, DOGBONE_H, k < 5 ? k : 5 + (k - 5) % 12, DOG_X - BONE_CX, floorY - DOGBONE_H + 1, false, true);   // picks it up (0-4), then gnaws (5-16)
    else celDogDraw(k, DOG_X, floorY);
  }
  u8g2.drawHLine(0, floorY + 1, 128);
}
