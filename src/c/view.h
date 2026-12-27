#pragma once
#include <pebble.h>

typedef struct {
  TextLayer *clock, *battery;
} FaceView;

void view_create(FaceView *view, Window *window);
void view_destroy(FaceView *view);
