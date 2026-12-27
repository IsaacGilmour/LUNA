#include "almanac.h"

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
