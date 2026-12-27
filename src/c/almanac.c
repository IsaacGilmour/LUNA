#include "almanac.h"
#include "calendar_data.h"

#ifdef HOST_TEST
#include <math.h>
#define TRIG_MAX_RATIO 65535
#define TRIG_MAX_ANGLE 65536
static int32_t sin_lookup(int32_t angle) {
  return (int32_t)lround(sin(angle * (6.283185307179586 / TRIG_MAX_ANGLE)) * TRIG_MAX_RATIO);
}
#endif

// Keep the angles small before converting degrees to Pebble's fixed-point turns.
static int32_t angle(float degrees) {
  degrees -= 360 * (int)(degrees / 360);
  return (int32_t)(degrees * (TRIG_MAX_ANGLE / 360.0f));
}

static float sine(float degrees) {
  return sin_lookup(angle(degrees)) / (float)TRIG_MAX_RATIO;
}

static float cosine(float degrees) {
  return sine(degrees + 90);
}

Moon moon_at(time_t utc) {
  // Meeus's short series for lunar phase, measured from new moon at 0 degrees.
  float days = (utc - 946728000.0f) / 86400.0f;  // J2000, noon UTC
  float d = 297.85019f + 12.19074912f * days;
  float sun = 357.52911f + 0.98560028f * days;
  float moon = 134.96340f + 13.06499295f * days;
  float phase = d + 6.289f * sine(moon) - 2.100f * sine(sun)
      + 1.274f * sine(2*d - moon) + 0.658f * sine(2*d)
      + 0.214f * sine(2*moon) + 0.110f * sine(d);
  int32_t turn = angle(phase);
  return (Moon) {
    .cosine = sin_lookup(turn + TRIG_MAX_ANGLE / 4),
    .waxing = sin_lookup(turn) >= 0,
  };
}

static int local_minute(float minutes) {
  return ((int)(minutes + 2 * MINUTES_IN_DAY + 0.5f)) % MINUTES_IN_DAY;
}

Sun sun_on_day(int day_of_year, int offset_minutes, const Almanac *data) {
  // NOAA fractional-year approximation. day_of_year is zero-based (tm_yday).
  float g = day_of_year * (360.0f / 365);
  float eq = 229.18f * (0.000075f + 0.001868f*cosine(g) - 0.032077f*sine(g)
                        - 0.014615f*cosine(2*g) - 0.040849f*sine(2*g));
  float declination = 57.29578f * (0.006918f - 0.399912f*cosine(g)
      + 0.070257f*sine(g) - 0.006758f*cosine(2*g) + 0.000907f*sine(2*g)
      - 0.002697f*cosine(3*g) + 0.00148f*sine(3*g));
  float lat = data->latitude / 100.0f;
  float target = cosine(90.833f) - sine(lat) * sine(declination);
  float range = cosine(lat) * cosine(declination);
  if (target <= -range || target >= range) {
    return (Sun){ -1, -1 };
  }

  // Find the hour angle directly in minutes, without a floating-point acos.
  int lo = 0, hi = 720;
  while (lo + 1 < hi) {
    int mid = (lo + hi) / 2;
    if (range * cosine(mid * 0.25f) > target) {
      lo = mid;
    } else {
      hi = mid;
    }
  }
  float noon = 720 - data->longitude * 0.04f - eq + offset_minutes;
  return (Sun){ local_minute(noon - lo - 0.5f), local_minute(noon + lo + 0.5f) };
}

int daylight_position(Sun sun, int minutes) {
  if (sun.rise < 0 || sun.set < 0 || sun.rise == sun.set) return -1;
  int duration = (sun.set - sun.rise + MINUTES_IN_DAY) % MINUTES_IN_DAY;
  int elapsed = (minutes - sun.rise + MINUTES_IN_DAY) % MINUTES_IN_DAY;
  return elapsed <= duration ? (elapsed * 1000 + duration / 2) / duration : -1;
}

// Retain an event through its entire local date, even after the instant of
// full moon or greatest eclipse. Copy tm values because localtime reuses them.
static bool on_day(time_t event, const struct tm *today) {
  const struct tm *date = localtime(&event);
  return date->tm_year == today->tm_year && date->tm_yday == today->tm_yday;
}

static int next_index(const time_t *events, int count, time_t utc, const struct tm *today) {
  int lo = 0, hi = count;
  while (lo < hi) {
    int mid = (lo + hi) / 2;
    if (events[mid] < utc) lo = mid + 1;
    else hi = mid;
  }
  if (lo > 0 && on_day(events[lo - 1], today)) --lo;
  return lo < count ? lo : -1;
}

SkyEvents sky_events(time_t utc) {
  SkyEvents events = {0};
  struct tm today = *localtime(&utc);
  if (today.tm_year < 101) return events;  // Start of the catalogue, 2001
  int full = next_index(s_full_moons, sizeof(s_full_moons) / sizeof(time_t), utc, &today);
  if (full >= 0) {
    events.full = s_full_moons[full];
    events.full_today = on_day(events.full, &today);
    if (full > 0) {
      int month = localtime(&events.full)->tm_mon;
      events.blue = localtime(&s_full_moons[full - 1])->tm_mon == month;
    }
  }
  int lunar = next_index(s_lunar_eclipses, sizeof(s_lunar_eclipses) / sizeof(time_t), utc, &today);
  int solar = next_index(s_solar_eclipses, sizeof(s_solar_eclipses) / sizeof(time_t), utc, &today);
  if (lunar >= 0 && (solar < 0 || s_lunar_eclipses[lunar] < s_solar_eclipses[solar])) {
    events.eclipse = s_lunar_eclipses[lunar];
    events.lunar = true;
  } else if (solar >= 0) {
    events.eclipse = s_solar_eclipses[solar];
  }
  events.eclipse_today = events.eclipse && on_day(events.eclipse, &today);
  return events;
}

Tides next_tides(time_t utc, const Almanac *data) {
  Tides next = {0};
  int32_t now = utc / 60;
  for (int i = 0; i < MAX_TIDES; ++i) {
    int32_t event = data->tides[i];
    // Suppress old or distant predictions and keep events through their minute.
    if (event == 0) break;
    if (event >= now && event <= now + MINUTES_IN_DAY && !next.high) {
      next.high = event * 60;
    } else if (event <= -now && event >= -now - MINUTES_IN_DAY && !next.low) {
      next.low = -event * 60;
    }
  }
  return next;
}
