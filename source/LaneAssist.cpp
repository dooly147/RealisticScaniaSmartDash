// LaneAssist: what the Smart Dash shows beyond the game's own. The game's lane keeping starts at 55 km/h as always; with min_kmh in LaneAssist.txt it can start earlier.
// And on the dashboard of the Scania Smart Dash (with the mod "Scania Dash ACC + Lane"): the road below the speed limit sign shows
// the adaptive cruise distance (1, 3 or 5 bars) and, by its two side lines, the lane keeping.
// Nothing on disk is changed: only the running game's two comparisons are pointed at our own number, and pointed back on exit.
#include <algorithm>
#include <cmath>
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
#include "news.h"
#include "scssdk_telemetry.h"
#include "eurotrucks2/scssdk_eut2.h"
#include "eurotrucks2/scssdk_telemetry_eut2.h"
static scs_log_t gLog; static HMODULE self; static float *num; 
struct Spot { unsigned char *at; int n; unsigned char old[12]; }; static std::vector<Spot> spots;
static void say(scs_log_type_t t, const char *f, double a = 0) { char b[256]; snprintf(b, sizeof b, f, a); if (gLog) gLog(t, b); }
// cmp of |speed * 3.6| with the limit: comiss xmm0, [rip + limit] and what stands around it in both places
static const int STEER[] = {0xf3,0x0f,0x10,0x80,-1,-1,0,0, 0xf3,0x0f,0x59,0xc7, 0x0f,0x54,0xc6, 0x0f,0x2f,0x05,-1,-1,-1,-1, 0x73};
static const int LAMP[]  = {0xf3,0x0f,0x10,0x81,-1,-1,0,0, 0x48,0x8d,0x0d,-1,-1,-1,-1, 0xf3,0x0f,0x59,0x05,-1,-1,-1,-1, 0x0f,0x54,0x05,-1,-1,-1,-1, 0x0f,0x2f,0x05,-1,-1,-1,-1, 0x0f,0x93,0xc3};
// comiss xmm7, xmm2 (100 m); jae none; movss [rbx + 0x218], xmm7 (the gap to the vehicle ahead); movaps xmm1, xmm7; jmp
static const int AHEAD[] = {0x0f,0x2f,0xfa, 0x0f,0x83,-1,-1,0,0, 0xf3,0x0f,0x11,0xbb,0x18,0x02,0,0, 0x0f,0x28,0xcf, 0xe9};
// The game measures the vehicle ahead for its emergency brake as well, but notes the gap only while the cruise control has a distance (g_acc is not 0): ucomiss xmm0, xmm10; je over it
static const int ALWAYS[] = {0x48,0x8d,0x0d,-1,-1,-1,-1, 0xe8,-1,-1,-1,-1, 0x41,0x0f,0x2e,0xc2, 0x74,0x50, 0xf3,0x0f,0x10,0x85,0x60,0x07,0,0, 0x0f,0x2f,0x05,-1,-1,-1,-1, 0x76,0x3f};
// and it measures at all only with that distance, the emergency brake or a warning switched on: test eax, eax; je over the measuring; mov edx, [rbx + 0x17c]; test dl, 4
static const int MEASURE[] = {0x48,0x8d,0x0d,-1,-1,-1,-1, 0xe8,-1,-1,-1,-1, 0x85,0xc0, 0x74,0x58, 0x8b,0x93,0x7c,0x01,0,0, 0xf6,0xc2,0x04, 0x74,0x16};
// the lane is left: the game plays its warning. test byte [rbx + 0x17c], 0x20; je; mov rcx, [rbx + ...]; xor r8d, r8d; lea edx, [r8 + 0x13]; call play; and dword [rbx + 0x17c], ~0x20
static const int WARNING[] = {0xf6,0x83,0x7c,0x01,0,0,0x20, 0x74,-1, 0x48,0x8b,0x8b,-1,-1,-1,-1, 0x45,0x33,0xc0, 0x41,0x8d,0x50,0x13, 0xe8,-1,-1,-1,-1, 0x83,0xa3,0x7c,0x01,0,0,0xdf};
// what follows the measuring: movups xmm0, [rax] (the gap comes first); mov eax, [rax + 0x10]; mov [rsp + 0x48], eax
static const int MEASURED[] = {0x0f,0x10,0x00, 0x8b,0x40,0x10, 0x89,0x44,0x24,0x48, 0xf3,0x0f,0x10,0x4c,0x24,0x48, 0xf3,0x0f,0x11,0x4c,0x24,0x30, 0x0f,0x11,0x44,0x24,0x38};
static unsigned char *findOne(unsigned char *b, size_t n, const int *p, int len) { unsigned char *r = nullptr; int c = 0; for (size_t i = 0; i + len < n; i++) { if (b[i] != p[0] || b[i + 1] != p[1]) continue; int k = 2; while (k < len && (p[k] < 0 || b[i + k] == p[k])) k++; if (k == len) c++, r = b + i; } return c == 1 ? r : nullptr; }
static unsigned char *find(unsigned char *b, size_t n, const int *p, int len, int at, unsigned char *lo, unsigned char *hi, int &count) {
  unsigned char *r = nullptr; count = 0;
  for (size_t i = 0; i + len + 8 < n; i++) {
    if (b[i] != p[0] || b[i + 1] != p[1]) continue;
    int k = 2; while (k < len && (p[k] < 0 || b[i + k] == p[k])) k++;
    if (k < len) continue;
    unsigned char *c = b + i + at; int d; memcpy(&d, c, 4); unsigned char *q = c + 4 + d;
    float v = 0; if (q >= lo && q + 4 <= hi) memcpy(&v, q, 4);
    if (v == 55.f) { count++; r = c; }
  }
  return r;
}
static float *nearPage(unsigned char *lo, unsigned char *hi) {       // a page of ours within reach (2 GB) of the game's code
  for (unsigned long long k = 0; k < 0x60000000ull; k += 0x10000) {
    unsigned char *q = (unsigned char *)(((unsigned long long)hi + 0xffff + k) & ~0xffffull);
    if (void *m = VirtualAlloc(q, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return (float *)m;
    q = (unsigned char *)(((unsigned long long)lo - 0x10000 - k) & ~0xffffull);
    if (k < 0x10000000ull && k < (unsigned long long)lo) if (void *m = VirtualAlloc(q, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return (float *)m;
  }
  return nullptr;
}
static bool put(unsigned char *c, const void *v, int n) {
  DWORD o; if (!VirtualProtect(c, n, PAGE_EXECUTE_READWRITE, &o)) return false;
  memcpy(c, v, n); DWORD x; VirtualProtect(c, n, o, &x); FlushInstructionCache(GetCurrentProcess(), c, n); return true;
}
static void swap(unsigned char *c, const void *v, int n) { Spot s = {c, n, {}}; memcpy(s.old, c, n); if (put(c, v, n)) spots.push_back(s); }
static float limitKmh = 55; static int lanePick; static bool dash = true;          // lanePick: chosen in the settings window, 0 not yet: then min_kmh of the file, or 55 as the game
static int cruiseKmh = 30;          // as the game; chosen in the settings window
static int cruiseStays;          // the lowest speed is reached: 0 the game switches it off, 1 it stays there
static void laneApply() { if (lanePick) limitKmh = (float)lanePick; if (num) *num = limitKmh; }
static float *cc_; static void cruiseApply() { if (cc_) cc_[0] = (float)cruiseKmh, ((int *)cc_)[2] = cruiseStays; }
namespace hold { static bool down(int); static bool install(); }          // the game's own reading of the keyboard (hold.h)
namespace ui { static void start(); static void ask(); static void watch(); static bool busy(); static void stop(); static bool told(char *, size_t); }          // the settings in the game (window.h)
namespace panels { static const int USUAL[3] = {0xdb, 0xdd, 0x479}; static int keysWanted[3] = {0xdb, 0xdd, 0x479}; static int keyOf(const char *); }
static void readSettings() {
  wchar_t p[MAX_PATH] = L""; GetModuleFileNameW(self, p, MAX_PATH); wchar_t *d = wcsrchr(p, L'.'); if (!d) return; wcscpy(d, L".txt");
  float v = 55; int on = 1;          // without the file, or without min_kmh in it: as the game does
  if (FILE *f = _wfopen(p, L"r")) { char l[256]; while (fgets(l, sizeof l, f)) { float x; int k; if (sscanf(l, " min_kmh = %f", &x) == 1) v = x; if (sscanf(l, " dash = %d", &k) == 1) on = k; for (k = 0; k < 3; k++) { char w[80]; if (sscanf(l, k > 1 ? " settings_key = %79[^\r\n]" : k ? " right_key = %79[^\r\n]" : " left_key = %79[^\r\n]", w) != 1) continue; if (char *c = strstr(w, " #")) *c = 0; const int key = panels::keyOf(w); if (key >= 0) panels::keysWanted[k] = key; else { char m[200]; snprintf(m, sizeof m, "[LaneAssist] LaneAssist.txt: the key \"%.40s\" is not known, the usual one stays", w); for (char *q = m; *q; q++) if (*q == '%') *q = '#'; say(SCS_LOG_TYPE_warning, m); } } } fclose(f); }
  limitKmh = v < 10 ? 10 : v > 55 ? 55 : v; dash = on != 0;
}
// The cruise control starts from 30 km/h in the game, in the real truck from 15. Three places look at that number, and all of them have to be there, otherwise nothing is changed:
// switching it on: |speed * 3.6| >= 30, the set speed is noted; lowering the set speed and taking the last one up again: both use the 30 read once before them.
// The steps of the distance to the vehicle ahead, right after that, use the same 30 for something else: they get it back.
static const int CC_ON[]   = {0xf3,0x0f,0x10,0x80,0xf0,0x02,0,0, 0xf3,0x0f,0x59,0x05,-1,-1,-1,-1, 0x0f,0x54,0x05,-1,-1,-1,-1, 0x0f,0x2f,0x05,-1,-1,-1,-1, 0xf3,0x0f,0x11,0x83,0x08,0x02,0,0};
static const int CC_LESS[] = {0xf3,0x0f,0x10,0x35,-1,-1,-1,-1, 0x45,0x33,0xff, 0x84,0xc9, 0x0f,0x84,-1,-1,-1,-1, 0x44,0x38,0xbf,0x04,0x02,0,0};
static const int CC_END[]  = {0x0f,0x2f,0xce, 0xf3,0x0f,0x11,0x8f,0x08,0x02,0,0, 0x73,0x0e, 0x44,0x88,0xbf,0x04,0x02,0,0, 0x44,0x89,0xbf,0x08,0x02,0,0};          // comiss xmm1, xmm6; movss [rdi + 0x208], xmm1; jae over it; off, no set speed
static const int CC_BACK[] = {0xc6,0x87,0x04,0x02,0,0,0x01, 0x44,0x89,0xbf,0x10,0x02,0,0, 0x48,0x8b,0x8f,-1,-1,-1,-1, 0x48,0x85,0xc9,0x74};
static bool cruiseFrom(unsigned char *t, size_t n, unsigned char *mod, unsigned char *hi) {
  if (!num) return false; unsigned char *on = findOne(t, n, CC_ON, sizeof CC_ON / 4), *less = findOne(t, n, CC_LESS, sizeof CC_LESS / 4), *back = findOne(t, n, CC_BACK, sizeof CC_BACK / 4), *end = findOne(t, n, CC_END, sizeof CC_END / 4);
  const auto is30 = [&](unsigned char *c) { int d; memcpy(&d, c, 4); unsigned char *q = c + 4 + d; float v = 0; if (q >= mod && q + 4 <= hi) memcpy(&v, q, 4); return v == 30.f; };
  if (!on || !less || !back || !end || end < less || back < end || back - less > 0x200 || !is30(on + 26) || !is30(less + 4)) { say(SCS_LOG_TYPE_warning, "[LaneAssist] the 30 km/h of the cruise control was not found in this game version, it stays"); return false; }
  float *mine = num + 768; unsigned char *q = (unsigned char *)(mine + 4), *e = q + 16; mine[1] = 30; back += 14;          // far behind everything else on our page: the lowest speed, 30, whether it stays
  const auto rel = [](unsigned char *next, void *to) { return (long long)((unsigned char *)to - next); };
  for (const long long far_ : {rel(on + 30, mine), rel(less + 8, mine), rel(back + 5, q), rel(end + 5, e)}) if (far_ > 0x7ff00000LL || far_ < -0x7ff00000LL) return false;
  cc_ = mine; cruiseApply();
  unsigned char c[16] = {0xf3, 0x0f, 0x10, 0x35, 0, 0, 0, 0}; int d = (int)rel(q + 8, mine + 1); memcpy(c + 4, &d, 4); memcpy(c + 8, back, 7); c[15] = 0xc3; memcpy(q, c, 16);          // movss xmm6, [30]; the game's own mov rcx, [rdi + ...]; ret
  unsigned char c2[25] = {0x83, 0x3d, 0, 0, 0, 0, 0, 0x74, 0x04, 0xf3, 0x0f, 0x5f, 0xce}; d = (int)rel(e + 7, mine + 2); memcpy(c2 + 2, &d, 4); memcpy(c2 + 13, end, 11); c2[24] = 0xc3; memcpy(e, c2, 25); FlushInstructionCache(GetCurrentProcess(), q, 64);          // stays? then not below xmm6: maxss xmm1, xmm6; what the game does here itself; ret
  unsigned char call[7] = {0xe8, 0, 0, 0, 0, 0x66, 0x90}; d = (int)rel(back + 5, q); memcpy(call + 1, &d, 4); swap(back, call, 7);
  unsigned char call2[11] = {0xe8, 0, 0, 0, 0, 0x66, 0x0f, 0x1f, 0x44, 0, 0}; d = (int)rel(end + 5, e); memcpy(call2 + 1, &d, 4); swap(end, call2, 11);
  d = (int)rel(less + 8, mine); swap(less + 4, &d, 4); d = (int)rel(on + 30, mine); swap(on + 26, &d, 4);
  say(SCS_LOG_TYPE_message, "[LaneAssist] cruise control from %.0f km/h", cruiseKmh); return true;
}
static bool attach(unsigned char *mod, float limit) {
  auto nt = (IMAGE_NT_HEADERS64 *)(mod + ((IMAGE_DOS_HEADER *)mod)->e_lfanew); unsigned char *hi = mod + nt->OptionalHeader.SizeOfImage;
  auto s = IMAGE_FIRST_SECTION(nt); unsigned char *t = mod + s->VirtualAddress; const size_t n = s->Misc.VirtualSize; int a, b;
  unsigned char *steer = find(t, n, STEER, sizeof STEER / 4, 18, mod, hi, a), *lamp = find(t, n, LAMP, sizeof LAMP / 4, 33, mod, hi, b);
  if (a != 1) { say(SCS_LOG_TYPE_warning, "[LaneAssist] the 55 km/h check was not found in this game version, nothing changed"); return false; }
  num = nearPage(mod, hi); if (!num) { say(SCS_LOG_TYPE_warning, "[LaneAssist] no room near the game, nothing changed"); return false; }
  *num = limit;
  // the steering check goes through a few bytes of ours: they note which truck is being steered (rcx), compare with our number and return
  unsigned char *code = (unsigned char *)num + 64; const auto rel = [](unsigned char *next, void *to) { return (int)((unsigned char *)to - next); };
  const long long far1 = code - steer, far2 = (unsigned char *)num - (lamp ? lamp : steer);
  if (far1 < 0x7ff00000LL && far1 > -0x7ff00000LL && far2 < 0x7ff00000LL && far2 > -0x7ff00000LL) {
    unsigned char c[23] = {0x48, 0x89, 0x0d, 0, 0, 0, 0, 0xf3, 0x0f, 0x11, 0x0d, 0, 0, 0, 0, 0x0f, 0x2f, 0x05, 0, 0, 0, 0, 0xc3}; int d = rel(code + 7, num + 2); memcpy(c + 3, &d, 4); d = rel(code + 15, num + 10); memcpy(c + 11, &d, 4); d = rel(code + 22, num); memcpy(c + 18, &d, 4); memcpy(code, c, 23); FlushInstructionCache(GetCurrentProcess(), code, 23);          // and how far beside the lane's middle it is (xmm1, metres, left is more than 0)
    unsigned char call[7] = {0xe8, 0, 0, 0, 0, 0x66, 0x90}; d = rel(steer - 3 + 5, code); memcpy(call + 1, &d, 4); swap(steer - 3, call, 7);
    if (b == 1) { d = rel(lamp + 4, num); swap(lamp, &d, 4); }
    // the gap goes through a few bytes of ours as well: they store it where the game wants it and once more for us (num + 6)
    if (unsigned char *g = dash ? findOne(t, n, AHEAD, sizeof AHEAD / 4) : nullptr) { unsigned char *q = code + 32, c2[17] = {0xf3, 0x0f, 0x11, 0xbb, 0x18, 0x02, 0, 0, 0xf3, 0x0f, 0x11, 0x3d, 0, 0, 0, 0, 0xc3}; d = rel(q + 16, num + 6); memcpy(c2 + 12, &d, 4); memcpy(q, c2, 17); FlushInstructionCache(GetCurrentProcess(), q, 17);
      unsigned char call2[8] = {0xe8, 0, 0, 0, 0, 0x0f, 0x1f, 0}; d = rel(g + 9 + 5, q); memcpy(call2 + 1, &d, 4); swap(g + 9, call2, 8); } else if (dash) say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: the vehicle ahead was not found in this game version, its picture stays grey");
    // the warning's sound goes through a few bytes of ours: they note that it sounds (num + 11) and go on to the game's
    if (unsigned char *g = dash ? findOne(t, n, WARNING, sizeof WARNING / 4) : nullptr) { unsigned char *q = code + 96, c4[15] = {0xc7, 0x05, 0, 0, 0, 0, 1, 0, 0, 0, 0xe9}; int e4; memcpy(&e4, g + 24, 4); d = rel(q + 10, num + 11); memcpy(c4 + 2, &d, 4); d = rel(q + 15, g + 28 + e4); memcpy(c4 + 11, &d, 4); memcpy(q, c4, 15); FlushInstructionCache(GetCurrentProcess(), q, 15); d = rel(g + 28, q); swap(g + 24, &d, 4); }
    else if (dash) say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: the warning for the lane was not found in this game version, its line does not blink");
    // the same with the distance of the cruise control switched off: the gap is always noted, and we read it as it comes (num + 8). Only the noting is new; the cruise control looks at it only when it has a distance
    unsigned char *w = dash ? findOne(t, n, ALWAYS, sizeof ALWAYS / 4) : nullptr, *r = dash ? findOne(t, n, MEASURED, sizeof MEASURED / 4) : nullptr, *e = dash ? findOne(t, n, MEASURE, sizeof MEASURE / 4) : nullptr;
    if (w && r) { unsigned char *q = code + 64, c3[15] = {0x0f, 0x10, 0x00, 0x8b, 0x08, 0x89, 0x0d, 0, 0, 0, 0, 0x8b, 0x40, 0x10, 0xc3}; d = rel(q + 11, num + 8); memcpy(c3 + 7, &d, 4); memcpy(q, c3, 15); FlushInstructionCache(GetCurrentProcess(), q, 15);
      unsigned char call3[6] = {0xe8, 0, 0, 0, 0, 0x90}, on[2] = {0x90, 0x90}; d = rel(r + 5, q); memcpy(call3 + 1, &d, 4); swap(r, call3, 6); swap(w + 16, on, 2); if (e) swap(e + 14, on, 2); else say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: without the distance of the cruise control the vehicle ahead needs the emergency brake switched on"); }          // measured always; braking is decided elsewhere, by their own settings
    else if (dash) say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: the vehicle ahead is seen only while the cruise control has a distance");
  }
  cruiseFrom(t, n, mod, hi);
  if (b != 1) say(SCS_LOG_TYPE_warning, "[LaneAssist] the dashboard light keeps its 55 km/h");
  if (spots.empty()) { VirtualFree(num, 0, MEM_RELEASE); num = nullptr; say(SCS_LOG_TYPE_warning, "[LaneAssist] could not be switched, nothing changed"); return false; }
  say(SCS_LOG_TYPE_message, "[LaneAssist] " VERSION " ready: lane keeping from %.0f km/h", limit); return true;
}
static void detach() { while (!spots.empty()) { const Spot s = spots.back(); spots.pop_back(); put(s.at, s.old, s.n); } }   // the page stays: it is 4 KB and never in the way

// ---- the dashboard ----
// Our two pictures in the dashboard's screen file are text elements with numbers of our own; their text names the picture: ".../scania_acc/a0.mat".
// The letter says whether the side lines are lit (a no, b yes), the digit how far the cruise distance is. The two characters are changed and the
// element is told that its text has changed, as the game does it itself.
// A third picture is the light for the beacons (l0 nothing, l1 lit), the last two show the mode of the adaptive automatic gearbox (m0 off: nothing, m1 eco, m2 normal, m3 power).
static const char PRE[] = "<color value=FFFFFFFF><img src=/material/ui/dashboard/scania_acc/"; static const unsigned IDS[] = {198700401, 198700402, 198700403, 198700404, 198700405};      // road, road, beacons, gearbox, gearbox
static unsigned char *mod, *modEnd, *codeLo, *codeHi, *acc, *shift, *lane; static CRITICAL_SECTION lock; static std::vector<unsigned char *> found, live; static volatile LONG quit; static HANDLE wake, worker; static volatile LONG tries;
static std::vector<unsigned> liveId; static size_t looking;          // the number of each element, so that only those are looked at that are to be changed
static float cruise; static bool scania, laneOn; static int shown = -1, level0 = -1; static ULONGLONG laneAt, checkedAt, aheadAt; static int aheadLines;
static volatile LONG seenIds;                                  // elements with our numbers met in the last search, usable or not (for the log)
static bool rd(const void *p, void *to, size_t n) { SIZE_T g = 0; return ReadProcessMemory(GetCurrentProcess(), p, to, n, &g) && g == n; }
// The speed bar turns red above the speed limit: the game's own lit bar (its number is 1710) has two more pictures in its text, clear (r0, s0) or red (r1, s1).
static const unsigned SPEED_BAR = 1710; static const char DIR_[] = "/scania_acc/"; struct Red { char *r, *s; };      // where the two digits stand
static Red redOf(char *t) {
  char u[4096]; size_t n = 0; Red q = {}; for (; n + 65 <= sizeof u; n += 64) { if (!rd(t + n, u + n, 64)) break; if (memchr(u + n, 0, 64)) { n += 64; break; } } u[n < sizeof u ? n : sizeof u - 1] = 0;
  for (char *p = u; (p = strstr(p, DIR_)); p++) { char *d = p + sizeof DIR_ - 1; if ((d[0] != 'r' && d[0] != 's') || (d[1] != '0' && d[1] != '1') || memcmp(d + 2, ".mat", 4)) continue; (d[0] == 'r' ? q.r : q.s) = t + (d + 1 - u); }
  return q.r && q.s ? q : Red{};
}
// The big number of the plain page turns red too. It is a number element (1020) that takes its look from a pattern "...<color value=FFxxxxxx>...%0..."; the
// first colour of the pattern is changed and the element is told to write its text anew. There are two numbers for the speed; the wider one is the big one.
static const unsigned SPEED_NUMBER = 1020; static const char RED8[] = "FF503CFF"; static char *bigAt, bigWas[8], numberLook[160]; static bool looked;      // alpha, blue, green, red
static char *bigOf(unsigned char *o, float *width = nullptr) {
  unsigned char b[0x110]; if (!rd(o, b, sizeof b)) return nullptr; unsigned id; memcpy(&id, b + 0x14, 4); unsigned char *vt, *fn, *p; memcpy(&vt, b, 8); if (id != SPEED_NUMBER || vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi) return nullptr;
  float l, w; memcpy(&l, b + 0x18, 4); memcpy(&w, b + 0x1c, 4); w -= l; if (!(w > 0 && w < 1e5f)) return nullptr; if (width) *width = w;
  char *t; memcpy(&p, b + 0xf8, 8); if (!p || !rd(p + 0x40, &t, 8) || !t) return nullptr; char u[513] = ""; size_t n = 0; for (; n < 512; n += 32) { if (!rd(t + n, u + n, 32)) break; if (memchr(u + n, 0, 32)) break; }
  if (n < 512) memcpy(numberLook, u, sizeof numberLook - 1); if (!strstr(u, "%0")) return nullptr; const char *c = strstr(u, "<color value="); if (!c || strspn(c + 13, "0123456789ABCDEFabcdef") != 8 || c[21] != '>') return nullptr; return t + (c + 13 - u);
}
// The axle page (198700406...): two pictures of the truck, alone and with a trailer, where the digit of ".../scania_2025/trck6.mat" is 0 when it is not
// to be seen; a picture with the trailer and the lines (w0...w3); and the numbers, each with six characters before its last "</font>" that hold ">" and the number.
// The vehicle ahead (198700420): v0 grey, v1 lit. The weights beside the pages (198700421...): the truck, the trailer's axles, everything, the load; 425... the way to go, its time, the range of the AdBlue, its time, that of the fuel; 430... the numbers of the scales.
static const unsigned PAGE = 198700406, PAGE_END = 198701152, UNIT = 198700633, JOINED = 198700690; static const char TRUCK_[] = "<color value=FFFFFFFF><img src=/material/ui/dashboard/scania_2025/trck", NUM_[] = "<align vstyle=center hstyle="; static char truckDigit;
static char *pageText(char *t, int k) {                          // k: 0, 1 the truck, 2 the picture, 3... the numbers
  char s[256] = ""; size_t n = 0; for (; n < 256; n += 32) { if (!rd(t + n, s + n, 32)) return nullptr; if (memchr(s + n, 0, 32)) break; } if (n >= 256 && k < 34) return nullptr;
  if (k < 2) { const char *q = s + sizeof TRUCK_ - 1; return !memcmp(s, TRUCK_, sizeof TRUCK_ - 1) && *q >= '0' && *q <= '9' && !memcmp(q + 1, ".mat", 4) ? t + (q - s) : nullptr; }
  if (k == 2 || k == 14) { const char *q = s + sizeof PRE - 1; return !memcmp(s, PRE, sizeof PRE - 1) && q[0] == (k == 2 ? 'w' : 'v') && q[1] >= '0' && q[1] <= (k == 2 ? '5' : '3') && !memcmp(q + 2, ".mat", 4) ? t + (q - s) : nullptr; }
  if (k >= 34) return !memcmp(s, "<color value=", 13) || !memcmp(s, NUM_, sizeof NUM_ - 1) ? t : nullptr;          // the windows beside the pages (panels.h)
  if (k >= 24) { if (memcmp(s, "<color value=", 13) || memcmp(s + 15, "C9AF9E><font face=", 18)) return nullptr; for (int i = 13; i < 15; i++) if (!strchr("0123456789ABCDEF", s[i]) || !s[i]) return nullptr; return t + 13; }          // a number of a scale: its opacity
  if (memcmp(s, NUM_, sizeof NUM_ - 1)) return nullptr; const char *q = strstr(s, "</font></align>"); if (!q || q - s < 60 || q[15]) return nullptr; q -= 6; int ends = 0; for (int i = 0; i < 6; i++) { if (!strchr(" >0123456789.-:", q[i])) return nullptr; ends += q[i] == '>'; } return ends == 1 ? t + (q - s) : nullptr;
}
// "scania_acn" in place of "scania_acc": the pictures of the needle dashboard, with the same names.
static char *textOf(unsigned char *o, int *kind = nullptr) {   // the element's text, if this still is one of our elements
  unsigned char b[0xf8]; if (!rd(o, b, sizeof b)) return nullptr; unsigned id; memcpy(&id, b + 0x14, 4); if (id != SPEED_BAR && id != SPEED_NUMBER && (id < IDS[0] || id > PAGE_END)) return nullptr; const int k = id == SPEED_BAR ? 5 : id >= PAGE ? 10 + id - PAGE : id - IDS[0];
  if (id == SPEED_NUMBER) { if (kind) *kind = 6; return bigOf(o); }
  unsigned char *vt, *fn; char *t, s[sizeof PRE + 8] = ""; memcpy(&vt, b, 8); memcpy(&t, b + 0xd0, 8); if (vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi || !t) return nullptr;
  if (kind) *kind = k;
  if (k == 5) return redOf(t).r ? t : nullptr;
  if (k >= 10) return pageText(t, k - 10);
  if (!rd(t, s, sizeof PRE + 5)) return nullptr; if (s[sizeof PRE - 3] == 'n') s[sizeof PRE - 3] = 'c'; if (memcmp(s, PRE, sizeof PRE - 1)) return nullptr; const char *q = s + sizeof PRE - 1; return (k == 2 ? q[0] == 'l' : k > 2 ? q[0] == 'm' : q[0] == 'a' || q[0] == 'b') && q[1] >= '0' && q[1] <= '3' && !memcmp(q + 2, ".mat", 4) ? t + sizeof PRE - 1 : nullptr;
}
static bool write(char *q, const char *v, int n) { if (!memcmp(q, v, n)) return false; memcpy(q, v, n); return true; }
// The game's own numbers, read from elements of ours that it fills (clear, in a corner): the use now and on average, the average speed, the trip, how far the fuel lasts, how full the tanks are. The text stands at +0x108, "138.3|l/100km".
static const int FEEDS = 7; static const unsigned FEED[FEEDS] = {1160, 1170, 1400, 1210, 1080, 1510, 1520}; static unsigned char *feedFound[FEEDS], *feed[FEEDS];
// Three lamps of the game, to know when it has them lit: the engine's, the fuel's, the air's. The game shows and hides them itself (bit 27 at +0x60)
static const unsigned GAMES[3] = {1190, 1200, 1260}; static unsigned char *lampFound[3], *lampAt[3];
static int lampOf(unsigned char *o) {
  unsigned char b[0xf8], *vt, *fn; unsigned id; if (!rd(o, b, sizeof b)) return -1; memcpy(&id, b + 0x14, 4); memcpy(&vt, b, 8); int k = 0; while (k < 3 && GAMES[k] != id) k++; if (k == 3 || vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi) return -1;
  char *t, u[72] = ""; memcpy(&t, b + 0xd0, 8); return t && rd(t, u, 71) && !memcmp(u, "<color value=", 13) && strstr(u, "/scania_2025/") ? k : -1;
}
static bool lit(int k) { unsigned bits; return lampAt[k] && lampOf(lampAt[k]) == k && rd(lampAt[k] + 0x60, &bits, 4) && (bits >> 27 & 1); }
// The vehicles beside us: the game shows two elements itself, 1660 and 1670. They do not mean left and right but "close to the driver" and "far from him": in a cab with the wheel on the right the two
// pictures (bl, br) change places. The mod does it for the cabs it can reach; here it is done for all, whichever file the cab uses
static std::vector<unsigned char *> besideFound, beside; static bool rightHand;
static char *besideOf(unsigned char *o, unsigned *which) {
  unsigned char b[0xf8], *vt, *fn; unsigned id; if (!rd(o, b, sizeof b)) return nullptr; memcpy(&id, b + 0x14, 4); memcpy(&vt, b, 8); if ((id != 1660 && id != 1670) || vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi) return nullptr;
  char *t, s[sizeof PRE + 8] = ""; memcpy(&t, b + 0xd0, 8); if (!t || !rd(t, s, sizeof PRE + 5) || memcmp(s, PRE, sizeof PRE - 1)) return nullptr; const char *q = s + sizeof PRE - 1; if (q[0] != 'b' || (q[1] != 'l' && q[1] != 'r') || memcmp(q + 2, ".mat", 4)) return nullptr; *which = id; return t + sizeof PRE;
}
// The letters of the middle pages (trip, fuel, coolant and battery, air) in the size that was chosen. The mod writes their sizes with four decimals, the last one says which it is: 0 large, 1 normal, four fifths of it, 2 in the middle, nine tenths.
// The numbers there come from the game, the look from a pattern (as with the big number of the speed); all that stands still has numbers of its own from 198700645
static const unsigned SIZED[] = {1030, 1080, 1090, 1160, 1170, 1210, 1320, 1400, 1510, 1520}; static std::vector<unsigned char *> sizedFound, sized;
static bool isSized(unsigned id) { return std::find(std::begin(SIZED), std::end(SIZED), id) != std::end(SIZED); }
static size_t readText(const char *t, char *s, size_t most) { for (size_t n = 0; n + 32 <= most; n += 32) { if (!rd(t + n, s + n, 32)) return 0; if (const void *e = memchr(s + n, 0, 32)) return (const char *)e - s; } return 0; }
static bool sizeIn(char *s, int size) {          // true when something was written over; no length changes
  bool any = false; for (const char *w : {"scale=", "vshift="}) for (char *q = s; (q = strstr(q, w)); q++) { char *v = strchr(q, '=') + 1; int n = 0; while (n < 6 && (n == 1 ? v[n] == '.' : v[n] >= '0' && v[n] <= '9')) n++; if (n < 6 || (v[6] >= '0' && v[6] <= '9') || v[5] > '2' || v[5] - '0' == size) continue;
      int x = (v[0] - '0') * 1000 + (v[2] - '0') * 100 + (v[3] - '0') * 10 + v[4] - '0'; x = v[5] == '1' ? x * 5 / 4 : v[5] == '2' ? (x * 10 / 9 + 3) / 5 * 5 : x; if (x > 9999) continue; x = size == 1 ? x * 4 / 5 : size ? x * 9 / 10 : x;          // the large ones are all whole fives, so nothing gets lost on the way
      v[0] = char('0' + x / 1000); v[2] = char('0' + x / 100 % 10); v[3] = char('0' + x / 10 % 10); v[4] = char('0' + x % 10); v[5] = char('0' + size); any = true; }
  static const char PIC[7][3][3] = {{"42", "34", "37"}, {"55", "44", "49"}, {"56", "45", "50"}, {"48", "39", "43"}, {"40", "32", "35"}, {"38", "30", "33"}, {"36", "29", "31"}}; if (!strstr(s, "<img ") || strncmp(s, "<align vstyle=center hstyle=center>", 35)) return any;          // every number stands there once
  for (const char *w : {" width=", " height="}) if (char *q = strstr(s, w)) { char *v = q + strlen(w); if (v[2] != ' ' && v[2] != '>') continue; for (int k = 0; k < 21; k++) if (k % 3 != size && !memcmp(v, PIC[k / 3][k % 3], 2)) { memcpy(v, PIC[k / 3][size], 2); any = true; break; } }
  return any;
}
static bool sizeText(char *t, int size) { char s[1024]; const size_t n = readText(t, s, sizeof s); if (n < 30 || !sizeIn(s, size)) return false; memcpy(t, s, n); return true; }
// The bars of these pages: 6 high, 4 in the normal size, 5 in the middle one
static const unsigned BARS[] = {1070, 1120, 1140, 1150}; static bool isBar(unsigned id) { return std::find(BARS, BARS + 4, id) != BARS + 4; } static std::vector<unsigned char *> barsFound, bars_;
static char *barOf(unsigned char *o) {
  unsigned char b[0xf8], *vt, *fn; unsigned id; if (!rd(o, b, sizeof b)) return nullptr; memcpy(&id, b + 0x14, 4); memcpy(&vt, b, 8); if (!isBar(id) || vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi) return nullptr;
  char *t, s[512]; memcpy(&t, b + 0xd0, 8); if (!t || !readText(t, s, sizeof s) || strncmp(s, "<color value=", 13) || !strstr(s, "/white.mat xscale=stretch height=")) return nullptr; return strstr(s, " height=6>") || strstr(s, " height=4>") || strstr(s, " height=5>") ? t : nullptr;
}
static bool barTo(char *t, int size) { char s[512]; const size_t n = readText(t, s, sizeof s); const char to = "645"[size]; bool any = false; if (n < 30) return false; for (char *q = s; (q = strstr(q, " height=")); q += 8) if (q[9] == '>' && q[8] >= '4' && q[8] <= '6' && q[8] != to) q[8] = to, any = true; if (any) memcpy(t, s, n); return any; }
// The minimal page has a size of its own. In the normal one its speed stands lower and smaller, the cruise control, the limit and the gear are as large as on the other pages, the road and the vehicle ahead between both, the limit beside the vehicle (as on the real one).
// Two things are changed: the texts, every one has three forms of the same length, and the places of the elements (four numbers from +0x18), after which the element is told so, as the game does it when it moves one
static const unsigned MINI_PAGE = 500;           // the id of the minimal page (its group is the seventh, display7)
static char seatWay[96];                         // for the log: the ids found on the way up from the gear's frame, when they do not lead to the page
static bool onMinimal(unsigned char *o) {         // +0x50 what it lies in; +0x58 is tried after it
  char way[96] = ""; size_t n = 0; unsigned own = 0; rd(o + 0x14, &own, 4);
  for (int by = 0x50; by <= 0x58; by += 8) { unsigned char *at = o; n += snprintf(way + n, sizeof way - n, " +%x:", by); for (int up = 0; up < 4; up++) { unsigned char *w = nullptr; unsigned id = 0; if (!rd(at + by, &w, 8) || !w || !rd(w + 0x14, &id, 4)) break; if (n < 70) n += snprintf(way + n, sizeof way - n, " %u", id); if (id >= 100 && id <= 800 && id % 100 == 0) { if (id == MINI_PAGE) return true; if (own != 198700404) return false; break; } at = w; } }
  if (own == 198700404) memcpy(seatWay, way, sizeof way); return false; }
struct Seat { unsigned id; short large[4], normal[4]; };          // left, right, bottom, top; the middle size lies half way
static const short *seatAt(const Seat *x, int size, short *m) { if (size < 2) return size ? x->normal : x->large; for (int k = 0; k < 4; k++) m[k] = (short)((x->large[k] + x->normal[k]) / 2); return m; }
static const Seat SEATS[] = {{198700404, {1061, 1173, 314, 434}, {1030, 1110, 274, 360}}, {198700402, {555, 885, -68, 262}, {592, 848, -55, 200}}, {198700618, {555, 885, -68, 262}, {592, 848, -55, 200}}, {198700619, {555, 885, -68, 262}, {592, 848, -55, 200}},
  {198700622, {555, 885, -68, 262}, {592, 848, -55, 200}}, {198700621, {555, 885, -68, 113}, {592, 848, -55, 85}}, {198700620, {555, 885, -68, 43}, {592, 848, -55, 31}}, {198700621, {555, 885, 79, 262}, {592, 848, 59, 200}}, {198700620, {555, 885, 145, 262}, {592, 848, 110, 200}},          // from mod 1.5.1 the steps are counted from the vehicle ahead
  {1660, {555, 885, -68, 262}, {592, 848, -55, 200}}, {1670, {555, 885, -68, 262}, {592, 848, -55, 200}}, {198700420, {664, 776, 170, 287}, {682, 758, 130, 209}},
  {198700691, {806, 922, 185, 301}, {782, 878, 131, 227}}, {1610, {806, 922, 185, 301}, {782, 878, 131, 227}}, {1380, {985, 1055, 326, 371}, {976, 1026, 283, 315}}, {1310, {985, 1055, 326, 371}, {976, 1026, 283, 315}}, {1300, {974, 1066, 377, 441}, {968, 1034, 319, 365}}, {1020, {487, 952, 323, 461}, {487, 952, 275, 413}},
  {198700692, {357, 437, 368, 448}, {357, 437, 320, 400}}, {1100, {327, 467, 315, 371}, {327, 467, 267, 323}}};
static const Seat *seatOf(unsigned id) { for (auto &x : SEATS) if (x.id == id) return &x; return nullptr; }
static std::vector<unsigned char *> seatsFound, seats; static float seatOdd[5]; static bool seatIsOdd;
static bool near__(float a, float b) { return a - b < 1.6f && b - a < 1.6f; }
// Which way the game counts from below or from above, and which of the two comes first, is seen from the numbers themselves: 0 top bottom, 1 bottom top, 2 and 3 the same counted from above. -1: not at one of its three places
static int seated_(const float *f, const short *p) { if (!near__(f[0], p[0]) || !near__(f[1], p[1]) || (f[1] - f[0]) - (p[1] - p[0]) > .2f || (p[1] - p[0]) - (f[1] - f[0]) > .2f) return -1; const float b = p[2], t = p[3]; return near__(f[2], t) && near__(f[3], b) ? 0 : near__(f[2], b) && near__(f[3], t) ? 1 : near__(f[2], 540 - t) && near__(f[3], 540 - b) ? 2 : near__(f[2], 540 - b) && near__(f[3], 540 - t) ? 3 : near__(f[2], -t) && near__(f[3], -b) ? 4 : near__(f[2], -b) && near__(f[3], -t) ? 5 : -1; }
static void place(float *f, const short *p, int way) { const float b = p[2], t = p[3]; f[0] = p[0]; f[1] = p[1]; const float base = way > 3 ? 0.f : 540.f, x = way < 2 ? t : base - t, y = way < 2 ? b : base - b; f[2] = way % 2 ? y : x; f[3] = way % 2 ? x : y; }
static void seatAs(float *f, const short *from, const short *to, int way) { float a[4], b[4]; place(a, from, way); place(b, to, way); for (int k = 0; k < 4; k++) f[k] += b[k] - a[k]; }
static bool isElement(unsigned char *o, unsigned *id) { unsigned char b[0x18], *vt, *fn; if (!rd(o, b, sizeof b)) return false; memcpy(&vt, b, 8); memcpy(id, b + 0x14, 4); return vt >= mod && vt + 0x100 <= modEnd && !((size_t)vt & 7) && rd(vt + 0xf8, &fn, 8) && fn >= codeLo && fn < codeHi; }
static bool seatFits(unsigned char *o) {
  unsigned id; float f[4]; if (!isElement(o, &id)) return false; if (!seatOf(id) || !onMinimal(o) || !rd(o + 0x18, f, 16)) return false; short m[4]; for (auto &x : SEATS) if (x.id == id) for (int k = 0; k < 3; k++) if (seated_(f, seatAt(&x, k, m)) >= 0) return true; if (!seatIsOdd) { seatIsOdd = true; seatOdd[0] = (float)(id % 100000); memcpy(seatOdd + 1, f, 16); } return false;
}
static bool seatTo(unsigned char *o, int size) { unsigned id; float f[4]; if (!isElement(o, &id)) return false; if (!seatOf(id) || !rd(o + 0x18, f, 16)) return false; short m[4], h[4]; for (auto &x_ : SEATS) if (x_.id == id) { const Seat *x = &x_; const short *to = seatAt(x, size, m); for (int k = 0; k < 3; k++) { if (k == size) continue; const short *from = seatAt(x, k, h); const int way = seated_(f, from); if (way < 0) continue; seatAs(f, from, to, way); memcpy(o + 0x18, f, 16); return true; } } return false; }
static const unsigned MINI_SIGN = 198700692, MINI_NONE = 198700691; static bool isMini(unsigned id) { return id == 1020 || id == 1100 || id == 1610 || id == 1300 || id == 1310 || id == 1380 || id == MINI_NONE || id == MINI_SIGN; } static std::vector<unsigned char *> miniFound, mini;
static bool miniIn(char *s, unsigned id, int size) {          // 0 large, 1 normal, 2 in the middle
  const bool cc = id == 1100;          // the set speed and the sign of the limit: in the normal size as large as on the other pages
  const char *P[9][3] = {{"xscale=8.100", "xscale=6.480", "xscale=7.290"}, {"yscale=8.750", "yscale=7.000", "yscale=7.875"}, {cc ? "scale=3.240" : "scale=2.780", cc ? "scale=2.600" : "scale=2.300", cc ? "scale=2.920" : "scale=2.540"}, {"vshift=7.25", "vshift=6.00", "vshift=6.60"}, {"width=116", "width=96 ", "width=106"}, {"height=116", "height=96 ", "height=106"}, {"vshift=00.0", id == 1100 ? "vshift=-3.0" : "vshift=15.0", id == 1100 ? "vshift=-1.5" : "vshift=07.5"}, {"scale=3.43", "scale=2.45", "scale=2.94"}, {"scale=1.89", "scale=1.35", "scale=1.62"}}, *I[2][3] = {{"width=80", "width=64", "width=72"}, {"height=80", "height=64", "height=72"}};
  bool any = false; const bool sign = id == MINI_SIGN; for (int k = 0; k < (sign ? 2 : 9); k++) for (int was = 0; was < 3; was++) { if (was == size) continue; const char *from = sign ? I[k][was] : P[k][was], *to = sign ? I[k][size] : P[k][size]; const size_t l = strlen(to); for (char *q = s; (q = strstr(q, from)); q += l) memcpy(q, to, l), any = true; } return any;
}
static char *miniOf(unsigned char *o, unsigned *which) {
  unsigned char b[0x110], *vt, *fn, *p; unsigned id; if (!rd(o, b, sizeof b)) return nullptr; memcpy(&id, b + 0x14, 4); memcpy(&vt, b, 8); if (!isMini(id) || vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi || !onMinimal(o)) return nullptr;
  char *t, s[600]; if (id == MINI_SIGN) memcpy(&t, b + 0xd0, 8); else { memcpy(&p, b + 0xf8, 8); if (!p || !rd(p + 0x40, &t, 8)) return nullptr; } if (!t || !readText(t, s, sizeof s)) return nullptr; *which = id;
  return (id == MINI_SIGN ? strstr(s, "width=80 height=80") || strstr(s, "width=64 height=64") || strstr(s, "width=72 height=72") : strstr(s, "%0") && (id == 1020 ? strstr(s, "xscale=8.100") || strstr(s, "xscale=6.480") || strstr(s, "xscale=7.290") : id == 1300 ? strstr(s, "xscale=3.43") || strstr(s, "xscale=2.45") || strstr(s, "xscale=2.94") : id == 1310 || id == 1380 ? strstr(s, "xscale=1.89") || strstr(s, "xscale=1.35") || strstr(s, "xscale=1.62") : id == 1100 ? strstr(s, "xscale=3.240") || strstr(s, "xscale=2.600") || strstr(s, "xscale=2.920") : strstr(s, "xscale=2.780") || strstr(s, "xscale=2.300") || strstr(s, "xscale=2.540"))) ? t : nullptr;
}
static char *patternOf(unsigned char *o) {
  unsigned char b[0x110], *vt, *fn, *p; unsigned id; if (!rd(o, b, sizeof b)) return nullptr; memcpy(&id, b + 0x14, 4); memcpy(&vt, b, 8); if (!isSized(id) || vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi) return nullptr;
  char *t, s[512]; memcpy(&p, b + 0xf8, 8); if (!p || !rd(p + 0x40, &t, 8) || !t || !readText(t, s, sizeof s) || strncmp(s, "<color value=", 13) || !strstr(s, "%0")) return nullptr; char other[512]; strcpy(other, s); return sizeIn(other, 1) || sizeIn(s, 0) ? t : nullptr;
}
static int feedOf(unsigned char *o) {
  unsigned char b[0x110], *vt, *fn, *p; unsigned id; if (!rd(o, b, sizeof b)) return -1; memcpy(&id, b + 0x14, 4); memcpy(&vt, b, 8); int k = 0; while (k < FEEDS && FEED[k] != id) k++; if (k == FEEDS || vt < mod || vt + 0x100 > modEnd || ((size_t)vt & 7) || !rd(vt + 0xf8, &fn, 8) || fn < codeLo || fn >= codeHi) return -1;
  char *t, u[33] = ""; memcpy(&p, b + 0xf8, 8); return p && rd(p + 0x40, &t, 8) && t && rd(t, u, 32) && !memcmp(u, "<color value=00000000>%0", 24) ? k : -1;
}
static bool feedText(int k, char *to, size_t most) {                          // the text that the game has put there last
  unsigned char *o = feed[k]; char *t; if (!o || feedOf(o) != k || !rd(o + 0x108, &t, 8) || !t) return false; size_t n = 0; for (; n + 8 < most && rd(t + n, to + n, 8); n += 8) if (memchr(to + n, 0, 8)) return *to != 0; return false;
}
static void search() {
  static unsigned long long buf[1 << 17]; std::vector<unsigned char *> hit, near_, lettered, thick, plain_, places; LONG ids = 0; MEMORY_BASIC_INFORMATION m; const unsigned long long a = IDS[0]; const auto ours = [a](unsigned long long q) { return (q >> 32) - a <= PAGE_END - IDS[0] || (q >> 32) == SPEED_BAR || (q >> 32) == SPEED_NUMBER || (q >> 32) == 1660 || (q >> 32) == 1670 || (q >> 32) == 1030 || (q >> 32) == 1070 || (q >> 32) == 1610 || ((q >> 32) - 1080 <= 520 && (std::find(FEED, FEED + FEEDS, (unsigned)(q >> 32)) != FEED + FEEDS || std::find(GAMES, GAMES + 3, (unsigned)(q >> 32)) != GAMES + 3 || isSized((unsigned)(q >> 32)) || isBar((unsigned)(q >> 32)) || (q >> 32) == 1100 || (q >> 32) == 1300 || (q >> 32) == 1310 || (q >> 32) == 1380)); }; unsigned char *lamps[3] = {}; unsigned char *fed[FEEDS] = {}; unsigned char *big = nullptr; float widest = 0; int numbers = 0;
  for (unsigned char *p = nullptr; !quit && VirtualQuery(p, &m, sizeof m); p = (unsigned char *)m.BaseAddress + m.RegionSize) {
    if (m.State != MEM_COMMIT || m.Type != MEM_PRIVATE || m.Protect != PAGE_READWRITE) continue;
    for (size_t o = 0; o < m.RegionSize && !quit; o += sizeof buf) {
      const size_t n = m.RegionSize - o < sizeof buf ? m.RegionSize - o : sizeof buf; unsigned char *at = (unsigned char *)m.BaseAddress + o; if (!rd(at, buf, n)) continue;
      for (size_t i = 0; i < n / 8; i += 64) { unsigned long long any = 0; const size_t e = i + 64 < n / 8 ? i + 64 : n / 8; for (size_t k = i; k < e; k++) any |= ours(buf[k]);
        if (any) for (size_t k = i; k < e; k++) if (ours(buf[k])) { unsigned char *c = at + k * 8 - 0x10, *vt; if (!rd(c, &vt, 8) || vt < mod || vt >= modEnd) continue; if (seatOf((unsigned)(buf[k] >> 32)) && seatFits(c)) places.push_back(c); if (isMini((unsigned)(buf[k] >> 32))) { unsigned w; if (miniOf(c, &w)) plain_.push_back(c); if ((buf[k] >> 32) != 1020 && (buf[k] >> 32) != MINI_SIGN) continue; } if ((buf[k] >> 32) == 1660 || (buf[k] >> 32) == 1670) { unsigned w; if (besideOf(c, &w)) near_.push_back(c); continue; } if (isBar((unsigned)(buf[k] >> 32))) { if (barOf(c)) thick.push_back(c); continue; } if ((buf[k] >> 32) < 2000 && (buf[k] >> 32) != SPEED_NUMBER && (buf[k] >> 32) != SPEED_BAR) { const int f = feedOf(c); if (patternOf(c)) lettered.push_back(c); else if (f >= 0) fed[f] = c; else { const int l = lampOf(c); if (l >= 0) lamps[l] = c; } continue; } if ((buf[k] >> 32) == SPEED_NUMBER) { float w; if (bigOf(c, &w)) { numbers++; if (w > widest) widest = w, big = c; } continue; } const bool mine = textOf(c) != nullptr; ids += mine || (buf[k] >> 32) != SPEED_BAR; if (mine) hit.push_back(c); } }
    }
  }
  if (big && !hit.empty() && (numbers > 1 || widest > 300)) hit.push_back(big);
  seenIds = ids; EnterCriticalSection(&lock); found = hit; besideFound = near_; sizedFound = lettered; barsFound = thick; miniFound = plain_; seatsFound = places; memcpy(feedFound, fed, sizeof fed); memcpy(lampFound, lamps, sizeof lamps); LeaveCriticalSection(&lock);
}
static DWORD WINAPI work(void *) { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); while (!quit) { WaitForSingleObject(wake, INFINITE); if (!quit) search(); } return 0; }
static unsigned char *findVar(const char *name) {              // a setting of the game: g_acc 0, 20, 30 or 40 m; g_adaptive_shift 0 off, 1.66 power, 3 normal, 10 eco
  const size_t n = strlen(name) + 1;
  auto nt = (IMAGE_NT_HEADERS64 *)(mod + ((IMAGE_DOS_HEADER *)mod)->e_lfanew); auto s = IMAGE_FIRST_SECTION(nt);
  for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, s++) if (!memcmp(s->Name, ".data\0", 6)) for (unsigned char *p = mod + s->VirtualAddress + 8, *e = p + s->Misc.VirtualSize - 0x140; p < e; p += 8) if (!memcmp(p, name, n)) { unsigned char *vt; memcpy(&vt, p - 8, 8); if (vt >= mod && vt < modEnd) return p - 8; }
  return nullptr;
}
static double varOf(unsigned char *c) {
  if (!c) return 0; unsigned char *n; for (int i = 0; i < 8 && (memcpy(&n, c + 0x120, 8), n); i++) c = n;
  return atof((const char *)c + (c[0xa1] ? 0x28 : 0xb1));
}
static const char *varText(unsigned char *c) { if (!c) return ""; unsigned char *n; for (int i = 0; i < 8 && (memcpy(&n, c + 0x120, 8), n); i++) c = n; return (const char *)c + (c[0xa1] ? 0x28 : 0xb1); }          // g_pounds has a word: kg, lb (with long tons), lb_short, lb_only
static int accLevel() { const double v = varOf(acc); return v > 30.5 ? 3 : v > 20.5 ? 2 : v > 0.5 ? 1 : 0; }
static int shiftMode() { const double v = varOf(shift); return v <= 0 ? 0 : v < 2.3 ? 3 : v < 6 ? 2 : 1; }
#include "weigh.h"
#include "height.h"
#include "trip.h"
#include "scale.h"
#include "score.h"
#include "driver.h"
#include "wear.h"
#include "panels.h"
#include "window.h"
static bool beacon, over; static float speed, roadLimit;      // km/h
static SCSAPI_VOID onSpeed(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { speed = v ? fabsf(v->value_float.value) * 3.6f : 0; }
static SCSAPI_VOID onLimit(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { roadLimit = v ? v->value_float.value * 3.6f : 0; }
static SCSAPI_VOID onBeacon(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { beacon = v && v->value_bool.value; }
static SCSAPI_VOID onCruise(const scs_string_t, const scs_u32_t, const scs_value_t *const v, const scs_context_t) { cruise = v ? v->value_float.value : 0; }
static SCSAPI_VOID onConfig(const scs_event_t, const void *const info, const scs_context_t) {
  auto c = (const scs_telemetry_configuration_t *)info; weigh::config(c); score::config(c); height::config(c->id); panels::config(c); if (strcmp(c->id, SCS_TELEMETRY_CONFIG_truck)) return; bool s = false;
  for (auto a = c->attributes; a->name; a++) if (!strcmp(a->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_brand_id) && a->value.type == SCS_VALUE_TYPE_string) s = !strcmp(a->value.value_string.value, "scania");
  { static int was = -1; float x = 0; bool known = false; for (auto a = c->attributes; a->name; a++) if (!strcmp(a->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_head_position) && a->value.type == SCS_VALUE_TYPE_fvector) x = a->value.value_fvector.x, known = true; if (known) rightHand = x > .1f; const int now = known ? rightHand : 2; if (now != was) { was = now; char m[120]; snprintf(m, sizeof m, "[LaneAssist] the driver sits %s (%.2f)", !known ? "at a place the game does not tell" : rightHand ? "on the right" : "on the left", x); say(SCS_LOG_TYPE_message, m, 0); } }
  scania = s; tries = s ? 8 : 0; checkedAt = GetTickCount64() - 7000;
}
static SCSAPI_VOID onFrame(const scs_event_t, const void *const, const scs_context_t) {
  { static float lead; static ULONGLONG leadAt; const ULONGLONG now_ = GetTickCount64(); if (num && num[8] > 0 && num[8] < 100) lead = num[8], leadAt = now_; else if (num && num[6] > 0 && num[6] < 100) lead = num[6], leadAt = now_;          // the vehicle ahead, also without the cruise control
    score::frame(speed, roadLimit, cruise, panels::danger, panels::paused, leadAt && now_ - leadAt < 300 ? lead : 0, rightHand);
  }
  panels::anchor = live.empty() ? nullptr : live[0]; const bool heavier = weigh::frame(speed); height::frame(speed); const bool farther = trip::frame(speed), paler = scale::frame(speed), other = panels::frame(speed, scania && !live.empty()); const ULONGLONG t = GetTickCount64(); unsigned char *truck; memcpy(&truck, num + 2, 8);
  { static int side; static ULONGLONG since; if (*(volatile int *)(num + 11)) { *(volatile int *)(num + 11) = 0; side = 3, since = t; }          // the game's warning sounds now: both lines blink for two seconds. Not one side: past the middle of the marking the game counts from the next lane, and left becomes right
    if (side && t - since > 2100) side = 0; panels::leaving = side; panels::leftAt = since; }
  const unsigned char *warns = truck; if (truck) { laneOn = truck[0x24d] & 0x20; laneAt = t; memset(num + 2, 0, 8); } else if (t - laneAt > 1000) laneOn = false;
  // The game's emergency brake: its warning (bit 0x10 at +0x17c), then the braking itself (1 at +0x1e4). Both only when it is switched on, for vehicles or for everything as set there
  static int alarm; static ULONGLONG alarmAt, alarmFrom; static bool alarmTold; { int a = 0; if (warns) { unsigned f; float b; memcpy(&f, warns + 0x17c, 4); memcpy(&b, warns + 0x1e4, 4); a = b > .5f ? 2 : f & 0x10 ? 1 : 0; }
    if (a && a >= alarm) { if (!alarm) alarmFrom = t; if (!alarmTold) alarmTold = true, say(SCS_LOG_TYPE_message, "[LaneAssist] dashboard: the emergency brake warns or brakes, the vehicle ahead is red"); alarm = a; alarmAt = t; } else if (t - alarmAt > 700) alarm = a, alarmAt = t; }
  panels::danger = alarm == 2 || (alarm && (t - alarmFrom) / 220 % 2 == 0);          // it blinks while the game warns and stays red while it brakes
  if (num[8] > 0 && num[8] < 100 && (cruise > .5f || alarm)) num[6] = num[8]; num[8] = 0;          // at any distance of the cruise control, none as well
  if (num[6] > 0) { if (t - aheadAt >= 600 && scania && !live.empty() && aheadLines < 12) { aheadLines++; say(SCS_LOG_TYPE_message, "[LaneAssist] the cruise control follows a vehicle, %.0f m ahead", num[6]); } aheadAt = t; panels::gap = num[6]; panels::gapAt = t; } num[6] = 0;
  if (!scania) return; bool fresh = false;
  if (TryEnterCriticalSection(&lock)) { if (!found.empty()) { live.swap(found); found.clear(); beside = besideFound; sized = sizedFound; bars_ = barsFound; mini = miniFound; seats = seatsFound; liveId.assign(live.size(), 0); for (size_t i = 0; i < live.size(); i++) rd(live[i] + 0x14, &liveId[i], 4); looking = 0; memcpy(feed, feedFound, sizeof feed); memcpy(lampAt, lampFound, sizeof lampAt); { int n = 0; for (auto f : feed) n += f != nullptr; say(SCS_LOG_TYPE_message, "[LaneAssist] dashboard: %.0f of 7 numbers of the game found", n); } fresh = true; tries = 0; say(SCS_LOG_TYPE_message, "[LaneAssist] dashboard: %.0f elements found", (double)live.size()); if (!looked && !std::any_of(live.begin(), live.end(), [](unsigned char *o) { int k = 0; return textOf(o, &k) && k == 6; })) { looked = true; char m[220]; snprintf(m, sizeof m, "[LaneAssist] the big number was not found; look: %s", numberLook[0] ? numberLook : "-"); for (char *p = m; *p; p++) { if (*p == '%') *p = '#'; if ((unsigned char)*p < 32) *p = ' '; } say(SCS_LOG_TYPE_message, m, 0); } } LeaveCriticalSection(&lock); }
  if (t - checkedAt > (live.empty() ? 10000u : 100u)) { checkedAt = t; bool ok = !live.empty(); for (size_t n = live.size() / 16 + 1; ok && n--; looking = (looking + 1) % live.size()) ok = textOf(live[looking]) != nullptr;          // a few at a time, all of them in under two seconds
    if (!ok) { if (!live.empty()) { live.clear(); tries = 8; } if (tries > 0) { tries--; SetEvent(wake); if (!tries) say(SCS_LOG_TYPE_message, "[LaneAssist] dashboard: not found (another dashboard, or its mod is off); elements met: %.0f", seenIds); } } }
  const int lv = accLevel(); panels::standby = cruise > .5f ? 0 : lv;          // the chosen distance: green steps while the cruise control is on, white ones while it is off
  over = roadLimit > 1 && speed > roadLimit + (over ? .8f : 1.f);          // only when the number shown is above the limit too, never at 40 of 40; a little lower back, so that it does not flicker
  static bool helps; helps = varOf(lane) > 1.5 && num && speed >= *num - (helps ? 1 : 0);
  const int now = (cruise > .5f ? lv : 0) | (laneOn || helps ? 4 : 0) | (beacon ? 8 : 0) | shiftMode() << 4 | (over ? 64 : 0) | (t - aheadAt < 600 ? 128 : 0) | (panels::danger ? 256 : 0);
  static float perWas = 1; const bool resized = weigh::per != perWas; perWas = weigh::per;
  if (!live.empty() && (heavier || fresh || resized) && weigh::shown.ready) { const bool l = weigh::shown.linked; int k; char *q; for (size_t i = 0; i < live.size(); i++) if (liveId[i] >= PAGE && liveId[i] < PAGE + 2 && (q = textOf(live[i], &k)) && (k == 10 || k == 11) && *q != '0') truckDigit = *q;
    for (size_t i = 0; i < live.size(); i++) { auto o = live[i]; if (liveId[i] < PAGE || liveId[i] > PAGE + 18 || !(q = textOf(o, &k)) || k < 10 || k == 24 || k > 28) continue; char f[8]; int n = 1; if (k < 12) f[0] = (k == 11) == l && truckDigit ? truckDigit : '0'; else if (k == 12) { q++; f[0] = ((truckDigit ? truckDigit == '6' : weigh::shown.axles < 2) ? '0' : !truckDigit && weigh::shown.axles > 2 ? '4' : '2') + l; } else { weigh::field(!truckDigit && weigh::shown.axles < 2 && (k == 16 || k == 20) ? -1 : weigh::slot(k - 13), f); n = 6; }
      if (write(q, f, n)) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } } }
  if (farther || fresh) for (size_t i = 0; i < live.size(); i++) { if (liveId[i] < PAGE + 19 || liveId[i] > PAGE + 23) continue; auto o = live[i]; int k; char *q = textOf(o, &k); if (q && k > 28 && k < 34 && write(q, trip::now[k - 29], 6)) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } }
  if (farther || fresh) { size_t one = live.size(); for (size_t i = 0; i < live.size(); i++) if (liveId[i] == JOINED) one = i; if (one < live.size()) for (size_t i = 0; i < live.size(); i++) if (i == one || liveId[i] == PAGE + 21 || liveId[i] == UNIT) {          // the range of the AdBlue on its page: one text in place of a number and a unit that stand apart
      char *t, s[512], was_[512]; if (!textOf(live[i]) || !rd(live[i] + 0xd0, &t, 8) || !t) continue; const size_t n = readText(t, s, sizeof s); char *c = strstr(s, "<color value="); if (n < 60 || !c) continue; memcpy(was_, s, n + 1);
      if (i == one) { char *e = strstr(s, "</font>"); if (!e || e - s < 60) continue; memcpy(e - 6, trip::now[2], 6); panels::unitIn(e + 7, trip::miles ? "mi" : "km"); c[13] = c[14] = 'F'; } else { const char *z = strstr(s, "scale="); if (!z || strspn(z + 6, "0123456789.") != 6) { if (liveId[i] == UNIT) continue; } c[13] = c[14] = '0'; }
      if (memcmp(s, was_, n)) { memcpy(t, s, n); void **vt; memcpy(&vt, live[i], 8); ((unsigned long long (*)(void *, int))vt[31])(live[i], 4); } } }
  if (paler || fresh) for (size_t i = 0; i < live.size(); i++) { if (liveId[i] < PAGE + 24 || liveId[i] > PAGE + 33) continue; auto o = live[i]; int k; char *q = textOf(o, &k); if (q && k > 33 && k < 44 && write(q, scale::now[k - 34], 2)) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } }
  if ((other || fresh) && !live.empty()) { for (size_t i = 0; i < live.size(); i++) { auto o = live[i]; const unsigned id = liveId[i]; if (id == UNIT) { char *q = textOf(o); if (q && panels::only(q)) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } continue; } if (id < PAGE + 34 || id > PAGE_END || !(fresh || panels::due(id - PAGE - 34))) continue; int k; char *q = textOf(o, &k); if (q && k > 43 && panels::write(q, k - 44)) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } } panels::done = panels::want; }
  { static int was = -1; if (!live.empty() && (fresh || was != panels::small_)) { was = panels::small_; int n = 0; const auto say2 = [](unsigned char *o) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); };
      for (size_t i = 0; i < live.size(); i++) { const unsigned d = liveId[i] - 198700000; if (!(d >= 427 && d <= 429) && d != 633 && !(d >= 645 && d < 691)) continue; char *t; if (!textOf(live[i]) || !rd(live[i] + 0xd0, &t, 8) || !t || !sizeText(t, was)) continue; n++; say2(live[i]); }
      for (auto o : sized) if (char *t = patternOf(o)) { sizeText(t, was); n++; say2(o); }          // several share one pattern: it is written once, all are told
      for (auto o : bars_) if (char *t = barOf(o)) if (barTo(t, was)) n++, say2(o);
      say(SCS_LOG_TYPE_message, was == 1 ? "[LaneAssist] dashboard: %.0f texts of the pages in the normal size" : was ? "[LaneAssist] dashboard: %.0f texts of the pages in the middle size" : "[LaneAssist] dashboard: %.0f texts of the pages in the large size", n); } }
  { static int was = -1; bool made = false; for (auto o : mini) { unsigned id = 0; if (rd(o + 0x14, &id, 4) && id == MINI_SIGN) made = true; }          // a mod older than 1.4 has not all of these parts: its page stays as it is, instead of half of it
    if (made && !live.empty() && (fresh || was != panels::mini_)) { was = panels::mini_; int n = 0; for (auto o : mini) { unsigned id; char *t = miniOf(o, &id), s[600]; if (!t) continue; const size_t l = readText(t, s, sizeof s); if (miniIn(s, id, was)) memcpy(t, s, l); n++; void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } int moved = 0; for (auto o : seats) if (seatTo(o, was)) { moved++; void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 5); }          // 1: its place, 4: its text
      char m[160]; snprintf(m, sizeof m, "[LaneAssist] dashboard: the minimal page in the %s size, %d texts, %d of %d parts moved", was == 1 ? "normal" : was ? "middle" : "large", n, moved, (int)seats.size()); say(SCS_LOG_TYPE_message, m); if (*seatWay && seats.empty()) { snprintf(m, sizeof m, "[LaneAssist] dashboard: the way up from the minimal page:%s", seatWay); say(SCS_LOG_TYPE_message, m); } if (seatIsOdd) { seatIsOdd = false; snprintf(m, sizeof m, "[LaneAssist] dashboard: a part of the minimal page lies elsewhere: %.0f at %.1f %.1f %.1f %.1f", seatOdd[0], seatOdd[1], seatOdd[2], seatOdd[3], seatOdd[4]); say(SCS_LOG_TYPE_message, m); } } }
  { static int was = -1; if (!live.empty() && (fresh || was != (int)rightHand)) { was = rightHand; int n = 0; for (auto o : beside) { unsigned id; char *q = besideOf(o, &id); if (q && write(q, (id == 1660) != rightHand ? "l" : "r", 1)) { n++; void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } } if (n) say(SCS_LOG_TYPE_message, "[LaneAssist] dashboard: %.0f signs for vehicles beside us changed sides", n); } }
  if (live.empty() || (now == shown && !fresh)) return; shown = now; const char road[] = {char(now & 4 ? 'b' : 'a'), char('0' + (now & 3))}, light[] = {'l', char(now & 8 ? '1' : '0')}, gear[] = {'m', char('0' + (now >> 4 & 3))}, car[] = {'v', char(now & 256 ? '2' : now & 128 ? '1' : '0')};
  for (size_t i = 0; i < live.size(); i++) { if (liveId[i] >= PAGE && liveId[i] <= PAGE_END && liveId[i] != PAGE + 14) continue; auto o = live[i]; int k; char *q = textOf(o, &k); if (!q || (k >= 10 && k != 24)) continue;
    if (k == 6) { if (q != bigAt) { bigAt = q; memcpy(bigWas, memcmp(q, RED8, 8) ? q : "FFFFFFFF", 8); } if (write(q, over ? RED8 : bigWas, 8)) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } continue; }
    if (k == 5) { const char c = over ? '1' : '0'; const Red d = redOf(q); if (!d.r || (*d.r == c && *d.s == c)) continue; *d.r = *d.s = c; void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); continue; } if (write(q, k == 24 ? car : k < 2 ? road : k == 2 ? light : gear, 2)) { void **vt; memcpy(&vt, o, 8); ((unsigned long long (*)(void *, int))vt[31])(o, 4); } }
}
static void dashStart(unsigned char *m, const scs_telemetry_init_params_v100_t *p) {
  auto nt = (IMAGE_NT_HEADERS64 *)(m + ((IMAGE_DOS_HEADER *)m)->e_lfanew); auto s = IMAGE_FIRST_SECTION(nt); mod = m; modEnd = m + nt->OptionalHeader.SizeOfImage; codeLo = m + s->VirtualAddress; codeHi = codeLo + s->Misc.VirtualSize;
  wear::locate(codeLo, codeHi); if (!wear::root) say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: the place of the damage was not found in this game version");
  score::autoRet = findVar("g_retarder_auto"); score::autoMotor = findVar("g_motor_brake_auto"); acc = findVar("g_acc"); shift = findVar("g_adaptive_shift"); lane = findVar("g_lane_assistant");          // 0 off, 1 the game warns by a sound when the lane is left, 2 it steers back as well (lane keeping support): only then the lines are green without the assistant
   if (!shift) say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: the gearbox mode was not found in this game version"); if (!acc) say(SCS_LOG_TYPE_warning, "[LaneAssist] dashboard: the cruise distance was not found in this game version");
  InitializeCriticalSection(&lock); quit = 0; aheadAt = 0; aheadLines = 0; shown = level0 = -1; live.clear(); found.clear(); wake = CreateEventW(nullptr, FALSE, FALSE, nullptr); worker = CreateThread(nullptr, 0, work, nullptr, 0, nullptr);
  p->register_for_event(SCS_TELEMETRY_EVENT_configuration, onConfig, nullptr); p->register_for_event(SCS_TELEMETRY_EVENT_frame_end, onFrame, nullptr);
  p->register_for_channel(SCS_TELEMETRY_TRUCK_CHANNEL_cruise_control, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_none, onCruise, nullptr);
  p->register_for_channel(SCS_TELEMETRY_TRUCK_CHANNEL_speed, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_none, onSpeed, nullptr);
  p->register_for_channel(SCS_TELEMETRY_TRUCK_CHANNEL_navigation_speed_limit, SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_no_value, onLimit, nullptr);
  p->register_for_channel(SCS_TELEMETRY_TRUCK_CHANNEL_light_beacon, SCS_U32_NIL, SCS_VALUE_TYPE_bool, SCS_TELEMETRY_CHANNEL_FLAG_none, onBeacon, nullptr);
  weigh::start(p); height::start(); trip::start(p); scale::start(p); score::start(p);
  panels::start(p); ui::self_ = self; hold::install(); ui::start(); news::start();
}
static void dashStop() {
  ui::stop(); if (!worker) return; quit = 1; SetEvent(wake); WaitForSingleObject(worker, 4000); CloseHandle(worker); CloseHandle(wake); worker = wake = nullptr; for (auto o : live) { int k; char *q = textOf(o, &k); if (q && k == 6 && q == bigAt) write(q, bigWas, 8); } bigAt = nullptr; live.clear(); }
extern "C" __declspec(dllexport) SCSAPI_RESULT scs_telemetry_init(const scs_u32_t version, const scs_telemetry_init_params_t *const params) {
  if (version != SCS_TELEMETRY_VERSION_1_00 && version != SCS_TELEMETRY_VERSION_1_01) return SCS_RESULT_unsupported;
  auto p = (const scs_telemetry_init_params_v100_t *)params; gLog = p->common.log; readSettings(); auto m = (unsigned char *)GetModuleHandleW(nullptr);
  if (spots.empty() && attach(m, limitKmh) && dash) dashStart(m, p); return SCS_RESULT_ok;
}
extern "C" __declspec(dllexport) SCSAPI_VOID scs_telemetry_shutdown(void) {
  dashStop(); detach(); gLog = nullptr; }
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID reserved) { if (r == DLL_PROCESS_ATTACH) self = h; if (r == DLL_PROCESS_DETACH && !reserved) detach(); return TRUE; }
