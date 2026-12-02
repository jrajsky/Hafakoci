// Hafakoci: tamagotchi with the dog Pejsek and the cat Kocicka (Josef Capek: Povidani o pejskovi a kocicce) on a 128x128 OLED.
// Main loop: room (home.cpp, free dog behaviour pet_free.cpp) -> care menu (menu.cpp) -> scenes (scenes.cpp)
// and minigames (game_*.cpp); needs model and saving in pet_state.cpp, time and night in timekeeper.cpp. Design: docs/design-main-loop.md.
// HW: LaskaKit microESP-C3 v3.1 + OLED SH1107 128x128 (I2C, pins see pins.h)

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "games/cake/game_cake.h"
#include "games/pegs/game_pegs.h"
#include "games/yarn/game_yarn.h"
#include "games/tower/game_tower.h"
#include "games/dig/game_dig.h"
#include "games/hens/game_hens.h"
#include "games/kite/game_kite.h"
#include "games/pinball/game_pinball.h"
#include "games/scrub/game_scrub.h"
#include "games/doll/game_doll.h"
#include "games/letters/game_road3d.h"
#include "games/game_prog.h"
#include "core/sound.h"
#include "core/pins.h"
#include "core/battery.h"
#include "core/accel.h"
#include "core/tuning.h"
#include "core/energy.h"
#include "room/gfx.h"
#include "room/menu.h"
#include "room/home.h"
#include "room/room.h"
#include "room/scenes.h"
#include "room/pet_free.h"
#include "core/pet_state.h"
#include "core/timekeeper.h"
#include "sprites/ui/logo_haf.h"

constexpr uint8_t DISPLAY_OFFSET = 96;
constexpr uint32_t DEBOUNCE_MS = 20;

enum App { APP_ROOM, APP_MENU, APP_GAME, APP_SCENE, APP_NIGHT };
App app = APP_ROOM;

U8G2_SH1107_128X128_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, PIN_SCL, PIN_SDA);

void displayInit() {
  u8g2.begin();
  u8g2.sendF("ca", 0xD3, DISPLAY_OFFSET);
  u8g2.setContrast(DISP_CONTRAST);
  Wire.end();
  Wire.setBufferSize(256);                  // the road game sends by pages: control byte + 128 B in one transaction
  Wire.begin(PIN_SDA, PIN_SCL);
  u8g2.setBusClock(400000);
  Wire.setClock(400000);
}

// --- Game icons in the submenu (around the centre cx, cy) ---
void iconCake(int cx, int cy, int t) {
  cy += 2;
  u8g2.drawRFrame(cx - 12, cy + 2, 25, 11, 2);              // lower tier
  u8g2.drawRFrame(cx - 8, cy - 5, 17, 8, 2);                // upper tier
  for (int x = -6; x <= 6; x += 6) u8g2.drawPixel(cx + x, cy + 7);        // sprinkles
  u8g2.drawHLine(cx - 15, cy + 14, 31);                     // plate
  u8g2.drawBox(cx - 1, cy - 12, 2, 7);                      // candle
  int fy = cy - 15 - (t & 1);                               // the flame flickers
  u8g2.drawDisc(cx, fy + 1, 1);
  u8g2.drawTriangle(cx - 1, fy + 1, cx + 1, fy + 1, cx, fy - 3);
}

void iconLetter(int cx, int cy, int) {
  u8g2.drawRFrame(cx - 15, cy - 15, 31, 31, 6);             // "badge" as in the Letters game
  u8g2.setFont(u8g2_font_logisoso20_tr);
  u8g2.drawStr(cx - u8g2.getStrWidth("A") / 2, cy + 10, "A");
}

void iconShirt(int cx, int cy, int) {                       // shirt / T-shirt, outline
  static const int8_t P[][2] = {{-4, -10}, {-10, -8}, {-15, -1}, {-11, 2}, {-8, -2}, {-8, 11},
                                {8, 11}, {8, -2}, {11, 2}, {15, -1}, {10, -8}, {4, -10}};
  for (int i = 0; i < 11; i++) {                            // (the neck cut-out lies between the last and the first point)
    const int8_t* a = P[i]; const int8_t* b = P[i + 1];
    u8g2.drawLine(cx + a[0], cy + a[1], cx + b[0], cy + b[1]);
  }
  u8g2.drawLine(cx - 4, cy - 10, cx, cy - 6);               // neck cut-out
  u8g2.drawLine(cx, cy - 6, cx + 4, cy - 10);
  u8g2.drawVLine(cx, cy - 4, 15);                           // fastening
  u8g2.drawPixel(cx + 3, cy + 1); u8g2.drawPixel(cx + 3, cy + 7);         // buttons
}

// --- Minigames: adding one = one row (icon, start, step, step length in ms (0 = no waiting), from which stage, result) ---
struct Game {
  void (*icon)(int cx, int cy, int t);
  void (*start)();
  bool (*tick)(uint8_t pressed);
  uint32_t ms;
  uint8_t minStage;
  int (*result)();                          // 0 aborted, 1 bad ending, 2 good ending
};
bool roadTick(uint8_t) { return road3dTick(); }
const Game GAMES[] = {
  { iconCake,   cakeStart,     cakeTick,    CAKE_TICK_MS,    2, cakeResult },
  { iconLetter, road3dStart,   roadTick,    0,               2, road3dResult },
  { iconShirt,  pegsStart,  pegsTick, PEGS_TICK_MS, 2, pegsResult },
  { iconYarn,   yarnStart, yarnTick, YARN_TICK_MS, 2, yarnResult },
  { iconTower,   towerStart,     towerTick,     0,                1, towerResult },
  { iconDig,    digStart,      digTick,      0,                1, digResult },
  { iconHen,    hensStart,  hensTick,  HENS_TICK_MS,  1, hensResult },
  { iconKite,   kiteStart,     kiteTick,     KITE_TICK_MS,     1, kiteResult },
  { iconPinball,  pinballStart,    pinballTick,    PINBALL_TICK_MS,    1, pinballResult },
  { iconScrub,   scrubStart,     scrubTick,     SCRUB_TICK_MS,     1, scrubResult },
  { iconDoll, dollStart, dollTick,  DOLL_TICK_MS,  1, dollResult },
};
constexpr int N_GAMES = sizeof(GAMES) / sizeof(GAMES[0]);
const Game* game = &GAMES[0];
// Level card (game icon + 5 difficulty pips): briefly before the game and after the game when the level changed (the changed pip blinks)
int gameIdx = 0, cardMode = 0, cardOld = 0, cardBlink = -1;   // cardMode: 0 nothing, 1 before the game, 2 after the game
uint32_t cardStart = 0;

// --- Care menu ---
enum MenuId {
  MI_FEED = 1, MI_PLAY, MI_CLEAN, MI_MED, MI_BED, MI_STATUS, MI_TRICKS, MI_SOUND,
  MI_FOOD_BOWL = 20, MI_FOOD_BONE,
  MI_GAME = 100,                             // + index in GAMES
  MI_TRICK = 200,                            // + trick index
};
enum MenuKind { MK_MAIN, MK_FOOD, MK_GAMES, MK_TRICKS };
MenuKind menuKind = MK_MAIN;
bool gamesFromRoom = false;                  // games menu opened directly with the middle button: back leads to the room

uint32_t epochNow() { return timeValid() ? timeNow() : 0; }

void openMenu(MenuKind kind) {
  menuKind = kind;
  MenuItem it[MENU_MAX_ITEMS];
  int n = 0;
  bool living = pet.phase == PH_LIVING;
  switch (kind) {
    case MK_MAIN:
      it[n++] = { iconBowl, MI_FEED };
      if (pet.phase != PH_EMPTY && !petPlayBlocked()) it[n++] = { energyTired() ? iconBallSleepy : iconBall, MI_PLAY };   // also in the warning phase (joy 0 = neglect); a sick / hungry dog does not play
      if (pet.poops) it[n++] = { iconClean, MI_CLEAN };
      if (pet.sickDoses) it[n++] = { iconMedicineWait, MI_MED };   // when paused between doses it is dimmed with a countdown
      if (living && timeValid() && inBedWindow(timeNow()) && !petAsleep(timeNow())) it[n++] = { iconMoon, MI_BED };
      it[n++] = { iconHeartBig, MI_STATUS };
      if (living && pet.stage >= 2 && !petPlayBlocked()) it[n++] = { iconTricks, MI_TRICKS };
      it[n++] = { iconSpeaker, MI_SOUND };
      break;
    case MK_FOOD:
      it[n++] = { iconBowl, MI_FOOD_BOWL };
      it[n++] = { iconBone, MI_FOOD_BONE };
      break;
    case MK_GAMES:
      for (int i = 0; i < N_GAMES; i++) if (UNLOCK_ALL_GAMES || pet.stage >= GAMES[i].minStage) it[n++] = { GAMES[i].icon, MI_GAME + i, (uint8_t)(progLevel(i) + 1) };
      break;
    case MK_TRICKS: {
      void (*ic[N_TRICKS])(int, int, int) = {iconTrickSit, iconTrickLie, iconTrickFetch, iconTrickPaw};
      for (int i = 0; i < N_TRICKS; i++) if (petTrickAvailable(i)) it[n++] = { ic[i], MI_TRICK + i };
      break;
    }
  }
  int sel = 0;                               // main menu: the tile of what the bubble shows is preselected
  if (kind == MK_MAIN) {
    Need need = homeNeed();
    int want = need == NEED_SICK ? MI_MED : need == NEED_HUNGER ? MI_FEED : need == NEED_POOP ? MI_CLEAN : need == NEED_JOY ? MI_PLAY : 0;
    for (int i = 0; i < n; i++) if (it[i].id == want) sel = i;
  }
  menuOpen(it, n, sel);
  app = APP_MENU;
}

// --- Transitions between app states ---
uint32_t lastInputMs = 0;                    // last button press (the child is watching, see WATCH_MS)
bool stepsRebase = false;                    // after a minigame: steps counted during it (tilting the box) are discarded
bool liveAutoSleep = false;                  // the dog fell asleep by itself in front of the child: play the going-to-bed scene
Phase shownPhase = PH_EMPTY;                 // what is on the display (difference from pet.phase = transition scene)
uint32_t nightPeekUntil = 0;
bool displayOn = true;                      // night: display off (except a peek)
bool idleOff = false;                       // idle: display off until the box moves / a button is pressed

void applyPower() {
  static bool shown = true;
  bool on = displayOn && !idleOff;
  if (on == shown) return;
  shown = on;
  u8g2.setPowerSave(on ? 0 : 1);
}

void displayPower(bool on) {
  displayOn = on;
  applyPower();
}

bool displayShown() { return displayOn && !idleOff; }

// Brightness demo (serial B): in the room button 1 = darker, 3 = brighter, 2 = end; contrast number top left.
// Writing VCOMH (0xDB) blanks this display permanently (until a new init), so brightness changes only by contrast.
const uint8_t DEMO_LEVELS[] = {0, 1, 2, 4, 8, 12, 16, 24, 32, 47, 64, 96, 128, 160, 192, 224, 255};
constexpr int N_DEMO = sizeof DEMO_LEVELS;
int brightDemo = -1;                        // index in DEMO_LEVELS, -1 = demo not running

void demoOverlay() {
  char buf[8];
  snprintf(buf, sizeof buf, "%d", DEMO_LEVELS[brightDemo]);
  u8g2.setDrawColor(0);
  u8g2.drawBox(2, 2, 52, 28);
  u8g2.setDrawColor(1);
  u8g2.drawFrame(2, 2, 52, 28);
  u8g2.setFont(u8g2_font_logisoso20_tr);
  u8g2.drawStr(28 - u8g2.getStrWidth(buf) / 2, 26, buf);
}

void demoSet(int i) {
  brightDemo = constrain(i, 0, N_DEMO - 1);
  u8g2.setContrast(DEMO_LEVELS[brightDemo]);
  homeOverlay = demoOverlay;
  Serial.printf("brightness demo: contrast %d\n", DEMO_LEVELS[brightDemo]);
}

bool demoButtons(uint8_t p) {               // true = the press was consumed by the demo
  if (brightDemo < 0 || !p) return false;
  if (p & 0b001) demoSet(brightDemo - 1);
  else if (p & 0b100) demoSet(brightDemo + 1);
  else if (p & 0b010) { brightDemo = -1; homeOverlay = nullptr; u8g2.setContrast(DISP_CONTRAST); Serial.println("brightness demo: end"); }
  return true;
}

// Idle: IDLE_OFF_MS without a button and without motion (BMI160) => display off; motion or a button turns it on.
// Returns true when this press only lit the display (the child did not see what it did => the press is dropped).
uint32_t idleOffMs = IDLE_OFF_MS;           // i<s>: debugging, another idle time (i0 = back to IDLE_OFF_MS)

int motionWakeLsb = MOTION_WAKE_LSB;        // N<n>: debugging the motion wake threshold (N0 = back to MOTION_WAKE_LSB), logs motion in the dark
bool motionLog = false;
uint8_t wakeRun = 0;

bool idleTick(bool input) {
  static uint32_t lastActive = 0, lastPoll = 0;
  static int16_t prev[3];
  static bool havePrev = false;
  uint32_t now = millis();
  bool moved = false;
  if (now - lastPoll >= MOTION_POLL_MS) {
    lastPoll = now;
    int16_t a[3];
    if (accelReadRaw(a)) {
      int d = abs(a[0] - prev[0]) + abs(a[1] - prev[1]) + abs(a[2] - prev[2]);
      if (idleOff) {                          // dark: only stronger motion in several reads in a row turns it on
        wakeRun = havePrev && d > motionWakeLsb ? wakeRun + 1 : 0;
        moved = wakeRun >= MOTION_WAKE_N;
        if (motionLog && d > MOTION_LSB) Serial.printf("motion in the dark: %d (threshold %d, %u/%u)\n", d, motionWakeLsb, wakeRun, MOTION_WAKE_N);
      } else {
        wakeRun = 0;
        moved = havePrev && d > MOTION_LSB;
      }
      if (moved && now - lastActive > 5000) Serial.printf("display: motion %d (after %lu s of rest)\n", d, (unsigned long)((now - lastActive) / 1000));
      memcpy(prev, a, sizeof prev);
      havePrev = true;
    }
  }
  bool swallow = input && idleOff;
  if (input || moved || app == APP_NIGHT) lastActive = now;   // at night the night mode controls the display
  // In the room the dog stretches and lies down before the display goes off (display off only when it lies); after turning on it gets up and stretches.
  static bool lieAsked = false;
  static uint32_t lyingSince = 0;
  bool off = idleOff;
  if (now - lastActive <= idleOffMs) {
    off = false;
    if (lieAsked) { lieAsked = false; freeWakeUp(); }
  } else if (!idleOff) {
    bool dogFree = app == APP_ROOM && pet.phase == PH_LIVING && !pet.sickDoses;
    if (!dogFree || now - lastActive > idleOffMs + IDLE_LIE_MAX_MS) off = true;   // cannot / did not manage to lie down
    else {
      if (!lieAsked) { lieAsked = true; lyingSince = 0; freeLieDown(); Serial.println("display: idle, the dog goes to lie down"); }
      if (freeLying()) {
        if (!lyingSince) lyingSince = now;
        if (now - lyingSince >= IDLE_LIE_SHOW_MS) off = true;
      }
    }
  }
  if (off != idleOff) {
    idleOff = off;
    Serial.println(off ? "display: idle, off" : (moved ? "display: motion, on" : "display: button, on"));
    applyPower();
  }
  return swallow;
}

void startScene(SceneId id) {
  displayPower(true);
  sceneStart(id, epochNow());
  app = APP_SCENE;
}

void enterNight() {
  app = APP_NIGHT;
  nightPeekUntil = 0;
  displayPower(false);
}

// Nap = a shrunken night: the same APP_NIGHT state (display off, a press shows the sleeping dog), just a shorter peek, nothing
// opens and it ends when energy reaches 100 % (flag napActive() in energy.cpp, it is not pet.sleepSince)
bool greetAfterWake = false;                 // after waking from the nap a greeting follows
void enterNap() {
  energyNapStart();
  enterNight();
}

// What should happen when the dog rests in the room (order = priority)
void roomTransitions(bool buttonWake = false) {
  uint32_t now = epochNow();
  if (pet.phase == PH_EMPTY) {
    if (pet.goneSince == 0 || (now && !isNightTime(now) && now - pet.goneSince >= RETURN_AFTER_S) || buttonWake) { shownPhase = PH_LIVING; startScene(SC_ARRIVE); }
    return;
  }
  if (now && petAsleep(now)) {
    if (liveAutoSleep) { liveAutoSleep = false; startScene(SC_BED_AUTO); }
    else enterNight();
    return;
  }
  bool watched = millis() - lastInputMs < WATCH_MS;   // leaving and rewards play only when the child is watching
  if (pet.leaveDue && watched) { pet.leaveDue = 0; shownPhase = PH_EMPTY; startScene(SC_LEAVE); return; }
  if (pet.phase == PH_WARNING && shownPhase == PH_LIVING) { shownPhase = PH_WARNING; startScene(SC_WARN_ENTER); return; }
  if (pet.phase == PH_WARNING && petNeedsOk()) { shownPhase = PH_LIVING; startScene(SC_UNPACK); return; }
  if (pet.phase == PH_LIVING && shownPhase != PH_LIVING) shownPhase = PH_LIVING;
  if (pet.phase == PH_LIVING && watched) {
    if (pet.stageUpPending) { startScene(SC_STAGEUP); return; }
    if (!pet.sickDoses && petWalkPawsNew() > 0) { startScene(SC_WALK_REWARD); return; }
  }
  if (energyNapDue()) startScene(SC_NAP);   // energy 0 % (after a game): the dog goes to sleep, the nap starts after the scene
}

void toRoom() {
  app = APP_ROOM;
  displayPower(true);
  roomTransitions();
}

void startGame(int i, bool card = true) {
  gameIdx = i;
  game = &GAMES[i];
  app = APP_GAME;
  cardOld = progLevel(i);
  cardMode = card ? 1 : 0;
  cardStart = millis();
  if (!card) game->start();
}

void onMenuPick(int id) {
  switch (id) {
    case MI_FEED:   openMenu(MK_FOOD); return;
    case MI_PLAY:   gamesFromRoom = false; openMenu(MK_GAMES); return;
    case MI_TRICKS: openMenu(MK_TRICKS); return;
    case MI_CLEAN:  startScene(SC_CLEAN); return;
    case MI_MED:    if (pet.medWait) soundPlay(SND_BAD); else startScene(SC_MED); return;   // pause between doses: the menu stays
    case MI_BED:    startScene(SC_BED); return;
    case MI_STATUS: startScene(SC_STATUS); return;
    case MI_SOUND:  soundSetEnabled(!soundEnabled()); soundPlay(SND_SELECT); openMenu(MK_MAIN); return;
    case MI_FOOD_BOWL: startScene(petFull() ? SC_REFUSE_BOWL : SC_FEED_BOWL); return;   // a full dog refuses
    case MI_FOOD_BONE: startScene(petFull() ? SC_REFUSE_BONE : SC_FEED_BONE); return;
    default: break;
  }
  if (id >= MI_TRICK) {                        // an unknown trick can be trained only once a day (then the dog is tired)
    int i = id - MI_TRICK;
    startScene(!petTrickKnown(i) && petTrickTrainedToday(i) ? SC_TIRED : (SceneId)(SC_TRICK0 + i));
    return;
  }
  if (id >= MI_GAME) startGame(id - MI_GAME);
}

// Bits of newly pressed buttons (0 = button 1); the state is accepted only after DEBOUNCE_MS without change
uint8_t pollButtons() {
  static uint8_t stable = 0, lastRaw = 0;
  static uint32_t since = 0;
  uint8_t raw = 0;
  for (int i = 0; i < 3; i++) if (digitalRead(PIN_BTN[i]) == LOW) raw |= 1 << i;
  uint32_t now = millis();
  if (raw != lastRaw) { lastRaw = raw; since = now; }
  uint8_t pressed = 0;
  if (raw != stable && now - since >= DEBOUNCE_MS) { pressed = raw & ~stable; stable = raw; }
  return pressed;
}

// List I2C addresses (diagnostics when the display stays black): 0x3C / 0x3D = OLED
void i2cScan() {
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf("I2C: device found 0x%02X\n", a); found++; }
  }
  if (!found) Serial.println("I2C: nothing found (missing 4k7 pull-ups on SDA/SCL, or wiring?)");
}

// --- Empty battery: save, show an empty battery with a plug and deep sleep. Every minute (or by button 1)
// it wakes up and measures; it comes up for good only on a charger (see batteryBootCheck). Thresholds in tuning.h.
RTC_DATA_ATTR uint16_t batSleepMv = 0;      // voltage when falling asleep because of the battery (0 = no); survives deep sleep
uint32_t batFakeMv = 0;                     // V<mV>: debugging, a faked voltage instead of the measurement (V0 = back to measuring)
bool batCharging = false;                   // last charging estimate (updateBattery); no sleeping while charging

[[noreturn]] void batterySleep(uint32_t mv, bool show) {
  if (!batSleepMv) batSleepMv = mv;
  Serial.printf("Battery empty: %lu mV, sleep (wake in %lu s or by button 1)\n", (unsigned long)mv, (unsigned long)BAT_SLEEP_S);
  if (show) {
    u8g2.setPowerSave(0);
    for (uint32_t t = 0; t < BAT_EMPTY_SHOW_MS / 250; t++) {
      u8g2.clearBuffer();
      drawPlugBattery((128 - 25 * 5) / 2, 44, 5, t);
      u8g2.sendBuffer();
      delay(250);
    }
    u8g2.setPowerSave(1);
  }
  for (int pin : PIN_BTN) gpio_wakeup_disable((gpio_num_t)pin);   // wake from light sleep (sleepInit) does not apply here
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  gpio_num_t b1 = (gpio_num_t)PIN_BTN[0];   // button 1 (GPIO5) can wake from deep sleep (GPIO0-5 only)
  gpio_pullup_en(b1);
  gpio_pulldown_dis(b1);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_BTN[0], ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_sleep_enable_timer_wakeup((uint64_t)BAT_SLEEP_S * 1000000ULL);
  Serial.flush();
  esp_deep_sleep_start();
}

// At the start of setup(): after waking from a battery sleep without a charger fall asleep again at once (the display shows only on a press),
// after power-on with a critically empty battery show the icon right away and fall asleep
void batteryBootCheck() {
  esp_sleep_wakeup_cause_t why = esp_sleep_get_wakeup_cause();
  bool fromBatSleep = batSleepMv && (why == ESP_SLEEP_WAKEUP_TIMER || why == ESP_SLEEP_WAKEUP_GPIO);
  uint32_t mv = batteryMillivolts();
  bool charging = fromBatSleep && (mv >= BAT_RESUME_MV || mv >= batSleepMv + BAT_CHARGE_RISE_MV);
  if (mv < BAT_NONE_MV || charging || (!fromBatSleep && mv >= BAT_CRIT_MV)) {
    if (batSleepMv) Serial.printf("Battery: %lu mV, woke from the battery sleep\n", (unsigned long)mv);
    batSleepMv = 0;
    return;
  }
  bool show = !fromBatSleep || why == ESP_SLEEP_WAKEUP_GPIO;
  if (show) displayInit();
  batterySleep(mv, show);
}

// Measure the battery (the display is refreshed every second); serial gets a line only once per 30 s
void updateBattery(bool log) {
  uint32_t mv = batFakeMv ? batFakeMv : batteryMillivolts();
  BatLevel lvl = batteryLevel(mv);
  static BatLevel lastLvl = BAT_OK;
  if (lvl == BAT_LOW && lastLvl == BAT_OK && app != APP_NIGHT) soundPlay(SND_LOWBAT);   // only once on the transition
  lastLvl = lvl;
  bool chg = batCharging = batteryCharging(mv);
  homeSetBattery(mv, lvl == BAT_LOW, chg);
  if (lvl == BAT_CRIT) {
    petSave(true);
    energySave();
    soundPlay(SND_LOWBAT);
    batterySleep(mv, true);
  }
  if (!log) return;
  Serial.printf("Battery: %lu mV (~%d %%)%s\n", (unsigned long)mv, batteryPercent(mv), chg ? ", charging" : "");
}

// Steps from the BMI160 (hardware counter) => walk reward
void pollSteps() {
  static int32_t base = -1;
  int32_t c = accelStepCount();
  if (c < 0) return;
  if (base >= 0 && !stepsRebase) {             // not counted: at night, for a sick dog, outside the LIVING phase and during minigames
    uint16_t delta = (uint16_t)(c - base);
    if (delta && delta < 3000 && pet.phase == PH_LIVING && !pet.sickDoses && !pet.sleepSince && app != APP_NIGHT) petAddSteps(delta);
  }
  stepsRebase = false;
  base = c;
}

// --- Serial debugging (lines ended with Enter): see docs/design-main-loop.md ---
uint8_t injectedPress = 0;                   // b<mask>: simulated button press (1, 2, 4 = button 1, 2, 3)
uint16_t dumpEvery = 0;                      // D<n>: every n-th frame is sent as "FB <hex>" (display preview on the PC)

void showTitle();

void dumpFrame() {
  const uint8_t* b = u8g2.getBufferPtr();
  Serial.print("FB ");
  for (int i = 0; i < 2048; i++) Serial.printf("%02x", b[i]);
  Serial.println();
}

void debugCommand(const String& line) {
  if (line.isEmpty()) return;
  char c = line[0];
  long v = line.substring(1).toInt();
  uint32_t now = epochNow();
  switch (c) {
    case 'x': accelLog(); break;
    case 'k': Serial.printf("steps: chip %ld, today %u (paws %d, seen %u), finds %u\n", (long)accelStepCount(), pet.stepsToday, petPaws(), pet.pawsSeen, pet.finds); break;
    case 'q':                                 // q<n> fake steps; q0 = reset today's walk
      if (v > 0) petAddSteps(v);
      else { pet.stepsToday = 0; pet.pawsSeen = 0; pet.dayFlags &= ~(DAY_GOAL | DAY_STALE); petSave(true); }
      break;
    case 'F': pet.finds = constrain(v, 0, 999); petSave(true); break;   // number of finds on the shelf
    case 'w': {
      char buf[24] = "no time";
      if (now) timeFormat(now, buf, sizeof(buf));
      Serial.printf("[%s] %s\n", buf, petDump());
      break;
    }
    case 't': timeShift(v * 3600); Serial.printf("time shifted by %ld h\n", v); break;
    case 'c': timeSetLocal(v / 100, v % 100); break;
    case 's': pet.stage = constrain(v, 1, 3); pet.goodDays = 0; shownPhase = (Phase)pet.phase; freeSetStage(pet.stage); petSave(true); break;
    case 'h': pet.hunger = constrain(v, 0, NEED_MAX); petSave(true); break;
    case 'j': pet.joy = constrain(v, 0, NEED_MAX); petSave(true); break;
    case 'p': pet.poops = constrain(v, 0, POOP_MAX); petSave(true); break;
    case 'n': pet.sickDoses = constrain(v, 0, DOSES_MAX); petSave(true); break;
    case 'f': pet.phase = constrain(v, 0, 2); pet.leaveDue = 0; pet.neglectSec = 0; shownPhase = (Phase)pet.phase; petSave(true); break;   // phase 0 empty, 1 living, 2 warning
    case 'r': pet.tricks[0] = pet.tricks[1] = pet.tricks[3] = constrain(v, 0, TRICK_SESSIONS); petSave(true); break;   // learned tricks sit + lie + paw
    case 'I': {                               // overview of the drawn icons (3x4, cell 42x32 px) into the display dump
      void (*ic[12])(int, int, int) = {iconBowl, iconBone, iconBall, iconClean, iconMedicine, iconMoon, iconHeartBig, iconSick,
                                       iconTrickSit, iconTrickLie, iconTrickFetch, iconTrickPaw};
      u8g2.clearBuffer(); u8g2.setDrawColor(1);
      for (int i = 0; i < 12; i++) ic[i](21 + (i % 3) * 42, 16 + (i / 3) * 32, 0);
      dumpFrame();
      break;
    }
    case 'J': {                               // overview of the drawn small things (4x3, cell 32 px) into the display dump
      u8g2.clearBuffer(); u8g2.setDrawColor(1);
      drawHeart(12, 6, 2); drawHeart(36, 6, 1); drawHeart(60, 6, 0);        // full, half, empty
      drawPoop(112, 28);
      drawBowlFloor(16, 58, 3); drawBoneFloor(48, 58); drawBall(80, 48, 8);
      drawZzz(100, 36, 2); drawSparkle(16, 80, 1); drawCloud(48, 80, 0);
      drawBundle(70, 74); drawNoseWave(112, 84, 3);
      u8g2.drawFrame(8, 100, 14, 12); u8g2.drawHLine(8, 104, 14);          // box from the furniture scene
      dumpFrame();
      break;
    }
    case 'K': {                               // only the room (stage v, 1..3) without characters: night = K<v>+10 is not, door open = +20
      u8g2.clearBuffer(); u8g2.setDrawColor(1);
      roomDraw(constrain(v % 10, 1, 3), v >= 20 ? ROOM_DOOR_OPEN : v >= 10 ? ROOM_NIGHT : 0);
      dumpFrame();
      break;
    }
    case 'E':                                 // E = print energy and nap; E<n> = set energy to n % (E0 in the room = goes to sleep)
      if (line.length() > 1) energySet(v);
      Serial.printf("energy %d %% (%s), nap %s%s\n", energyPct(), energyTired() ? "tired" : "ok", napActive() ? "yes" : "no", energyNapDone() ? " (finished, waiting for a press)" : "");
      break;
    case 'g': pet.goodDays = constrain(v, 0, 9); petSave(true); break;
    case 'u': pet.neglectSec = v * 3600UL; petSave(true); break;   // neglect in hours (tests of the warning / leaving)
    case 'z': petResetAll(); shownPhase = PH_EMPTY; Serial.println("state erased"); break;
    case 'S': if (app == APP_ROOM && v >= 0 && v < SC_COUNT) startScene((SceneId)v); break;
    case 'm': soundSetEnabled(v != 0); break;
    case 'M': if (app == APP_ROOM) { gamesFromRoom = true; openMenu(MK_GAMES); } break;   // opens the games menu (like the middle button)
    case 'D': dumpEvery = v; break;
    case 'V': batFakeMv = v; Serial.printf("battery: %s\n", v ? "faked voltage" : "measuring"); break;   // V3550 = weak, V3300 = falls asleep after 10 s; after waking the real voltage is measured again
    case 'B': if (app == APP_ROOM) { int i = 0; while (i < N_DEMO - 1 && DEMO_LEVELS[i] < DISP_CONTRAST) i++; demoSet(i); } break;
    case 'N': motionWakeLsb = v > 0 ? v : MOTION_WAKE_LSB; motionLog = true; Serial.printf("wake by motion: threshold %d, %u reads in a row\n", motionWakeLsb, MOTION_WAKE_N); break;
    case 'i': idleOffMs = v > 0 ? v * 1000UL : IDLE_OFF_MS; Serial.printf("idle: %lu s\n", (unsigned long)(idleOffMs / 1000)); break;
    case 'O': u8g2.setContrast(constrain(v, 0, 255)); Serial.printf("brightness: contrast %ld\n", v); break;
    case 'Y': u8g2.sendF("ca", 0xD9, (uint8_t)v); Serial.printf("brightness: pre-charge 0x%02lx\n", v); break;
    case 'b': injectedPress |= v & 7; break;
    case 'P': dumpFrame(); break;
    case 'A': freeForce(v); break;
    case 'X': freeSetPos(abs(v), v < 0 ? -1 : 1); break;   // debugging: dog at x = |v|, v < 0 faces left; debugging: dog goes straight into mode v (index in Mode, e.g. 44 = sits down on the floor)
    case 'C': catForce(v); break;             // debugging: the stage 3 cat stands up from the chair and plays idle clip v (0 read, 1 ballet, 2 twist, 3 stretch, 4 wash, 5 sit on the floor)
    case 'T': showTitle(); dumpFrame(); break;   // title screen into the display dump
    case 'G': if (v >= 0 && v < N_GAMES) startGame(v, false); break;   // start a game directly (index v in GAMES[]: 0 cake, 1 letters, 2 pegs, 3 yarn, 4 tower, 5 dig, 6 hens, 7 kite, 8 pinball, 9 scrub, 10 doll)
    case 'Z': homeFlyNow(); break;
    case 'H': freeSocialNow(v); break;        // joint moment with the cat at the dog's next stop (H1 wave, H2 sit down, H3 ball)
    case 'W': freeHuntToMouth(); break;       // fly to the muzzle (test of the catch); fly interlude now
    case 'L': if (v >= 0) progSet(v / 10, v % 10); break;   // game level: L<game index><level 0..4>, e.g. L32 = yarn level 3, L100 = scrub level 0
    default: Serial.println("?"); break;
  }
}

void debugPoll(bool inGame = false) {     // in a game only the commands D / P (display preview); other characters belong to the game
  static String line;
  while (Serial.available()) {
    if (inGame && !line.length() && Serial.peek() != 'D' && Serial.peek() != 'P') break;
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { debugCommand(line); line = ""; }
    else if (line.length() < 24) line += ch;
  }
}

// Title screen (lettering Haf-a-koci, the dog with the cat on a fence): holds TITLE_MS from when it is shown or until a button press
constexpr uint32_t TITLE_MS = 4500;
// Copyright at the bottom of the title screen (baseline; above the capital letters are the carons)
constexpr int COPYRIGHT_Y = 125;
void drawCopyright() {
  const char* text = "© 2026 Jiří Rajský a Eliška";
  u8g2.setFont(u8g2_font_helvR08_te);         // proportional, with Czech letters; the line is 122 px wide
  u8g2.drawUTF8((128 - u8g2.getUTF8Width(text)) / 2, COPYRIGHT_Y, text);
}

void showTitle() {
  u8g2.clearBuffer();
  gfxSprite(LOGO_HAF_bits, LOGO_HAF_W, LOGO_HAF_H, 0, 0, 0, false, false);   // 128x114, below it the copyright line
  drawCopyright();
  u8g2.sendBuffer();
}

// Debugging: after the start run the game with this index in GAMES[] right away (-1 = normal start in the room)
constexpr int START_GAME = -1;

// --- Power saving (2026-11-23; before it the loop ran flat out at 160 MHz even with the display off = ~25 mA, 2-3 days) ---
// Clock: minigames 160 MHz, elsewhere 80 MHz.
void cpuClock() {
  uint32_t want = app == APP_GAME ? CPU_MHZ_GAME : CPU_MHZ_REST;
  if (getCpuFrequencyMhz() != want) setCpuFrequencyMhz(want);
}

// Light sleep with the display off: the chip sleeps and is woken by a timer (SLEEP_POLL_MS: box motion, one-second step,
// battery) or a button press. IDF would disconnect pull-ups and outputs from the pins in sleep (GPIO reset workaround), hence
// gpio_sleep_sel_dis: the used pins keep their normal configuration in sleep too.
void sleepInit() {
  for (int pin : PIN_BTN) {
    gpio_sleep_sel_dis((gpio_num_t)pin);
    gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL);   // press = zero
  }
  for (int pin : {PIN_SDA, PIN_SCL, PIN_LED, (int)SOUND_PIN}) gpio_sleep_sel_dis((gpio_num_t)pin);
  esp_sleep_enable_gpio_wakeup();
}

// Sleeping is allowed only in the room and at night with the display off, without sound and without Wi-Fi. On USB (charging, debugging) there is no sleep:
// the serial line would drop in light sleep. isConnected() is valid only with the serial port open, hence also the charging estimate
// from the voltage (USB from a charger / a computer without a terminal; otherwise USB does not even enumerate in sleep).
bool canLightSleep() {
  return !displayShown() && (app == APP_ROOM || app == APP_NIGHT) && !soundBusy() && !timeSyncBusy()
      && !HWCDC::isConnected() && !batCharging && brightDemo < 0;
}

// Nothing to do until the next step (waitMs): display off = light sleep, otherwise a short delay() so that the CPU does not spin
// (FreeRTOS puts it to sleep with a wait instruction meanwhile) and the buttons are still read at least every 10 ms.
void rest(uint32_t waitMs) {
  if (canLightSleep()) {
    esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_POLL_MS * 1000ULL);
    esp_light_sleep_start();
  } else if (waitMs > 1) delay(min<uint32_t>(waitMs - 1, 10));
}

void setup() {
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);               // green LED on GPIO4 off
  Serial.begin(115200);
  for (int pin : PIN_BTN) pinMode(pin, INPUT_PULLUP);
  batteryBootCheck();
  sleepInit();
  soundInit();
  progLoad();
  displayInit();
  showTitle();
  uint32_t titleStart = millis();
  i2cScan();
  updateBattery(true);
  accelInit();
  randomSeed(esp_random());
  timeInit();
  petLoad();
  energyLoad();
  petNapFreeze(energyNapRunning());
  while (millis() - titleStart < TITLE_MS && !pollButtons()) delay(10);
  shownPhase = (Phase)pet.phase;
  homeInit();
  Serial.printf("State: %s\n", petDump());
  if (napActive()) {
    // Power-on during a nap: the box was switched off (the dog rested), the child switched it on because it wants to play
    // => the dog wakes up. Before, the nap continued = after the title screen a black display and light sleep.
    if (esp_reset_reason() == ESP_RST_POWERON) {
      Serial.println("Energy: power-on during a nap, the dog wakes up");
      energyMorning();
      petNapFreeze(false);
      startScene(SC_WAKE);
    } else {                                // another reset (battery sleep, error): the nap continues, the sleeping dog is shown
      enterNight();
      nightPeekUntil = millis() + NAP_PEEK_S * 1000UL;
      displayPower(true);
    }
  }
  if (START_GAME >= 0 && START_GAME < N_GAMES) startGame(START_GAME, false);
}

void loop() {
  static uint32_t last = 0;
  static uint8_t pressed = 0;               // presses collected until the next step
  cpuClock();
  uint8_t fresh = pollButtons() | injectedPress;
  injectedPress = 0;
  if (fresh) lastInputMs = millis();
  if (idleTick(fresh)) fresh = 0;
  static bool wasIdleOff = false;
  if (wasIdleOff && !idleOff && app == APP_ROOM && pet.phase == PH_LIVING && !pet.sickDoses && energyBreakGreetDue())
    startScene(SC_GREET);                   // the child came back after a longer break from minigames (button or box motion): a weaker greeting
  wasIdleOff = idleOff;
  pressed |= fresh;
  if (app != APP_GAME) { debugPoll(); timePoll(); }
  else debugPoll(true);
  static uint32_t lastSec = 0;
  static uint8_t secTicks = 0;
  if (millis() - lastSec >= 1000) {
    lastSec = millis();
    updateBattery(++secTicks % 30 == 0);
    energyTick(app == APP_GAME);              // energy: drains in a minigame, otherwise recovers
    petNapFreeze(energyNapRunning());         // the neglect is not counted during a nap
    if (napActive() && pet.sleepSince) energyNapEnd();   // the bed window fell into the nap: goes straight to night
    if (timeValid()) {
      uint32_t now = timeNow();
      uint8_t ev = petUpdate(now);
      if ((ev & EV_AUTOSLEEP) && app != APP_NIGHT && pet.sleepSince && now - pet.sleepSince < 120) liveAutoSleep = true;
      if (ev & EV_WAKE) energyMorning();       // in the morning after the night the dog is rested
      if ((ev & EV_WAKE) && app == APP_NIGHT) { startScene(SC_WAKE); pressed = 0; }
      if (app != APP_GAME && app != APP_NIGHT && !pet.sleepSince) homeCallTick();   // a sleeping dog does not call
    } else if (pet.medWait) pet.medWait--;    // the pause between medicine doses runs without time too (otherwise the medicine icon would never return)
    if (app == APP_ROOM || (app != APP_GAME && secTicks % 5 == 0)) pollSteps();   // in the room every second: steps are visible at once
  }
  uint32_t now = millis();
  uint32_t stepMs = app == APP_GAME ? game->ms : app == APP_MENU ? MENU_TICK_MS : app == APP_SCENE ? SCENE_MS : app == APP_NIGHT ? 100 : homeStepMs();
  if (now - last < stepMs) { rest(stepMs - (now - last)); return; }
  last = now;
  uint8_t p = pressed;
  pressed = 0;

  switch (app) {
    case APP_GAME:
      if (cardMode) {
        uint32_t el = millis() - cardStart;
        if (cardMode == 1 ? (el > 1200 || (p && el > 300)) : el > 2400) {
          bool before = cardMode == 1;
          cardMode = 0;
          if (before) game->start(); else toRoom();
          return;
        }
        u8g2.clearBuffer();
        u8g2.setDrawColor(1);
        progDrawCard(game->icon, progLevel(gameIdx), cardMode == 2 ? cardBlink : -1, el / 200);
        u8g2.sendBuffer();
        return;
      }
      if (!game->tick(p)) {
        int r = game->result();
        energyGameEnded();
        if (r) petAddJoy(r == 2 ? JOY_GAME_WIN : JOY_GAME_LOSE);
        stepsRebase = true;
        int nl = progLevel(gameIdx);
        if (nl != cardOld) {                 // the level changed: show the card with a blinking pip
          cardMode = 2; cardStart = millis(); cardBlink = max(nl, cardOld);
          soundPlay(nl > cardOld ? SND_WIN : SND_DOWN);
        } else toRoom();
      } else if (dumpEvery) { static uint16_t n = 0; if (++n % dumpEvery == 0) dumpFrame(); }
      return;
    case APP_MENU: {
      int id = 0;
      MenuResult r = menuTick(p, &id);
      if (r == MENU_PICK) onMenuPick(id);
      else if (r == MENU_BACK) { if (menuKind == MK_MAIN || (menuKind == MK_GAMES && gamesFromRoom)) toRoom(); else openMenu(MK_MAIN); }
      else if (r == MENU_TIMEOUT) toRoom();
      else if (dumpEvery) { static uint16_t n = 0; if (++n % dumpEvery == 0) dumpFrame(); }   // D<n> in the menu too (debugging the scrolling)
      return;
    }
    case APP_SCENE:
      if (!sceneTick(p)) {
        SceneId sc = sceneCurrent();
        if (sc == SC_NAP) enterNap();
        else if (sc == SC_WAKE && greetAfterWake) {           // waking from the nap: greeting, only when living and not sick
          greetAfterWake = false;
          if (pet.phase == PH_LIVING && !pet.sickDoses) startScene(SC_GREET_NAP); else toRoom();
        } else toRoom();
      } else if (dumpEvery) { static uint16_t n = 0; if (++n % dumpEvery == 0) dumpFrame(); }
      return;
    case APP_NIGHT: {
      bool nap = napActive() && !pet.sleepSince;
      if (p) {
        if (nap && energyNapDone()) {                          // the nap finished: the first press wakes the dog
          energyNapEnd();
          greetAfterWake = true;
          startScene(SC_WAKE);
          return;
        }
        nightPeekUntil = millis() + (nap ? NAP_PEEK_S : NIGHT_PEEK_S) * 1000UL;   // in a nap the dog does not wake up, it only shows
        displayPower(true);
      }
      if (displayOn) {
        if (millis() > nightPeekUntil) { displayPower(false); return; }
        static uint16_t nt = 0;
        u8g2.clearBuffer();
        u8g2.setDrawColor(1);
        roomDraw(pet.stage, ROOM_NIGHT);
        homeDrawSleepers(nt++ / 2, true);
        u8g2.sendBuffer();
      }
      return;
    }
    case APP_ROOM:
      break;
  }
  roomTransitions();                        // a press = the child is watching: a waiting scene (reward, leaving) has priority over the menu
  if (app != APP_ROOM) return;
  if (demoButtons(p)) p = 0;
  if (p) {
    if (pet.phase == PH_EMPTY) { soundPlay(SND_CLICK); roomTransitions(true); return; }   // empty house: the button brings the inhabitant back
    bool wantGames = p & 0b010;             // middle button = games right away; a sick / hungry dog does not play => care menu
    gamesFromRoom = wantGames && !petPlayBlocked();
    soundPlay(wantGames && !gamesFromRoom ? SND_BAD : SND_CLICK);
    openMenu(gamesFromRoom ? MK_GAMES : MK_MAIN);
    return;
  }
  if (!displayShown()) return;              // display off: the room is neither stepped nor drawn (I2C into a switched-off display)
  homeStep();
  homeDraw();
  if (dumpEvery) { static uint16_t n = 0; if (++n % dumpEvery == 0) dumpFrame(); }
}
