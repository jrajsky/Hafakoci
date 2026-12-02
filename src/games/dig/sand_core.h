// Core of the game "Dig" (Kopani) in the "Presypani" version (src/games/dig/game_dig.cpp; host preview and level solver tools/host/sand_host.cpp): a sand puzzle controlled by tilt. The dog does not dig, he only walks through corridors (buttons left / right);
// tilting the box pours sand (2x2 px particles) that fills a hole (bridge), makes a ramp / lifts the dog, buries the earthworm,
// or, the other way round, gets in the way and covers the bone. Core without Arduino: 33 ms step + drawing into a 2048 B buffer (SH1107 layout).
#pragma once
#include <stdint.h>

namespace sandcore {

constexpr int TICK_MS = 33;
enum : uint32_t { EV_STEP = 1, EV_WIN = 2, EV_MOLE = 4, EV_BUMP = 8, EV_SAND = 16 };       // EV_SAND = sand started to fall on the earthworm

int levels();
void init(int level);
// gx, gy = gravity acceleration in the display plane (+ right / down), 256 = 1 g; below ~0.14 g (the box lies flat) the sand stays
uint32_t step(bool L, bool R, int gx, int gy);
void draw(uint8_t* fb);
bool won();
int snapSize(); void save(void* p); void load(const void* p); uint32_t stateKey(); int dogX(); int dogY();   // for the level solver

}  // namespace sandcore
