#include "room/pet_free.h"
#include "room/gfx.h"
#include "core/pet_state.h"
#include "core/sound.h"
#include "core/accel.h"
#include "core/pins.h"
#include "core/tuning.h"
#include "core/energy.h"
#include <math.h>
#include "sprites/dog/dog_walk.h"
#include "sprites/dog/dog_idle.h"
#include "sprites/dog/dog_down.h"       // upright -> on all fours (ends exactly in the pose of the four-legged dog v3)
#include "sprites/dog/dog_quad.h"
#include "sprites/dog/dog_gallop.h"
#include "sprites/dog/dog_turn.h"
#include "sprites/dog/dog_qsniff.h"
#include "sprites/dog/dog_scratch.h"
#include "sprites/dog/dog_lie.h"
#include "sprites/dog/dog_sit.h"
#include "sprites/dog/dog_lsleep.h"
#include "sprites/dog/dog_lsick.h"
#include "sprites/dog/dog_qeat.h"
#include "sprites/dog/dog_bone.h"
#include "sprites/dog/dog_shy.h"
#include "sprites/dog/dog_paw.h"
#include "sprites/dog/dog_fetch.h"
#include "sprites/dog/dog_sadsit.h"
#include "sprites/dog/dog_sadidle.h"
#include "sprites/dog/dog_yawn.h"
#include "sprites/dog/dog_stretch_v3.h"
#include "sprites/dog/dog_roll_v3.h"
#include "sprites/dog/dog_tailchase_v3.h"
#include "sprites/dog/dog_tailchase_v4.h"
#include "sprites/dog/dog_wave_b.h"       // wave, review 2026-11-17 (B, C, D approved; see assets/README.md)
#include "sprites/dog/dog_wave_c.h"
#include "sprites/dog/dog_wave_d.h"
#include "sprites/dog/dog_qscratch_v4.h"
#include "sprites/dog/dog_grimace_s4.h"
#include "sprites/dog/dog_bark_s2.h"
#include "sprites/dog/dog_wbundle.h"
#include "sprites/dog/dog_lookback.h"     // idle animations 2026-11-13 (approved in the review, see assets/README.md)
#include "sprites/dog/dog_wave5.h"
#include "sprites/dog/dog_dance_jig.h"
#include "sprites/dog/dog_dance_twist.h"
#include "sprites/dog/dog_sitfloor.h"
#include "sprites/dog/dog_read3.h"
#include "sprites/dog/dog_sneeze.h"       // idle animations 2nd batch 2026-11-14 (review, see assets/README.md)
#include "sprites/dog/dog_fly.h"
#include "sprites/dog/dog_look.h"           // fly: head from steeply down to steeply up (tools/sprites/walk_look.py, review 2026-11-17)
#include "sprites/dog/dog_walklook.h"       // walk with the head following the fly (10 poses x 7 steps)
#include "sprites/dog/dog_flysnap4a.h"
#include "sprites/dog/dog_flyeat3.h"
#include "sprites/dog/dog_sniffair.h"
#include "sprites/dog/dog_warmpaws.h"
#include "sprites/dog/dog_pillow.h"
#include "sprites/dog/dog_rollball.h"
#include "sprites/dog/dog_doze.h"
#include "sprites/dog/dog_draw.h"
#include "sprites/dog/dog_handstand.h"    // 2nd attempts from the 2026-11-14 review
#include "sprites/dog/dog_joyjump2.h"
#include "sprites/dog/dog_juggle.h"
#include "sprites/dog/dog_stick2.h"
#include "sprites/dog/dog_tiptoe2.h"
#include "sprites/dog/dog_whistle2.h"
#include "room/home.h"

const Anim ANIMS[] = {
  { DOGWALK_bits,   DOGWALK_W,   DOGWALK_H,   DOGWALK_FRAMES,   115, 0, 0,  false, 12 },
  { DOGIDLE_bits,   DOGIDLE_W,   DOGIDLE_H,   DOGIDLE_FRAMES,   140, 2, 0,  false, 14 },
  { DOGDOWN_bits,   DOGDOWN_W,   DOGDOWN_H,   DOGDOWN_FRAMES,     90, 1, 0,  false, 28 },
  { DOGDOWN_bits,   DOGDOWN_W,   DOGDOWN_H,   1,                    130, 6, DOGDOWN_FRAMES - 1, false, 28 },
  { DOGDOWN_bits,   DOGDOWN_W,   DOGDOWN_H,   DOGDOWN_FRAMES,     90, 1, 0,  true,  28 },
  { DOGQUAD_bits,   DOGQUAD_W,   DOGQUAD_H,   DOGQUAD_FRAMES,   110, 0, 0,  false, 27 },
  { DOGGALLOP_bits, DOGGALLOP_W, DOGGALLOP_H, DOGGALLOP_FRAMES,  90, 0, 0,  false, 29 },
  { DOGTURN_bits,   DOGTURN_W,   DOGTURN_H,   DOGTURN_FRAMES,    80, 1, 0,  false, 15 },
  { DOGQSNIFF_bits, DOGQSNIFF_W, DOGQSNIFF_H, 4,                    100, 1, 0,  false, 28 },
  { DOGQSNIFF_bits, DOGQSNIFF_W, DOGQSNIFF_H, 5,                    110, 4, 4,  false, 28 },
  { DOGQSNIFF_bits, DOGQSNIFF_W, DOGQSNIFF_H, 4,                    100, 1, 9,  false, 28 },
  { DOGSCRATCH_bits, DOGSCRATCH_W, DOGSCRATCH_H, DOGSCRATCH_FRAMES, 100, 2, 0,  false, 13 },
  { DOGLIE_bits,    DOGLIE_W,    DOGLIE_H,    DOGLIE_FRAMES,     90, 1, 0,  false, 31 },   // LIE
  { DOGLIE_bits,    DOGLIE_W,    DOGLIE_H,    DOGLIE_FRAMES,     90, 1, 0,  true,  31 },   // LIEUP
  { DOGSIT_bits,    DOGSIT_W,    DOGSIT_H,    6,                   100, 1, 0,  false, 27 },   // SITDOWN (frames 0..5)
  { DOGSIT_bits,    DOGSIT_W,    DOGSIT_H,    11,                  100, 2, 6,  false, 27 },   // SITHOLD (6..16, wags its tail)
  { DOGSIT_bits,    DOGSIT_W,    DOGSIT_H,    6,                   100, 1, 0,  true,  27 },   // SITUP
  { DOGLSLEEP_bits, DOGLSLEEP_W, DOGLSLEEP_H, DOGLSLEEP_FRAMES, 220, 1, 0,  false, 27 },   // LSLEEP
  { DOGLSICK_bits,  DOGLSICK_W,  DOGLSICK_H,  DOGLSICK_FRAMES,  100, 1, 0,  false, 27 },   // LSICK
  { DOGQEAT_bits,   DOGQEAT_W,   DOGQEAT_H,   4,                   100, 1, 0,  false, 35 },   // QEATDOWN (head down)
  { DOGQEAT_bits,   DOGQEAT_W,   DOGQEAT_H,   5,                   110, 4, 4,  false, 35 },   // QEATLOOP (eating)
  { DOGQEAT_bits,   DOGQEAT_W,   DOGQEAT_H,   8,                   100, 1, 9,  false, 35 },   // QEATUP (head up)
  { DOGBONE_bits,   DOGBONE_W,   DOGBONE_H,   5,                   110, 1, 0,  false, 24 },   // BONEIN (takes the bone)
  { DOGBONE_bits,   DOGBONE_W,   DOGBONE_H,   12,                  110, 2, 5,  false, 24 },   // BONELOOP (gnaws)
  { DOGBONE_bits,   DOGBONE_W,   DOGBONE_H,   5,                   110, 1, 0,  true,  24 },   // BONEOUT
  { DOGSHY_bits,    DOGSHY_W,    DOGSHY_H,    DOGSHY_FRAMES,    110, 1, 0,  false, 13 },   // SHY
  { DOGPAW_bits,    DOGPAW_W,    DOGPAW_H,    DOGPAW_FRAMES,    100, 1, 0,  false, 29 },   // PAW (offers a paw, starts and ends in the sitting pose)
  { DOGSADSIT_bits,  DOGSADSIT_W,  DOGSADSIT_H,  DOGSADSIT_FRAMES,  120, 1, 0,  false, 26 },   // SADSIT (sits, lowers its head and raises it)
  { DOGSADSIT_bits,  DOGSADSIT_W,  DOGSADSIT_H,  6,                     120, 2, 4,  false, 26 },   // SADHOLD (sits sadly: frames 4..9, loop)
  { DOGSADIDLE_bits, DOGSADIDLE_W, DOGSADIDLE_H, DOGSADIDLE_FRAMES,  120, 1, 0,  false, 14 },   // SADIDLE (stands sadly)
  { DOGYAWN_bits,    DOGYAWN_W,    DOGYAWN_H,    DOGYAWN_FRAMES,     100, 1, 0,  false, 15 },   // YAWN
  { DOGSTRETCH3_bits, DOGSTRETCH3_W, DOGSTRETCH3_H, DOGSTRETCH3_FRAMES, 100, 1, 0, false, 26 },   // STRETCH (on all fours)
  { DOGROLL3_bits,   DOGROLL3_W,   DOGROLL3_H,   DOGROLL3_FRAMES,    100, 1, 0,  false, 31 },   // ROLL (rolling on its back)
  { DOGTAILCHASE3_bits, DOGTAILCHASE3_W, DOGTAILCHASE3_H, 3, 100, 1, 0, false, 28 },   // TAILCHASE3 (intro 0..2: standing -> starts to spin; then TC3LOOP)
  { DOGTAILCHASE4_bits, DOGTAILCHASE4_W, DOGTAILCHASE4_H, 3, 100, 1, 0, false, 25 },   // TAILCHASE4 (intro 0..2; then TC4LOOP)
  { DOGQSCRATCH4_bits, DOGQSCRATCH4_W, DOGQSCRATCH4_H, DOGQSCRATCH4_FRAMES, 100, 1, 0, false, 22 },   // QSCRATCH (scratching while sitting)
  { DOGGRIMACES4_bits, DOGGRIMACES4_W, DOGGRIMACES4_H, DOGGRIMACES4_FRAMES, 100, 1, 0, false, 15 },   // GRIMACE ("yuck")
  { DOGBARKS2_bits,  DOGBARKS2_W,  DOGBARKS2_H,  11,                    100, 1, 0,  false, 18 },   // BARK (frames 0..10, 11 ends with an open mouth)
  { DOGFETCH_bits,   DOGFETCH_W,   DOGFETCH_H,   DOGFETCH_FRAMES,    100, 1, 0,  false, 26 },   // FETCH (fetch: bends down to the ball, takes it in its mouth)
  { DOGWBUNDLE_bits, DOGWBUNDLE_W, DOGWBUNDLE_H, DOGWBUNDLE_FRAMES,  100, 0, 0,  false, 26 },   // WBUNDLE (walk with a bundle on a stick)
  { DOGLOOKBACK_bits, DOGLOOKBACK_W, DOGLOOKBACK_H, DOGLOOKBACK_FRAMES, 110, 1, 0, false, 14 },   // LOOKBACK (looks back at the viewer)
  { DOGWAVE5_bits,   DOGWAVE5_W,   DOGWAVE5_H,   DOGWAVE5_FRAMES,    110, 1, 0,  false, 19 },   // WAVE (waves with the farther paw above its head)
  { DOGDANCEJIG_bits, DOGDANCEJIG_W, DOGDANCEJIG_H, 16, 100, 1, 0, false, 20 },   // DANCEJIG (hopping dance: 0..15; 16 = almost frame 0, so the standing pose would appear twice on repeat)
  { DOGDANCETWIST_bits, DOGDANCETWIST_W, DOGDANCETWIST_H, 6, 100, 1, 0, false, 20 },   // DANCETWIST (twist, intro 0..5: from standing into the dance; then TWISTLOOP)
  { DOGSITFLOOR_bits, DOGSITFLOOR_W, DOGSITFLOOR_H, DOGSITFLOOR_FRAMES, 110, 1, 0, false, 20 },   // FSITDOWN (sits on the floor, legs forward)
  { DOGSITFLOOR_bits, DOGSITFLOOR_W, DOGSITFLOOR_H, 4,                    140, 2, 9,  false, 20 },   // FSITHOLD (sits and sways slightly: frames 9..12; 6..8 are still the sitting down with the hand in front = a jerk)
  { DOGREAD3_bits,   DOGREAD3_W,   DOGREAD3_H,   7,                     130, 1, 0,  false, 22 },   // FBOOK (takes a book and opens it: 0..6; starts with the last frame of FSITDOWN; 7 already raises the hand to the page)
  { DOGREAD3_bits,   DOGREAD3_W,   DOGREAD3_H,   6,                     100, 1, 0,  true,  22 },   // FBOOKEND (5..0 = FBOOK reversed: puts the book away; continues from the end of BOOKREAD = 6)
  { DOGSITFLOOR_bits, DOGSITFLOOR_W, DOGSITFLOOR_H, DOGSITFLOOR_FRAMES, 100, 1, 0, true,  20 },   // FSITUP (FSITDOWN reversed: gets up)
  { DOGLIE_bits,    DOGLIE_W,    DOGLIE_H,    1,                   200, 5, DOGLIE_FRAMES - 1, false, 31 },   // LIEHOLD (lies: last frame of LIE)
  { DOGREAD3_bits,   DOGREAD3_W,   DOGREAD3_H,   3,                     170, 6, 4,  false, 22 },   // BOOKREAD (reads: frames 4..6, loop; 7 = hand rising to the page = a jerk when jumping back to 4)
  { DOGREAD3_bits,   DOGREAD3_W,   DOGREAD3_H,   6,                     130, 1, 7,  false, 22 },   // BOOKPAGE (turns the page: 7..12, continues from 6)
  { DOGREAD3_bits,   DOGREAD3_W,   DOGREAD3_H,   7,                     130, 1, 6,  true,  22 },   // BOOKPAGEB (page back: 12..6, then BOOKREAD from 4)
  { DOGSNEEZE_bits,  DOGSNEEZE_W,  DOGSNEEZE_H,  DOGSNEEZE_FRAMES,   110, 1, 0,  false, 22 },   // SNEEZE
  { DOGFLY_bits,     DOGFLY_W,     DOGFLY_H,     DOGFLY_FRAMES,      110, 1, 0,  false, 23 },   // FLY (follows the fly, snaps at it, the fly flies away: FLY_PATH)
  { DOGSNIFFAIR_bits, DOGSNIFFAIR_W, DOGSNIFFAIR_H, DOGSNIFFAIR_FRAMES, 120, 1, 0, false, 24 },   // SNIFFAIR (sniffs quietly at the stove)
  { DOGWARMPAWS_bits, DOGWARMPAWS_W, DOGWARMPAWS_H, DOGWARMPAWS_FRAMES, 130, 1, 0, false, 23 },   // WARMPAWS (warms its paws at the stove)
  { DOGPILLOW_bits,  DOGPILLOW_W,  DOGPILLOW_H,  DOGPILLOW_FRAMES,   110, 1, 0,  false, 48 },   // PILLOW (takes the pillow from the bed, fluffs it, hugs it)
  { DOGPILLOW_bits,  DOGPILLOW_W,  DOGPILLOW_H,  DOGPILLOW_FRAMES,   90,  1, 0,  true,  48 },   // PILLOWB (reversed: pillow back on the bed)
  { DOGROLLBALL_bits, DOGROLLBALL_W, DOGROLLBALL_H, DOGROLLBALL_FRAMES, 110, 1, 0, false, 43 },   // ROLLBALL (sends the ball; from frame 7 the code draws it)
  { DOGDOZE_bits,    DOGDOZE_W,    DOGDOZE_H,    DOGDOZE_FRAMES,     150, 1, 0,  false, 20 },   // FDOZE (dozes sitting, startles)
  { DOGDRAW_bits,    DOGDRAW_W,    DOGDRAW_H,    10,                    120, 1, 0,  false, 22 },   // FDRAW (takes paper and pencil: 0..9)
  { DOGDRAW_bits,    DOGDRAW_W,    DOGDRAW_H,    6,                     150, 6, 10, false, 22 },   // FDRAWLOOP (draws: 10..15, loop)
  { DOGDRAW_bits,    DOGDRAW_W,    DOGDRAW_H,    16,                    80,  1, 0,  true,  22 },   // FDRAWEND (15..0: finishes drawing and tidies up)
  { DOGHANDSTAND_bits, DOGHANDSTAND_W, DOGHANDSTAND_H, DOGHANDSTAND_FRAMES, 120, 1, 0, false, 26 },   // HANDSTAND
  { DOGJOYJUMP2_bits, DOGJOYJUMP2_W, DOGJOYJUMP2_H, DOGJOYJUMP2_FRAMES, 100, 1, 0, false, 24 },   // JOYJUMP (jump for joy)
  { DOGJUGGLE_bits,  DOGJUGGLE_W,  DOGJUGGLE_H,  DOGJUGGLE_FRAMES,   110, 1, 0,  false, 28 },   // JUGGLE (juggles with a big ball)
  { DOGSTICK2_bits,  DOGSTICK2_W,  DOGSTICK2_H,  DOGSTICK2_FRAMES,   110, 1, 0,  false, 37 },   // STICK (marches with a stick, whistles: notes)
  { DOGTIPTOE2_bits, DOGTIPTOE2_W, DOGTIPTOE2_H, DOGTIPTOE2_FRAMES,  130, 1, 0,  false, 21 },   // TIPTOE (under the window: on tiptoe, paw over the eyes)
  { DOGWHISTLE2_bits, DOGWHISTLE2_W, DOGWHISTLE2_H, DOGWHISTLE2_FRAMES, 120, 2, 0, false, 18 },   // WHISTLE (whistles, notes)
  { DOGLOOK_bits,      DOGLOOK_W,      DOGLOOK_H,      DOGLOOK_FRAMES,      100, 1, 0, false, 18 },   // FLYLOOK (standing, frame = head pose 0 steeply down .. 4 level .. 9 steeply up)
  { DOGFLYSNAP4A_bits, DOGFLYSNAP4A_W, DOGFLYSNAP4A_H, DOGFLYSNAP4A_FRAMES, 100, 1, 0, false, 15 },   // FLYSNAP (snap: from head pose LOOK_SNAP to the first frame of FLYEAT)
  { DOGFLYEAT3_bits,   DOGFLYEAT3_W,   DOGFLYEAT3_H,   DOGFLYEAT3_FRAMES,   110, 1, 0, false, 23 },   // FLYEAT (chews and licks = end of the FLY clip)
  // tail chase: the clip has an intro 0..2 and a spinning cycle from 3 (frame 13 in v3 / 12 in v4 repeats 3), it does not return to standing by itself
  { DOGTAILCHASE3_bits, DOGTAILCHASE3_W, DOGTAILCHASE3_H, 10, 100, 2, 3, false, 28 },   // TC3LOOP (spins: 3..12, loop)
  { DOGTAILCHASE3_bits, DOGTAILCHASE3_W, DOGTAILCHASE3_H, 4,  100, 1, 0, true,  28 },   // TC3OUT (3..0: intro reversed = back to standing)
  { DOGTAILCHASE4_bits, DOGTAILCHASE4_W, DOGTAILCHASE4_H, 9,  100, 2, 3, false, 25 },   // TC4LOOP (3..11, loop)
  { DOGTAILCHASE4_bits, DOGTAILCHASE4_W, DOGTAILCHASE4_H, 4,  100, 1, 0, true,  25 },   // TC4OUT (3..0)
  { DOGWAVEB_bits,  DOGWAVEB_W,  DOGWAVEB_H,  DOGWAVEB_FRAMES,  110, 1, 0, false, 20 },   // WAVEB (nearer paw high above the head; ends standing)
  { DOGWAVEC_bits,  DOGWAVEC_W,  DOGWAVEC_H,  DOGWAVEC_FRAMES,  110, 1, 0, false, 15 },   // WAVEC (both paws up, hops)
  { DOGWAVED_bits,  DOGWAVED_W,  DOGWAVED_H,  DOGWAVED_FRAMES,  110, 1, 0, false, 21 },   // WAVED (turns to the viewer; the end is not exactly standing => only once)
  // twist: the clip ends in a dance pose far from standing (16 -> 0 = jump), hence intro / loop / return; frame 14 ~ 6, 13 -> 5 connects
  { DOGDANCETWIST_bits, DOGDANCETWIST_W, DOGDANCETWIST_H, 8, 100, 2, 6, false, 20 },   // TWISTLOOP (6..13, loop)
  { DOGDANCETWIST_bits, DOGDANCETWIST_W, DOGDANCETWIST_H, 6, 100, 1, 0, true,  20 },   // TWISTOUT (5..0 = intro reversed, back to standing)
  { DOGWALKLOOK_bits, DOGWALKLOOK_W, DOGWALKLOOK_H, DOGWALKLOOK_FRAMES, 100, 1, 0, false, 16 },   // HUNTWALK (fly: walking, frame = head pose * 7 + step)
};


namespace {

constexpr int SCREEN_W     = 128;
constexpr int DOG_SPEED    = 3;             // px per walk frame (estimate)
constexpr int QUAD_SPEED   = 4;             // px per walk frame on all fours (estimate)
constexpr int RUN_SPEED    = 6;             // px per gallop frame in a session (shorter segment)
constexpr int EDGE_MARGIN  = 26;            // keep the body centre at least this far from the edge at stops
constexpr int WALL_MIN_PX  = 14;            // the dog turns at the wall
constexpr int WALL_MAX_PX  = 114;
constexpr int ROOM_QWALK   = 76;            // room needed for a piece of walking on all fours
constexpr int ROOM_RUN     = 86;            // room needed for one gallop

int  stage = 1;
int  px   = 64;                             // x of the body centre on the display
int  dir  = 1;                              // +1 right, -1 left
Mode mode = WALK;
int  frame = 0;
int  loopsLeft = 0;
int  walkLeft = 30;                         // walk frames until the next stop
bool session = false;                       // we are in a "session" on all fours (after DROP, until RISE)
int  steps = 0;                             // how many activities remain in the session
int  moveLeft = 0;                          // movement frames of the current activity in the session
bool firstAct = false;                      // the first activity of a session = always walking on all fours (when there is room)
int  readLeft = 0;                          // how many reading segments remain (BOOKREAD / page turn)
bool lieReq = false;
// Ball (ROLLBALL): from frame 7 it is rolled left by code; at the cat on the chair it hops into her paws, otherwise it rolls out under the door
bool ballOn = false;
int  ballX = 0, ballY = 0, ballV = 0, ballHop = 0;
constexpr int BALL_R = 3;                   // (2 was barely visible on the display)
int ballCatchX() { return homeCatX() + (homeCatRight() ? 26 : -26); }   // the cat catches the ball in front of her (CATSITSWAT frame 3)

// Joint moments with the cat (see pet_free.h): every SOCIAL_MIN_S..MAX_S s at a stop the dog walks to the cat (goX) and waves / sits down next to her /
// starts a ball game (ROLLBALL -> the cat catches it -> the ball rolls back -> FETCH -> RISE -> again)
enum Social : uint8_t { SO_NONE, SO_WAVE, SO_SIT, SO_BALL };
constexpr uint32_t SOCIAL_MIN_S = 30, SOCIAL_MAX_S = 60;
constexpr int VISIT_DX = 36, FETCH_BALL_DX = 20;   // visit: this far from the cat; FETCH: the ball is this far in front of the body centre
Social social = SO_NONE, goAct = SO_NONE;
int  goX = -1;                              // where the dog walks to the cat (-1 = nowhere)
bool actAfterTurn = false;                  // arrived, turns to her: then the joint activity starts
bool mirror = false;                        // the current activity mimics the cat (the cat does not react to it)
bool forceRead = false;                     // mimics the reading cat: sits down and reads
Mode forceAct = WALK;                       // mimics the stretch: first activity on all fours (WALK = nothing)
int  ballRounds = 0, waitTicks = 0;         // ball game: how many more times it sends the ball; how long it waits for the ball
bool ballBack = false, ballAtCat = false;   // the ball rolls back from the cat / the cat is holding it right now
int  ballStop = 0;
uint32_t nextSocialMs = 0;
int forceSocial = 0;                        // debug (serial H<n>): 1 wave, 2 sit down, 3 ball
// Fly (FLY): position in raw coordinates of the DOGFLY sprite per frame (erased from the sprite so the dog does not eat it);
// after the snap (frame 9) it flies up and left
const int8_t FLY_PATH[][2] = { {0, 2}, {3, 4}, {3, 8}, {3, 12}, {4, 14}, {6, 18}, {9, 19}, {11, 15}, {10, 7}, {15, 3},
                               {15, 5}, {11, 0}, {7, -4}, {3, -8}, {-1, -12}, {-5, -16}, {-9, -20} };
                        // the display will soon turn off: stretch and lie down (freeLieDown)
constexpr int LIE_MARGIN = 36;              // the lying dog (67 px) fits entirely: lie down only this far from the edge

// --- Fly interlude (see pet_free.h) ---
constexpr uint32_t HUNT_TICK_MS = 50, HUNT_MS = 30000, HUNT_BUZZ_MS = 4000;
constexpr float HUNT_K = 520.0f, HUNT_DAMP = 2.0f, HUNT_VMAX = 110.0f;   // px/s^2 per 1 g of tilt, damping 1/s, speed cap px/s
// Snap (FLYSNAP): the mouth is HUNT_MOUTH_DX px in front of the body centre at height HUNT_SNAP_Y; a fly within HUNT_REACH px of it at frame
// HUNT_SNAP_AT (the mouth is closing) = caught -> FLYEAT. A fly above the head cannot be caught (no jump yet), the dog only follows it.
constexpr int HUNT_MOUTH_DX = 12, HUNT_SNAP_Y = FLOOR_Y - 57;
constexpr int HUNT_SNAP_AT = 4;
constexpr int HUNT_REACH = 12;
constexpr int HUNT_HEAD_Y = FLOOR_Y - 52;                                  // eye height (where the look angle is measured from)
constexpr int LOOK_LEVEL = 4, LOOK_MAX = DOGLOOK_FRAMES - 1, LOOK_SNAP = 6;   // head poses; FLYSNAP starts with pose 6 (= the former FLYLOOK 2)
constexpr int WALK_STEPS = DOGWALK_FRAMES;                                // walk steps in DOGWALKLOOK
int huntLook = LOOK_LEVEL, huntWalkStep = 0;                                // current head pose and walk step in the interlude
bool huntOn = false, huntCaught = false, huntGone = false;
bool huntArrive = false;                    // the fly is just arriving from behind the edge (flies by itself to the dog, the tilt is not used yet)
constexpr float HUNT_ARRIVE_V = 55.0f;      // arrival speed px/s
constexpr uint32_t HUNT_ARRIVE_MS = 3500;   // the arrival lasts at most this long
float hx, hy, hvx, hvy, hzX, hzY, hax, hay;  // hax/hay = where it arrives
int hzN, huntTick, huntCool;
uint32_t huntStart, huntLast, huntBuzz;

inline int cxEff(const Anim& a) { return (dir > 0) ? a.w - 1 - a.cx : a.cx; }   // the sprite is mirrored when facing right
inline int leftEdge(const Anim& a) { return px - cxEff(a); }

void enterMode(Mode m) {
  switch (m) {                              // dog sounds (walking and running are silent)
    case IDLE:      soundPlay(SND_BARK);    break;
    case BARK:      soundPlay(SND_BARK);    break;
    case TURN:      soundPlay(SND_TURN);    break;
    case SCRATCH:   soundPlay(SND_SCRATCH); break;
    case DROP:      soundPlay(SND_DOWN);    break;
    case RISE:      soundPlay(SND_UP);      break;
    case QSNIFFING: soundPlay(SND_SNIFF);   break;
    default: break;
  }
  mode = m;
  frame = 0;
  loopsLeft = ANIMS[m].loops;
  if (m == QSNIFFING) loopsLeft = random(3, 6);   // how long to sniff
  if (m == HOLD)      loopsLeft = random(4, 9);   // how long to stand on all fours
  // idle activities last longer (otherwise the dog just walks around and looks nervous)
  if (m == DANCEJIG)  loopsLeft = random(2, 5);
  if (m == TWISTLOOP) loopsLeft = random(3, 7);   // loop of 8 frames (originally 2-4x the whole 17-frame clip)
  bool wave = m == WAVE || m == WAVEB || m == WAVEC || m == WAVED;
  if (wave && m != WAVED) loopsLeft = random(1, 3);
  if (m == FSITHOLD)  loopsLeft = random(5, 12);   // loop of 4 frames (~0.56 s)
  if (m == BOOKREAD)     loopsLeft = random(5, 11);
  if (m == FBOOK)     readLeft = random(2, 6);
  if (m == FDRAWLOOP) loopsLeft = random(4, 9);
  if (m == TC3LOOP || m == TC4LOOP) loopsLeft = random(2, 4);   // how many turns after the tail
  if (m == SNEEZE)    soundPlay(SND_BARK, 5);
  if (!mirror && homeCatOnChair()) {                                         // the cat joins the dog
    if (wave && homeCatFacing(px, dir)) homeCatWave();                       // waves back
    else if ((m == DANCEJIG || m == DANCETWIST) && random(100) < 70) homeCatDance(m == DANCETWIST);   // they dance together
    else if (m == FBOOK && random(2)) homeCatReact(0);                       // reads too
    else if (m == STRETCH && !lieReq && random(100) < 40) homeCatReact(3);  // stretches too
    else if ((m == SCRATCH || m == QSCRATCH) && random(100) < 40) homeCatReact(4);   // washes
  }
}

bool isNeedy() { return pet.hunger < PTS_PER_HEART || pet.joy < PTS_PER_HEART || pet.poops > 0; }   // calls: icon in the bubble

void socialEnd() {
  social = goAct = SO_NONE;
  goX = -1;
  actAfterTurn = false;
  ballRounds = 0;
  nextSocialMs = millis() + random(SOCIAL_MIN_S, SOCIAL_MAX_S + 1) * 1000UL;
}

void socialCancel() {                       // interruption (scene, lying down, debugging): the joint moment and mimicking end
  if (social != SO_NONE || goX >= 0) socialEnd();
  if (ballBack || ballAtCat) { ballOn = false; ballBack = ballAtCat = false; }
  mirror = forceRead = false;
  forceAct = WALK;
}

void waitIdle() { mode = IDLE; frame = 0; loopsLeft = 1; }   // stands and waits for the ball (no barking from enterMode)

void socialAct() {                          // arrived at the cat and looks the right way
  switch (social) {
    case SO_WAVE: { static const Mode W[] = {WAVE, WAVEB, WAVEC, WAVED}; enterMode(W[random(4)]); break; }   // she waves back
    case SO_SIT:  enterMode(FSITDOWN); break;                                // sits down next to her (heart once seated)
    case SO_BALL: ballRounds = random(2, 4); waitTicks = 0; enterMode(ROLLBALL); break;
    default:      enterMode(IDLE); break;
  }
}

void arriveSocial() {
  goX = -1;
  social = goAct;
  int want = social == SO_BALL ? -1 : (homeCatX() > px ? 1 : -1);   // the ball rolls left, the cat is always left of the dog
  if (want != dir) { actAfterTurn = true; enterMode(TURN); }
  else socialAct();
}

bool trySocial() {                          // time for a joint moment: head for the cat
  if (lieReq || huntOn || isNeedy() || !homeCatOnChair() || (int32_t)(millis() - nextSocialMs) < 0) return false;
  int r = random(100);
  if (forceSocial) { r = forceSocial == 3 ? 0 : forceSocial == 1 ? 50 : 90; forceSocial = 0; }
  if (!energyTired() && r < 40) { goAct = SO_BALL; goX = max(ballCatchX() + 48, 96); }
  else if (r < 75) { goAct = SO_WAVE; goX = homeCatX() + (homeCatRight() ? VISIT_DX : -VISIT_DX); }   // waves in front of her (she must see him)
  else { goAct = SO_SIT; goX = homeCatX() + VISIT_DX; }      // sits down next to her on the free side (left of the chair are the stove and the door)
  social = SO_NONE;
  if (abs(goX - px) <= DOG_SPEED) { px = goX; arriveSocial(); return true; }
  if ((goX > px ? 1 : -1) != dir) enterMode(TURN); else enterMode(WALK);
  return true;
}

void startBehaviour();

void endBehaviour() {
  session = false;
  mirror = forceRead = false;
  if (social == SO_WAVE || social == SO_SIT) socialEnd();
  if (!lieReq && px >= EDGE_MARGIN && px <= SCREEN_W - EDGE_MARGIN && random(100) < 45) { startBehaviour(); return; }   // another activity without a walk
  enterMode(WALK);
  walkLeft = random(6, 16);
}

int roomAhead() {                           // how many pixels lie ahead of the dog (in the direction of movement) up to the edge
  return (dir > 0) ? (SCREEN_W - EDGE_MARGIN / 2 - px) : (px - EDGE_MARGIN / 2);
}

// Choice of the next activity on all fours; when they run out it gets up
void pickActivity() {
  if (lieReq) { enterMode(STRETCH); return; }               // before the display turns off: stretch -> lie down
  if (forceAct != WALK) { Mode m = forceAct; forceAct = WALK; enterMode(m); return; }   // mimics the cat (stretch)
  if (steps <= 0) { enterMode(RISE); return; }
  steps--;
  int room = roomAhead();
  bool tired = energyTired();                                // a tired dog does not gallop or chase its tail
  bool canWalk = room >= ROOM_QWALK, canRun = room >= ROOM_RUN && !tired;
  int r = random(100);
  if (firstAct && canWalk)    { enterMode(QUAD);   moveLeft = random(10, 17); }   // down -> walk -> ...
  else if (canRun && r < 25)  { enterMode(GALLOP); moveLeft = ANIMS[GALLOP].frames; }
  else if (canWalk && r < 65) { enterMode(QUAD);   moveLeft = random(10, 17); }
  else {
    int q = random(100);                                                  // rarer activities on all fours (in place)
    if (q < 12)       enterMode(STRETCH);                                 // stretch with a yawn
    else if (q < 22)  enterMode(ROLL);                                    // rolling on its back
    else if (q < 32)  enterMode(tired ? STRETCH : random(2) ? TAILCHASE3 : TAILCHASE4);     // tail chase (a tired dog only stretches)
    else if (q < 42)  enterMode(SITDOWN);                                 // sits down and scratches behind its ear
    else              enterMode(QDOWN);                                   // sniffing: down -> sniff -> up
  }
  firstAct = false;
}

// Chaining of segments: what plays after the current one finishes
void nextAfter(Mode m) {
  switch (m) {
    case DROP:      if (lieReq) pickActivity(); else if (social == SO_BALL) enterMode(FETCH); else enterMode(HOLD); break;   // down -> stand on all fours for a while (game: pick up the ball)
    case HOLD:      pickActivity();  break;                // then the session continues (or straight to RISE)
    case RISE:      if (social == SO_BALL) enterMode(ROLLBALL); else endBehaviour(); break;   // got up -> back to upright walking (game: send the ball again)
    case FETCH:     session = false; enterMode(RISE); break;   // ball game: the ball is in its mouth, it gets up
    case ROLLBALL:                                         // ball game: waits until the cat catches it and sends it back
      if (social == SO_BALL) { waitTicks = 0; waitIdle(); } else endBehaviour();
      break;
    case IDLE:
      if (social != SO_BALL) { endBehaviour(); break; }
      if (!ballOn && !ballBack && !ballAtCat) { socialEnd(); endBehaviour(); break; }   // ball caught for the last time / lost
      if (++waitTicks > 10) { socialCancel(); endBehaviour(); break; }                  // safety net (~10 s, IDLE ~1.1 s)
      waitIdle();
      break;
    case TURN:                                             // turn -> walks away in the opposite direction (or walks to / is at the cat)
      dir = -dir;
      if (goX >= 0) enterMode(WALK);
      else if (actAfterTurn) { actAfterTurn = false; socialAct(); }
      else endBehaviour();
      break;
    case QDOWN:     enterMode(QSNIFFING); break;
    case QSNIFFING: enterMode(QUP);       break;
    case QUP:       pickActivity(); break;
    case STRETCH:   if (lieReq) enterMode(LIE); else pickActivity(); break;
    case LIE:       enterMode(lieReq ? LIEHOLD : LIEUP); break;   // lies down and lies (the display turns off)
    case LIEHOLD:   enterMode(lieReq ? LIEHOLD : LIEUP); break;   // waking: lies a moment longer, then gets up
    case LIEUP:     enterMode(STRETCH); break;             // gets up on all fours, stretches, then RISE (steps = 0)
    case TAILCHASE3: enterMode(TC3LOOP); break;           // spins up -> spins -> straightens
    case TAILCHASE4: enterMode(TC4LOOP); break;
    case TC3LOOP:    enterMode(TC3OUT);  break;
    case TC4LOOP:    enterMode(TC4OUT);  break;
    case ROLL: case TC3OUT: case TC4OUT: pickActivity(); break;
    case SITDOWN:   enterMode(QSCRATCH); break;           // sits -> scratches -> gets up
    case QSCRATCH:  enterMode(SITUP);    break;
    case SITUP:     pickActivity();      break;
    case FSITDOWN:                                         // sits on the floor -> sometimes reads -> gets up
      if (social == SO_SIT) homeHeartPop((px + homeCatX()) / 2);   // sits next to the cat
      enterMode(FSITHOLD);
      break;
    case FSITHOLD: {                                       // sits on the floor: reads / draws / dozes, or gets up
      if (forceRead && !lieReq) { forceRead = false; enterMode(FBOOK); break; }   // reads with the cat
      int q = lieReq ? 100 : random(100);
      enterMode(q < 45 ? FBOOK : q < 65 ? FDRAW : q < 82 ? FDOZE : FSITUP);
      break;
    }
    case DANCETWIST: enterMode(TWISTLOOP); break;         // twist: intro -> loop -> return to standing
    case TWISTLOOP:  enterMode(TWISTOUT);  break;
    case FDRAW:     enterMode(FDRAWLOOP); break;
    case FDRAWLOOP: enterMode(FDRAWEND);  break;
    case FDRAWEND:  enterMode(FSITUP);    break;
    case FDOZE:     enterMode(FSITUP);    break;
    case PILLOW:    enterMode(PILLOWB);   break;          // pillow back on the bed (continuity)
    case FBOOK:     enterMode(BOOKREAD); break;              // reads: loop 4..7, sometimes turns the page
    case BOOKREAD:     if (lieReq || --readLeft <= 0) enterMode(FBOOKEND); else enterMode(random(100) < 40 ? BOOKPAGE : BOOKREAD); break;
    case BOOKPAGE:     enterMode(BOOKPAGEB); break;
    case BOOKPAGEB:    enterMode(BOOKREAD);  break;
    case FBOOKEND:  enterMode(FSITUP);   break;
    default:        endBehaviour(); break;                 // IDLE, SCRATCH
  }
}

void startBehaviour() {                     // the upright walk has stopped
  int r = random(100);
  // the newcomer (stage 1) is shy: looks around a lot (turns, idle), few sessions on all fours
  // idle activities (dance, reading, ...) prevail so the dog does not hop around nervously
  if (trySocial()) return;                                  // sometimes goes to the cat (visit, ball)
  int idle = stage == 1 ? 35 : 45, turn = stage == 1 ? 20 : 10, scratch = stage == 1 ? 10 : 8, shy = stage == 1 ? 15 : 3;
  bool needy = isNeedy();
  bool cozy = !needy && random(100) < 60;                   // places in the room: stove (stage 2 only, at 3 the cat is in between) / bed / cat
  if (cozy && stage == 2 && dir < 0 && px >= 62 && px <= 80) { enterMode(random(2) ? WARMPAWS : SNIFFAIR); return; }
  if (cozy && stage >= 2 && dir > 0 && px >= 56 && px <= 70) { enterMode(PILLOW); return; }
  if (cozy && homeCatOnChair() && dir < 0 && px >= ballCatchX() + 46 && px <= min(ballCatchX() + 70, WALL_MAX_PX)) { enterMode(ROLLBALL); return; }
  if (cozy && random(2) && px >= 94 && px <= 112) { enterMode(TIPTOE); return; }          // under the window: looks outside
  bool tired = energyTired();
  if (r < idle && tired && !needy) {                        // tired (energy below TIRED_PCT): often yawns, stands sadly, sits; no dances / handstand / jumps
    int q = random(100);
    if (q < 34)       enterMode(YAWN);
    else if (q < 44)  enterMode(SADIDLE);
    else if (q < 50)  enterMode(SNEEZE);
    else if (q < 58)  enterMode(LOOKBACK);
    else if (q < 63)  enterMode(SNIFFAIR);
    else if (q < 90)  enterMode(FSITDOWN);                  // sits on the floor (reads, draws, dozes)
    else              enterMode(IDLE);
  }
  else if (r < idle) {
    int q = random(100);
    if (needy && q < 40)      enterMode(BARK);                // barks when it needs something
    else if (needy && q < 70) enterMode(SADIDLE);             // or stands sadly
    else if (q < 5)           enterMode(YAWN);                // otherwise sometimes yawns
    else if (q < 9)           enterMode(SNEEZE);              // sneezes
    else if (needy)           enterMode(IDLE);                // when it needs something, it does not dance
    else if (q < 15)          enterMode(LOOKBACK);            // looks back
    else if (q < 21)          { static const Mode W[] = {WAVE, WAVEB, WAVEC, WAVED}; enterMode(W[random(4)]); }   // waves (one of 4 waves)
    else if (q < 29)          enterMode(DANCEJIG);            // dances
    else if (q < 37)          enterMode(DANCETWIST);
    else if (q < 43)          enterMode(FLY);                 // catches a fly
    else if (q < 46)          enterMode(SNIFFAIR);            // sniffs something
    else if (q < 51)          enterMode(JUGGLE);              // juggles with the ball
    else if (q < 55)          enterMode(HANDSTAND);           // handstand
    else if (q < 60)          enterMode(JOYJUMP);             // jump for joy
    else if (q < 65)          enterMode(WHISTLE);             // whistles
    else if (q < 69)          enterMode(STICK);               // marches with a stick and whistles
    else if (q < 91)          enterMode(FSITDOWN);            // sits on the floor (reads, draws, dozes)
    else                      enterMode(IDLE);
  }
  else if (r < idle + turn)          enterMode(TURN);
  else if (r < idle + turn + scratch) enterMode(SCRATCH);   // scratching the back of the head
  else if (r < idle + turn + scratch + shy) enterMode(SHY); // looks around shyly
  else if (tired && random(100) < 50) enterMode(YAWN);     // tired: half of the sessions on all fours are replaced by a yawn
  else {                                    // down on all fours, session of 1-3 activities (first = walk), then up
    session = true;
    firstAct = true;
    steps = random(1, 4);
    enterMode(DROP);
  }
}

}  // namespace

void freeInit(int st) {
  stage = st;
  lieReq = false;
  px = 64;
  dir = random(2) ? 1 : -1;
  session = false;
  socialCancel();
  ballOn = false;
  nextSocialMs = millis() + random(10, 25) * 1000UL;    // first joint moment soon after start
  enterMode(IDLE);
}

void freeSetStage(int st) { stage = st; }
int freePx() { return px; }
int freeDir() { return dir; }
void freeSetPos(int x, int d) { px = x; dir = d; }

void freeForce(int m) { if (m >= 0 && m <= HUNTWALK) { session = false; socialCancel(); enterMode((Mode)m); } }   // debug: serial A<n>

void freeResume() {
  session = false;
  lieReq = false;
  socialCancel();
  if (!ballBack && !ballAtCat) ballOn = false;
  enterMode(WALK);
  walkLeft = random(8, 20);
}

void freeLieDown() { lieReq = true; }
bool freeLying() { return mode == LIEHOLD; }

void freeWakeUp() {
  lieReq = false;
  if (mode == LIEHOLD) enterMode(LIEHOLD);  // after the display lights up it is visible for a moment that it lies; then LIEUP -> STRETCH -> RISE
}

uint32_t freeStepMs() { return huntOn ? HUNT_TICK_MS : ANIMS[mode].ms; }

bool freeHunting() { return huntOn; }

void freeHuntToMouth() { if (huntOn) { hx = px + dir * HUNT_MOUTH_DX + dir * 4; hy = HUNT_SNAP_Y; hvx = hvy = 0; } }

bool freeHuntStart() {
  if (huntOn || mode != WALK || session || lieReq || goX >= 0 || social != SO_NONE || !accelOk()) return false;
  huntOn = true; huntCaught = huntGone = false;
  huntArrive = true;                        // arrives from behind the farther edge to the dog's muzzle
  hx = px < 64 ? 134 : -6; hy = random(18, 45);
  hax = constrain(px + (hx > 64 ? 1 : -1) * 38, 16, 112); hay = HUNT_HEAD_Y - 32;   // stops above the dog, out of reach of the mouth
  hvx = hvy = hzX = hzY = 0; hzN = 0;
  huntTick = huntCool = 0;
  huntLook = LOOK_LEVEL; huntWalkStep = 0;
  huntStart = huntLast = huntBuzz = millis();
  soundPlay(SND_FLY);
  return true;
}

static void huntEnd() {
  huntOn = false;
  freeResume();
}

static void huntStep() {
  uint32_t now = millis();
  if (now - huntLast > 700) { huntEnd(); return; }          // the room did not run meanwhile (menu, scene): the fly is gone
  float dt = (now - huntLast) / 1000.0f;
  huntLast = now;
  bool snapping = mode == FLY;
  if (!huntCaught) {                                       // the fly: tilt = acceleration, plus slight jitter
    float ax, ay, tx = 0, ty = 0;
    if (accelReadG(ax, ay)) {
      tx = ACC_RIGHT[0] * ax + ACC_RIGHT[1] * ay; ty = ACC_DOWN[0] * ax + ACC_DOWN[1] * ay;
      if (hzN < 4) { hzX += tx / 4; hzY += ty / 4; hzN++; tx = ty = 0; }   // zero = how the box lies right now / how the child holds it
      else { tx -= hzX; ty -= hzY; }
    }
    if (huntArrive) {                                      // arrival: flies by itself to the target and buzzes, the tilt only calibrates zero
      float ex = hax - hx, ey = hay - hy, d = sqrtf(ex * ex + ey * ey);
      if (d < 6 || now - huntStart > HUNT_ARRIVE_MS) { huntArrive = false; huntStart = now; hvx *= 0.3f; hvy *= 0.3f; }
      else {
        float wob = sinf(now * 0.012f) * 25.0f;            // wave perpendicular to the flight direction
        hvx = ex / d * HUNT_ARRIVE_V - ey / d * wob;
        hvy = ey / d * HUNT_ARRIVE_V + ex / d * wob;
      }
      tx = ty = 0;
    }
    if (huntGone || (!huntArrive && now - huntStart > HUNT_MS)) { huntGone = true; tx = dir > 0 ? -0.5f : 0.5f; ty = -0.6f; }   // time ran out: it flies up
    if (!huntArrive) {
      hvx += (tx * HUNT_K - HUNT_DAMP * hvx) * dt + random(-30, 31) * 0.1f;
      hvy += (ty * HUNT_K - HUNT_DAMP * hvy) * dt + random(-30, 31) * 0.1f;
    }
    float v = sqrtf(hvx * hvx + hvy * hvy);
    if (v > HUNT_VMAX) { hvx *= HUNT_VMAX / v; hvy *= HUNT_VMAX / v; }
    hx += hvx * dt; hy += hvy * dt;
    if (huntArrive) {}                                     // nothing is limited beyond the edge
    else if (huntGone) { if (hy < -4 || hx < -4 || hx > 131) { huntEnd(); return; } }
    else {
      if (hx < 5) { hx = 5; hvx = fabsf(hvx) * 0.5f; } else if (hx > 122) { hx = 122; hvx = -fabsf(hvx) * 0.5f; }
      if (hy < 14) { hy = 14; hvy = fabsf(hvy) * 0.5f; } else if (hy > FLOOR_Y - 6) { hy = FLOOR_Y - 6; hvy = -fabsf(hvy) * 0.5f; }
      if (now - huntBuzz > HUNT_BUZZ_MS) { huntBuzz = now; soundPlay(SND_FLY); }
    }
  }
  if (++huntTick & 1) return;                              // dog: every second step (~100 ms per frame)
  if (huntCool > 0) huntCool--;
  if (mode == FLYSNAP) {                                   // snaps: fly at the mouth in the right frame = caught
    frame++;
    float dx = hx - (px + dir * HUNT_MOUTH_DX), dy = hy - HUNT_SNAP_Y;
    if (frame == HUNT_SNAP_AT && !huntCaught && !huntGone && dx * dx + dy * dy < HUNT_REACH * HUNT_REACH) {
      huntCaught = true;                                   // gulp: the fly is in the mouth
      soundPlay(SND_CATCH);
      petAddJoy(JOY_SHOW);
    }
    if (frame >= ANIMS[mode].frames) {
      if (huntCaught) { mode = FLYEAT; frame = 0; soundPlay(SND_SCRATCH); }   // swallow and lick
      else { mode = FLYLOOK; huntLook = LOOK_SNAP; frame = huntLook; huntCool = 6; }
    }
    return;
  }
  if (mode == FLYEAT) {
    if (++frame >= ANIMS[FLYEAT].frames) huntEnd();
    return;
  }
  int want = hx > px + 6 ? 1 : hx < px - 6 ? -1 : dir;     // turns after the fly
  if (want != dir && mode != WALK && mode != HUNTWALK) dir = want;             // (while walking only at the next stop, so it does not dither)
  else if (want != dir && fabsf(hx - px) > 14) dir = want;
  float dx = hx - (px + dir * HUNT_MOUTH_DX);
  // where it looks: angle from the eyes to the fly -> head pose (up in 15 deg steps to 9, down in 15 deg steps to 0); the head turns 1 pose per step
  float ang = atan2f(HUNT_HEAD_Y - hy, fmaxf(fabsf(hx - px), 6.0f)) * 57.3f;
  int look = constrain(LOOK_LEVEL + (int)lroundf(ang / 15.0f), 0, LOOK_MAX);
  if (huntLook < look) huntLook++; else if (huntLook > look) huntLook--;
  if (!huntGone && !huntArrive && !huntCool && fabsf(dx) < HUNT_REACH && fabsf(hy - HUNT_SNAP_Y) < HUNT_REACH) {   // within reach: snap
    mode = FLYSNAP; frame = 0; huntLook = LOOK_SNAP; soundPlay(SND_SNIFF); return;
  }
  bool room = (dir > 0 && px < WALL_MAX_PX) || (dir < 0 && px > WALL_MIN_PX);
  bool walking = mode == WALK || mode == HUNTWALK;
  if (!huntGone && fabsf(dx) > (walking ? 4 : 10) && room) {   // follows it (diverges only when it is farther) and follows it with its head
    mode = HUNTWALK;
    px += dir * DOG_SPEED;
    huntWalkStep = (huntWalkStep + 1) % WALK_STEPS;
    frame = huntLook * WALK_STEPS + huntWalkStep;
  } else {                                                 // stands and follows it with its head
    mode = FLYLOOK;
    frame = huntLook;
  }
}

void ballStep() {                           // ball after ROLLBALL: rolls left, slows down; at the cat it hops into her paws
  if (!ballOn) return;
  if (ballBack) {                                          // game: from the cat back to the dog (stops in front of its mouth)
    ballX = min(ballX + 3, ballStop);
    ballHop = max(0, ballHop - 2);
    if (ballX >= ballStop && !ballHop) {
      ballBack = false;
      if (social == SO_BALL && mode == IDLE) { session = true; steps = 0; enterMode(DROP); }   // down -> FETCH -> RISE -> ROLLBALL
    }
    return;
  }
  ballX -= ballV;
  if (ballV > 2 && (ballX & 3) == 0) ballV--;
  bool cat = homeCatOnChair();
  int cx = ballCatchX();
  if (cat && stage >= 3 && ballX <= cx + 12) ballHop = min(9, ballHop + 2);   // on the chair: the last bit hops up to the seat
  if (cat && ballX <= cx) {
    ballOn = false; ballAtCat = true;
    homeCatCatch();
    if (social != SO_BALL || ballRounds <= 0) homeHeartPop((cx + px) / 2);     // caught: joint moment
    return;
  }
  if (ballX < -BALL_R) ballOn = false;                                          // rolled out under the door
}

void freeStep() {
  ballStep();
  if (huntOn) { huntStep(); return; }
  if (lieReq && (social != SO_NONE || goX >= 0)) socialCancel();   // going to lie down (display going off)
  const Anim& a = ANIMS[mode];
  bool moving = (mode == WALK || mode == QUAD || mode == GALLOP);
  if (moving) {
    int speed = (mode == GALLOP) ? RUN_SPEED : (mode == QUAD) ? QUAD_SPEED : DOG_SPEED;
    px += dir * speed;
    frame = (frame + 1) % a.frames;
    if (goX >= 0 && mode == WALK && !session) {            // goes to the cat
      if ((dir > 0 && px >= goX) || (dir < 0 && px <= goX)) { px = goX; arriveSocial(); }
    } else if (session) {                                  // movement in a session: limited number of frames
      if (--moveLeft <= 0) {
        if (mode == GALLOP) { enterMode(QUAD); moveLeft = random(4, 7); }   // ran out of the gallop
        else pickActivity();
      }
    } else if (lieReq && mode == WALK && px >= LIE_MARGIN && px <= SCREEN_W - LIE_MARGIN) {
      session = true;                                      // going to lie down: down on all fours -> stretch -> LIE
      steps = 0;
      enterMode(DROP);
    } else if ((dir > 0 && px >= WALL_MAX_PX) || (dir < 0 && px <= WALL_MIN_PX)) {
      enterMode(TURN);                                     // turns at the wall
    } else if (--walkLeft <= 0 && px >= EDGE_MARGIN && px <= SCREEN_W - EDGE_MARGIN && mode == WALK) {
      startBehaviour();
    }
  } else {
    if (++frame >= a.frames) {
      frame = 0;
      if (--loopsLeft <= 0) nextAfter(mode);
    }
    if (mode == FETCH && frame >= 1 && social == SO_BALL) ballOn = false;   // the ball is in the sprite from frame 1 (in the mouth)
  }
}

void freeCatIdle(int clip) {                // the cat performs something by herself: the dog (often) joins
  if (huntOn || session || lieReq || social != SO_NONE || goX >= 0 || (mode != WALK && mode != IDLE)) return;
  if (isNeedy() || random(100) >= 70) return;
  mirror = true;
  switch (clip) {                                          // CAT_IDLES: 0 reads, 1 ballet, 2 twist, 3 stretch, 4 washing, 5 sit on the floor
    case 0: forceRead = true; enterMode(FSITDOWN); break;
    case 1: enterMode(DANCEJIG); break;
    case 2: enterMode(DANCETWIST); break;
    case 3: session = true; firstAct = false; steps = 0; forceAct = STRETCH; enterMode(DROP); break;
    case 4: enterMode(SCRATCH); break;
    case 5: enterMode(FSITDOWN); break;
    default: mirror = false; return;
  }
  homeHeartPop((px + homeCatX()) / 2);
}

void freeBallFromCat() {                    // the cat caught it: in the game she sends the ball back to the dog
  ballAtCat = false;
  if (social != SO_BALL || ballRounds <= 0 || mode != IDLE) return;
  ballOn = true; ballBack = true;
  ballX = ballCatchX(); ballY = FLOOR_Y - BALL_R - 1;
  ballHop = stage >= 3 ? 9 : 0;                            // she jumps down from the chair
  ballStop = px - FETCH_BALL_DX;                           // the dog looks left: the ball rolls up in front of its mouth
  waitTicks = 0;
}

void freeSocialNow(int kind) { nextSocialMs = millis(); forceSocial = kind; }

void drawAnim(Mode m, int fr, int bodyX, int floor, bool facingRight, bool halo) {
  const Anim& a = ANIMS[m];
  int idx = a.first + (a.rev ? a.frames - 1 - fr : fr);
  int cx = facingRight ? a.w - 1 - a.cx : a.cx;
  gfxSprite(a.bits, a.w, a.h, idx, bodyX - cx, floor - a.h + 1, facingRight, halo);
}

// Sprites face left: the head is in the front part (columns 0 .. cx+4). The topmost lit row there = crown, x = centre of
// its lit pixels.
void animHead(Mode m, int fr, int bodyX, int floor, bool facingRight, int* hx, int* hy) {
  const Anim& a = ANIMS[m];
  int idx = a.first + (a.rev ? a.frames - 1 - fr : fr);
  int bpr = (a.w + 7) / 8, cols = min(a.w, a.cx + 5);
  const unsigned char* b = a.bits + (size_t)idx * bpr * a.h;
  int ccx = facingRight ? a.w - 1 - a.cx : a.cx, x0 = bodyX - ccx, y0 = floor - a.h + 1;
  for (int y = 0; y < a.h; y++) {
    int sum = 0, n = 0;
    for (int x = 0; x < cols; x++)
      if ((pgm_read_byte(b + y * bpr + x / 8) >> (x & 7)) & 1) { sum += x; n++; }
    if (n) {
      int rx = sum / n;
      *hx = x0 + (facingRight ? a.w - 1 - rx : rx);
      *hy = y0 + y;
      return;
    }
  }
  *hx = bodyX; *hy = y0;
}

void freeHead(int* hx, int* hy) { animHead(mode, frame, px, FLOOR_Y, dir > 0, hx, hy); }

// Note (eighth) 6x7 px, top-left corner (x, y); dark outline around it so it is visible over furniture too
static void drawNote(int x, int y) {
  static const uint8_t NOTE[7] = { 0x08, 0x18, 0x28, 0x08, 0x0E, 0x0F, 0x06 };   // bit 0 = x
  for (int pass = 0; pass < 2; pass++) {
    u8g2.setDrawColor(pass ? 1 : 0);
    for (int r = 0; r < 7; r++)
      for (int c = 0; c < 6; c++)
        if ((NOTE[r] >> c) & 1) {
          if (pass) u8g2.drawPixel(x + c, y + r);
          else u8g2.drawBox(x + c - 1, y + r - 1, 3, 3);
        }
  }
}

// Raw sprite coordinate of mode m (faces left) -> screen by the dog's position and direction
static int rawToScreenX(Mode m, int rx) { const Anim& a = ANIMS[m]; return dir > 0 ? px + a.cx - rx : px - a.cx + rx; }
static int rawToScreenY(Mode m, int ry) { return FLOOR_Y - ANIMS[m].h + 1 + ry; }

void freeDraw() {
  drawAnim(mode, frame, px, FLOOR_Y, dir > 0);
  if (mode == ROLLBALL && frame == 7 && !ballOn) {          // the ball leaves the paw: the code draws it from here on
    ballOn = true; ballHop = 0; ballV = 5;
    ballX = rawToScreenX(ROLLBALL, 15); ballY = FLOOR_Y - BALL_R - 1;
    if (social == SO_BALL) ballRounds--;                    // ball game: one send
  }
  if (ballOn) drawBall(ballX, ballY - ballHop, BALL_R);
  if (mode == WARMPAWS && frame >= 3 && frame <= 11) {      // heat rises from the stove around the paws (waves)
    int t = millis() / 120;
    for (int k = 0; k < 2; k++) {
      int x = rawToScreenX(WARMPAWS, 2 + 5 * k), y0 = rawToScreenY(WARMPAWS, 30) - ((t + 3 * k) % 6);
      for (int i = 0; i < 5; i++) u8g2.drawPixel(x + ((i + t) & 2 ? 1 : 0), y0 - i);
    }
  }
  if (mode == WHISTLE || mode == STICK) {                   // whistling: notes rise from the mouth
    int mx = rawToScreenX(mode, mode == WHISTLE ? 5 : 24), my = rawToScreenY(mode, 12);
    uint32_t t = millis();
    for (int k = 0; k < 2; k++) {
      int age = (t + k * 900) % 1800;                       // ms since the note was born
      int nx = mx + (dir > 0 ? 1 : -1) * (3 + age / 150) + ((age / 300) & 1);
      drawNote(nx - 2, my - 6 - age / 90);
    }
  }
  if (huntOn) {                                             // interlude: the fly controlled by tilt (bigger, with a dark rim), caught = heart
    if (!huntCaught) {
      // body 3x3 + two wings (flapping); only a 1 px dark rim following the shape (not a black square), so it is visible over furniture too
      int fx = (int)lroundf(hx), fy = (int)lroundf(hy), w = (millis() / 50) & 1;
      int8_t P[15][2]; int n = 0;
      for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { P[n][0] = dx; P[n][1] = dy; n++; }
      static const int8_t WING[2][3][2] = { {{1, -2}, {2, -3}, {3, -3}}, {{1, -2}, {2, -1}, {3, -1}} };   // up / down
      for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 3; k++) { P[n][0] = s * WING[w][k][0]; P[n][1] = WING[w][k][1]; n++; }
      for (int pass = 0; pass < 2; pass++) {
        u8g2.setDrawColor(pass);
        for (int i = 0; i < n; i++) {
          if (pass) u8g2.drawPixel(fx + P[i][0], fy + P[i][1]);
          else u8g2.drawBox(fx + P[i][0] - 1, fy + P[i][1] - 1, 3, 3);
        }
      }
    } else if (mode == FLYEAT) drawHeart(px - 4, FLOOR_Y - 72 - frame, 2);
    return;
  }
  if (mode == FLY) {                                        // fly: 2 pixels, the wings flap
    int fx = rawToScreenX(FLY, FLY_PATH[frame][0]), fy = rawToScreenY(FLY, FLY_PATH[frame][1]);
    u8g2.setDrawColor(1);
    u8g2.drawPixel(fx, fy);
    u8g2.drawPixel(fx + ((millis() / 60) & 1 ? 1 : -1), fy - 1);
  }
}
