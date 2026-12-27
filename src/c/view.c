#include "view.h"

enum {
  SIDE = 260, ARC_HALF = 75, LEFT = SIDE / 2 - ARC_HALF, RIGHT = SIDE / 2 + ARC_HALF,
  CLOCK_CENTER = 113
};
// Orthographic near side of the Moon, four reflectance levels per pixel.
static uint8_t s_surface[SIDE * SIDE / 4];

static void label(GContext *ctx, const char *text, const char *font, int x, int y, int width) {
  graphics_draw_text(ctx, text, fonts_get_system_font(font), GRect(x - width/2, y, width, 76),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

static void line(GContext *ctx, int x1, int y1, int x2, int y2) {
  graphics_draw_line(ctx, GPoint(x1, y1), GPoint(x2, y2));
}

// The track follows a shallow arch. Interpolate horizontally in local daylight
// minutes so the marker sits above the date halfway from sunrise to sunset.
static int arc_y(int x) {
  int dx = x - SIDE / 2;
  return 16 + (dx * dx + 90) / 180;
}

static void daylight_arc(GContext *ctx, int daylight) {
  int start = LEFT;
  int end = RIGHT;
  int marker = start + (daylight * (end - start) + 500) / 1000;
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_fill_color(ctx, GColorWhite);
  for (int x = start; x <= end; ++x) {
    int y = arc_y(x);
    if (daylight >= 0 && x <= marker) {
      line(ctx, x, y, x, y + 1);
    } else if ((x - start) % 5 == 0) {
      graphics_fill_circle(ctx, GPoint(x, y), 1);
    }
  }
  graphics_fill_circle(ctx, GPoint(start, arc_y(start)), 2);
  graphics_fill_circle(ctx, GPoint(end, arc_y(end)), 2);
  if (daylight < 0) return;

  int y = arc_y(marker);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_circle(ctx, GPoint(marker, y), 9);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_circle(ctx, GPoint(marker, y), 6);
  graphics_context_set_fill_color(ctx, GColorYellow);
  graphics_fill_circle(ctx, GPoint(marker, y), 4);
  graphics_context_set_stroke_width(ctx, 2);
  for (int i = 0; i < 8; ++i) {
    int a = i * TRIG_MAX_ANGLE / 8;
    int dx = cos_lookup(a), dy = sin_lookup(a);
    line(ctx, marker + dx*9/TRIG_MAX_RATIO, y + dy*9/TRIG_MAX_RATIO,
              marker + dx*10/TRIG_MAX_RATIO, y + dy*10/TRIG_MAX_RATIO);
  }
  graphics_context_set_stroke_width(ctx, 1);
}

// Enlarge the 49px system Roboto mask by 7/6 before applying the lunar ink.
// Work from the outside in on both axes so the source never needs a copy.
// This entire 176 x 48 rectangle lies inside the stationary round display.
static void enlarge_clock(GBitmap *fb) {
  for (int dy = 23; dy >= 0; --dy) {
    int sy = (dy * 6 + 3) / 7;
    for (int half = 0; half < 2; ++half) {
      int y = half ? CLOCK_CENTER + dy : CLOCK_CENTER - 1 - dy;
      int src_y = half ? CLOCK_CENTER + sy : CLOCK_CENTER - 1 - sy;
      uint8_t *dst = gbitmap_get_data_row_info(fb, y).data;
      const uint8_t *src = gbitmap_get_data_row_info(fb, src_y).data;
      for (int dx = 87; dx >= 0; --dx) {
        int sx = (dx * 6 + 3) / 7;
        dst[SIDE / 2 + dx] = src[SIDE / 2 + sx];
        dst[SIDE / 2 - 1 - dx] = src[SIDE / 2 - 1 - sx];
      }
    }
  }
}

static void details(GContext *ctx, const FaceView *view) {
  const FaceText *text = &view->text;
  graphics_context_set_antialiased(ctx, false);
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  if (*text->rise) {
    daylight_arc(ctx, view->daylight);
    label(ctx, text->rise, FONT_KEY_GOTHIC_24_BOLD, LEFT, 50, 68);
    label(ctx, text->set, FONT_KEY_GOTHIC_24_BOLD, RIGHT, 50, 68);
  }
  if (*text->battery) {
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_round_rect(ctx, GRect(104, 36, 17, 10), 2);
    graphics_context_set_fill_color(ctx, GColorRed);
    graphics_fill_rect(ctx, GRect(106, 38, 3, 6), 0, GCornerNone);
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_rect(ctx, GRect(121, 39, 2, 4), 0, GCornerNone);
    label(ctx, text->battery, FONT_KEY_GOTHIC_18_BOLD, 142, 29, 40);
  } else {
    label(ctx, text->weekday, FONT_KEY_GOTHIC_18_BOLD, 130, 29, 68);
  }
  label(ctx, text->date, FONT_KEY_GOTHIC_24_BOLD, 130, 50, 78);
  label(ctx, text->clock, FONT_KEY_ROBOTO_BOLD_SUBSET_49, 130, CLOCK_CENTER - 32, 238);
  label(ctx, text->phase, FONT_KEY_GOTHIC_18_BOLD, 130, 139, 222);
  bool has_tides = *text->high || *text->low;
  if (has_tides) {
    label(ctx, "HIGH", FONT_KEY_GOTHIC_18_BOLD, LEFT, 159, 70);
    label(ctx, "LOW", FONT_KEY_GOTHIC_18_BOLD, RIGHT, 159, 70);
    label(ctx, *text->high ? text->high : "--", FONT_KEY_GOTHIC_24_BOLD, LEFT, 175, 84);
    label(ctx, *text->low ? text->low : "--", FONT_KEY_GOTHIC_24_BOLD, RIGHT, 175, 84);
  }
  int event_y = has_tides ? 201 : 173;
  if (*text->full) {
    label(ctx, text->full, FONT_KEY_GOTHIC_18_BOLD, 130, event_y, 188);
    event_y += 18;
  }
  if (*text->eclipse) {
    label(ctx, text->eclipse, FONT_KEY_GOTHIC_18_BOLD, 130, event_y, 152);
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
  if (!origin.x && !origin.y) enlarge_clock(fb);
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
      } else if (mask == GColorYellowARGB8) {
        row.data[sx] = lit ? GColorChromeYellowARGB8 : GColorIcterineARGB8;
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
