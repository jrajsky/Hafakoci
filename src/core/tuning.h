#pragma once
// All tempos and times of the main loop in one place (tuned on the device). Times are in seconds of AWAKE time
// (nothing is counted at night), need points: 10 points = 1 heart.
#include <Arduino.h>

// --- Temporary debug switches ---
constexpr bool NIGHT_OFF         = true;             // true = no night: the dog never falls asleep by itself, no "time to go to bed" window
constexpr bool UNLOCK_ALL_GAMES  = true;             // true = all minigames are in the games menu regardless of stage

constexpr bool NAP_OFF           = false;            // true = the tiredness and nap mechanism is off (energy never drains)

// --- Needs ---
constexpr int HEARTS         = 4;                    // hearts for hunger and for joy
constexpr int PTS_PER_HEART  = 10;
constexpr int NEED_MAX       = HEARTS * PTS_PER_HEART;
constexpr uint32_t HUNGER_SEC_PER_PT = 1800;         // 1 heart of hunger per 5 h of awake time
constexpr uint32_t JOY_SEC_PER_PT    = 2160;         // 1 heart of joy per 6 h
constexpr int MEAL_PTS       = 20;                   // bowl = 2 hearts of hunger
constexpr int SNACK_PTS      = 10;                   // bone = 1 heart of hunger ...
constexpr int SNACK_JOY      = 5;                    // ... and half a heart of joy
constexpr int FULL_PTS       = 36;                   // at hunger >= this the dog is full and refuses food (no overfeeding sickness)

// --- Poop and sickness ---
constexpr uint32_t POOP_DELAY_MIN_S = 1 * 3600;      // the poop appears 1-3 h after food
constexpr uint32_t POOP_DELAY_MAX_S = 3 * 3600;
constexpr int      POOP_MAX         = 3;
constexpr uint32_t POOP_SICK_AFTER_S = 10 * 3600;    // an uncleaned poop for this long => the dog gets sick (longer than a day in kindergarten)
constexpr int      DOSES_MAX        = 2;             // the sickness is cured by 1 to 2 doses
constexpr uint32_t MED_GAP_S        = 3 * 60;        // a short pause between doses (the medicine icon goes dark with a countdown)

// --- Neglect and leaving ---
constexpr int      NEGLECT_POOPS     = 2;            // this many poops = neglect
constexpr uint32_t WARN_AFTER_S      = 18 * 3600;    // neglect => warning (sad at the door)
constexpr uint32_t GONE_AFTER_S      = 42 * 3600;    // ... and after another 24 h they leave
constexpr uint32_t RETURN_AFTER_S    = 12 * 3600;    // after leaving they come back (or on a button press)
constexpr int      OK_HUNGER_PTS     = 10;           // unpacking the bundle: hunger at least 1 heart, no poop, healthy;
                                                     // below this value (or sick) the dog does not play and does not train
constexpr uint32_t WATCH_MS          = 20000;        // "the child is watching" = a button press less than this long ago; only then
                                                     // the reward and leaving scenes play (new furniture, walk, leaving)

// --- Stages ---
constexpr int DAYS_TO_STAGE[2] = {2, 4};             // good days for the transition 1->2 and 2->3

// --- Night and time ---
constexpr int BED_FROM_MIN = 19 * 60 + 30;           // the "time to go to bed" window (placeholder)
constexpr int BED_TO_MIN   = 21 * 60;                // at this time the dog falls asleep by itself
constexpr int WAKE_MIN     = 7 * 60;                 // wakes up in the morning
constexpr int AUTO_SLEEP_JOY_PENALTY = 10;           // falls asleep by itself => joy -1 heart
constexpr uint32_t NIGHT_PEEK_S = 20;                // a button press at night shows the sleeping dog for this long
constexpr uint32_t BED_DARK_AFTER_TICKS = 40;        // the going-to-bed scene turns the display off after this many steps
constexpr uint32_t CATCHUP_MAX_S = 7UL * 24 * 3600;  // the most time that is caught up after a long switch-off
#define TZ_STRING "CET-1CEST,M3.5.0,M10.5.0/3"
constexpr uint32_t NTP_RESYNC_S = 24 * 3600;
constexpr uint32_t WIFI_TIMEOUT_MS = 15000;
constexpr uint32_t NTP_RETRY_S = 10 * 60;            // after a failure try again soon, then after 2x, 4x ... longer
constexpr uint32_t NTP_RETRY_MAX_S = 6 * 3600;       // ... at most this long (the time is already valid, it is only a daily refinement)
constexpr uint32_t NTP_RETRY_NOTIME_S = 3600;        // ... at most this long while there is no time at all (needs stand still)

// --- Joy ---
constexpr int JOY_GAME_WIN  = 10;                    // good ending of a minigame
constexpr int JOY_GAME_LOSE = 3;                     // bad ending
constexpr int JOY_TRAIN     = 5;                     // one trick training
constexpr int JOY_SHOW      = 2;                     // showing off a learned trick
constexpr int TRICK_SESSIONS = 3;                    // trainings until the trick is learned

// --- The dog's energy: tiredness from minigames and the nap (docs/design-main-loop.md part 7) ---
constexpr uint32_t PLAY_DRAIN_MIN  = 20;             // full energy is used up in this many minutes of minigames (time in APP_GAME)
constexpr uint32_t NAP_RECOVER_MIN = 60;             // outside minigames 100 % is recovered in this many minutes (the nap lasts until full)
constexpr int      TIRED_PCT       = 30;             // below this: the dog yawns more often in the room, the ball in the menu is sleepy
constexpr uint32_t NAP_PEEK_S      = 5;              // a button press during the nap shows the sleeping dog for this long
constexpr int      NAP_JOY         = 5;              // joy for waking from the nap (5 = half a heart)
constexpr int      NAP_FIND_PCT    = 15;             // chance of a find on the shelf after the nap
constexpr uint32_t BREAK_GREET_MIN = 20;             // a weaker greeting when the child returns this many minutes after the last minigame
constexpr int      BREAK_JOY       = 2;              // joy for this weaker greeting

// --- Walk (steps from the BMI160) ---
constexpr int PAW_STEPS     = 200;                   // this many steps = one paw
constexpr int WALK_PAWS     = 5;                     // daily goal in paws (5 x 200 = 1000 steps); reaching it = a find on the shelf
                                                     // and every trick can be trained one more time that day
constexpr int JOY_PAW       = 3;                     // joy for each paw (credited in the scene after the return)
constexpr uint32_t WALK_CALL_S = 3600;               // a poop within an hour => a bubble with a paw "I want out"; a paw of steps settles it outside
constexpr int FINDS_SHOWN   = 8;                     // this many finds fit on the shelf in the room

// --- Calling and saving ---
constexpr int      CALL_HUNGER_PTS = 10;             // the dog calls when hunger <= 1 heart
constexpr int      CALL_JOY_PTS    = 10;
constexpr uint32_t CALL_BEEP_MS    = 90000;
constexpr uint32_t SAVE_PERIOD_S   = 15 * 60;        // otherwise NVS is written only on a change (child's action, phase)
constexpr uint32_t MENU_IDLE_MS    = 12000;

// --- Battery (voltage V_BATT in mV, measured every second) ---
constexpr uint32_t BAT_NONE_MV        = 3000;        // below this the measurement makes no sense (no ADC jumper / USB only) = ignore
constexpr uint32_t BAT_LOW_MV         = 3600;        // ~15 %: in the room a battery icon with a plug blinks + one beep
constexpr uint32_t BAT_LOW_CLEAR_MV   = 3700;        // the warning disappears only above this (hysteresis, e.g. after plugging in a charger)
constexpr uint32_t BAT_CRIT_MV        = 3400;        // ~5 %: save the state, show a big icon and deep sleep
constexpr uint8_t  BAT_CONFIRM_S      = 10;          // this many seconds in a row below the threshold before the state changes (measurement noise)
constexpr uint32_t BAT_SLEEP_S        = 60;          // in the battery sleep it wakes up this often and measures
constexpr uint32_t BAT_RESUME_MV      = 3800;        // wake up for good above this voltage ...
constexpr uint32_t BAT_CHARGE_RISE_MV = 150;         // ... or when the voltage has risen by at least this much since falling asleep (charging)
constexpr uint8_t  BAT_CHG_WIN_S      = 40;          // window for estimating charging from the voltage course (the board has no charge-status pin)
constexpr uint32_t BAT_CHG_RISE_MV    = 60;          // voltage above the window minimum by this much = a charger plugged in
constexpr uint32_t BAT_CHG_DROP_MV    = 50;          // voltage below the window maximum by this much = the charger unplugged
constexpr uint32_t BAT_EMPTY_SHOW_MS  = 3000;        // how long the big icon is shown before falling asleep

// --- Display: brightness and switching off when idle (a button press or box motion from the BMI160 turns it on) ---
constexpr uint8_t  DISP_CONTRAST      = 0;           // brightness = contrast 0..255 (chosen in demo B; even 0 is well readable,
                                                     // the u8g2 default is 47)
constexpr uint32_t IDLE_OFF_MS        = 90000;       // this long without a button and without motion => display off (was 3 min)
constexpr uint32_t IDLE_LIE_SHOW_MS   = 1500;        // the dog lies down before the display goes off: it is visible lying for this long
constexpr uint32_t IDLE_LIE_MAX_MS    = 30000;       // if it does not lie down by then (a long animation), the display goes off anyway
constexpr int      FLY_MIN_S = 90, FLY_MAX_S = 300;  // fly interlude: after how long (s, random in the range) the next one arrives; only with the display on
constexpr uint32_t MOTION_POLL_MS     = 100;         // how often the accelerometer is read
constexpr int      MOTION_LSB         = 820;         // sum of changes of the 3 axes between reads above this (~0.05 g) = motion (keeps the display on)
constexpr int      MOTION_WAKE_LSB    = 3300;        // a display that is off is turned on only by stronger motion (~0.2 g) ...
constexpr uint8_t  MOTION_WAKE_N      = 2;           // ... in this many reads in a row (a shaking table or walking past does not turn it on)

// --- Power saving (battery 1500 mAh; before the change on 2026-11-23 it lasted 2-3 days = ~25 mA continuously) ---
constexpr uint32_t CPU_MHZ_GAME  = 160;              // minigames (physics, 3D, fast sending) need the full clock
constexpr uint32_t CPU_MHZ_REST  = 80;               // room, menu, scenes, night (min. 80: Wi-Fi and the APB bus)
constexpr uint32_t SLEEP_POLL_MS = 200;              // display off: light sleep, the chip wakes this often and measures motion
