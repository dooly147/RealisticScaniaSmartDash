// Beside the pages: the way to the destination and how far the AdBlue lasts.
namespace trip {
static void six(const char *d, char *o) { const int n = (int)strlen(d); memset(o, ' ', 6); if (n > 5) { o[5] = '>'; return; } o[5 - n] = '>'; memcpy(o + 6 - n, d, n); }
static float metres, seconds, adblue = -1, perKm, fuel = -1; static float usedFuel, usedBlue; static int range = -1; static ULONGLONG at; static float reach = -1; static char now[5][6]; static double km_, h_; static bool miles; static float mean = -1, far_ = -1;          // the average speed of the trip and how far the fuel lasts, as the game shows them (panels.h reads them)
static double pace() { return mean > 0 ? mean : (km_ + 60 * .5) / (h_ + .5); }
static void lasts(double km, char *o) { if (mean >= 0 && mean < 1) { six("--", o); return; }          // the trip has just been set to nothing: dashes until there is an average speed
  const int m = (int)(km / pace() * 12 + .5) * 5; char d[16]; snprintf(d, sizeof d, m < 6000 ? "%02d:%02d" : "%d", m / 60, m % 60); six(d, o); }          // hours and minutes in fives, as on the real truck
static SCSAPI_VOID to(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t c) { *(float *)c = v ? v->value_float.value : 0; }
// what the tanks lose while driving; a jump up is a refill, a big jump down another truck
static SCSAPI_VOID onFuel(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { const float n = v ? v->value_float.value : -1, d = fuel - n; if (fuel >= 0 && n >= 0 && d > 0 && d < 1) usedFuel += d; fuel = n; }
static SCSAPI_VOID onBlue(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { const float n = v ? v->value_float.value : -1, d = adblue - n; if (adblue >= 0 && n >= 0 && d > 0 && d < 1) usedBlue += d; adblue = n; }
static bool frame(float kmh) {                                             // true when a text has changed
  const ULONGLONG t = GetTickCount64(); if (at && t - at < 1000) return false; if (at && kmh > 5 && t - at < 3000) { const double h = (t - at) / 3.6e6; h_ += h; km_ += h * kmh; } at = t; char d[24], o[5][6];          // the usual speed, for the time that the AdBlue lasts: starts from 60 km/h
  const bool way = metres > 50; if (way) { const float way_ = metres * (miles ? .621371f : 1); snprintf(d, sizeof d, way_ < 9950 ? "%.1f" : "%.0f", way_ / 1000); } six(way ? d : "-", o[0]);
  if (way) { const int m = (int)(seconds / 60 + .5f); snprintf(d, sizeof d, "%d:%02d", m / 60, m % 60); } six(way ? d : "-", o[1]);
  float part = usedFuel > 5 ? usedBlue / usedFuel : .06f; if (part < .02f || part > .2f) part = .06f; const float ahead = far_ >= 0 ? far_ : reach, use = fuel > 5 && ahead > 5 && fuel / ahead > .05f && fuel / ahead < 2 ? fuel / ahead : perKm > .05f && perKm < 2 ? perKm : .30f;          // litres for a kilometre as the game reckons how far the fuel lasts: that does not jump when the trip is set to nothing
           // litres of AdBlue for a litre of fuel: as the game's Scania engines have it, until it has been measured
  if (adblue < 0) { six("-", o[2]); six("-", o[3]); } else { const float km = adblue / (part * use), step = km < 1000 ? 10.f : 100.f; if (range < 0 || fabsf(km - range) > step * .8f) range = (int)(floorf(km / step + .5f) * step); snprintf(d, sizeof d, "%d", range > 99999 ? 99999 : range); six(d, o[2]); lasts(range, o[3]); }
  const float left = far_ >= 0 ? far_ : reach; if (left < 1) six("-", o[4]); else lasts(left, o[4]);
  if (!memcmp(o, now, sizeof o)) return false; memcpy(now, o, sizeof o); return true;
}
static void start(const scs_telemetry_init_params_v100_t *p) {
  metres = seconds = perKm = usedFuel = usedBlue = 0; adblue = fuel = reach = far_ = mean = -1; range = -1; at = 0; km_ = h_ = 0; memset(now, 0, sizeof now); const auto on = [p](const char *n, scs_telemetry_channel_callback_t f, void *c) { p->register_for_channel(n, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_no_value, f, c); };
  on(SCS_TELEMETRY_TRUCK_CHANNEL_navigation_distance, to, &metres); on(SCS_TELEMETRY_TRUCK_CHANNEL_navigation_time, to, &seconds); on(SCS_TELEMETRY_TRUCK_CHANNEL_fuel_average_consumption, to, &perKm); on(SCS_TELEMETRY_TRUCK_CHANNEL_fuel_range, to, &reach); on(SCS_TELEMETRY_TRUCK_CHANNEL_fuel, onFuel, nullptr); on(SCS_TELEMETRY_TRUCK_CHANNEL_adblue, onBlue, nullptr);
}
}
