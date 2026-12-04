// Minigame "Letters" (Pismenka; road, 3D world road3d.cpp / r3d.cpp): the dog runs forward (rear view) and collects the letters of the word PEJSEK in the left / right lane.
// Buttons: 1 = lane left, 3 = lane right (every lane change = a jump), 2 = jump over an obstacle. Holding all three = quit the game. World and render are in road3d.cpp + r3d.cpp; here are the game flow, drawing of the dog and the HUD.
// Serial console (debugging): r = intro again, m = quit the game, a = autopilot, g = ground pattern.
#include "games/letters/game_road3d.h"
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "games/letters/road3d.h"

#include "games/letters/road_dog_jump.h"  // jump from lane to lane (take-off + landing, diagonal rear view, jumps right; left mirrored)
#include "games/letters/road_dog_walk.h"  // intro: the dog (from the side, looking left) walks to the gate
#include "games/letters/road_dog_drop.h"  // intro: the dog lies down on all fours (from the side, looking left)
#include "games/letters/road_dog_vjump.h" // vertical jump over a trunk / stone (from behind)
#include "games/letters/road_dog_roll.h"  // stumble over an obstacle: forward roll into a ball and standing up (from behind)
#include "games/letters/road_dog_party.h" // end: the dog from the front, jumping with joy with his arms up
#include "games/letters/road_dog_turn.h"  // intro: turn from the side to the rear view
#include "games/letters/road_dog.h"      // the dog gallops on all fours straight from behind (Pixellab "Pejsek 4legs v3", north, start = own rear view)
#include "core/sound.h"
#include "core/pins.h"
#include "games/game_prog.h"

constexpr uint8_t DISPLAY_OFFSET = 96;
constexpr uint32_t ROAD_I2C_HZ = 800000;    // the game needs ~28 fps; the dog and the Cake game run at 400 kHz
constexpr uint32_t PET_I2C_HZ = 400000;
constexpr uint32_t EXIT_HOLD_MS = 1000;     // holding all three buttons = quit the game

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;  // from main.cpp

namespace {

R3State road;
struct { int32_t gateSeg; uint8_t gateStyle; } opts = {-1, 0};   // gate (absolute segment number)

// By difficulty level (game_prog): words to collect ('s' = S with caron; only letters of ROAD_LETTER_CHARS, at most R3_WORD_LEN),
// one picked at random per game but never the previous one (user 2026-12-04: ELIsKA three times in a row at the top level),
// and the base speed in segments per second; with every collected letter the dog speeds up a little (by 2/3 segment/s),
// after a stumble (a lost letter) he slows down again.
constexpr int WORDS_PER_LEVEL = 5;
const char* const WORDS[PROG_LEVELS][WORDS_PER_LEVEL] = {
  {"HAF", "PES", "LES", "KOs", "OKO"},
  {"KOST", "DORT", "KOLO", "AHOJ", "HRAD"},
  {"LIsKA", "sIsKA", "TAsKA", "KAPR", "POTOK"},
  {"PEJSEK", "ELIsKA", "JAHODA", "LOPATA", "sKOLKA"},
  {"PEJSEK", "ELIsKA", "JAHODA", "LOPATA", "sKOLKA"},
};
const char* lastWord = nullptr;               // the previous game's word (not repeated)
constexpr int SPEEDS[PROG_LEVELS] = {11, 12, 13, 13, 14};
int level = 0;
int bonesGot = 0, bonesMissed = 0;            // bones collected / missed on the way (stars at the finish)

// --- collecting letters ---
int laneTarget = -1;                          // -1 left, +1 right lane
bool autopilot = false;
uint8_t gotMask = 0;                          // collected slots of the word PEJSEK
uint32_t flashUntil = 0;
int laps = 0;

// --- game state ---
uint8_t fillOrder[R3_WORD_LEN];             // order of the collected slots (for losing the last one)
int fillN = 0;
int bonks = 0;
uint32_t stumbleStart = 0, stumbleUntil = 0;  // stumble: slowdown and blinking
int lostSlot = -1;
uint32_t lostFlashUntil = 0;
bool vJump = false;                           // vertical jump (button 2): jumps over a trunk / stone
uint32_t vJumpStart = 0;
constexpr uint32_t VJUMP_FRAME_MS = 56;      // 12 frames = 672 ms (a longer flight = a higher jump)
constexpr int VJUMP_EXTRA = 14;               // extra on top of the height in the animation (px); ~24 px above the ground in total
constexpr uint32_t VJUMP_MS = ROADDOGVJUMP_FRAMES * VJUMP_FRAME_MS;

int vJumpExtra(int f) { float t = (f + 0.5f) / ROADDOGVJUMP_FRAMES; return (int)(VJUMP_EXTRA * 4.0f * t * (1.0f - t) + 0.5f); }   // extra lift in frame f
bool airborne() { int f = (int)((millis() - vJumpStart) / VJUMP_FRAME_MS); return vJump && f >= 3 && f <= 8; }   // frames 3..8 = legs in the air

uint32_t statRender = 0, statSend = 0, statFrames = 0, statT0 = 0;
uint32_t fastErrors = 0;                      // number of NACKs / errors from Wire.endTransmission

// Own transfer: u8g2 sends 32 B at a time and sets the clock again before every chunk (Wire.setClock). Here one transaction
// for the commands + one with 128 B of data per page (SH1107: column 96 = x offset, page 0xB0|p, page mode).
void fastSend(const uint8_t* buf) {
  for (int p = 0; p < 16; p++) {
    Wire.beginTransmission(0x3C);
    Wire.write((uint8_t)0x00);
    Wire.write((uint8_t)(0x10 | (DISPLAY_OFFSET >> 4)));
    Wire.write((uint8_t)(DISPLAY_OFFSET & 15));
    Wire.write((uint8_t)(0xB0 | p));
    if (Wire.endTransmission() != 0) fastErrors++;
    Wire.beginTransmission(0x3C);
    Wire.write((uint8_t)0x40);
    Wire.write(buf + p * 128, 128);
    if (Wire.endTransmission() != 0) fastErrors++;
  }
}

// --- inputs ---------------------------------------------------------------------------------------
bool btn[3];
void startIntro();                             // intro (defined below, next to the dog drawing)
bool exitRequested = false;                    // the game is ending (back to the dog)

void handleChar(char c) {
  switch (c) {
    case 'r': startIntro(); break;                                  // intro again
    case 'm': exitRequested = true; break;                          // quit the game
    case 'a': autopilot = !autopilot; Serial.printf("autopilot %s\n", autopilot ? "on" : "off"); break;
    default: break;
  }
}

// The dog at the bottom centre (the camera rides behind the player, so he is always in the middle). A black outline 1 px from the background, then the body.
constexpr uint32_t DOG_FRAME_MS = 100;
constexpr uint32_t JUMP_FRAME_MS = 35;         // 12 frames = 420 ms ~ the length of the move between lanes
constexpr int DOG_FLOOR_Y = 124;               // bottom row of the run sprite (paws ~3 px above it)
constexpr int JUMP_FLOOR_Y = 125;              // jump: the standing frame has a 4 px gap -> paws at the same height as in the run
constexpr int JUMP_CX = 13;                    // x of the body centre of the standing frame in the jump sprite
bool jumping = false;
int jumpDir = 1;                               // +1 right (sprite as it is), -1 left (mirrored)
uint32_t jumpStart = 0;

void setLane(int lane) {                       // a lane change starts a jump
  if (lane == laneTarget) return;
  jumpDir = lane > laneTarget ? 1 : -1;
  laneTarget = lane;
  jumping = true;
  jumpStart = millis();
  soundPlay(SND_HOP);
  vJump = false;                               // a lane change has its own jump animation
}

void blitDog(const uint8_t* fr, int W, int H, int floorY, int cx = -1, bool flip = false, int sx0 = 64) {
  const int rb = (W + 7) / 8;
  if (cx < 0) cx = W / 2;
  int x0 = sx0 - (flip ? W - 1 - cx : cx), y0 = floorY - H + 1;
  uint8_t* b = u8g2.getBufferPtr();
  auto lit = [&](int sx, int sy) -> bool {
    if (sx < 0 || sy < 0 || sx >= W || sy >= H) return false;
    if (flip) sx = W - 1 - sx;
    return (pgm_read_byte(fr + sy * rb + (sx >> 3)) >> (sx & 7)) & 1;
  };
  for (int sy = -1; sy <= H; sy++) {
    int y = y0 + sy; if (y < 0 || y > 127) continue;
    for (int sx = -1; sx <= W; sx++) {
      int x = x0 + sx; if (x < 0 || x > 127) continue;
      bool body = lit(sx, sy);
      bool near = body || lit(sx - 1, sy) || lit(sx + 1, sy) || lit(sx, sy - 1) || lit(sx, sy + 1)
                  || lit(sx - 1, sy - 1) || lit(sx + 1, sy - 1) || lit(sx - 1, sy + 1) || lit(sx + 1, sy + 1);
      if (!near) continue;
      uint8_t m = (uint8_t)(1 << (y & 7));
      if (body) b[(y >> 3) * 128 + x] |= m; else b[(y >> 3) * 128 + x] &= (uint8_t)~m;
    }
  }
}

// --- intro: movement stands, we see the START gate, the dog comes in from the side into a random lane, lies down on all fours and starts running ---
enum Phase { PH_WALK, PH_DROP, PH_HOLD, PH_TURN, PH_GO, PH_PLAY, PH_FINRUN, PH_FINSTOP, PH_FTURN, PH_FRISE, PH_PARTY };
Phase phase = PH_WALK;
uint32_t phaseStart = 0;
float walkX = 0;                               // x of the dog's body centre on the screen on arrival
constexpr int GATE_AHEAD = 5;                  // the gate is 8 segments in front of the dog
constexpr float WALK_PX_PER_S = 38.0f;
constexpr uint32_t WALK_FRAME_MS = 80, DROP_FRAME_MS = 90, HOLD_MS = 500, TURN_FRAME_MS = 80, GO_RAMP_MS = 1400;
constexpr int GROUND_ROW = 121;
constexpr int FIN_GATE_AHEAD = 16;             // the finish gate is 20 segments in front of the dog when the word is complete
constexpr uint32_t FSTOP_MS = 450, FTURN_MS = ROADDOGTURN_FRAMES * 80, FRISE_MS = ROADDOGDROP_FRAMES * 90, PARTY_FRAME_MS = 90;
constexpr uint32_t PARTY_MIN_MS = 2500, PARTY_AUTO_MS = 16000;      // a button can end the party after 2.5 s; otherwise it returns by itself after 16 s
uint32_t finRunDist = 0;                       // distance run since the finish gate was shown (1/16 unit)                // row on which the dog's feet stand (all sprites)
constexpr int SIDE_FLOOR_Y = 122;              // from the side: paws ~1 px above the bottom row (same height as the run)

void startIntro() {
  r3Seed(micros() ^ ((uint32_t)millis() << 12));      // every game has a different layout of letters and obstacles
  r3Init(road);
  gotMask = 0; fillN = 0; bonks = 0; jumping = false; vJump = false; autopilot = false; stumbleUntil = 0;
  bonesGot = bonesMissed = 0;
  laneTarget = (random(2) ? 1 : -1);           // random lane; the dog arrives from its side of the screen
  road.playerX = laneTarget * (R3_ROAD_HALF / 2);
  opts.gateSeg = r3SegAhead(road, GATE_AHEAD); opts.gateStyle = 0;
  walkX = laneTarget < 0 ? -(float)ROADDOGWALK_W : 128.0f + ROADDOGWALK_W;
  phase = PH_WALK; phaseStart = millis();
  Serial.printf("start: lane %s\n", laneTarget < 0 ? "left" : "right");
}

// draws the dog by the intro phase; returns true if it drew (otherwise the run / jump is drawn)
bool drawIntroDog() {
  if (phase == PH_PLAY || phase == PH_GO || phase == PH_FINRUN || phase == PH_FINSTOP) return false;
  if (phase == PH_FTURN) {                       // reverse of the intro turn: from the rear view back to the side
    int f = (int)((millis() - phaseStart) / 80);
    if (f > ROADDOGTURN_FRAMES - 1) f = ROADDOGTURN_FRAMES - 1;
    f = ROADDOGTURN_FRAMES - 1 - f;
    const int rb = (ROADDOGTURN_W + 7) / 8;
    blitDog(ROADDOGTURN_bits + (size_t)f * rb * ROADDOGTURN_H, ROADDOGTURN_W, ROADDOGTURN_H, GROUND_ROW + pgm_read_byte(&ROADDOGTURN_pad[f]), 15, laneTarget < 0, 64);
    return true;
  }
  if (phase == PH_FRISE) {                       // reverse of lying down: from all fours back onto two legs (standing up)
    int f = (int)((millis() - phaseStart) / 90);
    if (f > ROADDOGDROP_FRAMES - 1) f = ROADDOGDROP_FRAMES - 1;
    f = ROADDOGDROP_FRAMES - 1 - f;
    const int rb = (ROADDOGDROP_W + 7) / 8;
    blitDog(ROADDOGDROP_bits + (size_t)f * rb * ROADDOGDROP_H, ROADDOGDROP_W, ROADDOGDROP_H, SIDE_FLOOR_Y, 16, laneTarget < 0, 64);
    return true;
  }
  if (phase == PH_PARTY) {                       // party: the dog jumps from the front with his arms up
    int f = (int)(((millis() - phaseStart) / PARTY_FRAME_MS) % ROADDOGPARTY_FRAMES);
    const int rb = (ROADDOGPARTY_W + 7) / 8;
    blitDog(ROADDOGPARTY_bits + (size_t)f * rb * ROADDOGPARTY_H, ROADDOGPARTY_W, ROADDOGPARTY_H, GROUND_ROW + 1, 13, false, 64);   // from the front, the standing frames have 1 row below the feet
    return true;
  }
  if (phase == PH_TURN) {                        // turn from the side to the rear view; paws are kept on the ground by ROADDOGTURN_pad
    int f = (int)((millis() - phaseStart) / TURN_FRAME_MS);
    if (f > ROADDOGTURN_FRAMES - 1) f = ROADDOGTURN_FRAMES - 1;
    const int rb = (ROADDOGTURN_W + 7) / 8;
    blitDog(ROADDOGTURN_bits + (size_t)f * rb * ROADDOGTURN_H, ROADDOGTURN_W, ROADDOGTURN_H, GROUND_ROW + pgm_read_byte(&ROADDOGTURN_pad[f]), 15, laneTarget < 0, 64);
    return true;
  }
  bool flip = laneTarget < 0;                   // the sprites look left; arriving from the left going right -> mirror
  if (phase == PH_WALK) {
    const int rb = (ROADDOGWALK_W + 7) / 8;
    int f = (int)((millis() / WALK_FRAME_MS) % ROADDOGWALK_FRAMES);
    blitDog(ROADDOGWALK_bits + (size_t)f * rb * ROADDOGWALK_H, ROADDOGWALK_W, ROADDOGWALK_H, SIDE_FLOOR_Y, 7, flip, (int)walkX);
    return true;
  }
  uint32_t el = millis() - phaseStart;
  int f = phase == PH_DROP ? (int)(el / DROP_FRAME_MS) : ROADDOGDROP_FRAMES - 1;
  if (f > ROADDOGDROP_FRAMES - 1) f = ROADDOGDROP_FRAMES - 1;
  const int rb = (ROADDOGDROP_W + 7) / 8;
  blitDog(ROADDOGDROP_bits + (size_t)f * rb * ROADDOGDROP_H, ROADDOGDROP_W, ROADDOGDROP_H, SIDE_FLOOR_Y, 16, flip, 64);
  return true;
}

// small "shadow" under the jumping dog: a half ellipse (checkerboard), shrinks during the jump
void drawShadow(int cx, int y, int rx) {
  uint8_t* b = u8g2.getBufferPtr();
  for (int dy = -2; dy <= 2; dy++) for (int dx = -rx; dx <= rx; dx++) {
    if (dx * dx * 4 + dy * dy * rx * rx > rx * rx * 4) continue;
    if (((dx + dy) & 1) == 0) continue;
    int x = cx + dx, yy = y + dy;
    if (x < 0 || x > 127 || yy < 0 || yy > 127) continue;
    b[(yy >> 3) * 128 + x] |= (uint8_t)(1 << (yy & 7));
  }
}

void drawDog() {
  if (drawIntroDog()) return;
  uint32_t now = millis();
  if (now < stumbleUntil) {                      // stumble: somersault (0..360 ms), yarn ball (up to 440 ms), unrolling and standing up (up to 1 s)
    uint32_t el = now - stumbleStart;
    int f = el < 360 ? (int)(el / 45) : (el < 440 ? 7 : 8 + (int)((el - 440) / 70));
    if (f > ROADDOGROLL_FRAMES - 1) f = ROADDOGROLL_FRAMES - 1;
    const int rb = (ROADDOGROLL_W + 7) / 8;
    blitDog(ROADDOGROLL_bits + (size_t)f * rb * ROADDOGROLL_H, ROADDOGROLL_W, ROADDOGROLL_H, GROUND_ROW + pgm_read_byte(&ROADDOGROLL_pad[f]), 8);
    return;
  }
  if (jumping) {
    uint32_t f = (now - jumpStart) / JUMP_FRAME_MS;
    if (f < ROADDOGJUMP_FRAMES) {
      const int rb = (ROADDOGJUMP_W + 7) / 8;
      blitDog(ROADDOGJUMP_bits + (size_t)f * rb * ROADDOGJUMP_H, ROADDOGJUMP_W, ROADDOGJUMP_H, JUMP_FLOOR_Y, JUMP_CX, jumpDir < 0);
      return;
    }
    jumping = false;
  }
  if (vJump) {                                   // vertical jump over a trunk / stone
    uint32_t f = (now - vJumpStart) / VJUMP_FRAME_MS;
    if (f < ROADDOGVJUMP_FRAMES) {
      const int rb = (ROADDOGVJUMP_W + 7) / 8;
      int extra = vJumpExtra((int)f);
      int lift = (int)pgm_read_byte(&ROADDOGVJUMP_pad[f]) - (int)pgm_read_byte(&ROADDOGVJUMP_pad[0]) + extra;
      if (lift > 2) drawShadow(64, GROUND_ROW + 1, max(2, 7 - lift / 4));
      blitDog(ROADDOGVJUMP_bits + (size_t)f * rb * ROADDOGVJUMP_H, ROADDOGVJUMP_W, ROADDOGVJUMP_H, JUMP_FLOOR_Y - extra, 8);
      return;
    }
    vJump = false;
  }
  const int rb = (ROADDOG_W + 7) / 8;
  blitDog(ROADDOG_bits + (size_t)((now / DOG_FRAME_MS) % ROADDOG_FRAMES) * rb * ROADDOG_H, ROADDOG_W, ROADDOG_H, DOG_FLOOR_Y);
}

// The word PEJSEK across the whole width at the top: 6 cells of 18x18, a collected letter = a white badge with a black letter
// (same look as the letters on the road), not yet collected = only an outline; 
int lastSlot = -1;
constexpr int HUD_SLOT_W = 18, HUD_SLOT_GAP = 2, HUD_Y = 6, HUD_H = 18;      // HUD_Y 6: room for the wave at the top

void drawWordHud(bool wave) {
  const char* word = r3Word();
  const int WLEN = r3WordLen();
  const int total = WLEN * HUD_SLOT_W + (WLEN - 1) * HUD_SLOT_GAP;
  const int x0 = (128 - total) / 2;
  u8g2.setFont(u8g2_font_helvB12_tr);
  uint32_t now = millis();
  bool flash = now < flashUntil;
  bool blink = (now / 350) & 1;
  for (int i = 0; i < WLEN; i++) {
    int x = x0 + i * (HUD_SLOT_W + HUD_SLOT_GAP);
    int up = 0;                                                         // wave: the letters hop one after another (finish)
    if (wave) { int w = (int)((now / 80 + (WLEN - i) * 2) % 16); up = w < 6 ? (w < 3 ? w * 2 : (5 - w) * 2) : 0; }
    int HUD_Y = ::HUD_Y - up;
    bool caron = word[i] == 's';                                        // 's' = S with caron: S with a caron drawn above it
    char c[2] = {caron ? 'S' : word[i], 0};
    int tx = x + (HUD_SLOT_W - u8g2.getStrWidth(c)) / 2, ty = HUD_Y + HUD_H - (caron ? 2 : 4);
    auto drawCaron = [&]() { if (!caron) return; int mx = x + HUD_SLOT_W / 2; u8g2.drawLine(mx - 2, HUD_Y + 1, mx, HUD_Y + 3); u8g2.drawLine(mx, HUD_Y + 3, mx + 2, HUD_Y + 1); };
    if ((gotMask >> i) & 1) {
      bool inv = flash && i == lastSlot;
      u8g2.setDrawColor(1);
      u8g2.drawRBox(x, HUD_Y, HUD_SLOT_W, HUD_H, 4);
      if (inv) { u8g2.setDrawColor(0); u8g2.drawRBox(x + 2, HUD_Y + 2, HUD_SLOT_W - 4, HUD_H - 4, 3); }   // blink: black core, white letter
      u8g2.setDrawColor(inv ? 1 : 0);
      u8g2.drawStr(tx, ty, c);
      drawCaron();
    } else {
      u8g2.setDrawColor(0);
      u8g2.drawRBox(x, HUD_Y, HUD_SLOT_W, HUD_H, 4);
      u8g2.setDrawColor(1);
      bool lost = now < lostFlashUntil && i == lostSlot;
      if (!lost || blink) u8g2.drawRFrame(x, HUD_Y, HUD_SLOT_W, HUD_H, 4);
    }
  }
  u8g2.setDrawColor(1);
  u8g2.setFont(u8g2_font_4x6_tr);
}

void drawHud() {
  drawWordHud(phase == PH_PARTY);
  drawDog();
}

// --- end of the game: confetti, rating stars ---
// fireworks: rockets rise from below (a dot with a trail), explode at height into sparks (circle / bouquet / willow / star), the sparks
// fly out, fall and twinkle until they go out. All white, drawn straight into the buffer.
struct Rocket { float x, y, vy, targetY; bool on; };
struct Spark { float x, y, px, py, vx, vy, life, maxLife; uint8_t kind; bool on; };
Rocket rockets[3];
Spark sparks[140];
uint32_t nextRocketAt = 0;
uint32_t flashUntilMs = 0;
int flashX = 0, flashY = 0;

void confettiReset() { for (auto& r : rockets) r.on = false; for (auto& s : sparks) s.on = false; nextRocketAt = 0; flashUntilMs = 0; }

void explode(float x, float y) {
  int type = random(4);
  int n = type == 0 ? 24 : type == 1 ? 30 : type == 2 ? 16 : 12;
  flashUntilMs = millis() + 70; flashX = (int)x; flashY = (int)y;
  for (int k = 0; k < n; k++) {
    Spark* sp = nullptr;
    for (auto& s : sparks) if (!s.on) { sp = &s; break; }
    if (!sp) return;
    float ang = type == 0 ? (6.2832f * k / n) : (random(628) / 100.0f);
    float spd = type == 0 ? 44.0f : type == 1 ? 16.0f + random(40) : type == 2 ? 26.0f + random(16) : 54.0f;
    sp->on = true; sp->x = sp->px = x; sp->y = sp->py = y;
    sp->vx = cosf(ang) * spd; sp->vy = sinf(ang) * spd;
    sp->maxLife = sp->life = type == 2 ? 1.6f + random(40) / 100.0f : 0.9f + random(40) / 100.0f;
    sp->kind = (uint8_t)type;
  }
}

void confettiStep(float dt, bool spawn) {                              // (the name kept: originally confetti)
  uint32_t now = millis();
  if (spawn && now >= nextRocketAt) {
    nextRocketAt = now + 550 + random(600);
    for (auto& r : rockets) if (!r.on) { r.on = true; r.x = 14.0f + random(100); r.y = 118; r.vy = -95.0f; r.targetY = 22.0f + random(40); break; }
  }
  for (auto& r : rockets) if (r.on) {
    r.y += r.vy * dt;
    if (r.y <= r.targetY) { r.on = false; explode(r.x, r.y); }
  }
  for (auto& s : sparks) if (s.on) {
    s.px = s.x; s.py = s.y;
    s.vy += (s.kind == 2 ? 55.0f : 32.0f) * dt;                       // gravity (the willow falls more)
    s.vx *= (1.0f - 0.9f * dt); s.vy *= (1.0f - 0.5f * dt);           // air drag
    s.x += s.vx * dt; s.y += s.vy * dt;
    s.life -= dt;
    if (s.life <= 0 || s.y > 127) s.on = false;
  }
}

void drawConfetti() {
  uint8_t* b = u8g2.getBufferPtr();
  auto px = [&](int x, int y) { if (x >= 0 && x < 128 && y >= 0 && y < 128) b[(y >> 3) * 128 + x] |= (uint8_t)(1 << (y & 7)); };
  uint32_t now = millis();
  for (auto& r : rockets) if (r.on) {                                  // rocket: head + dashed trail
    int x = (int)r.x, y = (int)r.y;
    px(x, y); px(x, y + 1);
    px(x, y + 4); px(x, y + 7); if (((now / 60) & 1) == 0) px(x, y + 10);
  }
  for (auto& s : sparks) if (s.on) {
    bool fading = s.life < 0.35f;
    if (fading && ((now / 50) & 1)) continue;                          // fading: blinking
    int x = (int)s.x, y = (int)s.y;
    px(x, y);
    if (s.life > s.maxLife * 0.5f) { px(x + 1, y); px(x, y + 1); px(x + 1, y + 1); }   // first half of the life the spark is 2x2, then 1 px
    px((int)s.px, (int)s.py);                                                          // short trail behind the spark
    if (s.kind == 2 && !fading) { px((int)(s.x - s.vx * 0.05f), (int)(s.y - s.vy * 0.05f)); px((int)(s.x - s.vx * 0.1f), (int)(s.y - s.vy * 0.1f)); }   // willow: longer trail
  }
  if (now < flashUntilMs) {                                            // flash of the explosion
    for (int d = -3; d <= 3; d++) { px(flashX + d, flashY); px(flashX, flashY + d); }
  }
}

// --- game events ---
void fillSlot(int s) {
  if ((gotMask >> s) & 1) return;
  gotMask |= (uint8_t)(1 << s);
  fillOrder[fillN++] = (uint8_t)s;
  lastSlot = s;
  soundPlay(SND_LETTER, (int8_t)(fillN * 2));      // one tone higher with every letter
  flashUntil = millis() + 250;
}

void bonk() {                                   // mistake: wrong letter or obstacle
  bonks++;
  soundPlay(SND_STUMBLE);
  vJump = false; jumping = false;                // a fall interrupts the jump
  stumbleStart = millis(); stumbleUntil = stumbleStart + 1000;
  if (fillN > 0) {                              // the dog loses the last collected letter
    int s = fillOrder[--fillN];
    gotMask &= (uint8_t)~(1 << s);
    lostSlot = s; lostFlashUntil = millis() + 700;
  }
  Serial.printf("bonk %d (words %d/6)\n", bonks, fillN);
}
uint32_t tPrev = 0;
void frame() {
  uint32_t t0 = micros();
  uint32_t dt = t0 - tPrev; tPrev = t0;
  if (dt > 200000) dt = 200000;

  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c != '\n' && c != '\r') handleChar(c);
  }

  // buttons
  bool b1 = digitalRead(PIN_BTN[0]) == LOW, b2 = digitalRead(PIN_BTN[1]) == LOW, b3 = digitalRead(PIN_BTN[2]) == LOW;
  bool bothNow = b1 && b3 && !b2 && !(btn[0] && btn[2]);                        // press edge of 1+3 together
  bool press1 = b1 && !btn[0], press2 = b2 && !btn[1], press3 = b3 && !btn[2];
  btn[0] = b1; btn[1] = b2; btn[2] = b3;
  uint32_t nowB = millis();
  static uint32_t allSince = 0;                                          // all three buttons held ~1 s = quit the game (back to the dog)
  if (b1 && b2 && b3) {
    if (!allSince) allSince = nowB;
    else if (nowB - allSince >= EXIT_HOLD_MS) { exitRequested = true; soundPlay(SND_CLICK); }
  } else allSince = 0;
  if (phase == PH_PLAY && press2 && !vJump && !jumping && nowB >= stumbleUntil) { vJump = true; vJumpStart = nowB; soundPlay(SND_JUMP); }   // middle button = jump
  if (phase == PH_PARTY && (press1 || press2 || press3) && nowB - phaseStart > PARTY_MIN_MS) { exitRequested = true; }

  // movement: constant speed, independent of fps
  // intro state machine
  uint32_t now0 = millis();
  if (phase == PH_WALK) {
    float dx = WALK_PX_PER_S * dt / 1e6f;
    walkX += laneTarget < 0 ? dx : -dx;
    if ((laneTarget < 0 && walkX >= 64) || (laneTarget > 0 && walkX <= 64)) { walkX = 64; phase = PH_DROP; phaseStart = now0; }
  } else if (phase == PH_DROP && now0 - phaseStart >= ROADDOGDROP_FRAMES * DROP_FRAME_MS) { phase = PH_HOLD; phaseStart = now0; }
  else if (phase == PH_HOLD && now0 - phaseStart >= HOLD_MS) { phase = PH_TURN; phaseStart = now0; }
  else if (phase == PH_TURN && now0 - phaseStart >= ROADDOGTURN_FRAMES * TURN_FRAME_MS) { phase = PH_GO; phaseStart = now0; soundPlay(SND_GO); }
  else if (phase == PH_GO && now0 - phaseStart >= GO_RAMP_MS) phase = PH_PLAY;
  else if (phase == PH_FINRUN && finRunDist >= (uint32_t)(FIN_GATE_AHEAD + 5) * R3_SEG * 16) { phase = PH_FINSTOP; phaseStart = now0; }
  else if (phase == PH_FINSTOP && now0 - phaseStart >= FSTOP_MS) { phase = PH_FTURN; phaseStart = now0; }
  else if (phase == PH_FTURN && now0 - phaseStart >= FTURN_MS) { phase = PH_FRISE; phaseStart = now0; }
  else if (phase == PH_FRISE && now0 - phaseStart >= FRISE_MS) { phase = PH_PARTY; phaseStart = now0; confettiReset(); soundPlay(SND_PARTY); }
  else if (phase == PH_PARTY && now0 - phaseStart >= PARTY_AUTO_MS) exitRequested = true;   // after the party back to the dog (like Cake)

  static Phase lastPhase = PH_WALK;
  if (phase != lastPhase) { Serial.printf("phase %d\n", (int)phase); lastPhase = phase; }

  // movement: constant speed, independent of fps; accelerates smoothly at the start, slows down after a stumble, stops at the finish
  float ramp = 1.0f;
  if (phase == PH_WALK || phase == PH_DROP || phase == PH_HOLD || phase == PH_TURN) ramp = 0.0f;
  else if (phase == PH_GO) { float r = (float)(now0 - phaseStart) / GO_RAMP_MS; ramp = r * r * (3 - 2 * r); }
  else if (phase == PH_FINSTOP) { float r = 1.0f - (float)(now0 - phaseStart) / FSTOP_MS; ramp = r > 0 ? r * r : 0; }
  else if (phase == PH_FTURN || phase == PH_FRISE || phase == PH_PARTY) ramp = 0.0f;
  if (now0 < stumbleUntil) { float r = (float)(now0 - stumbleStart) / 1000.0f; ramp *= 0.25f + 0.75f * r; }
  float speedSegs = SPEEDS[level] + fillN * 2 / 3.0f;
  int64_t dPos = (int64_t)(speedSegs * ramp * 1000) * R3_SEG * 16 * dt / 1000000 / 1000;
  if (ramp > 0) { r3Advance(road, (int32_t)dPos); if (phase == PH_FINRUN) finRunDist += (uint32_t)dPos; }
  if (opts.gateSeg >= 0 && road.pos / (R3_SEG * 16) > opts.gateSeg + 5) opts.gateSeg = -1;   // the gate is behind us
  bool canSteer = phase == PH_PLAY;             // in the intro the script steers the dog, not the buttons
  if (b1 || b3) autopilot = false;
  if (canSteer && b1 && !b3) setLane(-1);
  if (canSteer && b3 && !b1) setLane(1);
  if (canSteer && autopilot) {                  // test autopilot: takes the right letters and jumps over obstacles
    int l = r3NextLetterLane(road); if (l) setLane(l);
    int ol = 0, ahead = 0, ok = r3ObstacleAhead(road, 8, ol, ahead);
    if (ok && ahead <= 4 && !vJump && !jumping && (ok == 1 || ol == laneTarget)) { vJump = true; vJumpStart = nowB; soundPlay(SND_JUMP); }
  }
  int32_t goal = laneTarget * (R3_ROAD_HALF / 2), step = (int32_t)((int64_t)2400 * dt / 1000000);   // move between lanes ~0.25 s
  if (road.playerX < goal) road.playerX = min(goal, road.playerX + step);
  else if (road.playerX > goal) road.playerX = max(goal, road.playerX - step);
  r3Spawn(road, gotMask);                                             // letters into the next rows according to what the player is missing
  int got = (phase == PH_PLAY || phase == PH_GO || phase == PH_FINRUN) ? r3Collect(road, airborne()) : 0;
  if (got & 0x100) { laps++; Serial.printf("lap %d completed\n", laps); }
  for (int s = 0; s < r3WordLen(); s++) if ((got >> s) & 1) fillSlot(s);
  if (got & 0x200) { bonesGot++; soundPlay(SND_CATCH); }
  if (got & 0x800) bonesMissed++;
  if ((got & 0x400) && phase != PH_FINRUN) bonk();   // obstacle (no falling on the finish straight)
  if (phase == PH_PLAY && gotMask == (1 << r3WordLen()) - 1) {            // the word is complete
    progAdjust(GM_ROAD, bonks <= 1 ? 1 : bonks >= 5 ? -1 : 0);
    phase = PH_FINRUN; phaseStart = now0; stumbleUntil = 0; finRunDist = 0;
    soundPlay(SND_WIN);
    r3ClearAhead(road, 90, now0);                                        // no more obstacles / letters: everything in view sinks into the road
    opts.gateSeg = r3SegAhead(road, FIN_GATE_AHEAD); opts.gateStyle = 1;
    Serial.printf("FINISH: bonks=%d\n", bonks);
  }

  // render straight into the u8g2 buffer
  uint8_t* buf = u8g2.getBufferPtr();
  { R3View rv; rv.ms = now0; rv.gateSeg = opts.gateSeg; rv.gateStyle = opts.gateStyle; uint32_t tr = micros(); r3Render(buf, road, rv); statRender += micros() - tr; }
  drawHud();
  if (phase == PH_PARTY) { confettiStep(dt / 1e6f, (now0 - phaseStart) < 12000); drawConfetti(); }
  uint32_t ts = micros();
  fastSend(buf);
  statSend += micros() - ts; statFrames++;
  uint32_t nowS = millis();
  if (nowS - statT0 >= 3000) {
    if (statFrames) Serial.printf("road3d: %u fps, render %u us, send %u us\n", (unsigned)(statFrames * 1000 / (nowS - statT0)), (unsigned)(statRender / statFrames), (unsigned)(statSend / statFrames));
    statT0 = nowS; statRender = statSend = statFrames = 0;
  }
}

}  // namespace

void road3dStart() {
  for (int i = 0; i < 3; i++) btn[i] = digitalRead(PIN_BTN[i]) == LOW;   // a button held from the games menu is not a new press
  u8g2.setBusClock(ROAD_I2C_HZ);
  Wire.setClock(ROAD_I2C_HZ);
  u8g2.setFont(u8g2_font_4x6_tr);
  opts = {-1, 0};
  autopilot = false; stumbleUntil = 0; vJump = false; jumping = false; fastErrors = 0;
  gotMask = 0; fillN = 0; bonks = 0;
  level = progLevel(GM_ROAD);
  const char* w;
  do w = WORDS[level][esp_random() % WORDS_PER_LEVEL]; while (w == lastWord || (lastWord && !strcmp(w, lastWord)));
  lastWord = w;
  r3SetWord(w);
  Serial.printf("Letters: level %d, word %s\n", level, w);
  r3Seed(micros());
  r3Init(road);
  exitRequested = false;
  startIntro();
  statT0 = millis(); statRender = statSend = statFrames = 0;
  tPrev = micros();
}

static int lastResult = 0;
int road3dResult() { return lastResult; }

bool road3dTick() {
  frame();
  if (!exitRequested) return true;
  lastResult = (phase == PH_PARTY) ? 2 : 0;
  u8g2.setBusClock(PET_I2C_HZ);
  Wire.setClock(PET_I2C_HZ);
  return false;
}
