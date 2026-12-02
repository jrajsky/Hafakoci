#pragma once
#include <Arduino.h>

// Accelerometer + gyroscope BMI160 (GY-BMI160 on I2C, address 0x68 or 0x69). So far only a wiring check.
bool accelInit();     // finds the chip (CHIP_ID 0xD1), turns on the accelerometer and the gyroscope; false = not found
void accelLog();      // prints the acceleration in g and the rotation in degrees/s to serial
int32_t accelStepCount();   // steps since the chip was switched on (16 bits, wraps); -1 = read error
bool accelOk();             // the chip was found at start
bool accelReadG(float& x, float& y);   // raw acceleration in g (chip axes); false = read error
bool accelReadRaw(int16_t a[3]);       // raw acceleration of all 3 axes (LSB, 16384 = 1 g); false = read error
// Fast reading for scrubbing recognition (game_scrub.cpp): range +-8 g and the chip FIFO (accelerometer only, 100 Hz), so no
// sample is lost even when the game reads only once per step. Stop restores the +-2 g range (other code counts with 16384 LSB/g).
constexpr float ACC_FIFO_LSB_PER_G = 4096.0f;
bool accelFifoStart();
int accelFifoRead(int16_t out[][3], int max);   // returns the number of samples (0 = nothing new, -1 = read error); max at most 40
void accelFifoStop();
