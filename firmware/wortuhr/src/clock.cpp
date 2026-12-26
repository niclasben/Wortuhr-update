#include "clock.h"
#include "config.h"
#include "timezone.h"

#include <Arduino.h>
#include <time.h>

static bool outdated = true;  // Zeitzone wurde geaendert

void Clock::setup() {
  // SNTP merkt sich nur die Zeiger, der Text muss also bestehen bleiben.
  static char server[65];
  static char tz[40];
  strlcpy(server, Config::ntpServer.c_str(), sizeof(server));
  if (Config::autoTimezone) {
    strlcpy(tz, TZ_CENTRAL_EUROPE, sizeof(tz));
  } else {
    fixedTimezone(Config::timezone, tz, sizeof(tz));
  }
  outdated = true;
  configTime(tz, server, "pool.ntp.org", "time.cloudflare.com");
}

bool Clock::now(int& minutes) {
  // Die Umrechnung in Ortszeit ist nur einmal pro Minute noetig.
  static time_t converted = 0;
  static int result = 0;
  const time_t t = time(nullptr);
  if (t < 1700000000) return false;
  if (outdated || t / 60 != converted) {
    outdated = false;
    converted = t / 60;
    struct tm local;
    localtime_r(&t, &local);
    result = local.tm_hour * 60 + local.tm_min;
  }
  minutes = result;
  return true;
}
