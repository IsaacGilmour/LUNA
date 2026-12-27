#include "view.h"

enum { SIDE = 260, LEFT = 84, RIGHT = 176 };
// Orthographic near side of the Moon, four reflectance levels per pixel.
static uint8_t s_surface[SIDE * SIDE / 4];

static void label(GContext *ctx, const char *text, const char *font, int x, int y, int width) {
  graphics_draw_text(ctx, text, fonts_get_system_font(font), GRect(x - width/2, y, width, 76),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

static void line(GContext *ctx, int x1, int y1, int x2, int y2) {
  graphics_draw_line(ctx, GPoint(x1, y1), GPoint(x2, y2));
}

static void sun_icon(GContext *ctx, int x, int y, bool rise) {
  // Sunrise and sunset share one horizon motif.
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_circle(ctx, GPoint(x, y), 9);
  graphics_draw_circle(ctx, GPoint(x, y), 8);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(x - 10, y, 21, 11), 0, GCornerNone);
  for (int i = -1; i <= 1; i += 2) {
    line(ctx, x + i*11, y - 11, x + i*9, y - 9);
    line(ctx, x + i*15, y - 6, x + i*12, y - 5);
    line(ctx, x + i*16, y, x + i*6, y);
    line(ctx, x + i*16, y+1, x + i*6, y+1);
  }
  line(ctx, x, y - 16, x, y - 13);
  int tip = rise ? y - 5 : y + 6;
  int wing = tip + (rise ? 4 : -4);
  for (int i = 0; i < 2; ++i) {
    line(ctx, x+i, y - 5, x+i, y + 6);
    line(ctx, x-4+i, wing, x+i, tip);
    line(ctx, x+4+i, wing, x+i, tip);
  }
}

static void tide_icon(GContext *ctx, bool rising) {
  // Two small waves and a chevron pointing up toward high or down toward low.
  graphics_context_set_stroke_color(ctx, GColorCyan);
  graphics_context_set_stroke_width(ctx, 1);
  for (int i = 0; i < 3; ++i) {
    int tip = (rising ? 176 : 182) + i;
    int wing = tip + (rising ? 6 : -6);
    line(ctx, 123, wing, 129, tip);
    line(ctx, 130, tip, 136, wing);
  }
  static const int8_t wave[] = {0, 1, 2, 2, 1, 0, -1, -2, -2, -1};
  for (int x = 0; x < 21; ++x) {
    int y = 190 + wave[x % 10];
    line(ctx, 119+x, y, 119+x, y+1);
    line(ctx, 119+x, y+6, 119+x, y+7);
  }
}

static void details(GContext *ctx, const FaceView *view) {
  const FaceText *text = &view->text;
  graphics_context_set_antialiased(ctx, false);
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  if (*text->rise) {
    sun_icon(ctx, LEFT, 48, true);
    sun_icon(ctx, RIGHT, 48, false);
    label(ctx, text->rise, FONT_KEY_GOTHIC_24_BOLD, LEFT, 53, 84);
    label(ctx, text->set, FONT_KEY_GOTHIC_24_BOLD, RIGHT, 53, 84);
  } else {
    label(ctx, text->date, FONT_KEY_GOTHIC_24_BOLD, 130, 43, 190);
  }
  label(ctx, text->clock, FONT_KEY_LECO_60_NUMBERS_AM_PM, 130, 87, 252);
  if (*text->high || *text->low) {
    label(ctx, "HIGH", FONT_KEY_GOTHIC_18_BOLD, LEFT, 167, 70);
    label(ctx, "LOW", FONT_KEY_GOTHIC_18_BOLD, RIGHT, 167, 70);
    tide_icon(ctx, view->high_first);
    label(ctx, *text->high ? text->high : "--", FONT_KEY_GOTHIC_24_BOLD, LEFT, 186, 84);
    label(ctx, *text->low ? text->low : "--", FONT_KEY_GOTHIC_24_BOLD, RIGHT, 186, 84);
  } else {
    label(ctx, text->phase, FONT_KEY_GOTHIC_18_BOLD, 130, 179, 202);
  }
  if (*text->battery) {
    graphics_context_set_stroke_color(ctx, GColorWhite);
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_round_rect(ctx, GRect(104, 228, 17, 10), 2);
    graphics_context_set_fill_color(ctx, GColorRed);
    graphics_fill_rect(ctx, GRect(106, 230, 3, 6), 0, GCornerNone);
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_rect(ctx, GRect(121, 231, 2, 4), 0, GCornerNone);
    label(ctx, text->battery, FONT_KEY_GOTHIC_18_BOLD, 142, 221, 40);
  }
}

static uint8_t surface(int x, int y, bool lit) {
  int index = y * SIDE + x;
  int tone = (s_surface[index / 4] >> (2 * (index & 3))) & 3;
  static const uint8_t colors[2][4] = {
    { GColorBlackARGB8, GColorOxfordBlueARGB8, GColorLibertyARGB8, GColorDarkGrayARGB8 },
    { GColorLightGrayARGB8, GColorBabyBlueEyesARGB8, GColorWhiteARGB8, GColorWhiteARGB8 }
  };
  return colors[lit][tone];
}

static void draw(Layer *layer, GContext *ctx) {
  FaceView *view = *(FaceView **)layer_get_data(layer);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
  details(ctx, view);

  // First draw system glyphs as a mask. Resolve ink and albedo together, so
  // even a single stroke crossing the curved terminator reverses contrast.
  GPoint origin = layer_convert_point_to_screen(layer, GPointZero);
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  bool right_lit = view->moon.waxing != view->south;
  for (int y = 0; y < SIDE; ++y) {
    int screen_y = y + origin.y;
    if (screen_y < 0 || screen_y >= SIDE) continue;
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, screen_y);
    // At each latitude the terminator is a constant fraction of the chord.
    GBitmapDataRowInfo chord = origin.y ? gbitmap_get_data_row_info(fb, y) : row;
    int boundary = (chord.max_x - chord.min_x + 1) * view->moon.cosine / TRIG_MAX_RATIO;
    for (int sx = row.min_x; sx <= row.max_x; ++sx) {
      int x = sx - origin.x;
      if (x < chord.min_x || x > chord.max_x) continue;
      int dx = 2*x - (SIDE - 1);
      bool lit = (right_lit ? dx : -dx) > boundary;
      uint8_t mask = row.data[sx];
      if (mask == GColorBlackARGB8) {
        row.data[sx] = view->south ? surface(SIDE-1-x, SIDE-1-y, lit) : surface(x, y, lit);
      } else if (mask == GColorCyanARGB8) {
        row.data[sx] = lit ? GColorMidnightGreenARGB8 : GColorElectricBlueARGB8;
      } else if (mask == GColorRedARGB8) {
        row.data[sx] = lit ? GColorDarkCandyAppleRedARGB8 : GColorSunsetOrangeARGB8;
      } else {
        row.data[sx] = lit ? GColorBlackARGB8 : GColorWhiteARGB8;
      }
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}

void view_create(FaceView *view, Window *window) {
  Layer *root = window_get_root_layer(window);
  window_set_background_color(window, GColorBlack);
  resource_load(resource_get_handle(RESOURCE_ID_LUNAR), s_surface, sizeof(s_surface));
  view->layer = layer_create_with_data(layer_get_bounds(root), sizeof(view));
  *(FaceView **)layer_get_data(view->layer) = view;
  layer_set_update_proc(view->layer, draw);
  layer_add_child(root, view->layer);
}

void view_destroy(FaceView *view) {
  layer_destroy(view->layer);
}
