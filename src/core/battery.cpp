#include "core/battery.h"
#include "core/pins.h"
#include "core/tuning.h"

// microESP-C3 v3.1: V_BATT -> R5 1M -> GPIO0 -> R1 1.3M -> GND (+ 100 nF), i.e. U_adc = U_bat * 1.3 / 2.3
constexpr uint32_t DIV_TOP = 1000;          // kOhm
constexpr uint32_t DIV_BOTTOM = 1300;       // kOhm
constexpr int SAMPLES = 16;

uint32_t batteryMillivolts() {
  analogReadMilliVolts(PIN_BAT_ADC);        // discard the first reading (the source has a high impedance)
  uint32_t sum = 0;
  for (int i = 0; i < SAMPLES; i++) sum += analogReadMilliVolts(PIN_BAT_ADC);
  return sum / SAMPLES * (DIV_TOP + DIV_BOTTOM) / DIV_BOTTOM;
}

int batteryPercent(uint32_t mv) {
  // voltage -> % (typical LiPo curve): 3.30 V = 0 %, 4.20 V = 100 %
  static const uint16_t V[] = {3300, 3500, 3600, 3700, 3800, 3900, 4000, 4100, 4200};
  static const uint8_t P[]  = {0,    5,    15,   35,   55,   70,   82,   92,   100};
  if (mv <= V[0]) return 0;
  for (int i = 1; i < 9; i++)
    if (mv <= V[i]) return P[i - 1] + (P[i] - P[i - 1]) * (int)(mv - V[i - 1]) / (V[i] - V[i - 1]);
  return 100;
}

bool batteryCharging(uint32_t mv) {
  static uint16_t win[BAT_CHG_WIN_S];
  static uint8_t n = 0, head = 0;
  static bool chg = false;
  if (mv < BAT_NONE_MV) { n = 0; chg = false; return HWCDC::isConnected(); }
  win[head] = mv; head = (head + 1) % BAT_CHG_WIN_S;
  if (n < BAT_CHG_WIN_S) n++;
  uint16_t lo = 0xFFFF, hi = 0;
  for (int i = 0; i < n; i++) { lo = min(lo, win[i]); hi = max(hi, win[i]); }
  if (mv >= lo + BAT_CHG_RISE_MV) chg = true;
  else if (mv + BAT_CHG_DROP_MV <= hi) chg = false;
  return chg || HWCDC::isConnected();
}

BatLevel batteryLevel(uint32_t mv) {
  static bool low = false;
  static uint8_t lowSec = 0, critSec = 0;
  if (mv < BAT_NONE_MV) { low = false; lowSec = critSec = 0; return BAT_OK; }
  lowSec = mv < BAT_LOW_MV ? min(lowSec + 1, 255) : 0;
  critSec = mv < BAT_CRIT_MV ? min(critSec + 1, 255) : 0;
  if (critSec >= BAT_CONFIRM_S) return BAT_CRIT;
  if (lowSec >= BAT_CONFIRM_S) low = true;
  else if (mv >= BAT_LOW_CLEAR_MV) low = false;
  return low ? BAT_LOW : BAT_OK;
}
