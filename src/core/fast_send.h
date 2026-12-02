#pragma once
// Fast sending of the whole buffer to the display: one I2C transaction per page (u8g2.sendBuffer() sends 32 B at a time and sets the clock again before each
// chunk - 37 ms instead of 28 ms at 800 kHz, games with a 33 ms step then run in slow motion). As in game_road3d.cpp.
#include <Arduino.h>
#include <Wire.h>

inline void fastSendBuffer(const uint8_t* buf) {
  constexpr uint8_t X_OFFSET = 96;             // SH1107 column offset (see main.cpp)
  for (int p = 0; p < 16; p++) {
    Wire.beginTransmission(0x3C);
    Wire.write((uint8_t)0x00);
    Wire.write((uint8_t)(0x10 | (X_OFFSET >> 4)));
    Wire.write((uint8_t)(X_OFFSET & 15));
    Wire.write((uint8_t)(0xB0 | p));
    Wire.endTransmission();
    Wire.beginTransmission(0x3C);
    Wire.write((uint8_t)0x40);
    Wire.write(buf + p * 128, 128);
    Wire.endTransmission();
  }
}
