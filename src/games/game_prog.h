#pragma once
// Progress in minigames: each game has a difficulty level 0..PROG_LEVELS-1 stored in NVS ("games"). The game reads it at start
// (progLevel) and moves it itself at the end (progAdjust: well finished +1, bad ending -1), so the difficulty searches for "just right" by itself.
// The level is shown to the child the same way everywhere: 5 pips (full = level reached) under the icon in the games menu and on the card before the game / after a change.
#include <Arduino.h>

enum GameId : uint8_t { GM_CAKE, GM_ROAD, GM_PEGS, GM_YARN, GM_TOWER, GM_DIG, GM_HENS, GM_KITE, GM_PINBALL, GM_SCRUB, GM_DOLL, GM_N };   // order = GAMES[] in main.cpp
constexpr int PROG_LEVELS = 5;

void progLoad();                              // at start
int  progLevel(int g);                        // 0..PROG_LEVELS-1
void progSet(int g, int level);               // saves (only on change)
void progAdjust(int g, int delta);
void progDrawPips(int cx, int y, int level);                         // small pips (menu): 5 x 3 px, centre cx, top edge y
void progDrawCard(void (*icon)(int, int, int), int level, int blink, int t);   // full screen: icon + big pips; blink = index of the blinking pip (-1 none)
