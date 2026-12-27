#include "format.h"

void format_time(FaceText *text, const struct tm *now, bool use_24h) {
  strftime(text->clock, sizeof(text->clock), use_24h ? "%H:%M" : "%I:%M", now);
}

void format_battery(FaceText *text, unsigned percent) {
  snprintf(text->battery, sizeof(text->battery), "%u%%", percent > 100 ? 100 : percent);
}
