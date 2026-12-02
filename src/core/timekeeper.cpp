#include "core/timekeeper.h"
#include "core/tuning.h"
#include <WiFi.h>
#include <esp_sntp.h>
#include <Preferences.h>
#include <sys/time.h>
#include <time.h>

#if __has_include("secrets.h")
#include "core/secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASS ""
#endif

namespace {

enum SyncState { S_IDLE, S_WIFI, S_NTP };
SyncState syncState = S_IDLE;
uint32_t syncStartMs = 0;
uint32_t lastSyncEpoch = 0;                 // last successful synchronisation (NVS, so that it does not synchronise needlessly after a restart)
uint32_t retryAtMs = 0;
bool bootSync = true;                       // after the start it always synchronises (the ESP clock does not run through a restart)

bool epochValid(time_t t) { return t > 1700000000; }   // after November 2023

void stopWifi() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

// Failure (e.g. away from home): the next try after NTP_RETRY_S, then each time after double up to NTP_RETRY_MAX_S
// (Wi-Fi draws ~100 mA; trying every 10 min would drain the battery more than the whole rest of the box asleep)
uint8_t failCount = 0;
void syncFailed(uint32_t ms, const char* why) {
  stopWifi(); syncState = S_IDLE; bootSync = false;
  uint32_t cap = epochValid(time(nullptr)) ? NTP_RETRY_MAX_S : NTP_RETRY_NOTIME_S;
  uint32_t s = min<uint32_t>(NTP_RETRY_S << min<uint8_t>(failCount, 8), cap);
  if (failCount < 255) failCount++;
  retryAtMs = ms + s * 1000UL;
  Serial.printf("Time: %s, next try in %lu min\n", why, (unsigned long)(s / 60));
}

}  // namespace

void timeInit() {
  setenv("TZ", TZ_STRING, 1);
  tzset();
  Preferences p;
  p.begin("time", true);
  lastSyncEpoch = p.getUInt("sync", 0);
  p.end();
}

bool timeSyncBusy() { return syncState != S_IDLE; }
bool timeValid() { return epochValid(time(nullptr)); }
uint32_t timeNow() { return (uint32_t)time(nullptr); }

void timePoll() {
  uint32_t ms = millis();
  switch (syncState) {
    case S_IDLE: {
      if ((int32_t)(ms - retryAtMs) < 0 || strlen(WIFI_SSID) == 0) return;
      bool due = bootSync || !timeValid() || (timeNow() - lastSyncEpoch > NTP_RESYNC_S);
      if (!due) return;
      WiFi.mode(WIFI_STA);
      WiFi.begin(WIFI_SSID, WIFI_PASS);
      syncState = S_WIFI;
      syncStartMs = ms;
      Serial.println("Time: connecting Wi-Fi");
      break;
    }
    case S_WIFI:
      if (WiFi.status() == WL_CONNECTED) {
        configTzTime(TZ_STRING, "pool.ntp.org", "time.google.com");
        syncState = S_NTP;
        syncStartMs = ms;
      } else if (ms - syncStartMs > WIFI_TIMEOUT_MS) {
        syncFailed(ms, "Wi-Fi did not connect");
      }
      break;
    case S_NTP:
      if (epochValid(time(nullptr)) && sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
        lastSyncEpoch = timeNow();
        Preferences p;
        p.begin("time", false);
        p.putUInt("sync", lastSyncEpoch);
        p.end();
        char buf[24]; timeFormat(lastSyncEpoch, buf, sizeof(buf));
        Serial.printf("Time: synchronised, %s\n", buf);
        stopWifi(); syncState = S_IDLE; bootSync = false; failCount = 0;
      } else if (ms - syncStartMs > WIFI_TIMEOUT_MS) {
        syncFailed(ms, "NTP did not respond");
      }
      break;
  }
}

int minuteOfDay(uint32_t t) {
  time_t tt = t;
  struct tm tm;
  localtime_r(&tt, &tm);
  return tm.tm_hour * 60 + tm.tm_min;
}

bool inBedWindow(uint32_t t) {
  if (NIGHT_OFF) return false;
  int m = minuteOfDay(t);
  return m >= BED_FROM_MIN && m < BED_TO_MIN;
}

bool isNightTime(uint32_t t) {
  if (NIGHT_OFF) return false;
  int m = minuteOfDay(t);
  return m >= BED_TO_MIN || m < WAKE_MIN;
}

uint32_t wakeTimeAfter(uint32_t t) {
  time_t tt = t;
  struct tm tm;
  localtime_r(&tt, &tm);
  tm.tm_hour = WAKE_MIN / 60; tm.tm_min = WAKE_MIN % 60; tm.tm_sec = 0; tm.tm_isdst = -1;
  time_t w = mktime(&tm);
  if (w <= tt) { tm.tm_mday++; tm.tm_isdst = -1; w = mktime(&tm); }
  return (uint32_t)w;
}

void timeFormat(uint32_t t, char* buf, size_t n) {
  time_t tt = t;
  struct tm tm;
  localtime_r(&tt, &tm);
  strftime(buf, n, "%Y-%m-%d %H:%M:%S", &tm);
}

void timeShift(int32_t seconds) {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  tv.tv_sec += seconds;
  settimeofday(&tv, nullptr);
}

void timeSetLocal(int hh, int mm) {
  time_t now = time(nullptr);
  struct tm tm;
  if (!epochValid(now)) { memset(&tm, 0, sizeof(tm)); tm.tm_year = 126; tm.tm_mon = 0; tm.tm_mday = 1; }   // 2026-01-01
  else localtime_r(&now, &tm);
  tm.tm_hour = hh; tm.tm_min = mm; tm.tm_sec = 0; tm.tm_isdst = -1;
  struct timeval tv = { mktime(&tm), 0 };
  settimeofday(&tv, nullptr);
}
