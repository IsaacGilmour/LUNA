#pragma once
#include <pebble.h>
#include "format.h"

typedef struct {
  Layer *layer;
  FaceText text;
  Moon moon;
  int daylight;
  bool south, high_first;
} FaceView;

void view_create(FaceView *view, Window *window);
void view_destroy(FaceView *view);
