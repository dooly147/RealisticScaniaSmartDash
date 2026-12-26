// The driving score, after Scania's own Driver Support: how hills are used, how gently the truck is slowed down, how early the driver sees that he has to. Each situation gives up to five stars, the per cent are the
// mean of the last ones. What a driver of the game cannot help is left out: below 15 km/h, with the cruise control, when the emergency brake warns. A hill that can hardly be seen on the screen only counts when it went well.
namespace score {
enum { HILL, BRAKE, AHEAD, ROWS }; constexpr int KEEP = 20;
struct In { double t; float kmh, limit, cruise, throttle, brake, y; int retarder; bool blink, alarm; };          // the pedals are those of the driver, not what the truck makes of them
static signed char stars[ROWS] = {-1, -1, -1}; static unsigned char had[ROWS][KEEP]; static int count[ROWS]; static double at_[ROWS]; static bool fresh;          // half stars, 2 to 10; -1 none yet
static int percent(int r) { const int n = count[r] < KEEP ? count[r] : KEEP; if (!n) return -1; int s = 0; for (int i = 0; i < n; i++) s += had[r][i]; return (int)(s * 10.f / n + .5f); }
static void give(int r, float s, double t) { int h = (int)(s * 2 + .5f); h = h < 2 ? 2 : h > 10 ? 10 : h; stars[r] = (signed char)h; had[r][count[r] % KEEP] = (unsigned char)h; count[r]++; at_[r] = t; fresh = true; }
struct Sample { double t, d; float kmh, y, throttle; }; constexpr int N = 256; static Sample ring[N]; static long long n_; static const Sample &back(int k) { return ring[(n_ - 1 - k + N * 4) % N]; }
static double lastT, dist, offAt, cruiseAt, blinkAt, alarmAt; static float offKmh; static bool pressed, ready_; static int offRet;
static struct { bool on, spoilt; double from, last, coast; float v0, v1, most; bool early; } b;
static struct { bool on, spoilt, turning, given; double from, lead, over, all; float y0, low, steep, before; double d0, steepD; } h;
static void reset() { memset(ring, 0, sizeof ring); n_ = 0; lastT = dist = 0; offAt = 0; cruiseAt = blinkAt = alarmAt = -1000; pressed = ready_ = false; b = {}; h = {}; offKmh = 0; offRet = 0; }
static float slope(float span) { if (n_ < 8) return 0; const Sample &a = back(0); const int m = n_ < N ? (int)n_ : N; for (int k = 1; k < m; k++) { const double d = a.d - back(k).d; if (d >= span) { const float g = (float)((a.y - back(k).y) / d * 100); return g > 15 || g < -15 ? 0 : g; } } return 0; }          // per cent over the last metres
static void slowed(double t) {
  const float drop = b.v0 - b.v1; b.on = false; if (b.spoilt || drop < 10) return; const float most = b.most;
  float s = 5 - (most - 7) / 2.75f; if (s < 1) s = 1; if (b.early) s += .5f; give(BRAKE, s > 5 ? 5 : s, t);
  float need = most * .27f; if (need < .8f) need = .8f; const float part = (float)b.coast / need; give(AHEAD, 1 + 4 * (part > 1 ? 1 : part), t);
}
static void passed(double t) {
  h.on = false; const float high = h.y0 - h.low; if (h.spoilt || high < 4) return; const bool real = h.steep >= 6 && h.steepD >= 80 && high >= 8;          // one that can be seen: it counts either way; overtaking or turning off the driver may need the pedal, then only when it went well
  float s = h.lead > -2.5 ? 5 : 5 - 4 * h.before; if (h.lead > 0 && h.lead < 1.5) s = 5 - 2 * h.before; if (s < 1) s = 1; if (h.all > 0) s -= (float)(h.over / h.all) * 1.5f; if (s < 1) s = 1;
  if (real ? s >= 4 || !h.turning : s >= 4 && h.steep >= 4 && !h.turning) give(HILL, s, t);
}
static void step(const In &i) {
  if (lastT > 0 && (i.t - lastT > 1.5 || i.t < lastT)) reset(); if (lastT > 0 && i.t - lastT < .09) return; const double dt = lastT > 0 ? i.t - lastT : 0; lastT = i.t; dist += i.kmh / 3.6 * dt;
  if (n_ && fabsf(i.y - back(0).y) > 6) { reset(); lastT = i.t; }          // put somewhere else
  ring[n_ % N] = {i.t, dist, i.kmh, i.y, i.throttle}; n_++;
  if (i.cruise > .5f) cruiseAt = i.t; if (i.blink) blinkAt = i.t; if (i.alarm) alarmAt = i.t; const bool cruised = i.t - cruiseAt < 5, alarmed = i.t - alarmAt < 3;
  const bool gas = i.throttle > .05f; if (gas) pressed = true, offRet = 0; else { if (pressed) offAt = i.t, offKmh = i.kmh; pressed = false; if (i.retarder > offRet) offRet = i.retarder; }
  // slowing down with the foot brake; pressed again within 2.5 seconds it is still the same one
  const bool foot = i.brake > .02f;
  if (!b.on && foot && i.kmh > 15) { b = {}; b.on = true; b.from = b.last = i.t; b.v0 = b.v1 = i.kmh; b.coast = pressed ? 0 : i.t - offAt; b.early = !pressed && b.coast > 2 && offKmh - i.kmh >= 3 && offRet > 0; }
  if (b.on) { if (cruised || alarmed) b.spoilt = true; if (foot) b.last = i.t, b.v1 = i.kmh > 15 ? i.kmh : 15;
    if (i.kmh > 15) for (int k = 1; k < 30 && k < n_; k++) { const Sample &a = back(k); if (a.t < b.from - .4) break; if (i.t - a.t >= .95) { const float m = (float)((a.kmh - i.kmh) / (i.t - a.t)); if (m > b.most) b.most = m; break; } }
    if (i.kmh <= 15 || i.throttle > .25f || i.t - b.last > 2.5) { if (i.kmh <= 15) b.v1 = 15; slowed(i.t); } }
  // a hill: where it begins to go down, whether the foot was off the pedal before that, and what it was used for
  const float g = slope(30); if (!h.on && g < -1.2f && i.kmh > 40) { h = {}; h.on = true; h.from = i.t; h.d0 = dist; h.y0 = h.low = i.y; h.lead = pressed ? -99 : i.t - offAt; double sum = 0; int c = 0; for (int k = 0; k < 100 && k < n_ && i.t - back(k).t < 5; k++) sum += back(k).throttle, c++; h.before = c ? (float)(sum / c) : 0; }
  if (h.on) { if (cruised || i.kmh < 25) h.spoilt = true; if (i.t - blinkAt < 30) h.turning = true; if (h.lead < -90 && !gas && i.t - h.from < 2.5) h.lead = h.from - i.t; if (i.y < h.low) h.low = i.y; if (-g > h.steep) h.steep = -g; if (g < -6) h.steepD += i.kmh / 3.6 * dt;
    h.all += dt; const float top = i.limit > 20 ? i.limit : 80; if (gas && i.kmh > top - 5) h.over += dt * (i.throttle > .5f ? 1 : i.throttle * 2);
    if (h.given) { if (g > -.8f) h.on = false; } else if (g > -.8f || i.t - h.from > 40) { passed(i.t); if (g <= -.8f) h.on = h.given = true; } }          // a long way down is one hill
}
}
