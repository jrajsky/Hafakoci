#pragma once
// Shared drawing: sprites with a halo, small pictures from text, menu icons and symbols (heart, poop, bowl...).
// Everything draws into u8g2 (see main.cpp), without clearBuffer / sendBuffer.
#include <Arduino.h>
#include <U8g2lib.h>

extern U8G2_SH1107_128X128_F_HW_I2C u8g2;

void drawXBMFlip(int x, int y, int w, int h, const unsigned char* bits, bool flip);   // definition: gfx.cpp
// Frame of a sprite (PROGMEM XBM, lit = body); x, y = top-left corner; halo = black 1 px rim (covers the background)
void gfxSprite(const unsigned char* bits, int w, int h, int frame, int x, int y, bool flip = false, bool halo = true);
void gfxPic(const char* const* rows, int n, int x, int y);          // '#' = dot, everything else nothing
void gfxPicHalo(const char* const* rows, int n, int x, int y);      // the same with a black rim

void drawHeart(int x, int y, int fill);                             // 9x8; fill 0 empty, 1 half, 2 whole
void drawHearts(int x, int y, int pts);                             // HEARTS hearts by need points
void drawPoop(int cx, int floorY);                                  // poop, centre x, bottom at floorY
void drawBowlFloor(int cx, int floorY, int food);                   // bowl on the floor (food 0..3 = how much food is left)
void drawBoneFloor(int cx, int floorY);
void drawBall(int cx, int cy, int r);
void drawZzz(int x, int y, int t);                                  // floating Z
void drawSparkle(int cx, int cy, int t);                            // sparkle (t = phase)
void drawCloud(int cx, int cy, int t);                              // sad cloud
void drawBundle(int x, int y);
void drawBundleCarried(int bodyX, bool faceRight, int y);               // bundle carried over the shoulder
void drawBox(int x, int bottomY);                                      // cardboard box                                      // bundle (top-left corner, 12x11)
void drawNoseWave(int cx, int cy, int t);                           // smell above the poop
void drawPaw(int cx, int cy, bool solid);                           // paw 11x10, top edge cy - 5 (solid = walked, outline = not yet)
void drawPawBig(int cx, int cy);                                    // paw 15x13 ("wants out" bubble, walk row in the status)
void drawFind(int kind, int cx, int bottomY);                       // find from a walk (kind % 3: bone, ball, stick), ~9x7
void drawPlugBattery(int x, int y, int s, int t);                   // empty battery with a plug (25s x 8s, top-left corner)

// menu icons (drawn around centre cx, cy; t = ~4x per second, the selected icon bounces)
void iconBowl(int cx, int cy, int t);
void iconBone(int cx, int cy, int t);
void iconBall(int cx, int cy, int t);
void iconBallSleepy(int cx, int cy, int t);                   // ball with "z z" (games, when the dog is tired)
void iconClean(int cx, int cy, int t);      // cleaning up poop (stinky poop)
void iconMedicine(int cx, int cy, int t);
void iconMedicineWait(int cx, int cy, int t);                  // medicine: during the pause between doses dimmed, with a filling indicator
void iconMoon(int cx, int cy, int t);
void iconHeartBig(int cx, int cy, int t);
void iconTricks(int cx, int cy, int t);
void iconTrickSit(int cx, int cy, int t);
void iconTrickLie(int cx, int cy, int t);
void iconTrickFetch(int cx, int cy, int t);
void iconTrickPaw(int cx, int cy, int t);                           // paw: paw print (outline = does not know it, solid = knows it)
void iconSick(int cx, int cy, int t);                               // symbol of sickness (thermometer / cross)

// Character in a scene: bits = sprite, cx = x of the body centre in the sprite, rawLeft = faces left in the frames (dog) / right (cat)
void gfxActor(const unsigned char* bits, int w, int h, int frame, int cx, int bodyX, int floor, bool rawLeft, bool faceRight, bool halo = true);
void drawBowlSprite(int bodyX, int floor, bool faceRight, int food);   // bowl in the same place as in the DOGQEAT sprite
