#pragma once
// Minigame "Tower" ("Vez"): the dog (or the cat) cannot reach the shelf with the bone (yarn ball). The character tosses a book up, where it sways back and forth
// (like on a crane without the crane). Any button drops it onto the stool and the books really (2D physics, phys2d) stack into a tower. Goal = the tower reaches the shelf height and stands for a while.
// Books that fall off the stool vanish. No time limit, no lives.
// All three buttons held for 1 s = exit. Serial: 'w' = winning end, 'r' = new tower, 'b' = drop the book, 'p' = autopilot, 'h' = finished tower (countdown test), 'c' = dog/cat.
#include <Arduino.h>

void towerStart();
bool towerTick(uint8_t pressed);         // step + drawing; false = the game (including the final scene) is over
int towerResult();                       // 0 aborted, 2 tower built
void iconTower(int cx, int cy, int t);   // icon for the games menu
