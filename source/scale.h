// The numbers of the two scales (20 40 60 80 100 km/h, 5 10 15 20 25 x 100 rpm) as on the real truck: clear up to a little above the bar, then dim, then not there.
namespace scale {
static float rpm; static int level[10]; static char now[10][2];
static SCSAPI_VOID onRpm(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { rpm = v ? v->value_float.value : 0; }
static bool frame(float kmh) {
  bool any = false; for (int i = 0; i < 10; i++) { const float d = i < 5 ? (i + 1) * 20 - kmh : (i - 4) * 5 - rpm / 100; float a = i < 5 ? (100 - d) / 40 : (20 - d) / 10; a = (a < 0 ? 0 : a > 1 ? 1 : a) * 15;
    if (level[i] >= 0 && fabsf(a - level[i]) < .7f) continue; const int n = (int)(a + .5f); if (n == level[i]) continue; level[i] = n; now[i][0] = now[i][1] = "0123456789ABCDEF"[n]; any = true; } return any; }
static void start(const scs_telemetry_init_params_v100_t *p) { rpm = 0; for (int &l : level) l = -1; memset(now, 'F', sizeof now); p->register_for_channel(SCS_TELEMETRY_TRUCK_CHANNEL_engine_rpm, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_no_value, onRpm, nullptr); }
}
