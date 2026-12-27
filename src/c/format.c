#include "format.h"
#include <stdio.h>

void format_time(FaceText *text, const struct tm *now, bool use_24h) {
  strftime(text->clock, sizeof(text->clock), use_24h ? "%H:%M" : "%I:%M", now);
  strftime(text->date, sizeof(text->date), "%d %b", now);
  strftime(text->weekday, sizeof(text->weekday), "%a", now);
}

void format_battery(FaceText *text, unsigned percent) {
  text->battery[0] = '\0';
  if (percent < 15) {
    snprintf(text->battery, sizeof(text->battery), "%u%%", percent);
  }
}

static void event_time(char out[7], int minutes, bool use_24h) {
  if (minutes < 0 || minutes >= MINUTES_IN_DAY) {
    out[0] = '\0';
    return;
  }
  int hour = minutes / 60;
  if (use_24h) {
    snprintf(out, 7, "%02d:%02d", hour, minutes % 60);
  } else {
    snprintf(out, 7, "%d:%02d%c", (hour + 11) % 12 + 1, minutes % 60, hour < 12 ? 'a' : 'p');
  }
}

static int tide_minute(time_t event) {
  if (!event) {
    return -1;
  }
  const struct tm *local = localtime(&event);
  return local->tm_hour * 60 + local->tm_min;
}

static void format_calendar(FaceText *text, SkyEvents events, bool use_24h) {
  static const char *const names[] = {
    "Wolf", "Snow", "Worm", "Pink", "Flower", "Strawberry",
    "Buck", "Sturgeon", "Harvest", "Hunter", "Beaver", "Cold"
  };
  text->full[0] = text->eclipse[0] = '\0';
  if (events.full_today) {
    const struct tm *date = localtime(&events.full);
    char when[7];
    event_time(when, date->tm_hour * 60 + date->tm_min, use_24h);
    snprintf(text->full, sizeof(text->full), "%s Moon  %s", names[date->tm_mon], when);
  }
  if (events.eclipse_today) {
    snprintf(text->eclipse, sizeof(text->eclipse), "%s eclipse today", events.lunar ? "Lunar" : "Solar");
  }
}

void format_almanac(FaceText *text, Sun sun, Tides tides, Moon moon, SkyEvents events, bool use_24h) {
  event_time(text->rise, sun.rise, use_24h);
  event_time(text->set, sun.set, use_24h);
  event_time(text->high, tide_minute(tides.high), use_24h);
  event_time(text->low, tide_minute(tides.low), use_24h);

  format_calendar(text, events, use_24h);
  unsigned lit = ((65535 - moon.cosine) * 100 + 65535) / 131070;
  const char *name;
  // Near-full illumination can span adjacent dates. Use the local calendar.
  if (events.full_today) {
    name = events.blue ? "Blue Moon" : "Full Moon";
  } else if (lit == 0) {
    name = "New moon";
  } else if (lit >= 49 && lit <= 51) {
    name = moon.waxing ? "First quarter" : "Last quarter";
  } else if (lit < 50) {
    name = moon.waxing ? "Waxing crescent" : "Waning crescent";
  } else {
    name = moon.waxing ? "Waxing gibbous" : "Waning gibbous";
  }
  snprintf(text->phase, sizeof(text->phase), "%s", name);
}
