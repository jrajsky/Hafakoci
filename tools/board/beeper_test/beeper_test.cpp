// Passive buzzer test (LaskaKit LA216001, 5 V, 16 ohm, electromagnetic).
// Wiring: GPIO 1 -> 220 ohm -> buzzer (+); buzzer (-) -> GND;
// BAT46 diode in parallel with the buzzer (cathode on +, anode on GND). No transistor.
//
// Build / upload:  pio run -e beeper_test -t upload
// Serial monitor (115200): number + Enter = plays that frequency [Hz] (0 = silence),
// "s" = sweep 200-6000 Hz, "m" = melody, "a" = automatic cycle of everything.
#include <Arduino.h>

constexpr uint8_t BUZZER_PIN = 1;

enum { N_C4 = 262, N_D4 = 294, N_E4 = 330, N_F4 = 349, N_G4 = 392, N_A4 = 440, N_B4 = 494,
       N_C5 = 523, N_D5 = 587, N_E5 = 659, N_F5 = 698, N_G5 = 784, N_A5 = 880, REST = 0 };

void beep(uint16_t f, uint16_t ms) {
  if (f) tone(BUZZER_PIN, f); else noTone(BUZZER_PIN);
  delay(ms);
  noTone(BUZZER_PIN);
  delay(15);
}

// Sweep - looking for the resonance (the loudest spot)
void sweep() {
  Serial.println("sweep 200-6000 Hz");
  for (int f = 200; f <= 6000; f += 50) {
    if (f % 500 == 0) Serial.println(f);
    tone(BUZZER_PIN, f);
    delay(60);
  }
  noTone(BUZZER_PIN);
}

// Long tones every 500 Hz so the loudest frequency can be recognised
void steps() {
  Serial.println("steps of 500 Hz (1 s each)");
  for (int f = 500; f <= 5000; f += 500) {
    Serial.println(f);
    tone(BUZZER_PIN, f);
    delay(1000);
    noTone(BUZZER_PIN);
    delay(200);
  }
}

// "Skakal pes pres oves" (Czech folk song) - a test of musical notes
void melody() {
  Serial.println("melody");
  const uint16_t n[][2] = {
    {N_C5, 250}, {N_C5, 250}, {N_C5, 250}, {N_G4, 250}, {N_E5, 250}, {N_E5, 250}, {N_E5, 500},
    {N_C5, 250}, {N_D5, 250}, {N_E5, 250}, {N_F5, 250}, {N_G5, 500}, {N_G5, 500},
  };
  for (auto &x : n) beep(x[0], x[1]);
}

// Beeps and "success"/"error" sounds for the games
void effects() {
  Serial.println("effects: pickup, success, error");
  beep(1800, 60); beep(2400, 80);
  delay(400);
  beep(N_C5, 100); beep(N_E5, 100); beep(N_G5, 100); beep(N_C5 * 2, 250);
  delay(400);
  for (int f = 400; f > 150; f -= 25) { tone(BUZZER_PIN, f); delay(20); }
  noTone(BUZZER_PIN);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("Beeper test, GPIO 6. Number=Hz, s=sweep, k=steps, m=melody, e=effects, a=all");
}

void loop() {
  if (!Serial.available()) return;
  String s = Serial.readStringUntil('\n');
  s.trim();
  if (!s.length()) return;
  if (s == "s") sweep();
  else if (s == "k") steps();
  else if (s == "m") melody();
  else if (s == "e") effects();
  else if (s == "a") { steps(); sweep(); melody(); effects(); }
  else {
    long f = s.toInt();
    if (f > 0) { Serial.printf("%ld Hz\n", f); tone(BUZZER_PIN, f); }
    else { Serial.println("silence"); noTone(BUZZER_PIN); }
  }
}
