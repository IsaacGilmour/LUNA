#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef HOST_TEST
#include <time.h>
#else
#include <pebble.h>
#endif

enum { MAX_TIDES = 16, MINUTES_IN_DAY = 1440 };

typedef struct {
  bool located;
  int32_t latitude, longitude;  // hundredths of a degree, east positive
  int32_t tides[MAX_TIDES];     // UTC epoch minutes, positive high / negative low
} Almanac;

typedef struct {
  int32_t cosine;  // 65535 at new moon, -65535 at full moon
  bool waxing;
} Moon;

typedef struct {
  int rise, set;  // local minutes since midnight, -1 for polar day/night
} Sun;

typedef struct {
  time_t high, low;  // UTC seconds, zero if unavailable
} Tides;

typedef struct {
  time_t full, eclipse;
  bool full_today, blue;
  bool eclipse_today, lunar;
} SkyEvents;

Moon moon_at(time_t utc);
Sun sun_on_day(int day_of_year, int offset_minutes, const Almanac *data);
int daylight_position(Sun sun, int minutes);  // 0..1000 along the arc or -1 at night
SkyEvents sky_events(time_t utc);
Tides next_tides(time_t utc, const Almanac *data);
