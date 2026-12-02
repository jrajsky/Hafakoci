#pragma once
// Time from Wi-Fi (NTP) at start and then once a day; in between the system clock runs. Without Wi-Fi credentials (secrets.h)
// or without a connection timeValid() stays false and the main loop does not count needs and ignores the night.
#include <Arduino.h>

void timeInit();                       // sets the time zone, possibly starts the first synchronisation
void timePoll();                       // call from loop(): a non-blocking synchronisation state machine
bool timeSyncBusy();                   // Wi-Fi is running (synchronisation): the chip must not sleep
bool timeValid();
uint32_t timeNow();                    // epoch (s); meaningful only when timeValid()
int minuteOfDay(uint32_t t);           // local time in minutes since midnight
bool inBedWindow(uint32_t t);          // the "time to go to bed" window
bool isNightTime(uint32_t t);          // after the window ends until morning (the dog should be asleep)
uint32_t wakeTimeAfter(uint32_t t);    // the nearest morning waking after the moment t
void timeFormat(uint32_t t, char* buf, size_t n);   // "YYYY-MM-DD HH:MM:SS"
// debugging
void timeShift(int32_t seconds);       // shift the clock
void timeSetLocal(int hh, int mm);     // sets today's local time (and thereby makes it valid)
