#pragma once
#include "almanac.h"

typedef struct {
  char clock[6], battery[5];
  char rise[7], set[7], high[7], low[7];
  char date[24], phase[28];
} FaceText;

void format_time(FaceText *text, const struct tm *now, bool use_24h);
void format_battery(FaceText *text, unsigned percent);
void format_almanac(FaceText *text, Sun sun, Tides tides, Moon moon, bool use_24h);
