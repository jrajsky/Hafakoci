#pragma once
#include <Arduino.h>

// Battery voltage in mV (average of several samples, computed back through the divider on the board)
uint32_t batteryMillivolts();
// Rough charge estimate 0-100 % from the Li-Ion/LiPo cell voltage (unloaded; overstated while charging from USB)
int batteryPercent(uint32_t mv);

// Charging? Call once per second. The board has no charge-status pin: USB connected to a computer (HWCDC) or the
// voltage rises by BAT_CHG_RISE_MV above the minimum of the last BAT_CHG_WIN_S seconds (a charger plugged in); it ends when the
// voltage drops by BAT_CHG_DROP_MV below the maximum of the window (unplugged)
bool batteryCharging(uint32_t mv);

enum BatLevel : uint8_t { BAT_OK, BAT_LOW, BAT_CRIT };
// Battery state from a measurement called once per second: thresholds and hysteresis in tuning.h; below BAT_NONE_MV = no measurement => BAT_OK
BatLevel batteryLevel(uint32_t mv);
