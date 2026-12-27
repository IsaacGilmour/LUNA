#pragma once
#ifndef HOST_TEST
#include <pebble.h>
#else
#include <stdbool.h>
#include <time.h>
#include <stdio.h>
#endif

typedef struct {
  char clock[6];
  char battery[5];
} FaceText;

void format_time(FaceText *text, const struct tm *now, bool use_24h);
void format_battery(FaceText *text, unsigned percent);
