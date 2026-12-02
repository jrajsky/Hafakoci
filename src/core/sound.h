#pragma once
// Sounds for a passive buzzer (GPIO SOUND_PIN through 220 ohm directly to the buzzer, a BAT46 diode in parallel). Playback runs in a separate task,
// so it does not depend on the game step length or on blocking sends to the display.
#include <Arduino.h>

enum Snd : uint8_t {
  SND_CLICK, SND_SELECT,                    // menu
  SND_BARK, SND_TURN, SND_SNIFF, SND_SCRATCH, SND_DOWN, SND_UP,   // dog
  SND_CATCH, SND_BAD, SND_SPLAT,            // cake game
  SND_HOP, SND_JUMP, SND_LETTER, SND_STUMBLE, SND_GO,             // letters game
  SND_WIN, SND_LOSE, SND_PARTY,             // game endings
  SND_CALL,                                 // the dog calls (needs something)
  SND_LOWBAT,                               // weak / empty battery
  SND_FLY,                                  // buzzing of the fly (interlude in the room)
  SND_CRY, SND_GIGGLE,                      // the doll cries thinly / giggles (Doll game)
  SND_COUNT
};

void soundInit();
// Starts a sound; a sound with a lower priority does not interrupt a playing sound with a higher one. semitones = pitch shift in semitones.
void soundPlay(Snd s, int8_t semitones = 0);
void soundStop();
bool soundBusy();                // a sound is playing right now (the chip must not sleep, LEDC would stop in sleep)
bool soundEnabled();
void soundSetEnabled(bool on);   // saved to NVS, survives a restart
