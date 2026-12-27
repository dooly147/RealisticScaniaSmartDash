// The windows left and right of the pages, changed with a key each: every window can stand on either side, as on the real truck. What is to be seen is written, what is not becomes clear.
// From 198700440 the left side, from 198700500 the right one: 0... pictures and lines, 20... numbers, 50... bars; from 198700560 the distance of the vehicle ahead, the row of pictures over the speed and the marks of the lift axles.
namespace panels {
enum { SIDE = 60, NUM = 20, BAR = 50, COMMON = 120, COUNT = 205 }; enum { FUEL, USE, WEIGHTS, AIR, ENGINE, WAY, TRIP, SCORE, HARM, NONE, KINDS };
enum { P_FUEL, P_USE, P_ROAD, P_STAND, P_WEIGHTS, P_AIR, P_ENGINE, P_WAY, P_BED, P_STOP, P_EITHER, P_PERKM, P_HOUR, P_TRIP, P_ROW, P_HARM = P_ROW + 3, LOAD = 56 };          // the pictures; a number and a bar are to be seen with one of these
static const signed char NUM_OF[30] = {P_FUEL, P_FUEL, P_FUEL, P_FUEL, P_FUEL, P_FUEL, P_USE, P_PERKM, P_HOUR, P_WEIGHTS, P_WEIGHTS, P_WEIGHTS, P_WEIGHTS, P_ENGINE, P_ENGINE, P_ENGINE, P_WAY, P_WAY, P_BED, P_STOP, P_TRIP, P_TRIP, P_TRIP, P_HARM, P_HARM, P_HARM, P_HARM + 2, P_HARM + 2, P_HARM + 2, P_HARM + 2}, BAR_OF[10] = {P_FUEL, P_FUEL, P_USE, P_AIR, P_ENGINE, P_ENGINE, P_HARM + 2};
struct Side { char num[30][6]; short bar[10]; unsigned seen; }; struct Want { Side s[2]; char gap[6], rear[4][6], count[6], two[3][6], high[3][6], percent[3][6], unit[8][10], longTrip[12]; unsigned long long rows; short small, ahead, tab, lift, behind, lamps, alert, leave, wait, pulled, low, danger, tall, star[3], dim; int harm; };
static Want want, done; static int small_ = 1, mini_ = 1;          // the letters and the minimal page: 0 large, 1 normal, 2 in the middle. Normal, unless the player has chosen another one
 static int kind[2] = {FUEL, WEIGHTS}, (&keys)[3] = keysWanted; static bool down[3], paused, begun, chosen; static int standby; static bool danger; static int leaving; static ULONGLONG leftAt; static ULONGLONG at; static unsigned char *fatigue, *mandatory, *hotter, *psi, *pounds; static bool asPsi;
static float gap; static int gapNow; static ULONGLONG gapAt; static float tankF, tankB, air, oil, water, volt; static int rest, stop; static bool restKnown, stopKnown;
// what moves all the time moves softly: thirty times a second towards where it should be, the figures five times
static float mapScale = 1;                                                    // seconds and metres of the game's world for one of ours (19 on the open road, less in towns): the tank empties with the world's distance
static bool cold, lowBlue, emergency, hot, oilLow, flat;          // two lamps: the engine is cold (on below 50 degrees, off from 55), the game's warning for the AdBlue
static bool onRoad; static double sumKm, sumL; static float average, flow, pace, litres, needle, softAir, softOil, softWater, figUse, figOil; static ULONGLONG quickAt, figAt;
struct Told { char num[8], all[12], unit[10]; bool hour, ok; float v; }; static Told game[FEEDS];          // the game's own numbers, as it writes them
static void listen() {
  for (int k = 0; k < FEEDS; k++) { Told &g = game[k]; char u[40] = ""; g.ok = feedText(k, u, sizeof u); if (!g.ok) continue; char *bar = strchr(u, '|'); g.hour = bar && strstr(bar, "/h") && !strstr(bar, "km/h"); *g.unit = 0; if (bar) { *bar = 0; const bool l = !strncmp(bar + 1, "l/100", 5) && bar[6] && bar[6] != ' '; snprintf(g.unit, sizeof g.unit, l ? "l/100 %s" : "%s", bar + (l ? 6 : 1)); } g.v = (float)atof(u); snprintf(g.all, sizeof g.all, "%s", u); for (char *q = g.all; *q; q++) if (!strchr("0123456789", *q)) { *g.all = 0; break; } if (strlen(g.all) > 7) snprintf(g.all, sizeof g.all, "%lld", atoll(g.all) % 10000000); if (g.all[0] && atoll(g.all) < 100000 && strlen(u) > 5) strcpy(u, g.all);          // after 9999999 it starts again from 0, as the real one does. "31.0|l/100km", with miles "49.7|l/100mi": the unit as the player has chosen it
    if (strlen(u) > 5) { snprintf(u, sizeof u, "%.0f", g.v); if (strlen(u) > 5) u[5] = 0; } for (char *c = u; *c; c++) if (!strchr("0123456789.-:", *c)) *c = '-'; strcpy(g.num, u); }
  trip::mean = game[2].ok ? game[2].v : -1; trip::far_ = game[4].ok ? game[4].v : -1; trip::miles = game[4].ok && !strncmp(game[4].unit, "mi", 2);
}
static bool quick(ULONGLONG t, float kmh) {
  if (quickAt && t - quickAt < 30) return false; const float dt = quickAt ? (t - quickAt) * .001f : 0; const bool fits = dt > 0 && dt < 1; quickAt = t; const auto near_ = [&](float &v, float to, float slow) { v += (to - v) * (fits ? 1 - expf(-dt / slow) : 1); };
  const float d = litres - trip::fuel; litres = trip::fuel; if (fits) { near_(flow, d >= 0 && d < .5f ? d / (dt * mapScale) * 3600 : flow, 1.f); near_(pace, kmh, 1.f); } else { flow = 0; pace = kmh; }          // litres an hour, km/h
  if (fits && sumKm < 30) { sumKm += kmh * dt / 3600 * mapScale; if (d >= 0 && d < .5f) sumL += d; if (sumKm >= 30) { say(SCS_LOG_TYPE_message, "[LaneAssist] fuel over 30 km: %.1f l/100 km", sumL / sumKm * 100); say(SCS_LOG_TYPE_message, "[LaneAssist] fuel, the game's average: %.1f l/100 km", average); } }
  if (t - figAt >= 100) listen(); if (trip::perKm > .001f) average = trip::perKm * 100;
  onRoad = game[0].ok ? !game[0].hour : kmh > (onRoad ? 17 : 20); const float use = game[0].ok && !strncmp(game[0].unit, "l/", 2) ? game[0].v : onRoad ? flow / (pace > 15 ? pace : 15) * 100 : flow, all = onRoad ? 60.f : 15.f;          // the game's number; without it, or in miles a gallon (there less is more), our own reckoning
  near_(needle, use >= all ? 1.f : use / all, .25f); near_(softAir, air * .0689476f, .15f); near_(softOil, oil * .0689476f, .15f); near_(softWater, water, .5f);
  if (t - figAt >= 100) { figAt = t; figUse = use < .3f ? 0 : use; figOil = softOil; } return true;
}
static SCSAPI_VOID whole(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t c) { const bool b = v != nullptr; if (b) *(int *)c = v->value_s32.value; (c == &rest ? restKnown : stopKnown) = b; }
static bool waterKnown; static SCSAPI_VOID onWater(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { if ((waterKnown = v != nullptr)) water = v->value_float.value; }
static ULONGLONG startedAt; static SCSAPI_VOID warns(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t c) { *(bool *)c = v && v->value_bool.value; }
static SCSAPI_VOID onBlue(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { lowBlue = v && v->value_bool.value; }
static SCSAPI_VOID scaled(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { const float s = v ? v->value_float.value : 1; mapScale = s >= .5f && s < 100 ? s : 1; }
static SCSAPI_VOID onPause(const scs_event_t e, const void *const, const scs_context_t) { paused = e == SCS_TELEMETRY_EVENT_paused; if (!paused) begun = true; }
static bool driving() { return begun && !paused; }
// A key as it is written in LaneAssist.txt: "[", "K", "F9", "Num1", "Ctrl+K", "none" or a number of Windows. The key itself, with 0x100 for Ctrl, 0x200 for Alt, 0x400 for Shift; 0 no key, -1 not understood
enum { CTRL = 0x100, ALT = 0x200, SHIFT = 0x400 };
static int keyOf(const char *t) {
  char s[40]; int n = 0, m = 0; for (; *t && n < 39; t++) if ((unsigned char)*t > ' ') s[n++] = *t >= 'A' && *t <= 'Z' ? *t + 32 : *t; s[n] = 0; char *p = s;          // spaces do not matter, nor do capitals
  static const struct { const char *s; int bit; } MODS[] = {{"ctrl+", CTRL}, {"control+", CTRL}, {"strg+", CTRL}, {"alt+", ALT}, {"shift+", SHIFT}}; for (bool more = true; more;) { more = false; for (auto &x : MODS) { const size_t l = strlen(x.s); if (!strncmp(p, x.s, l) && p[l]) p += l, m |= x.bit, more = true; } }
  if (!*p) return -1; if (!strcmp(p, "none") || !strcmp(p, "off")) return 0;
  static const struct { const char *s; int key; } NAMES[] = {{"space", 0x20}, {"tab", 9}, {"enter", 13}, {"backspace", 8}, {"insert", 0x2d}, {"delete", 0x2e}, {"home", 0x24}, {"end", 0x23}, {"pageup", 0x21}, {"pagedown", 0x22}, {"left", 0x25}, {"up", 0x26}, {"right", 0x27}, {"down", 0x28}, {"pause", 0x13}, {"scrolllock", 0x91}, {"num*", 0x6a}, {"num+", 0x6b}, {"num-", 0x6d}, {"num.", 0x6e}, {"num/", 0x6f}, {"mouse4", 5}, {"mouse5", 6}};
  for (auto &x : NAMES) if (!strcmp(p, x.s)) return m | x.key;
  if (!strncmp(p, "num", 3) && p[3] >= '0' && p[3] <= '9' && !p[4]) return m | (0x60 + p[3] - '0');
  if (p[0] == 'f' && p[1] >= '1' && p[1] <= '9') { char *e; const long f = strtol(p + 1, &e, 10); return !*e && f < 25 ? m | (0x6f + f) : -1; }
  if (p[1]) { char *e; const long k = strtol(p, &e, 0); return !*e && k > 0 && k < 255 ? m | k : -1; }
  if ((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) return m | (*p >= 'a' ? *p - 32 : *p);
  const char *c = strchr("[]\\;'-=,./`", *p); if (!c) return -1; const SHORT k = VkKeyScanW((wchar_t)*p); if (k != -1 && (k & 255)) return m | (k & 255) | (k & 0x100 ? SHIFT : 0) | (k & 0x200 ? CTRL : 0) | (k & 0x400 ? ALT : 0);          // where this sign is on the keyboard in use
  static const unsigned char K[] = {0xdb, 0xdd, 0xdc, 0xba, 0xde, 0xbd, 0xbb, 0xbc, 0xbe, 0xbf, 0xc0}; return m | K[c - "[]\\;'-=,./`"];
}
static bool isDown(int k) { return (GetAsyncKeyState(k) & 0x8000) || (k == 0x11 && (GetAsyncKeyState(0x19) & 0x8000)) || hold::down(k); }          // the right Ctrl of a Korean keyboard is a key of its own (Hanja)
static bool held(int k) { return k > 0 && isDown(k & 255) && ((k & CTRL) != 0) == isDown(0x11) && ((k & ALT) != 0) == isDown(0x12) && ((k & SHIFT) != 0) == isDown(0x10); }          // with just the keys that were asked for: Ctrl+K is not K
static bool place(wchar_t *p) { const DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", p, MAX_PATH - 30); if (!n || n > MAX_PATH - 30) return false; wcscat(p, L"\\LaneAssist_panels.txt"); return true; }
static void remember(bool save) {                                          // what stands on both sides, and the keys that were chosen in the game (they count more than those of LaneAssist.txt)
  wchar_t p[MAX_PATH]; if (!place(p)) return; FILE *f = _wfopen(p, save ? L"w" : L"r"); if (!f) return; const int *w = keysWanted;
  if (save) fprintf(f, "panes %d %d\nsize %d %d\nkeys %d %d %d\nnews %d\n", kind[0], kind[1], small_, mini_, w[0], w[1], w[2], (int)news::on), score::save(f);
  else { char l[100]; while (fgets(l, sizeof l, f)) { int a, b, c; if (sscanf(l, " news %d", &a) == 1) news::on = a != 0; { int m_ = 1; if (sscanf(l, " size %d %d", &a, &m_) >= 1) small_ = a >= 0 && a < 3 ? a : 1, mini_ = m_ >= 0 && m_ < 3 ? m_ : 1; } score::load(l); const bool before = sscanf(l, " sides %d %d", &a, &b) == 2; if (before) a += a > TRIP, b += b > TRIP;          // up to 1.1 the empty window was the eighth one, in 1.2 the ninth
    const bool older = before || sscanf(l, " windows %d %d", &a, &b) == 2; if (older) a += a > SCORE, b += b > SCORE;
    if ((older || sscanf(l, " panes %d %d", &a, &b) == 2) && a >= 0 && a < KINDS && b >= 0 && b < KINDS && (a != b || a == NONE)) kind[0] = a, kind[1] = b; const auto good = [](int k) { return k >= 0 && k < 0x800 && (!k || ((k & 255) > 2 && (k & 255) < 255)); }; if (sscanf(l, " keys %d %d %d", &a, &b, &c) == 3 && good(a) && good(b) && good(c) && c) keysWanted[0] = a, keysWanted[1] = b, keysWanted[2] = c == 0x1dc ? USUAL[2] : c; } }
  fclose(f);
}
static bool looked() { DWORD id = 0; const HWND w = GetForegroundWindow(); if (w) GetWindowThreadProcessId(w, &id); return id == GetCurrentProcessId(); }
static void choose(int side, int way) { int &p = kind[side]; do p = (p + way + KINDS) % KINDS; while (p == kind[1 - side] && p != NONE); chosen = true; remember(true); }          // the next one that does not stand on the other side; the empty one may stand on both
static void press(int side) { choose(side, 1); }
static void resize(bool page_, int way = 1) { int &x = page_ ? mini_ : small_; x = (x + (way > 0 ? 1 : 2)) % 3; chosen = true; remember(true); }          // normal, middle, large and round
static void text(char *o, const char *f, double v, bool known = true) { char d[24]; snprintf(d, sizeof d, f, v); trip::six(known ? d : "-", o); }
static void hours(char *o, int m, bool known) { char d[16]; if (m < 0) m = 0; snprintf(d, sizeof d, "%d:%02d", m / 60, m % 60); trip::six(known ? d : "-", o); }
static float part(float v, float all) { const float p = all > 0 && v > 0 ? v / all : 0; return p > 1 ? 1.f : p; } static short wide(float p, int w) { return (short)(p * w * 1.2f + .5f); }          // the windows are drawn 1.2 times as large as laid out (build.py)
// The customer waits: the game plays its music and says so from hurry_up_timer (economy_data.sii: 114) minutes before the delivery is due
static unsigned due_, now_; static bool pressing() { return due_ && due_ != ~0u && now_ && (long long)due_ - now_ <= 114; }
static SCSAPI_VOID minutes(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { now_ = v ? v->value_u32.value : 0; }
static void config(const scs_telemetry_configuration_t *c) {
  if (!strcmp(c->id, SCS_TELEMETRY_CONFIG_job)) { due_ = 0; for (auto a = c->attributes; a->name; a++) if (!strcmp(a->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_delivery_time) && a->value.type == SCS_VALUE_TYPE_u32) due_ = a->value.value_u32.value; return; }
  if (strcmp(c->id, SCS_TELEMETRY_CONFIG_truck)) return; tankF = tankB = 0; for (auto a = c->attributes; a->name; a++) if (a->value.type == SCS_VALUE_TYPE_float) { if (!strcmp(a->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_fuel_capacity)) tankF = a->value.value_float.value; if (!strcmp(a->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_adblue_capacity)) tankB = a->value.value_float.value; } }
// Which page is to be seen: the window keeps its pages by number (100... 800); a page that is hidden has its bit cleared. Only read.
static unsigned char *anchor; static int page, told; static ULONGLONG pageAt, openAt; static const signed char TABS[9] = {-1, 3, 4, 4, 4, 5, 0, 1, 2};
static int pageNow() {
  unsigned char *o = anchor; for (int up = 0; o && up < 5; up++) { unsigned char *w = nullptr; if (!rd(o + 0x58, &w, 8) || !w) return 0; unsigned char *list = nullptr; unsigned long long n = 0; if (!rd(w + 0x70, &list, 8) || !rd(w + 0x78, &n, 8)) return 0;
    if (list && n >= 8 && n < 64) { unsigned char *c[64]; int pages = 0, on = 0; if (rd(list, c, n * 8)) for (unsigned i = 0; i < n; i++) { unsigned id = 0, bits = 0; if (!c[i] || !rd(c[i] + 0x14, &id, 4) || !rd(c[i] + 0x60, &bits, 4)) continue; if (id >= 100 && id <= 800 && id % 100 == 0) { pages++; if (bits >> 27 & 1) on = on ? -1 : (int)id / 100; } } if (pages == 8) return on > 0 ? on : 0; }
    o = w; }
  return 0;
}
// two dashes stand there only while the engine is off
static void moving(float kmh) {                                               // the parts that move all the time
  for (int i = 0; i < 2; i++) { Side &s = want.s[i]; 
    if (kind[i] == USE) { s.seen = 1u << P_USE | 1u << (onRoad ? P_ROAD : P_STAND) | 1u << (onRoad ? P_PERKM : P_HOUR); trip::six("", s.num[7]); trip::six("", s.num[8]); if (game[0].ok) trip::six(game[0].num, s.num[onRoad ? 7 : 8]); else if (onRoad) text(s.num[7], "%.1f", figUse > 999 ? 999.f : figUse); else if (scale::rpm > 100 || figUse > .05f) text(s.num[8], "%.1f", figUse); else trip::six("--", s.num[8]); s.bar[2] = wide(part(needle, 1), 210); }
    if (kind[i] == AIR) s.bar[3] = wide(part(softAir, 12), 180);
    if (kind[i] == ENGINE) { if (asPsi) text(s.num[14], "%.0f", figOil * 14.50377f); else text(s.num[14], "%.1f", figOil); s.bar[4] = wide(part(softWater, 130), 210); s.bar[5] = wide(part(softOil, 7), 210); } }
}
static void tall() { want.tall = (short)height::place(); for (int k = 0; k < 3; k++) height::field(height::mm[k], want.high[k]); }          // the height of the suspension: twenty times a second while it moves
static bool frame(float kmh, bool here) {                                    // true when something is to be written
  { const bool d = held(keys[2]) || held(USUAL[2]); if (d && !down[2] && looked()) ui::ask(); down[2] = d; }          // looked at in both threads: whichever sees it first
  for (int i = 0; i < 2; i++) { const bool d = held(keys[i]); if (d && !down[i] && !ui::busy() && looked() && here && !paused) press(i); down[i] = d; }
  { ui::watch(); char m[260]; while (ui::told(m, sizeof m)) say(SCS_LOG_TYPE_message, m); }          // for the log: from this thread only
  const ULONGLONG t = GetTickCount64(); if (here && t - pageAt > 80) { pageAt = t; const int p = pageNow(); if (p && p != page) { page = p; openAt = t; chosen = true; if (!told++) say(SCS_LOG_TYPE_message, "[LaneAssist] dashboard: page %.0f is shown", p); } if (openAt && t - openAt > 3500) openAt = 0, chosen = true; }
  if (score::changed) score::changed = false, chosen = true, remember(true);          // new stars: at once, and kept
  const short red_ = leaving && (t - leftAt) / 220 % 2 == 0 ? (short)leaving : 0; if (red_ != want.leave || standby != want.wait || danger != (want.danger != 0)) chosen = true;          // the line of the lane that is left blinks
  const bool fast = quick(t, kmh); if (!chosen && at && t - at < 250) { static ULONGLONG hi; const bool up = height::moved && t - hi > 45; if (up) hi = t, height::moved = false, tall(); if (fast) moving(kmh); return (fast || up) && memcmp(&want, &done, sizeof want); } chosen = false; at = t;
  asPsi = varOf(psi) > .5; const bool warmF = varOf(hotter) > .5; { const char *lb = varText(pounds); weigh::thousands = !strcmp(lb, "lb_only"); weigh::per = weigh::thousands ? 2.204623f : !strcmp(lb, "lb") ? .984207f : !strcmp(lb, "lb_short") ? 1.102311f : 1; }
  memset(&want, 0, sizeof want); want.small = (short)small_; const bool f = !fatigue || varOf(fatigue) > .5, m = !mandatory || varOf(mandatory) > .5; const float pf = part(trip::fuel, tankF), pb = part(trip::adblue, tankB);
  for (int i = 0; i < 2; i++) { Side &s = want.s[i]; for (auto &n : s.num) trip::six("", n);
    switch (kind[i]) {
    case FUEL: s.seen = 1u << P_FUEL; if (game[4].ok) trip::six(game[4].num, s.num[0]); else text(s.num[0], "%.0f", trip::reach, trip::reach >= 0); if (game[5].ok) trip::six(game[5].num, s.num[1]); else text(s.num[1], "%.0f", pf * 100, tankF > 0 && trip::fuel >= 0); memcpy(s.num[2], trip::now[4], 6); memcpy(s.num[3], trip::now[2], 6); if (game[6].ok) trip::six(game[6].num, s.num[4]); else text(s.num[4], "%.0f", pb * 100, tankB > 0 && trip::adblue >= 0); memcpy(s.num[5], trip::now[3], 6); s.bar[0] = wide(pf, 210); s.bar[1] = wide(pb, 210); break;
    case USE: if (game[1].ok) trip::six(game[1].num, s.num[6]); else text(s.num[6], "%.1f", average, average > .1f); break;
    case TRIP: s.seen = 1u << P_TRIP; if (game[3].ok && strlen(game[3].all) > 5) strcpy(want.longTrip, game[3].all); for (int k = 0; k < 3; k++) trip::six(game[1 + k].ok ? game[1 + k].num : "-", s.num[20 + k]); break;
    case SCORE: s.seen = 7u << P_ROW; break;
    case HARM: { wear::read(); s.seen = (wear::trailer[0] < 0 ? 3u : 7u) << P_HARM; want.harm = wear::levels(); const int v[7] = {wear::truck[0], wear::truck[1], wear::truck[2], wear::trailer[0], wear::trailer[1], wear::trailer[2], wear::load}; for (int k = 0; k < 7; k++) text(s.num[23 + k], "%.0f", v[k], v[k] >= 0);
      static int was[7] = {-2}, lines; if (memcmp(was, v, sizeof was) && lines < 40) { memcpy(was, v, sizeof was); lines++; char m_[190]; snprintf(m_, sizeof m_, "[LaneAssist] damage, wear, wheels: truck %d %d %d, trailer %d %d %d, load %d; the route advisor shows %.1f and %.1f", v[0], v[1], v[2], v[3], v[4], v[5], v[6], wear::advisor[0] * 100, wear::advisor[1] * 100); say(SCS_LOG_TYPE_message, m_); } } break;
    case WEIGHTS: s.seen = 1u << P_WEIGHTS; for (int k = 0; k < 4; k++) weigh::field(weigh::slot(12 + k), s.num[9 + k]); break;
    case AIR: s.seen = 1u << P_AIR; break;
    case ENGINE: s.seen = 1u << P_ENGINE; text(s.num[13], "%.0f", warmF ? water * 1.8f + 32 : water); text(s.num[15], "%.1f", volt); break;
    case WAY: s.seen = 1u << P_WAY | (f ? 1u << P_BED : 0) | (m ? 1u << P_STOP : 0) | (f || m ? 1u << P_EITHER : 0); memcpy(s.num[16], trip::now[0], 6); memcpy(s.num[17], trip::now[1], 6); if (f) hours(s.num[18], rest, restKnown); if (m) hours(s.num[19], stop, stopKnown); } }
  trip::six("", want.gap); if (gapAt && t - gapAt < 600) { if (gapNow < 0 || fabsf(gap - gapNow) > .65f) gapNow = (int)(gap + .5f); want.ahead = 1; text(want.gap, "%.0f", gapNow > 999 ? 999 : gapNow); } else gapNow = -1;          // the vehicle ahead, metres
  want.tab = openAt && TABS[page] >= 0 ? (short)(TABS[page] + 1) : 0; for (int k = 0; k < 2; k++) { const int l = weigh::lifted(k); want.lift |= (short)((l == 1 || (l == 3 && t / 400 % 2) ? 1 : l == 2 ? 2 : 0) << k * 2); }          // up, down, or blinking on the way
  if (waterKnown) cold = water < (cold ? 55 : 50); want.lamps = (short)((waterKnown && cold ? 1 : 0) | (lowBlue ? 2 : 0));
  want.danger = danger; want.leave = red_; want.wait = (short)standby;
  { // the notifications: the engine's and the air's stand in the first row by the game itself, ours below them, the urgent ones first (notes.py has the same order)
    const bool engine = lit(0), thin = lit(2), runs = scale::rpm > 300; if (!runs) startedAt = t; const bool warm = t - startedAt > 4000;          // an engine that stands has no oil pressure
    // the breaks as in the game's own messages: from 120 minutes before the one that the law asks for, and when 85 per cent of the 11 hours are driven; not when switched off in the settings
    const bool on[9] = {emergency, hot, oilLow && warm, engine && thin, m && stopKnown && stop <= 120, f && restKnown && rest < 100, lit(1), lowBlue, flat && warm}; int row = engine || thin, all = 0; bool red = false, amber = false; for (int k = 0; k < 9; k++) if (on[k]) { all++; (k < 3 ? red : amber) = true; if (row < 4) want.rows |= 1ull << (k * 4 + row++); }
    all += engine || thin; want.alert = (short)((red && !thin ? 2 : amber && !engine && !thin ? 1 : 0) | (all ? 4 : 0)); if (all) text(want.count, "%.0f", all); else trip::six("", want.count); }
  for (int k = 0; k < 4; k++) { const int v = weigh::third(k); weigh::field(v, want.rear[k]); if (v >= 0) want.behind |= (short)(1 << k); }          // 8x4: the third axle and the sum
  want.low = (short)((lit(1) ? 1 : 0) | (lowBlue ? 2 : 0) | (f && restKnown && rest < 100 ? 4 : 0) | (m && stopKnown && stop <= 120 ? 8 : 0) | (pressing() ? 16 : 0));          // what runs short is amber in the windows too, at the same time as its notification
  tall();
  want.dim = 0; for (int k = 0; k < 3; k++) { want.star[k] = score::stars[k]; const int n = score::percent(k); char d[12] = "--"; if (n >= 0) snprintf(d, sizeof d, "%d", n); trip::six(d, want.percent[k]); if (score::lately(k)) want.dim |= (short)(1 << k); }          // the driving score; what has just been given stands out
  want.pulled = (short)weigh::pictures(); for (int k = 0; k < 3; k++) weigh::field(weigh::two(k), want.two[k]);          // the pictures with a trailer
  { const char *u[5] = {trip::miles ? "mi" : "km", game[1].unit, game[0].hour ? game[0].unit : "", game[2].unit, game[3].unit}; for (int k = 0; k < 5; k++) if (!k || (k == 2 ? game[0].ok : game[k == 1 ? 1 : k - 1].ok)) strcpy(want.unit[k], u[k]); }          strcpy(want.unit[5], weigh::thousands ? "klb" : "ton"); strcpy(want.unit[6], warmF ? "\xC2\xB0" "F" : "\xC2\xB0" "C"); strcpy(want.unit[7], asPsi ? "psi" : "bar");          // distances, use, use while standing, average speed, trip, weight, coolant, oil
  moving(kmh); return memcmp(&want, &done, sizeof want) != 0;
}
struct Place { const char *num; int bar; bool on; signed char low; const char *unit, *wide; };        // what an element is to show: a number, a bar or neither; low: 1 in amber, 2 in red, 0 in its own colour, -1 left alone, 4... the pictures of the fuel window, that have one number (the fuel's 1, the AdBlue's 2)
static int lowOf(const Want &w, int i) { if (i >= NUM + 23 && i < BAR) return w.harm >> (i - NUM - 23) * 2 & 3; if (i == P_HARM + 1 || i == P_HARM + 2) return w.harm >> (i == P_HARM + 1 ? 14 : 16) & 3; if (i == LOAD) return w.harm >> 12 & 3; static const struct { signed char i, bit; } OF[] = {{7, 16}, {36, 16}, {37, 16}, {8, 4}, {9, 8}, {20, 1}, {21, 1}, {22, 1}, {23, 2}, {24, 2}, {25, 2}, {38, 4}, {39, 8}, {50, 1}, {51, 2}}; if (!i) return 4 + (w.low & 3); for (auto &o : OF) if (o.i == i) return (w.low & o.bit) != 0; return -1; }
static const char *unitOf(const Want &w, int j) { static const signed char U[23] = {0, -1, -1, 0, -1, -1, 1, 1, 2, -1, -1, -1, -1, 6, 7, -1, 0, -1, -1, -1, 1, 3, 4}; return j >= 0 && j < 23 && U[j] >= 0 ? w.unit[U[j]] : nullptr; }
// the unit behind a number, between the last two tags: written over in its own place, that keeps its length; what does not fit is left out rather than cut
static void unitIn(char *s, const char *u) { if (!u || !*u) return; char *e = s, *z = nullptr; while ((e = strstr(e, "</font>")) != nullptr) z = e++; if (!z) return; char *a = z; while (a > s && a[-1] != '>') a--; const size_t room = z - a; const bool gap_ = *a == ' '; char b[24]; if (!strcmp(u, "gal/h") && room < 6) u = "gph"; snprintf(b, sizeof b, "%s%s", gap_ ? " " : "", u); if (strlen(b) > room) snprintf(b, sizeof b, "%s", u); if (strlen(b) > room) *b = 0; memset(a, ' ', room); memcpy(a, b, strlen(b)); }
static bool ends(const char *s, const char *a, const char *b) { const char *z = nullptr, *e = s; while ((e = strstr(e, "</font>")) != nullptr) z = e++; return z && z - s > 4 && ((z[-1 - (int)strlen(a)] == '>' && !strncmp(z - strlen(a), a, strlen(a))) || (z[-1 - (int)strlen(b)] == '>' && !strncmp(z - strlen(b), b, strlen(b)))); }          // the last text is one of these two
// The side windows are there in three sizes: the normal ones have numbers SMALL higher, those in the middle twice as much. Only one of the three is to be seen
enum { SMALL = 260 }; static bool sided(int i) { return (i >= 0 && i < COMMON) || i == COMMON + 71 || i == COMMON + 72; } static int plain(int i) { return i >= SMALL && sided(i - SMALL) ? i - SMALL : i >= 2 * SMALL && sided(i - 2 * SMALL) ? i - 2 * SMALL : i; }
static Place place_(const Want &w, int i) {
  if (i >= COMMON) { i -= COMMON; if (i > 73) return {i < 84 ? w.high[height::of(i - 74)] : nullptr, -1, (w.tall >> (i - 74) & 1) != 0, -1}; if (i > 70) return {nullptr, -1, (w.low & 2) && (w.s[i - 71].seen >> P_FUEL & 1), -1}; if (i > 67) return {w.two[i - 68], -1, w.pulled > 15, -1}; if (i > 62) return {nullptr, -1, (w.pulled >> (i - 63) & 1) != 0, -1}; if (i > 59) return {nullptr, -1, w.wait == i - 59, -1}; if (i > 57) return {nullptr, -1, (w.leave >> (i - 58) & 1) != 0, -1}; if (i == 57) return {w.count, -1, (w.alert >> 2 & 1) != 0, -1}; if (i > 53) return {nullptr, -1, (w.alert >> (i - 54) & 1) != 0, -1}; if (i > 17) return {nullptr, -1, (w.rows >> (i - 18) & 1) != 0, -1}; if (i > 15) return {nullptr, -1, (w.lamps >> (i - 16) & 1) != 0, -1}; if (i > 11) return {w.rear[i - 12], -1, (w.behind >> (i - 12) & 1) != 0, -1}; if (!i) return {w.gap, -1, w.ahead != 0, (signed char)(w.danger ? 2 : 0)}; return {nullptr, -1, i == 1 ? w.tab != 0 : i < 8 ? w.tab == i - 1 : (w.lift >> (i - 8) & 1) != 0, -1}; }
  const Side &s = w.s[i / SIDE]; i %= SIDE; const signed char low = (signed char)lowOf(w, i); if (i < NUM) return {nullptr, -1, (s.seen >> i & 1) != 0, low, i == P_WEIGHTS ? w.unit[5] : nullptr}; if (i < BAR) return {s.num[i - NUM], -1, (s.seen >> NUM_OF[i - NUM] & 1) != 0, low, unitOf(w, i - NUM), i - NUM == 22 ? w.longTrip : nullptr}; if (i == LOAD) return {nullptr, -1, (s.seen >> (P_HARM + 2) & 1) != 0, low}; const int b = s.bar[i - BAR]; return {nullptr, b, (s.seen >> BAR_OF[i - BAR] & 1) && b > 0, low};
}
static Place of(const Want &w, int i) { const int k = plain(i); if (k < 0 || k >= COUNT) return {nullptr, -1, false, -1}; Place p = place_(w, k); if (sided(k) && (i - k) / SMALL != w.small) p.on = false; return p; }
static int rowOf(int i) { return i < COMMON && i % SIDE >= P_ROW && i % SIDE < P_ROW + 3 ? i % SIDE - P_ROW : -1; }          // a row of the driving score
static bool due(int i) { if (const int r = rowOf(plain(i)); r >= 0 && (want.star[r] != done.star[r] || want.dim != done.dim || memcmp(want.percent[r], done.percent[r], 6))) return true; const Place a = of(want, i), b = of(done, i); return a.on != b.on || a.bar != b.bar || a.low != b.low || (a.num && memcmp(a.num, b.num, 6)) || (a.unit && strcmp(a.unit, b.unit)) || (a.wide && strcmp(a.wide, b.wide)); }
static size_t copy(const char *t, char *s, size_t most) { size_t n = 0; for (; n + 32 <= most; n += 32) { if (!rd(t + n, s + n, 32)) return 0; if (const void *e = memchr(s + n, 0, 32)) return (const char *)e - s; } return 0; }
static bool only(char *t) { char s[1024], old[1024]; const size_t n = copy(t, s, sizeof s); if (n < 30) return false; memcpy(old, s, n + 1); unitIn(s, ends(s, "ton", "klb") ? weigh::thousands ? "klb" : "ton" : trip::miles ? "mi" : "km"); if (!memcmp(old, s, n)) return false; memcpy(t, s, n); return true; }          // a unit that stands alone: beside the AdBlue on the fuel page
static bool write(char *t, int i) {                                          // one element: true when its text has changed
  char s[1024], old[1024]; const size_t n = copy(t, s, sizeof s); if (n < 30 || i < 0 || plain(i) >= COUNT) return false; memcpy(old, s, n + 1); Place p = of(want, i); i = plain(i); static const char AMBER[] = "1BC2F1", RED[] = "503CFF";
  if (const int r = rowOf(i); r >= 0) {          // the sign, the stars and the per cent, each an element of its own
    const char v = !p.on ? '0' : want.dim && !(want.dim >> r & 1) ? '5' : 'F'; for (char *q = s; (q = strstr(q, "<color value=")); q += 13) if (q[13] && q[14] == q[13]) q[13] = q[14] = v;
    if (char *q = strstr(s, "/scania_acc/q")) q[13] = want.star[r] < 0 ? '0' : "0123456789a"[want.star[r]];
    else if (char *e = strstr(s, "</font>")) { if (e - s < 40) return false; int ends_ = 0; for (int k = -6; k < 0; k++) { if (!strchr(" >0123456789-", e[k])) return false; ends_ += e[k] == '>'; } if (ends_ != 1) return false; memcpy(e - 6, want.percent[r], 6); }
    if (!memcmp(old, s, n)) return false; memcpy(t, s, n); return true; }
  if (p.low > 3) { const bool blue = strstr(s, "top=0.75 bottom=0.8125") != nullptr, fuel = strstr(s, "top=0.9375 bottom=1>") != nullptr; if (blue && (p.low & 2)) p.on = false; p.low = fuel ? p.low & 1 : -1; }          // the AdBlue's picture gives way to an amber one (its drop is blue)
  const char a = p.on ? 'F' : '0', *own = i >= COMMON ? "F0DBCC" : i % SIDE == P_HARM + 1 || i % SIDE == P_HARM + 2 || i % SIDE == LOAD ? "B0A195" : i % SIDE < NUM ? "F0DBCC" : i % SIDE < BAR ? "DCCABC" : "9FB200";
  for (char *q = s; (q = strstr(q, "<color value=")); q += 13) if (q[13] && q[14] && (q[13] == 'F' || q[13] == '0') && q[14] == q[13]) { q[13] = q[14] = a; const char *to = p.low == 2 ? RED : p.low ? AMBER : own; if (p.low >= 0 && memcmp(q + 15, to, 6) && (!memcmp(q + 15, own, 6) || !memcmp(q + 15, AMBER, 6) || !memcmp(q + 15, RED, 6))) memcpy(q + 15, to, 6); }
  if (!p.num && p.unit && ends(s, "ton", "klb")) unitIn(s, p.unit);
  if (p.num && p.wide) {          // the trip: up to seven figures, into the blanks that the mod has left before the number
    char *e = strstr(s, "</font>"); if (!e || e - s < 40) return false; char *g = e; while (g > s + 40 && strchr("0123456789.-:", g[-1])) g--; if (g[-1] != '>') return false; g--; while (g > s + 40 && g[-1] == ' ') g--; const int room = (int)(e - g) - 1; if (room < 6 - 1) return false;
    char v[12] = ""; if (*p.wide) strcpy(v, p.wide); else { int k = 0; while (k < 6 && p.num[k] != '>') k++; if (k < 6) { memcpy(v, p.num + k + 1, 5 - k); v[5 - k] = 0; } } if ((int)strlen(v) + 1 > room) strcpy(v, "99999"); const int n_ = (int)strlen(v); memset(g, ' ', e - g); e[-n_ - 1] = '>'; memcpy(e - n_, v, n_); if (p.unit) unitIn(e + 7, p.unit); }
  else if (p.num) { char *e = strstr(s, "</font>"); if (!e || e - s < 40) return false; int ends = 0; for (int k = -6; k < 0; k++) { if (!strchr(" >0123456789.-:+", e[k])) return false; ends += e[k] == '>'; } if (ends != 1) return false; memcpy(e - 6, p.num, 6); if (p.unit) unitIn(e + 7, p.unit); }
  if (p.bar >= 0) { char *e = strstr(s, "yscale=stretch width="); if (!e || e[24] != '>') return false; char d[8]; snprintf(d, sizeof d, "%-3d", p.bar < 1 ? 1 : p.bar); memcpy(e + 21, d, 3); }
  if (!memcmp(old, s, n)) return false; memcpy(t, s, n); return true;
}
static void start(const scs_telemetry_init_params_v100_t *p) {
  at = gapAt = pageAt = openAt = quickAt = figAt = 0; average = flow = pace = needle = litres = softAir = softOil = softWater = figUse = figOil = 0; page = told = 0; onRoad = false; sumKm = sumL = 0; anchor = nullptr; gapNow = -1; rest = stop = 0; restKnown = stopKnown = paused = chosen = down[0] = down[1] = down[2] = false; air = oil = water = volt = 0; memset(&want, 0, sizeof want); memset(&done, 0, sizeof done); kind[0] = FUEL; kind[1] = WEIGHTS; remember(false); fatigue = findVar("g_fatigue"); mandatory = findVar("g_mandatory_break"); hotter = findVar("g_fahrenheit"); psi = findVar("g_psi"); pounds = findVar("g_pounds"); weigh::per = 1; weigh::thousands = false;
  if (!fatigue || !mandatory) say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: the settings for the rest were not found in this game version");
  const auto on = [p](const char *n, float *c) { p->register_for_channel(n, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_none, trip::to, c); };
  on(SCS_TELEMETRY_TRUCK_CHANNEL_brake_air_pressure, &air); on(SCS_TELEMETRY_TRUCK_CHANNEL_oil_pressure, &oil); waterKnown = cold = lowBlue = false; p->register_for_channel(SCS_TELEMETRY_TRUCK_CHANNEL_water_temperature, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_no_value, onWater, nullptr); p->register_for_channel(SCS_TELEMETRY_TRUCK_CHANNEL_adblue_warning, SCS_U32_NIL, SCS_VALUE_TYPE_bool, SCS_TELEMETRY_CHANNEL_FLAG_none, onBlue, nullptr);
  emergency = hot = oilLow = flat = false; startedAt = GetTickCount64(); { const auto bell = [p](const char *n, bool *c) { p->register_for_channel(n, SCS_U32_NIL, SCS_VALUE_TYPE_bool, SCS_TELEMETRY_CHANNEL_FLAG_none, warns, c); }; bell(SCS_TELEMETRY_TRUCK_CHANNEL_brake_air_pressure_emergency, &emergency); bell(SCS_TELEMETRY_TRUCK_CHANNEL_water_temperature_warning, &hot); bell(SCS_TELEMETRY_TRUCK_CHANNEL_oil_pressure_warning, &oilLow); bell(SCS_TELEMETRY_TRUCK_CHANNEL_battery_voltage_warning, &flat); } on(SCS_TELEMETRY_TRUCK_CHANNEL_battery_voltage, &volt);
  due_ = now_ = 0; p->register_for_channel(SCS_TELEMETRY_CHANNEL_game_time, SCS_U32_NIL, SCS_VALUE_TYPE_u32, SCS_TELEMETRY_CHANNEL_FLAG_none, minutes, nullptr);
  mapScale = 1; memset(game, 0, sizeof game); p->register_for_channel(SCS_TELEMETRY_CHANNEL_local_scale, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_none, scaled, nullptr);
  p->register_for_channel("rest.stop", SCS_U32_NIL, SCS_VALUE_TYPE_s32, SCS_TELEMETRY_CHANNEL_FLAG_no_value, whole, &rest); p->register_for_channel("mandatory.break", SCS_U32_NIL, SCS_VALUE_TYPE_s32, SCS_TELEMETRY_CHANNEL_FLAG_no_value, whole, &stop);
  p->register_for_event(SCS_TELEMETRY_EVENT_paused, onPause, nullptr); p->register_for_event(SCS_TELEMETRY_EVENT_started, onPause, nullptr);
}
}
