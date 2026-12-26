// What the driving score (score.h) hears from the game, and how it is kept from one game to the next
namespace score {
static float gas_, foot_, high_; static int ret_; static bool left_, right_; static double clock_, shownAt = -100; static ULONGLONG was_; static unsigned lately_; static int told_; static bool changed; static volatile LONG wipe;          // wipe: asked for in the settings, done here, in the game's own thread
static SCSAPI_VOID pedal(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t c) { *(float *)c = v ? v->value_float.value : 0; }
static SCSAPI_VOID lamp(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t c) { *(bool *)c = v && v->value_bool.value; }
static SCSAPI_VOID steps(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { ret_ = v ? (int)v->value_u32.value : 0; }
static SCSAPI_VOID place(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { if (v) high_ = (float)v->value_dplacement.position.y; }
static bool lately(int r) { return clock_ - shownAt < 4 && (lately_ >> r & 1); }          // for a few seconds the others are dimmed, as in the real one
static void clear() { for (int r = 0; r < ROWS; r++) stars[r] = -1, count[r] = 0; reset(); shownAt = -100; changed = true; }
static void frame(float kmh, float limit, float cruise, bool alarm, bool paused) {
  const ULONGLONG t = GetTickCount64(); const double dt = was_ ? (t - was_) * .001 : 0; was_ = t; if (wipe) { wipe = 0; clear(); say(SCS_LOG_TYPE_message, "[LaneAssist] score: cleared"); } if (paused) return; clock_ += dt > .3 ? .3 : dt; int before[ROWS]; memcpy(before, count, sizeof before);
  step({clock_ + 1, kmh, limit, cruise, gas_, foot_, high_, ret_, left_ || right_, alarm}); if (!fresh) return; fresh = false; changed = true; lately_ = 0; shownAt = clock_; for (int r = 0; r < ROWS; r++) if (count[r] != before[r]) lately_ |= 1u << r;
  if (told_++ < 60) { char l[200]; if (lately_ & 1) snprintf(l, sizeof l, "[LaneAssist] score: hill %.1f stars, %d per cent (%.1f per cent steep, %.0f m high)", stars[HILL] / 2.f, percent(HILL), h.steep, h.y0 - h.low);
    else snprintf(l, sizeof l, "[LaneAssist] score: brake %.1f stars, %d per cent (%.0f to %.0f km/h, %.1f in a second); ahead %.1f stars, %d per cent (%.1f s)", stars[BRAKE] / 2.f, percent(BRAKE), b.v0, b.v1, b.most, stars[AHEAD] / 2.f, percent(AHEAD), b.coast); say(SCS_LOG_TYPE_message, l); }
}
static void save(FILE *f) { for (int r = 0; r < ROWS; r++) { const int n = count[r] < KEEP ? count[r] : KEEP; fprintf(f, "score %d ", r); for (int i = 0; i < n; i++) fputc("0123456789a"[had[r][(count[r] - n + i) % KEEP]], f); fputc('\n', f); } }          // the last ones, the oldest first
static void load(const char *l) { int r; char d[KEEP + 2] = ""; if (sscanf(l, " score %d %20[0-9a]", &r, d) != 2 || r < 0 || r >= ROWS) return; count[r] = 0; for (const char *q = d; *q; q++) { const int v = *q == 'a' ? 10 : *q - '0'; if (v >= 2 && v <= 10) had[r][count[r]++ % KEEP] = (unsigned char)v; } }
static void start(const scs_telemetry_init_params_v100_t *p) {
  reset(); for (int r = 0; r < ROWS; r++) stars[r] = -1, count[r] = 0; gas_ = foot_ = high_ = 0; ret_ = told_ = 0; left_ = right_ = fresh = changed = false; clock_ = 0; shownAt = -100; was_ = 0; lately_ = 0; wipe = 0;
  const auto on = [p](const char *n, scs_value_type_t t, scs_telemetry_channel_callback_t c, void *x) { p->register_for_channel(n, SCS_U32_NIL, t, SCS_TELEMETRY_CHANNEL_FLAG_none, c, x); };
  on(SCS_TELEMETRY_TRUCK_CHANNEL_input_throttle, SCS_VALUE_TYPE_float, pedal, &gas_); on(SCS_TELEMETRY_TRUCK_CHANNEL_input_brake, SCS_VALUE_TYPE_float, pedal, &foot_); on(SCS_TELEMETRY_TRUCK_CHANNEL_retarder_level, SCS_VALUE_TYPE_u32, steps, nullptr);
  on(SCS_TELEMETRY_TRUCK_CHANNEL_lblinker, SCS_VALUE_TYPE_bool, lamp, &left_); on(SCS_TELEMETRY_TRUCK_CHANNEL_rblinker, SCS_VALUE_TYPE_bool, lamp, &right_); on(SCS_TELEMETRY_TRUCK_CHANNEL_world_placement, SCS_VALUE_TYPE_dplacement, place, nullptr);
}
}
