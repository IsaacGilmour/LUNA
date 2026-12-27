#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "format.h"

static void test_daylight(void) {
  Sun day = {360, 1080};
  assert(daylight_position(day, 359) == -1);
  assert(daylight_position(day, 360) == 0);
  assert(daylight_position(day, 540) == 250);
  assert(daylight_position(day, 720) == 500);
  assert(daylight_position(day, 1080) == 1000);
  assert(daylight_position(day, 1081) == -1);
  assert(daylight_position((Sun){1200, 240}, 0) == 500);
  assert(daylight_position((Sun){1200, 240}, 721) == -1);
  assert(daylight_position((Sun){-1, -1}, 720) == -1);
  assert(daylight_position((Sun){120, 120}, 120) == -1);
}

static void test_calendar(void) {
  FaceText text = {0};
  const char *names[] = {
    "Wolf Moon", "Snow Moon", "Worm Moon", "Pink Moon", "Flower Moon", "Strawberry Moon",
    "Buck Moon", "Sturgeon Moon", "Harvest Moon", "Hunter Moon", "Beaver Moon", "Cold Moon"
  };
  // 2027 has one full moon in each calendar month, in UTC.
  for (int month = 0; month < 12; ++month) {
    struct tm start = {.tm_year = 127, .tm_mon = month, .tm_mday = 1};
    time_t first = mktime(&start);
    SkyEvents next = sky_events(first);
    assert(!next.full_today && !next.blue && localtime(&next.full)->tm_mon == month);
    format_almanac(&text, (Sun){0}, (Tides){0}, moon_at(first), next, true);
    assert(!*text.full && !*text.eclipse);
    assert(!strchr(text.phase, '%'));
    SkyEvents on_day = sky_events(next.full);
    assert(on_day.full_today && on_day.full == next.full);
    format_almanac(&text, (Sun){0}, (Tides){0}, moon_at(next.full), on_day, true);
    assert(strstr(text.full, names[month]) == text.full);
    assert(!strcmp(text.phase, "Full Moon"));
  }

  // 31 December 2028 is a second full moon and the peak of a lunar eclipse.
  time_t peak = 1861894080;
  SkyEvents before = sky_events(peak - 86400);
  assert(before.full == peak && before.blue && !before.full_today);
  format_almanac(&text, (Sun){0}, (Tides){0}, moon_at(peak - 86400), before, true);
  assert(!*text.full && !*text.eclipse);
  assert(!strcmp(text.phase, "Waxing gibbous"));
  SkyEvents today = sky_events(peak + 6 * 3600);
  assert(today.full_today && today.blue && today.lunar && today.eclipse_today);
  format_almanac(&text, (Sun){0}, (Tides){0}, moon_at(peak), today, false);
  assert(!strcmp(text.full, "Cold Moon  4:48p"));
  assert(!strcmp(text.phase, "Blue Moon"));
  assert(!strcmp(text.eclipse, "Lunar eclipse today"));
  SkyEvents tomorrow = sky_events(peak + 8 * 3600);
  assert(!tomorrow.full_today && !tomorrow.blue && tomorrow.full > peak);
  assert(!tomorrow.eclipse_today && !tomorrow.lunar && tomorrow.eclipse > peak);
  // The labels must clear at midnight even if the disc still rounds to 100%.
  format_almanac(&text, (Sun){0}, (Tides){0}, moon_at(peak + 8 * 3600), tomorrow, true);
  assert(!*text.full && !*text.eclipse);
  assert(!strcmp(text.phase, "Waning gibbous"));

  // The same event in UTC+8 falls on 1 January, so it is a Wolf Moon.
  assert(setenv("TZ", "UTC-8", 1) == 0);
  tzset();
  today = sky_events(peak);
  assert(today.full_today && !today.blue && today.eclipse_today);
  format_almanac(&text, (Sun){0}, (Tides){0}, moon_at(peak), today, true);
  assert(!strcmp(text.full, "Wolf Moon  00:48"));
  time_t prior = peak - 3600;
  format_almanac(&text, (Sun){0}, (Tides){0}, moon_at(prior), sky_events(prior), true);
  assert(!*text.full && !*text.eclipse);
  assert(setenv("TZ", "UTC", 1) == 0);
  tzset();
}

int main(void) {
  test_daylight();
  test_calendar();
  FaceText text = {0};
  struct tm now = {.tm_mday = 1, .tm_mon = 0, .tm_wday = 5};
  format_time(&text, &now, true);
  assert(!strcmp(text.clock, "00:00"));
  assert(!strcmp(text.date, "01 Jan") && !strcmp(text.weekday, "Fri"));
  format_time(&text, &now, false);
  assert(!strcmp(text.clock, "12:00"));
  now.tm_hour = 23;
  now.tm_min = 59;
  format_time(&text, &now, true);
  assert(!strcmp(text.clock, "23:59"));
  format_time(&text, &now, false);
  assert(!strcmp(text.clock, "11:59"));

  format_battery(&text, 0);
  assert(!strcmp(text.battery, "0%"));
  format_battery(&text, 14);
  assert(!strcmp(text.battery, "14%"));
  format_battery(&text, 15);
  assert(!text.battery[0]);
  format_battery(&text, 100);
  assert(!text.battery[0]);

  // April 2024 eclipse, first quarter, full moon and May last quarter.
  Moon eclipse = moon_at(1712600460);
  Moon first = moon_at(1713208380);
  Moon full = moon_at(1713916140);
  Moon last = moon_at(1714562820);
  assert(eclipse.cosine > 65500 && full.cosine < -65500);
  assert(first.waxing && abs(first.cosine) < 2000);
  assert(!last.waxing && abs(last.cosine) < 2000);

  Almanac data = {.located = true, .latitude = 5078, .longitude = -110};
  Sun winter = sun_on_day(354, 0, &data);
  assert(abs(winter.rise - 485) < 6 && abs(winter.set - 961) < 6);
  Sun summer = sun_on_day(171, 60, &data);
  assert(abs(summer.rise - 287) < 6 && abs(summer.set - 1281) < 6);
  data.latitude = 7800;
  assert(sun_on_day(171, 60, &data).rise == -1);
  assert(sun_on_day(354, 60, &data).set == -1);

  int32_t midnight = 1704067200 / 60;
  data.tides[0] = midnight;
  data.tides[1] = -(midnight + 317);
  data.tides[2] = midnight + 720;
  data.tides[3] = -(midnight + 1441);
  Tides events = next_tides(midnight * 60 + 59, &data);
  assert(events.high == midnight * 60 && events.low == (midnight + 317) * 60);
  format_almanac(&text, (Sun){0, 1439}, events, first, (SkyEvents){0}, true);
  assert(!strcmp(text.rise, "00:00") && !strcmp(text.set, "23:59"));
  assert(!strcmp(text.high, "00:00") && !strcmp(text.low, "05:17"));
  assert(!strcmp(text.phase, "First quarter"));
  events = next_tides((midnight + 1) * 60, &data);
  format_almanac(&text, (Sun){0, 1439}, events, full, sky_events(1713916140), false);
  assert(!strcmp(text.high, "12:00p") && !strcmp(text.low, "5:17a"));
  assert(!strcmp(text.rise, "12:00a") && !strcmp(text.set, "11:59p"));
  assert(!strcmp(text.phase, "Full Moon"));
  assert(!strcmp(text.full, "Pink Moon  11:49p"));
  assert(!*text.eclipse);
  events = next_tides((midnight + 1442) * 60, &data);
  format_almanac(&text, (Sun){-1, -1}, events, eclipse, sky_events(1712600460), true);
  assert(!*text.rise && !*text.set && !*text.high && !*text.low);
  assert(!strcmp(text.phase, "New moon"));
  assert(!strcmp(text.eclipse, "Solar eclipse today"));
  assert(!*text.full);
}
