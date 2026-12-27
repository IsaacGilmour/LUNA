#include "view.h"

enum { ALMANAC_KEY = 1 };
static FaceView s_view;
static Almanac s_data;
static Sun s_sun;
static SkyEvents s_events;
static int s_day = -1, s_year, s_offset;
static bool s_phone_ready;

static void request_forecast(void) {
  if (!s_phone_ready || !connection_service_peek_pebble_app_connection()) return;
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) == APP_MSG_OK) {
    dict_write_uint8(out, MESSAGE_KEY_Refresh, 1);
    app_message_outbox_send();
  }
}

static void connected(bool online) {
  if (online) request_forecast();
}

static void update(const struct tm *local, time_t utc) {
  struct tm now = *local;
  bool use_24h = clock_is_24h_style();
  if (s_day != now.tm_yday || s_year != now.tm_year || s_offset != now.tm_gmtoff) {
    bool refresh = s_day >= 0;
    s_day = now.tm_yday;
    s_year = now.tm_year;
    s_offset = now.tm_gmtoff;
    s_sun = s_data.located ? sun_on_day(s_day, s_offset / 60, &s_data) : (Sun){-1, -1};
    s_events = sky_events(utc);
    if (refresh) request_forecast();
  }
  format_time(&s_view.text, &now, use_24h);
  s_view.daylight = daylight_position(s_sun, now.tm_hour * 60 + now.tm_min);
  s_view.moon = moon_at(utc);
  s_view.south = s_data.latitude < 0;
  Tides tides = next_tides(utc, &s_data);
  s_view.high_first = tides.high && (!tides.low || tides.high < tides.low);
  format_almanac(&s_view.text, s_sun, tides, s_view.moon, s_events, use_24h);
  layer_mark_dirty(s_view.layer);
}

static void tick(struct tm *now, TimeUnits changed) {
  (void)changed;
  update(now, time(NULL));
}

static void battery_changed(BatteryChargeState state) {
  format_battery(&s_view.text, state.charge_percent);
  layer_mark_dirty(s_view.layer);
}

static bool read_number(DictionaryIterator *in, uint32_t key, int32_t *out) {
  Tuple *item = dict_find(in, key);
  if (!item || item->length != 4 || (item->type != TUPLE_INT && item->type != TUPLE_UINT)) {
    return false;
  }
  *out = item->value->int32;
  return true;
}

static void received(DictionaryIterator *in, void *context) {
  (void)context;
  int32_t status;
  if (!read_number(in, MESSAGE_KEY_Status, &status)) return;
  s_phone_ready = true;
  if (status < -1 || status > 1) return;  // Temporary location failure or unknown message
  Almanac data = {0};
  if (status == -1) {
    persist_delete(ALMANAC_KEY);
  } else {
    if (!read_number(in, MESSAGE_KEY_Latitude, &data.latitude) ||
        !read_number(in, MESSAGE_KEY_Longitude, &data.longitude) ||
        data.latitude < -9000 || data.latitude > 9000 ||
        data.longitude < -18000 || data.longitude > 18000) return;
    data.located = true;
    if (status == 1) {
      for (int i = 0; i < MAX_TIDES; ++i) {
        if (!read_number(in, MESSAGE_KEY_Tide + i, &data.tides[i])) break;
      }
    } else if (status == 0 && data.latitude == s_data.latitude &&
               data.longitude == s_data.longitude) {
      // A failed request at a different location must not reuse the old coast.
      memcpy(data.tides, s_data.tides, sizeof(data.tides));
    }
    if (memcmp(&data, &s_data, sizeof(data))) {
      persist_write_data(ALMANAC_KEY, &data, sizeof(data));
    }
  }
  s_data = data;
  s_day = -1;
  time_t utc = time(NULL);
  update(localtime(&utc), utc);
}

int main(void) {
  Window *window = window_create();
  view_create(&s_view, window);
  if (persist_read_data(ALMANAC_KEY, &s_data, sizeof(s_data)) != (int)sizeof(s_data)) {
    s_data = (Almanac){0};
  }
  time_t utc = time(NULL);
  update(localtime(&utc), utc);
  battery_changed(battery_state_service_peek());
  tick_timer_service_subscribe(MINUTE_UNIT, tick);
  battery_state_service_subscribe(battery_changed);
  connection_service_subscribe((ConnectionHandlers){.pebble_app_connection_handler = connected});
  app_message_register_inbox_received(received);
  app_message_open(256, 32);
  window_stack_push(window, false);
  app_event_loop();
  app_message_deregister_callbacks();
  connection_service_unsubscribe();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  view_destroy(&s_view);
  window_destroy(window);
  return 0;
}
