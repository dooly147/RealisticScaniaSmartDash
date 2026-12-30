// The road ahead: the game tells nobody where it goes up or down, so the ways down of its own map are kept here (hilldata.h). The sign can then come before the top, as in the real one.
// Only a hint: what is rated is still what the truck feels. On a road that is not in there (map mods) nothing comes, and everything is as it was
#include "hilldata.h"
namespace hillmap {
#pragma pack(push, 1)
struct Hill { int x, z; short y, dy; signed char dx, dz; unsigned char s[12]; };          // the place where it begins (1/8 m, 1/16 m), the road 60 m before it (cm, 1/2 m), then the slope of every 25 m (1/10 per cent)
#pragma pack(pop)
static_assert(sizeof(Hill) == 26); static const Hill *all() { return (const Hill *)hillData; }
static int target = -1, on_ = -1; static double left_, past, px, pz; static bool have; static ULONGLONG looked;
static void reset() { target = on_ = -1; have = false; looked = 0; }
// how well a place fits: metres to it along the road, or -1
static float fits(const Hill &h, double x, double y, double z, float hx, float hz) {
  const float vx = (float)(h.x / 8. - x), vz = (float)(h.z / 8. - z), al = vx * hx + vz * hz; if (al < 0 || al > 95) return -1;
  const float ax = -h.dx / 2.f, az = -h.dz / 2.f, n = sqrtf(ax * ax + az * az); if (n < 5) return -1; const float ux = ax / n, uz = az / n;
  if (ux * hx + uz * hz < .93f || fabsf(vx * uz - vz * ux) > 12) return -1;          // the same way, on the same road
  const float w = al / 60 > 1.3f ? 1.3f : al / 60; return fabs(h.y / 16. + h.dy / 100. * w - y) > 1.5 ? -1 : al;
}
// from where it is steep enough for this truck, metres from the beginning; -1 never
static float steepAt(const Hill &h, float need, float *mean) {
  const int want = (int)((need + .2f) * 10 + .5f); int k = 0; while (k < 9 && h.s[k] < want) k++; if (k == 9) return -1; int n = 0, sum = 0; for (int i = k; i < 12 && h.s[i] >= want; i++) n++, sum += h.s[i]; if (n < 4 && !(n >= 12 - k)) return -1;
  *mean = sum / 10.f / n; return k ? 25 * (k - .5f) + 25.f * (want - h.s[k - 1]) / (h.s[k] - h.s[k - 1]) : 0;
}
// how much faster the truck gets when it is let roll down to the end of it, km/h, from so many metres after the beginning
static float reach(const Hill &h, double from, float kmh, float need) { const float v = kmh / 3.6f; float up = 0, best = 0; for (int i = (int)(from / 25); i < 12; i++) { const float m = 25 * (i + 1) - (float)from; up += (h.s[i] / 10.f - need) / 100 * (m > 25 ? 25 : m); if (up > best) best = up; } if (h.s[11] / 10.f > need + .5f) best += 3; return (sqrtf(v * v + 19.6f * best) - v) * 3.6f; }
static float rest(float kmh, float need) { return on_ < 0 ? -1 : reach(all()[on_], past, kmh, need); }          // on the way down now; -1 where the map does not know
// seconds until the truck is to be let roll by itself (99: nothing near); gain: how much faster ten seconds of it make the truck
static float look(double x, double y, double z, float turn, float kmh, float need, float *gain, ULONGLONG t) {
  if (!x && !z) return 99; const double d = have ? sqrt((x - px) * (x - px) + (z - pz) * (z - pz)) : 0; px = x; pz = z; have = true; if (d > 60) target = on_ = -1; left_ -= d; past += d; if (on_ >= 0 && past > 290) on_ = -1; if (target >= 0 && left_ <= 0 && on_ != target && -left_ < 60) on_ = target, past = -left_; const float a = turn * .01745329f, hx = -sinf(a), hz = -cosf(a);
  if (t - looked >= 200) { looked = t; if (target < 0 || left_ > 3) { int best = -1; float near_ = 1e9; const Hill *h = all(); const int X = (int)(x * 8), Z = (int)(z * 8); 
      unsigned lo = 0, hi = hillCount; while (lo < hi) { const unsigned m = (lo + hi) / 2; if (h[m].x < X - 800) lo = m + 1; else hi = m; }          // they are in the order of x
      for (unsigned i = lo; i < hillCount && h[i].x <= X + 800; i++) if (abs(h[i].z - Z) <= 800) { const float m = fits(h[i], x, y, z, hx, hz); float u; if (m >= 0 && m < near_ && steepAt(h[i], need, &u) >= 0) near_ = m, best = (int)i; }
      if (best >= 0) target = best, left_ = near_; else if (left_ > 3) target = -1; } }
  if (target < 0) return 99; float mean = 0; const float at = steepAt(all()[target], need, &mean); if (at < 0 || left_ + at < -60) { target = -1; return 99; }
  *gain = (mean - need) * 3.5f; { const float r = reach(all()[target], at, kmh, need); if (r < *gain) *gain = r; } return (float)(left_ + at) / (kmh > 20 ? kmh / 3.6f : 5.6f);
}
}
