#include <assert.h>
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
  format_battery(&text, 70);
  assert(!strcmp(text.battery, "70%"));
  format_battery(&text, 100);
  assert(!strcmp(text.battery, "100%"));
}
