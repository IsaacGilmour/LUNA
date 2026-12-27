#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "format.h"

int main(void) {
  FaceText text = {0};
  struct tm now = {0};
  format_time(&text, &now, true);
  assert(!strcmp(text.clock, "00:00"));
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
  format_almanac(&text, (Sun){0, 1439}, events, first, true);
  assert(!strcmp(text.rise, "00:00") && !strcmp(text.set, "23:59"));
  assert(!strcmp(text.high, "00:00") && !strcmp(text.low, "05:17"));
  events = next_tides((midnight + 1) * 60, &data);
  format_almanac(&text, (Sun){0, 1439}, events, full, false);
  assert(!strcmp(text.high, "12:00p") && !strcmp(text.low, "5:17a"));
  assert(!strcmp(text.rise, "12:00a") && !strcmp(text.set, "11:59p"));
  assert(!strcmp(text.phase, "Full moon  100%"));
  events = next_tides((midnight + 1442) * 60, &data);
  format_almanac(&text, (Sun){-1, -1}, events, eclipse, true);
  assert(!*text.rise && !*text.set && !*text.high && !*text.low);
  assert(!strcmp(text.phase, "New moon  0%"));
}
