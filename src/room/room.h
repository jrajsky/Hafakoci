#pragma once
// House interior: back wall, door, window, furniture by stage. Outlines only (dark fill, white lines), solid white
// belongs to the characters. Floor: the characters' feet at y = 122 (FLOOR_Y), the floor line one row lower.
#include <Arduino.h>

constexpr uint8_t ROOM_DOOR_OPEN = 1;      // door open (dark opening)
constexpr uint8_t ROOM_NIGHT     = 2;      // night in the window (moon, stars)
constexpr uint8_t ROOM_EMPTY     = 4;      // no furniture regardless of stage (empty house)

constexpr int DOOR_CX    = 15;             // centre of the door (the characters come out from here)
constexpr int BED_SPOT_X = 100;            // where the dog sleeps when there is a bed (stage 2+)
constexpr int POOP_SLOTS[3] = {36, 56, 92};

void roomDraw(int stage, uint8_t flags);   // background (without clearBuffer)
int  roomSleepX(int stage);
int  roomPoopX(int i);
