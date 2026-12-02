#pragma once
// Minigame "Cake" ("Jak pejsek a kocicka varili dort", Game & Watch style): the cat throws ingredients, the dog catches them in a bowl.
// Buttons 1 / 2 / 3 (diagonal "/" on the board: 1 bottom-left, 3 top-right) =
// shelf bottom / middle / top (cat on the left, dog on the right).
#include <Arduino.h>

constexpr uint32_t CAKE_TICK_MS = 60;       // length of one game step

void cakeStart();
void cakeStartBadEnding();                  // shortcut: straight to the spoiled ending (scene debugging)
bool cakeTick(uint8_t pressed);             // game step + drawing; pressed = bits 0..2 of newly pressed buttons;
                                            // returns false when the game (including the final scene) is over
int cakeResult();                           // after the game: 0 aborted, 1 bad ending, 2 good ending
