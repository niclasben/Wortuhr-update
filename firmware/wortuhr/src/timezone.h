#pragma once
#include <stdio.h>
#include <stddef.h>

// Mitteleuropa (DE/CH/AT): Sommerzeit vom letzten Sonntag im Maerz bis zum letzten Sonntag im Oktober.
#define TZ_CENTRAL_EUROPE "CET-1CEST,M3.5.0,M10.5.0/3"

// POSIX zaehlt umgekehrt: UTC+1 heisst dort "UTC-1".
inline void fixedTimezone(int seconds, char* out, size_t size) {
  const int minutes = (seconds < 0 ? -seconds : seconds) / 60;
  snprintf(out, size, "UTC%c%d:%02d", seconds < 0 ? '+' : '-', minutes / 60, minutes % 60);
}

inline bool isNight(int now, int start, int end) {
  if (start == end) return false;
  return start < end ? (now >= start && now < end) : (now >= start || now < end);
}
