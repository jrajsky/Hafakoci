#include "core/sound.h"
#include "core/pins.h"
#include <math.h>
#include <Preferences.h>

namespace {

// SOUND_PIN is in pins.h: GPIO -> 220 ohm -> buzzer -> GND, BAT46 in parallel with the buzzer (no transistor)
constexpr uint8_t LEDC_CH = 0;
constexpr uint32_t TASK_MS = 4;

struct Note { uint16_t f0, f1; uint16_t ms; };   // frequency glides from f0 to f1 over ms; f0 == 0 = silence

enum { C4 = 262, E4 = 330, G4 = 392, C5 = 523, D5 = 587, E5 = 659, F5 = 698, G5 = 784, C6 = 1047 };

const Note N_CLICK[]   = { {2200, 2200, 12} };
const Note N_SELECT[]  = { {1500, 1500, 40}, {2200, 2200, 70} };
const Note N_BARK[]    = { {1400, 700, 90}, {0, 0, 60}, {1400, 600, 120} };       // "haf" (a bark)
const Note N_TURN[]    = { {1200, 1800, 60} };
const Note N_SNIFF[]   = { {1800, 2000, 25}, {0, 0, 40}, {1900, 2100, 25}, {0, 0, 40}, {1700, 1900, 25}, {0, 0, 90},
                           {1800, 2000, 25}, {0, 0, 40}, {1900, 2100, 25} };
const Note N_SCRATCH[] = { {1000, 1000, 15}, {0, 0, 45}, {1000, 1000, 15}, {0, 0, 45}, {1000, 1000, 15}, {0, 0, 45},
                           {1000, 1000, 15} };
const Note N_DOWN[]    = { {1800, 900, 120} };
const Note N_UP[]      = { {900, 1800, 120} };
const Note N_CATCH[]   = { {1568, 1568, 50}, {2093, 2093, 90} };
const Note N_BAD[]     = { {500, 150, 250} };
const Note N_SPLAT[]   = { {300, 100, 90} };
const Note N_HOP[]     = { {900, 1300, 50} };
const Note N_JUMP[]    = { {500, 1400, 120} };
const Note N_LETTER[]  = { {1319, 1319, 60}, {1760, 1760, 120} };
const Note N_STUMBLE[] = { {700, 150, 300}, {300, 200, 120}, {200, 120, 200} };
const Note N_GO[]      = { {1760, 1760, 250} };
const Note N_WIN[]     = { {C5, C5, 100}, {E5, E5, 100}, {G5, G5, 100}, {C6, C6, 300} };
const Note N_LOSE[]    = { {G4, G4, 180}, {370, 370, 180}, {349, 349, 180}, {330, 220, 450} };
const Note N_PARTY[]   = { {C5, C5, 200}, {C5, C5, 200}, {C5, C5, 200}, {G4, G4, 200}, {E5, E5, 200}, {E5, E5, 200}, {E5, E5, 400},
                           {C5, C5, 200}, {D5, D5, 200}, {E5, E5, 200}, {F5, F5, 200}, {G5, G5, 400}, {G5, G5, 400} };

const Note N_CALL[]    = { {1700, 2300, 70}, {0, 0, 70}, {1700, 2300, 70} };
const Note N_LOWBAT[]  = { {1200, 1200, 90}, {0, 0, 60}, {800, 800, 90}, {0, 0, 60}, {600, 400, 200} };   // three falling tones
const Note N_FLY[]     = { {330, 400, 45}, {400, 330, 45}, {330, 400, 45}, {400, 330, 45}, {330, 420, 45}, {420, 330, 45},
                           {0, 0, 70}, {350, 420, 45}, {420, 350, 45}, {350, 420, 45}, {420, 300, 60} };   // bzzz-bzz
const Note N_CRY[]     = { {2500, 2200, 90}, {2200, 2500, 90}, {2500, 2100, 150}, {0, 0, 70}, {2400, 2100, 90}, {2100, 1900, 170} };   // thin crying
const Note N_GIGGLE[]  = { {1600, 2000, 50}, {0, 0, 30}, {1800, 2200, 50}, {0, 0, 30}, {2000, 2400, 50}, {0, 0, 30}, {2200, 2700, 80} };

struct Def { const Note* notes; uint8_t n; uint8_t prio; };
#define DEF(a, p) { a, (uint8_t)(sizeof(a) / sizeof(a[0])), p }
const Def DEFS[SND_COUNT] = {               // the order must match the Snd enum
  DEF(N_CLICK, 1),  DEF(N_SELECT, 2),
  DEF(N_BARK, 1),   DEF(N_TURN, 1),   DEF(N_SNIFF, 1),  DEF(N_SCRATCH, 1), DEF(N_DOWN, 1),   DEF(N_UP, 1),
  DEF(N_CATCH, 2),  DEF(N_BAD, 3),    DEF(N_SPLAT, 2),
  DEF(N_HOP, 1),    DEF(N_JUMP, 2),   DEF(N_LETTER, 3), DEF(N_STUMBLE, 3), DEF(N_GO, 3),
  DEF(N_WIN, 4),    DEF(N_LOSE, 4),   DEF(N_PARTY, 4),
  DEF(N_CALL, 1),
  DEF(N_LOWBAT, 3),
  DEF(N_FLY, 2),
  DEF(N_CRY, 1),    DEF(N_GIGGLE, 2),
};

SemaphoreHandle_t lock;
Preferences prefs;
bool enabled = true;
const Def* cur = nullptr;                   // nullptr = silence
uint8_t idx = 0;
uint32_t noteStart = 0;
float ratio = 1.0f;
uint16_t lastF = 0xFFFF;

void setFreq(uint16_t f) {
  if (f == lastF) return;
  lastF = f;
  ledcWriteTone(LEDC_CH, f);                // f == 0 -> duty 0, output at zero, the buzzer draws no current
}

void step() {                               // call with the lock held
  if (!cur) return;
  uint32_t el = millis() - noteStart;
  while (el >= cur->notes[idx].ms) {
    el -= cur->notes[idx].ms;
    noteStart += cur->notes[idx].ms;
    if (++idx >= cur->n) { cur = nullptr; setFreq(0); return; }
  }
  const Note& n = cur->notes[idx];
  float f = n.f0 ? n.f0 + ((int)n.f1 - (int)n.f0) * (float)el / n.ms : 0;
  setFreq((uint16_t)(f * ratio));
}

void soundTask(void*) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(TASK_MS));
    xSemaphoreTake(lock, portMAX_DELAY);
    step();
    xSemaphoreGive(lock);
  }
}

}  // namespace

void soundInit() {
  lock = xSemaphoreCreateMutex();
  prefs.begin("hafakoci", false);
  enabled = prefs.getBool("sound", true);
  ledcSetup(LEDC_CH, 2000, 8);
  ledcAttachPin(SOUND_PIN, LEDC_CH);
  ledcWrite(LEDC_CH, 0);
  xTaskCreate(soundTask, "sound", 2048, nullptr, 2, nullptr);
}

void soundPlay(Snd s, int8_t semitones) {
  if (s >= SND_COUNT || !enabled) return;
  xSemaphoreTake(lock, portMAX_DELAY);
  if (!cur || DEFS[s].prio >= cur->prio) {
    cur = &DEFS[s];
    idx = 0;
    noteStart = millis();
    ratio = semitones ? powf(2.0f, semitones / 12.0f) : 1.0f;
    lastF = 0xFFFF;
    step();
  }
  xSemaphoreGive(lock);
}

void soundStop() {
  xSemaphoreTake(lock, portMAX_DELAY);
  cur = nullptr;
  setFreq(0);
  xSemaphoreGive(lock);
}

bool soundEnabled() { return enabled; }
bool soundBusy() { return cur != nullptr; }

void soundSetEnabled(bool on) {
  if (!on) soundStop();
  enabled = on;
  prefs.putBool("sound", on);
}
