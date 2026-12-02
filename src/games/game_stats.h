#pragma once
// Timing of a minigame step (simulation + drawing + sending to the display), printed to the serial line every 3 s: "name: N steps/s, ...".
#include <Arduino.h>

struct GameStats {
  uint32_t t0 = 0, sim = 0, draw = 0, send = 0, n = 0, worst = 0;
  void reset(uint32_t now) { t0 = now; sim = draw = send = n = worst = 0; }
  void add(const char* name, uint32_t now, uint32_t simUs, uint32_t drawUs, uint32_t sendUs) {   // times in microseconds
    sim += simUs; draw += drawUs; send += sendUs; n++;
    if (simUs + drawUs + sendUs > worst) worst = simUs + drawUs + sendUs;
    if (now - t0 >= 3000) {
      Serial.printf("%s: %u steps/s, sim %u us, draw %u us, send %u us, worst step %u us\n", name,
                    (unsigned)(n * 1000 / (now - t0)), (unsigned)(sim / n), (unsigned)(draw / n), (unsigned)(send / n), (unsigned)worst);
      reset(now);
    }
  }
};
