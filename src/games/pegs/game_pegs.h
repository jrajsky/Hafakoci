#pragma once
// Minigame "Pegs" ("Kolicky", Game & Watch style): the dog and the cat hang laundry on a line, the wind blows. Buttons 1 / 2 / 3 =
// left / middle / right piece of laundry (the dog moves under it and when a piece comes loose, pins it with a jump).
#include <Arduino.h>

constexpr uint32_t PEGS_TICK_MS = 60;    // length of one game step

void pegsStart();
void pegsStartBadEnding();               // shortcut: straight to the bad ending (scene debugging); serial key 'b' also works in the game
bool pegsTick(uint8_t pressed);          // game step + drawing; pressed = bits 0..2 of newly pressed buttons;
                                            // returns false when the game (including the final scene) is over
int pegsResult();                        // after the game: 0 aborted, 1 bad ending, 2 good ending
