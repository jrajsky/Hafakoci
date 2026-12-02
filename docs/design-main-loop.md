# Hafakoči – main game loop (tamagotchi mode)

Status: **approved 2026-10-18, logic implemented with placeholders** (see part 5). Graphics are being generated. The decided design is in part 1, the architecture in part 2,
the list of graphics with cost in part 3, open questions in part 4.

---

## 1. Design (decided)

### 1.1 Story and presentation
- The dog and the cat arrive with a bundle at an **empty little house**. No egg, no puppy.
- Only the **interior** is shown: back wall, door, window, floor at y=122. Arrival and departure through the door.
- Background (walls, furniture) **outline only** (dark fill, white lines). Only the characters are solid white,
  drawn over the furniture with a halo (`drawFrameHalo`).
- The former pet mode (walking, idle, sniffing...) = the dog's **free behaviour** in the house.

### 1.2 Stages (settling in, not growing up)
| Stage | Room | Dog / unlocked |
|---|---|---|
| 1 Newcomer | empty | shy, looks around; feed, clean, cure, put to bed |
| 2 Settled | + stove, table, bed | first tricks; minigames and walks |
| 3 At home | + pots, picture on the wall, the cat's chair | more tricks; more minigames |

The transition happens after N days of good care and is shown by a scene (the cat brings a piece of furniture). Furniture = static 1-bit images.

Minigame unlocking (`GAMES[].minStage` in `main.cpp`, as of 2026-11-26): from stage 1 Tower, Dig, Hens, Kite, Pinball, Scrub and Doll;
from stage 2 Cake, Letters, Pegs and Yarn. The temporary switch `UNLOCK_ALL_GAMES` in `tuning.h` is currently on (= all games always in the menu).

### 1.3 Needs and events
- **Hunger** (hearts): bowl or bone. **Joy** (hearts): minigames, walks, learning tricks.
- **Poop**: appears some time after a meal, several side by side. Cleaned with the stinky poop icon (originally a dustpan, changed 2026-11-24), a short funny animation.
- **Sickness**: from a poop left uncleaned for long (`POOP_SICK_AFTER_S` = 10 h of awake time); overfeeding sickness was dropped (part 6: a full dog refuses food). Sad lying dog + sickness symbol. Medicine 1–2 doses.
  Not fatal, it only counts towards neglect.
- **Walk**: steps from the BMI160 (the hardware step counter counts even while the ESP sleeps).
- **No discipline.** Instead, **learning tricks** (sit, lie down, fetch and paw = `N_TRICKS` 4; "beg" was dropped – the clip was not understandable) as progression.
- **Needs decay slowly** (kindergarten, 3–4 visits a day). All tempos in `src/core/tuning.h`.

### 1.4 Night
- Time from Wi-Fi (NTP) at start (again after every restart, the ESP clock does not survive a restart) and then once a day (`NTP_RESYNC_S`), zone `CET-1CEST,M3.5.0,M10.5.0/3` (`TZ_STRING`); in between the system time runs (deep sleep is not used, only with a flat battery, see 2.6).
- Wi-Fi credentials in the gitignored `src/core/secrets.h`.
- Without a valid time: needs do not decay, night is not handled.
- "Bedtime" window (placeholder **19:30–21:00**, wake-up **7:00**): the child puts the dog to bed with the moon icon and turns off the light.
  Otherwise the dog falls asleep by itself at the end of the window and joy drops slightly.
- At night: needs do not decay, no poops or sickness appear, OLED off, the CPU is in light sleep (not deep sleep, see 2.6). Woken by a button
  or the BMI160; the sleeping dog is shown (`NIGHT_PEEK_S` = 20 s) and then goes dark again.
- Temporarily `NIGHT_OFF` = true in `tuning.h`: no night (the sleep window is ignored, the dog does not fall asleep by itself, the day is closed at wake-up time).

### 1.5 Ending after bad care (no death)
1. After longer neglect (empty hearts, uncleaned poops, untreated sickness) the dog and the cat sit sadly at the door with a bundle = **warning**.
2. If the child takes care of them, they unpack the bundle and stay.
3. Otherwise they **leave through the door**, the room stays empty.
4. After a while or on a button press they **come back** (same scene as the beginning), starting from stage 1.
- Leaving = arrival played backwards.

### 1.6 Controls (no text)
- Icons: bowl, ball (minigames), poop (cleaning; originally a dustpan), medicine, moon, heart (status). + tricks (from stage 2) + speaker.
- Buttons **A** (GPIO5) moves, **B** (GPIO6) confirms, **C** (GPIO7) cancels. The call icon lights up when the dog needs something.

### 1.7 Persistence
NVS (`Preferences`), write only on change. On wake the elapsed time is computed from the clock (night is not counted).

---

## 2. Architecture

### 2.1 Files
| File | Role |
|---|---|
| `main.cpp` | `setup()` + `loop()`: app states `APP_ROOM/MENU/SCENE/GAME/NIGHT`, buttons, transitions (`roomTransitions()`), care menu (`openMenu()`), minigame table `GAMES[]`, battery (`updateBattery()`, `batterySleep()`), power saving (`cpuClock()`, `rest()`), serial debugging `debugCommand()`. The estimate "shrinks to ~120 lines" did not hold, today ~800 lines. |
| `pet_free.cpp/.h` | the dog's existing state machine **moved** out of `main.cpp` (`ANIMS`, `freeStep()`, `freeDraw()`, `startBehaviour()`...) = free behaviour |
| `home.cpp/.h` | the room at rest: background, the dog's free behaviour, the cat, need bubble, row of paws, low battery icon |
| `room.cpp/.h` | room drawing by stage (outlines, door, window, furniture) directly with u8g2 primitives, no generated headers |
| `pet_state.cpp/.h` | model: `PetState`, `petUpdate(now)`, NVS `petLoad/petSave` |
| `tuning.h` | **all** tempo constants (hours, probabilities, day counts) with comments |
| `timekeeper.cpp/.h` | NTP (`timeInit()`, `timePoll()`), `timeValid()`, `minuteOfDay()`, night/sleep window (`inBedWindow()`, `isNightTime()`), `wakeTimeAfter()` |
| `power.cpp/.h` | **never created**: power saving is in `main.cpp` (`canLightSleep()`, `rest()`, `batterySleep()`), battery measurement in `battery.cpp` (see 2.6) |
| `scenes.cpp/.h` | all scenes (care: feeding, cleaning, medicine, bed, trick, status; story: arrival, stage up, warning, unpacking, leaving; nap, greeting): `sceneStart(id)`, `sceneTick(pressed)`; instead of the planned `care.cpp` and `story.cpp` |
| `menu.cpp/.h` | icon menu (moved from `main.cpp`), used for the games submenu too |
| `accel.cpp` | step counter (`REG_STEP_CONF0/1`, `REG_STEP_CNT`) done; the any-motion interrupt on INT1 was not done, motion is detected by polling (`accelReadRaw()`, `idleTick()` in `main.cpp`) |
| `energy.cpp/.h` | the dog's energy and nap (part 7) |
| `secrets.h` (gitignored) + `secrets.example.h` | `WIFI_SSID`, `WIFI_PASS` |
| `debug.cpp` | **never created**: serial commands are in `debugCommand()` in `main.cpp` (see 2.8 and part 5) |

### 2.2 Main state machine
A uniform **scene** interface: a minigame = a row of the `GAMES[]` table (struct `Game`: `icon`, `start`, `tick(pressed)→bool`, `ms`, `minStage`, `result`);
care and story scenes have the same shape but their own entry: `sceneStart(SceneId, now)` + `sceneTick(pressed)→bool` in `scenes.cpp`.
App states: `APP_ROOM`, `APP_MENU`, `APP_SCENE`, `APP_GAME`, `APP_NIGHT`; the nap (part 7) is a flag inside `APP_NIGHT`.

```
            ┌──────────── BOOT: load NVS, get time (NTP), catch up elapsed ───────────────┐
            ▼
   ┌─────────────────┐  button   ┌──────────┐ B   ┌───────────────────────────┐
   │ ROOM (dog's     │──────────▶│ MENU     │────▶│ SCENE (care / story /     │
   │ free behaviour) │◀──────────│ A/B/C    │     │ games submenu → minigame) │
   └─────────────────┘  C / 12 s └──────────┘     └───────────────────────────┘
        │  ▲                                              │ tick()==false
        │  └──────────── onSceneEnd(): result → PetState, save ◀────┘
        ▼
   bedtime: manual (moon) / automatic (end of window) ──▶ NIGHT (OLED off, light sleep); idle 90 s ──▶ display off (light sleep)
```

The story phase (`PetState.phase`) controls what ROOM draws and which icons it offers:
`PH_EMPTY` (empty house, before arrival and after leaving) → `PH_LIVING` → `PH_WARNING` → `PH_EMPTY` (new cycle, one stage lower, see part 6).
The former names `MOVING_IN` and `GONE` are now just `PH_EMPTY` + `goneSince` (0 = they never came yet).
In `PH_WARNING` a scene at the door replaces the free behaviour and the menu offers care (bowl, cleaning, medicine, status, sound; the ball only when the dog is neither hungry nor sick; no tricks);
the bundle is unpacked once the needs are fine. After `GONE_AFTER_S` `leaveDue` is set and the leaving scene `SC_LEAVE` plays when the child is watching.
In `PH_EMPTY` after leaving the room is empty, any button = come back now, otherwise they return after `RETURN_AFTER_S` (12 h, not at night).

### 2.3 Calling a minigame and returning
- Menu → ball → games submenu (the existing icon grid, filtered by stage; `Game` has `minStage`; since 2026-11-14 every game has a level 0–4 from `game_prog.cpp`, a level card before the game).
- The minigame runs unchanged. When `tick()==false` the game's new `int result()` is called (0 = aborted, 1 = bad end,
  2 = good end); every game exposes one function. Joy: good end +`JOY_GAME_WIN` (10 points = 1 heart), bad +`JOY_GAME_LOSE` (3), aborted 0; after the game also `energyGameEnded()` (part 7).
- Return: the dog stays in the room where it was (replaces `petReset()`, which led it back across the edge of the display).
- The road (`road3dStart()`; today other games too) switches I2C to 800 kHz and back; light sleep does not run in a game (only in the room and at night with the display off) and deep sleep only with a critically low battery (`batterySleep()`).

### 2.4 Model and simulation (`pet_state`)
```
struct PetState {            // blob in NVS (namespace "pet"), version 3 (`petLoad()` migrates versions 1 and 2), no CRC
  uint8_t  version, stage, phase;        // stage 1..3, phase = PH_EMPTY / PH_LIVING / PH_WARNING
  uint8_t  hunger, joy;                  // in points 0..NEED_MAX (10 points = 1 heart)
  uint8_t  poops, pendingPoops;          // poops on the floor / not yet appeared
  uint8_t  sickDoses;                    // 0 = healthy, 1–2 = doses left
  uint8_t  trainedToday;                 // bits of tricks already trained today
  uint8_t  tricks[N_TRICKS];             // trainings 0..TRICK_SESSIONS (= known)
  uint8_t  goodDays, dayFlags;           // good days in the stage; DAY_BAD / DAY_CARED / DAY_GOAL / DAY_STALE
  uint8_t  stageUpPending, pawsSeen, leaveDue;
  uint16_t hungerAcc, joyAcc;            // remaining seconds to the next point
  uint16_t stepsToday, finds;            // steps since morning, finds from walks
  uint32_t poopTimer, poopAge, medWait;  // to the next poop / age of the uncleaned one / pause between medicine doses (s)
  uint32_t neglectSec;                   // accumulated neglect
  uint32_t lastTick;                     // epoch of the last catch-up
  uint32_t sleepSince;                   // epoch of going to bed (0 = awake)
  uint32_t goneSince;                    // epoch of leaving (0 = they never came yet)
};
```
(The original design also had `nextPoopAt`, `poopSickAt`, `lastSyncEpoch`, `lastStepCnt`: poops are counted by `poopTimer` / `poopAge` in seconds of awake time,
the time of the last NTP sync is in the NVS namespace `time`, the step counter base is kept by `pollSteps()` in RAM only.)
- `petUpdate(now)` steps in minutes from `lastTick` to `now`, **skips the night** (`sleepSince`..next 7:00),
  decays needs, triggers poops/sickness (a poop comes `POOP_DELAY_MIN_S`..`POOP_DELAY_MAX_S` = 1–3 h after a meal, randomly via `esp_random`; sickness after `POOP_SICK_AFTER_S` of an uncleaned poop), counts `neglectSec`; returns `PetEvent` bits.
  Capped at ~7 days (`CATCHUP_MAX_S`; so that a catch-up after a week in a drawer does not kill the room; more than that means leaving anyway).
- Without a valid time `petUpdate` is not called.
- A **good day** is evaluated on falling asleep (`evaluateDay()`; with `NIGHT_OFF` at wake-up time): at least one care action and no neglect that day ⇒ `goodDays++`. When `goodDays ≥ DAYS_TO_STAGE[stage - 1]`
  `stageUpPending` is set and the stage-up scene `SC_STAGEUP` plays when the child is watching.
- **NVS writes**: immediately on a child's action, on falling asleep, on a phase change; otherwise at most every 15 min (`lastTick`).
  Compared with the last saved blob, unchanged data is not written.

### 2.5 Time and night (`timekeeper`)
- `timeInit()` at start sets the zone and loads the time of the last sync; the **non-blocking** state machine `timePoll()` (called from `loop()`, not a FreeRTOS task):
  STA, `configTzTime(TZ_STRING, "pool.ntp.org", "time.google.com")`, timeout `WIFI_TIMEOUT_MS` = 15 s, then `WiFi.mode(WIFI_OFF)`. Meanwhile the dog behaves normally (no valid time yet).
- Resync after every start and then when `now - lastSyncEpoch > NTP_RESYNC_S` (24 h). A failure (e.g. away from home) is retried after `NTP_RETRY_S` (10 min) and then always twice as long,
  at most after `NTP_RETRY_MAX_S` (6 h; 1 h while there is no time at all), because Wi-Fi takes ~100 mA. The system time does not survive a restart (deep sleep is not used), so it always syncs after start.
- `inBedWindow(t)` 19:30–21:00, `isNightTime(t)` = after the end of the window until 7:00, `wakeTimeAfter(t)` = epoch of the nearest morning after `t` (for the end of sleep); `minuteOfDay(t)` = local time in minutes.
  With `NIGHT_OFF` both the window and the night always return false.
- `timeSyncBusy()` (Wi-Fi running) forbids light sleep.
- Wi-Fi on the ESP32-C3 + ADC: the battery is on GPIO0 (ADC1), works with Wi-Fi. Button A (GPIO5, ADC2) is read digitally, no problem.

### 2.6 Sleep and power saving (originally `power`) – an important HW limitation
**The ESP32-C3 wakes from deep sleep only from GPIO0–5.** The buttons are on GPIO5/6/7, so only
**A (GPIO5)** wakes it from deep sleep; B and C do not. BMI160 INT1 is on GPIO3 (OK). Any GPIO wakes it from light sleep.

The original design (deep sleep at night and during the day, `sleepNow()`, any-motion INT1 → GPIO3, timer to 7:00) was **not implemented** (decision in part 5).
Current state (2026-11-23, `main.cpp`, constants in `tuning.h`):
- **Display**: after `IDLE_OFF_MS` = 90 s (original design `IDLE_SLEEP_S` 90 s) without a press and without BMI160 motion it turns off (`idleTick()`: sum of 3-axis changes between reads every `MOTION_POLL_MS` = 100 ms > `MOTION_LSB`);
  in the room the dog first stretches and lies down (`freeLieDown()`). A dark display is turned on by a button (the first press is swallowed) or by stronger motion (`MOTION_WAKE_LSB` in `MOTION_WAKE_N` reads in a row).
- **CPU**: `cpuClock()` = 160 MHz in a minigame (`CPU_MHZ_GAME`), otherwise 80 MHz (`CPU_MHZ_REST`); `rest()` waits with `delay()` up to 10 ms instead of an empty loop; when `canLightSleep()`
  (display off, room or night, no sound, Wi-Fi, USB or charging) `esp_light_sleep_start()` woken after `SLEEP_POLL_MS` = 200 ms (motion check, one-second tick) or by a button.
- **Night and nap**: after waking by a button the sleeping dog is shown for `NIGHT_PEEK_S` (`NAP_PEEK_S` in a nap) and the display goes dark again.
- **Deep sleep only for a flat battery** (`battery.cpp`, `batterySleep()`): below `BAT_CRIT_MV` (3.4 V) it saves the state, shows an icon for `BAT_EMPTY_SHOW_MS` and sleeps; wakes every `BAT_SLEEP_S` = 60 s or by button 1 (GPIO5)
  and continues only when charging (`batteryBootCheck()` at the start of `setup()`, `BAT_RESUME_MV`, `BAT_CHARGE_RISE_MV`).
- Not implemented: deep sleep after longer idle, BMI160 any-motion INT1 (GPIO3; would allow longer sleeps than 200 ms).
- Flash: Wi-Fi added ~0.6–0.8 MB, hence `board_build.partitions = huge_app.csv` (done in `platformio.ini`).

### 2.7 Steps (walk)
The BMI160 step counter is enabled by `accelInit()` (`REG_STEP_CONF0/1`), read from `REG_STEP_CNT`; it runs even while the ESP sleeps. `pollSteps()` in `main.cpp` (every second in the room, every 5 s elsewhere):
`delta = (uint16_t)(STEP_CNT - base)` (`base` in RAM only; steps are not counted in a minigame, at night, for a sick dog or outside the "living here" phase) → `petAddSteps(delta)`.
Instead of the original `STEPS_PER_JOY` / `STEPS_WALK_BONUS` there is `PAW_STEPS` (200 steps = 1 paw), `WALK_PAWS` (5 paws = daily goal) and `JOY_PAW` (joy per paw), see part 6.
The "walk" scene `SC_WALK_REWARD`: the dog rolls (`ROLL`) and hearts rise above it (original idea: a joyful jump `pejsek_jump`, not used, the header was deleted 2026-11-26).
To verify on the device that it counts while carried in a pocket.

### 2.8 Changes in `main.cpp` and debugging
- **The original debug button mapping is gone (done)**: before, *any* button in pet mode opened the games menu and in the menu 1 = previous, 3 = next, 2 = select.
  Design: any button in ROOM opens the care menu (the first press only opens it, does nothing else); in the menu **A = next, B = confirm, C = back**. Today: the middle button in the room opens the games menu directly
  (`gamesFromRoom`, back returns to the room; a hungry or sick dog does not play = `petPlayBlocked()`, the care menu opens and `SND_BAD` plays), the other buttons open the main menu
  (the tile of the need from the bubble is preselected). In minigames 1/2/3 stay unchanged (left/middle/right). Three buttons for 1 s = end of game stays.
- The serial key `x` (accelerometer) stayed, debug commands were added (original design: `t<h>`, `s<n>`, `h/j/p/n`, `w`, `z` and `g` = sleep now; today `g<n>` sets good days and immediate sleep does not exist).
  The current complete list is in part 5 (`debugCommand()` in `main.cpp`).
- `petReset()`, `FLOORS[]` and crossing the display edge (`startCrossing`) are gone (no longer in the code): in the interior the dog at a wall
  uses `TURN` instead of leaving the display (leaving/arriving only through the door in scenes).
- Battery: today `battery.cpp` (measured every second); in the menu it is drawn as a gauge with 5 segments (`homeDrawBatteryGauge()`), in the room only a blinking icon with a plug on a low battery (`drawBattery()` in `home.cpp`).
  The background shift against OLED burn-in was removed 2026-11-14: the display turns off after idle (`IDLE_OFF_MS`).

### 2.9 Proposals beyond the brief (drop them if they bother)
- The cat is in the room only in scenes (cleaning, medicine, arrival/leaving, stage up) and at stage 3 sits on the chair. She does not move freely. **Changed 2026-11-24:** the cat is in the room in all stages (1–2 sits on the floor by the stove, 3 on the chair) and she and the dog react to each other: visit, ball game, imitation, a heart above them.
- Hunger ½ heart for steps (not implemented); bowl +2 hearts (`MEAL_PTS`), bone +1 heart of hunger (`SNACK_PTS`) and +0.5 joy (`SNACK_JOY`, originally +1); overfeeding (feeding at full hunger twice in a row) → chance of sickness (dropped, part 6: a full dog refuses food).
- Minigames: originally stage 2 = Cake + Pegs, stage 3 = Letters; today see 1.2 (parameter `minStage` in `GAMES[]`).
- Medicine: originally the placeholder "bleh" from `dog_bowl.h` (frames 12–17); today the cat with a spoon (`CATSPOON`) and the dog grimaces (`GRIMACE`).
- Fetch: no new clip – gallop (`dog_gallop`) to the ball, bend down (`dog_qsniff` down/up) and back with the ball drawn by code at the muzzle.
- Walk: reward = joy + 1 extra trick training.

---

## 3. List of graphics

**By hand / by code (free; furniture and the room in `room.cpp`, icons in `gfx.cpp` and `home.cpp`; the planned `tools/room_art.py` was never created)**: door, window, stove, table, bed, pots, picture, the cat's chair,
bundle (drawn over the dog's and the cat's walk), bowl, bone, ball, poop (+ flies), dustpan + brush, pill/spoon, full/empty heart,
call icon, sickness symbol, Zzz, moon, sparkles after cleaning, sad cloud above a character, all menu icons.

**Pixellab** (cost in "generations"; 1535 of 2000 left, credit $3.99; 64×64 clip = 1, 92×92 clip = 4, Pro Flash edit = 5;
estimate = clips × about 3 attempts + key frames):

| # | Animation | Character | Use | Est. gen. |
|---|---|---|---|---|
| A1 | `lie_down` (lies down from four legs) | Pejsek 4legs v3 | sleep, sickness | 12 + key frame 15 |
| A2 | `lie_sleep` (breathing, eyes closed) | 4legs v3 | night, bedtime | 8 |
| A3 | `lie_sick` (sad, shivering, sighing) | 4legs v3 | sickness | 8 + key frame 10 |
| A4 | `eat_bowl_quad` (eats from a bowl on the floor; bowl drawn by code) | 4legs v3 | feeding | 12 |
| B1 | `sit` (sit, hold, wag the tail) | 4legs v3 | trick, sad sitting at the door | 12 + key frame 15 |
| B2 | `beg` (begging) | Pejsek v1 | trick | 3 |
| B3 | `shy_look` (looks around shyly) | Pejsek v1 | stage 1 | 3 |
| B4 | `cat_sweep` (sweeps with a brush onto a dustpan) | Kocicka v1 | cleaning | 3 + key frame 10 |
| C1 | `cat_toss` / `cat_hold_nose` (throws it out of the window / holds her nose) | Kocicka v1 | funny end of cleaning | 6 |
| C2 | `eat_bone` (gnaws a bone held in the paws) | Pejsek v1 | feeding a bone | 3 + key frame 10 |
| C3 | `cat_sleep` (curled up in the corner) | Kocicka v1 | night | 3 |

Totals: **A ≈ 73**, **B ≈ 66**, **C ≈ 22** ⇒ **~160 generations** including a reserve for rerolls, i.e. ~10 % of the remaining subscription,
the ($) credit will probably not be touched. Without Pixellab these suffice: walk, idle, turn, scratch, sniff, quad, gallop, DROP/RISE,
bowl + bleh, joyful jump, cat walk/hello/jump – existing sprites (see `assets/README.md`).

**Placeholders (phase 4)**: sleeping/sick dog = `dog_down` HOLD + Zzz icon / sickness symbol; sit = the same; beg = `dog_idle`;
cleaning = cat `cat_hello` + drawn dustpan; feeding = `dog_qsniff` with a drawn bowl. New graphics are then just swapped into the tables (today most are replaced by final clips, see "Graphics status" and `assets/README.md`).

---

## 4. Open questions
1. **Furniture after leaving**: keep it or empty the room? I recommend emptying (the arrival is "the same scene as at the beginning", starting from stage 1).
2. **Days and neglect**: days of good care per stage up (proposal 1→2: 2 days, 2→3: 4 days); neglect until warning (proposal 18 h of awake time) and until leaving (another 24 h); return after 12 h or on A.
3. **Daytime sleep** after 90 s without a press (see 2.6) – agree? And confirm that only A (GPIO5) and motion may wake it.
4. The sleep window 19:30–21:00 and wake-up 7:00 are placeholders from the brief so far (and `NIGHT_OFF` is temporarily on, see 1.4).

(Status 2026-11-26: questions 1–3 are decided in part 5; question 3 turned out differently than proposed: there is no deep sleep during the day, the display turns off after 90 s and the CPU light-sleeps, see 2.6.)

---

## 5. Decisions of 2026-10-18 and implementation status

Decided: after leaving the house is **emptied** (stage 1, the animals come again with a bundle); days and neglect times as proposed
(2 / 4 days, warning 18 h, leaving +24 h, return after 12 h or on a button, all in `tuning.h`); **power saving is not handled for now**:
no sleeping during the day and **no deep sleep** (night = OLED off, the device keeps running and every button shows the sleeping dog for 20 s,
at 7:00 it wakes by itself; deep sleep will be added to `power.cpp` when it comes to that). **Changed 2026-11-23:** power saving came differently and `power.cpp` was never created,
see 2.6 (display off after 90 s, 80 MHz, light sleep); deep sleep stayed only for a flat battery. Graphics: generate everything from the list A+B+C, more is fine.

Implemented (placeholders = existing sprites + drawn additions): model and simulation with catch-up and NVS (`pet_state.cpp`), time over NTP
(`timekeeper.cpp`; **without `src/core/secrets.h` with Wi-Fi credentials no time is obtained and needs do not decay**), room by stage (`room.cpp`), free behaviour
(`pet_free.cpp`), care menu (`menu.cpp`) and scenes (`scenes.cpp`), night/waking, warning/leaving/return, steps from the BMI160, minigame result → joy.

Debugging over serial (lines + Enter, at most 24 characters; in a minigame only `D` and `P` work, other characters belong to the game; code in `debugCommand()` in `main.cpp`):
- state and time: `w` state, `t<h>` shift the clock by h hours (catch-up test), `c<hhmm>` set the time, `s<n>` stage, `h/j<n>` hunger/joy in points, `p<n>` poops, `n<n>` medicine doses,
  `g<n>` good days, `u<h>` neglect in hours, `f<n>` phase (0 empty, 1 living, 2 warning; resets neglect), `r<n>` learned tricks sit + lie down + paw (0–3), `z` erase the state;
- scenes, menu, games: `S<id>` start a scene (`SceneId` in `scenes.h`, only in the room), `M` open the games menu, `G<n>` start a game directly (index in `GAMES[]`), `L<game><level>` set a game's level (e.g. `L34` = Yarn level 4),
  `b<mask 1|2|4>` simulated button press, `m<0|1>` sound;
- steps and sensor: `q<n>` fake steps (`q0` reset today's walk), `F<n>` number of finds, `k` print steps, `x` print accelerometer;
- energy and battery: `E` print energy, `E<n>` set energy (`E0` in the room = goes to sleep), `V<mV>` fake battery voltage (`V3550` low, `V3300` sleeps after 10 s, `V0` back to measuring);
- display: `P` one frame, `D<n>` every n-th frame of a scene / menu / game, `T` title screen, `I` / `J` overview of drawn icons / small items, `K<v>` room only (stage v, +10 night, +20 door open),
  `B` brightness demo, `O<n>` contrast, `Y<n>` pre-charge, `i<s>` time to display off (`i0` = default), `N<n>` motion wake threshold;
- dog and cat: `A<n>` the dog switches to mode n (index in `Mode`), `X<n>` the dog at x = |n| (n < 0 facing left), `C<n>` the cat plays clip n, `H<n>` a joint moment with the cat, `Z` fly now, `W` fly to the muzzle.
Display preview without a camera: `~/.platformio/penv/bin/python tools/board/screen.py -o /tmp/a.png -c "S5" -c "D4" -t 6` (PNG from `FB` lines).


### Graphics status (2026-10-18, evening)
The clips from part 3 are converted and wired (see `assets/README.md`): sleeping dog + cat at night (the cat comes through the door and curls up on the left, in the morning gets up and leaves), the sick dog lies and breathes (`LSICK`) until cured, bedtime/waking with lying down, feeding from a bowl and a bone, cleaning (nose, sweeping), tricks sit/lie down, shy looking around at stage 1. The "beg" trick was dropped, the third one is "lie down".
Title screen (logo) at start `TITLE_MS` = 4.5 s, a button skips it (`showTitle()`). Placeholders left: arrival/leaving/warning/new furniture (bundle and box drawn by code), fetch, walk reward.

Caution: shifting the clock (`t`, `c`) runs the catch-up and may send the dog into warning / away (loss of a stage); after a test restore the state with the commands `s`, `r`, `f`, `h`, `j`, `p`. Connecting over serial (DTR) restarts the device and the time is synced again from NTP.


---

## 6. Changes after the review of 2026-11-13 (playability for a 5-year-old, walks)

All approved by the user; constants in `tuning.h`. Where it differs from parts 1–5, this part applies.

**Loop fixes**
- `NIGHT_OFF`: the day is closed at wake-up time (otherwise good days were never evaluated and the stage never advanced).
- The leaving, new furniture and walk reward scenes play only when the child is watching (a button press less than `WATCH_MS` = 20 s ago;
  a press in the room with a pending scene starts it instead of the menu). Warning and unpacking play immediately.
- An uncleaned poop = sickness only after 10 h of awake time (before 4 h: every kindergarten day ended in sickness and could not be "good").
- Leaving costs only one stage; tricks and finds stay (before everything was erased, a long weekend was enough).

**Clarity**
- The call bubble shows in the warning too (shows what is missing to unpack the bundle).
- A full dog (hunger ≥ `FULL_PTS`) refuses food – grimaces (`SC_REFUSE_BOWL/BONE`); overfeeding sickness dropped.
- The main menu has the tile of the need from the bubble preselected.
- The ball (games) is in the menu from stage 1 (today Tower, Dig, Hens, Kite, Pinball, Scrub, Doll); so joy can always be raised.
- Pause between medicine doses 3 min (before 20).
- Status: stage = door / bed / picture instead of dots; a row of walk paws.
- The battery is not drawn in the room (only on a low battery an icon blinks top-left), the menu has a 5-segment gauge at the top without text (`homeDrawBatteryGauge()`). The row of paws in the room is at the top only when the dog asks for a walk or within 10 s (`WALK_SHOW_MS`) of new steps.

**Playability**
- A sick or hungry (< 1 heart) dog does not play or train: the games and tricks tiles disappear, the middle button
  opens the care menu (sound `SND_BAD`).
- Joy is more expensive: win +1 heart, loss +0.3, bone +0.5.
- An unknown trick can be trained once a day (the icon then dims with a checkerboard, selecting it = the dog yawns, `SC_TIRED`);
  learned ones can be performed any time.

**Walk (steps from the BMI160)**
- `PAW_STEPS` (200) steps = 1 paw, daily goal `WALK_PAWS` (5) paws. The row of paws (`homeDrawWalkTrail()`, 5 paws, unfilled = ghost, the current one fills from the bottom) is at the top of the room (see above) and in the status.
- A poop due within an hour shows a bubble with a paw ("wants out", no beeping). Every walked paw takes care of one
  pending poop outside.
- After returning (first press) a scene: new paws appear, the dog rolls, +`JOY_PAW` joy per paw. When the goal is reached
  it puts down a find (bone / ball / stick), which then lies on the shelf under the window (`pet.finds`, 8 fit), and each trick can be
  trained once more that day. Unseen paws wait for the scene even overnight.
- Steps are not counted during minigames (tilting), at night, for a sick dog and outside the "living here" phase.
- Debugging: `q<n>` steps, `q0` reset today's walk, `F<n>` number of finds, `k` print.


---

## 7. Tiredness and nap (limiting long play, design and implementation 2026-11-20)

Goal: the child has a reason to put the toy down after a while. No text and no feeling of punishment: the dog gets tired from playing and must sleep;
putting it down is rewarded. Approved by the user: 20 min of games, 60 min nap, only minigames drain, no daily cap for now.

**The dog's energy** (`energy`, 0–100 %, in NVS)
- Drained **only by minigames** (time in `APP_GAME` including the level card): full energy = `PLAY_DRAIN_MIN` = 20 min of play.
- Outside minigames (room, menu, scenes, display off, walk) it recovers at 100 % per `NAP_RECOVER_MIN` = 60 min.
- Always 100 % in the morning after the night. Neither a restart nor a flat battery recharges it (NVS; with a valid NTP time the time between
  restarts counts too, without it the saved value continues).

**What the child sees**
- Below `TIRED_PCT` (30 %): the dog in the room yawns more often (`YAWN`, `SADIDLE`), the games tile in the menu shows a sleepy ball (with a "z").
- At 0 %: the running game is **not interrupted**, it plays to its end (Yarn: the next win ends the game instead of another
  maze). After the game a "goes to sleep" scene: yawns, stretches, lies down in the bed (like `SC_BED`), the cat may curl up next to it,
  the display goes dark.
- **Nap** = a smaller night: a button shows the sleeping dog for 5 s (it does not wake; the cat may raise her head, a quiet "shh"),
  the menu and games cannot be opened. Poking does not disturb the recovery, it just brings nothing. Lasts until the energy grows back to 100 % (60 min).
- The nap does not stop needs (hunger, poops go on), but neglect during it does not trigger the warning. If the bedtime window
  falls into the nap, it goes straight into the night.

**Reward for putting it down**
- The first press after the nap: waking (`STRETCH` + `YAWN`), then a joyful greeting (`celebrate.cpp`), a "looked forward to you" joy bonus,
  occasionally a find for the shelf (`finds`). A weaker greeting also after a normal break of over 20 min without games.

**Between minigames**: when energy drops below `TIRED_PCT` during the day, the middle button in the room still opens the games (only
  a sleepy icon); blocking comes only at 0 %. A hungry / sick dog still follows `petPlayBlocked()`.

**For parents**: constants `PLAY_DRAIN_MIN`, `NAP_RECOVER_MIN`, `TIRED_PCT` and the switch `NAP_OFF` in `tuning.h`; over serial
`E<n>` sets the energy, `E` prints the state. No secret button combination (the child would find it).

**Implementation (2026-11-20)**
- `src/core/energy.cpp/.h`: energy as a float 0–100 %, `energyTick(playing)` once a second from `loop()` (in `APP_GAME` drains `100 / PLAY_DRAIN_MIN`,
  otherwise recovers), NVS namespace `energy` (energy, nap flag, save epoch), written after a 5 % change, at nap start/end,
  at the end of a game and before switching off on a flat battery. After a restart (once there is a valid time) the recovery for the off time is caught up.
- The nap = **a flag inside `APP_NIGHT`** (`napActive()` and `!pet.sleepSince`), no new app state; drawing the sleeping dog and the peek are
  shared with the night, only the peek lasts `NAP_PEEK_S` and after recovering to 100 % the first press starts `SC_WAKE` and then `SC_GREET_NAP`. The menu and games
  cannot be opened in it. A reset during a nap continues it (the sleeping dog shows for `NAP_PEEK_S`); only a power cycle (`ESP_RST_POWERON` in `setup()`) wakes the dog (`energyMorning()` + `SC_WAKE`, no greeting). If the bedtime window falls into it, the flag is cleared and the normal night applies
  (in the morning `energyMorning()` = 100 %).
- Start: `roomTransitions()` (after the end of a game and after the level card, also on `E0`) at 0 % energy starts `SC_NAP` (yawn, walk to the bed, kneel,
  stretch, lie down = code `sBed`, the cat curls up), after the scene `enterNap()`. Neglect: `petNapFreeze()` in `pet_state.cpp`
  – while the nap runs, `tickAwake()` does not increase `neglectSec` nor set `DAY_BAD` (needs keep decaying). After recovering to 100 %, while the dog
  waits for a press, neglect counts normally again.
- Weaker greeting (`SC_GREET`, `BREAK_JOY`): starts when the display lights up after idle (**by a button or by moving the box**, not only a press –
  the child usually picks the box up first), in the room, the dog is alive and not sick, `BREAK_GREET_MIN` has passed since the last minigame and there was at least one game since the last
  greeting (time in `millis()`, not counted after a restart).
- Greeting after the nap (`SC_GREET_NAP`): `NAP_JOY` joy and with a chance of `NAP_FIND_PCT` a find (`pet.finds`); only when the dog is alive and not sick.
- Yarn: at `energyPct() == 0` the next win ends the game (the code gives only `MAZES` = 3 mazes per game anyway).
- Constants `PLAY_DRAIN_MIN`, `NAP_RECOVER_MIN`, `TIRED_PCT`, `NAP_PEEK_S`, `NAP_JOY`, `NAP_FIND_PCT`, `BREAK_GREET_MIN`, `BREAK_JOY`, switch `NAP_OFF` in `tuning.h`.
  Serial `E` prints the state, `E<n>` sets the energy (`E0` in the room = goes to sleep, `E100` during a nap = it ended and waits for a press).
