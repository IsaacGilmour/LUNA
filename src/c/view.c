#include "view.h"

static TextLayer *label(Layer *root, GRect frame, const char *font, GColor color) {
  TextLayer *layer = text_layer_create(frame);
  text_layer_set_background_color(layer, GColorClear);
  text_layer_set_text_color(layer, color);
  text_layer_set_text_alignment(layer, GTextAlignmentCenter);
  text_layer_set_font(layer, fonts_get_system_font(font));
  layer_add_child(root, text_layer_get_layer(layer));
  return layer;
}

void view_create(FaceView *view, Window *window) {
  Layer *root = window_get_root_layer(window);
  window_set_background_color(window, GColorBlack);
  view->clock = label(root, GRect(6, 76, 248, 78), FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM, GColorWhite);
  view->battery = label(root, GRect(60, 152, 140, 36), FONT_KEY_GOTHIC_24_BOLD, GColorLightGray);
}

void view_destroy(FaceView *view) {
  text_layer_destroy(view->battery);
  text_layer_destroy(view->clock);
}
