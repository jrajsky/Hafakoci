#pragma once
// Pin wiring - LaskaKit microESP-C3 v3.1 (ESP32-C3-MINI-1-N4). All GPIO numbers are only here.
#include <Arduino.h>

constexpr int PIN_SDA = 8;                  // I2C OLED SH1107 (the pull-ups are on the OLED/BMI160 modules, measured SDA-3V3 and SCL-3V3 = 5k2; the board has only 10k on SDA)
constexpr int PIN_SCL = 10;
constexpr int PIN_BTN[3] = {5, 6, 7};       // buttons 1, 2, 3 (to GND, internal pull-up)
constexpr int PIN_LED = 4;                  // green LED on the board (fixed), otherwise do not use; after start LOW = off
constexpr uint8_t SOUND_PIN = 1;            // passive buzzer: GPIO1 -> 220 ohm -> buzzer (+), buzzer (-) -> GND, BAT46 diode in parallel with the buzzer (cathode on +, anode on GND), no transistor; GPIO 6 is button 2

constexpr int PIN_BAT_ADC = 0;              // battery measurement: divider 1M / 1.3M on the board (see battery.cpp), V_BATT = pad JP2 pin 1

constexpr int PIN_ACC_INT = 3;              // interrupt INT1 from the BMI160 accelerometer (not used yet)
// Tilt for the Yarn game (Klubicko): horizontal (+ = right on the display) = ACC_RIGHT[0]*ax + ACC_RIGHT[1]*ay, vertical (+ = down) analogously
// (ax, ay = raw chip acceleration in g; the chip measures the reaction, so tilting sideways gives a negative reading). Verify against the chip's
// mounting with serial 'x' (acc print) and swap the axes / signs accordingly.
constexpr float ACC_RIGHT[2] = {0, -1};
constexpr float ACC_DOWN[2]  = {1, 0};

// Do not use: GPIO2 and GPIO9 (strapping pins)
