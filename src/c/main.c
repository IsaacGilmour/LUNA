#include "view.h"
#include "format.h"

static FaceView s_view;
static FaceText s_text;

static void tick(struct tm *now, TimeUnits changed) {
  (void)changed;
  format_time(&s_text, now, clock_is_24h_style());
  text_layer_set_text(s_view.clock, s_text.clock);
}

static void battery_changed(BatteryChargeState state) {
  format_battery(&s_text, state.charge_percent);
  text_layer_set_text(s_view.battery, s_text.battery);
}

int main(void) {
  Window *window = window_create();
  view_create(&s_view, window);
  time_t now = time(NULL);
  tick(localtime(&now), MINUTE_UNIT);
  battery_changed(battery_state_service_peek());
  tick_timer_service_subscribe(MINUTE_UNIT, tick);
  battery_state_service_subscribe(battery_changed);
  window_stack_push(window, false);
  app_event_loop();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  view_destroy(&s_view);
  window_destroy(window);
  return 0;
}
