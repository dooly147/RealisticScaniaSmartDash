// The settings, in a small window over the game: which window stands left and right on the dashboard, and the keys. One key opens it (Shift+F10 at first), the same key or the cross closes it.
// It lives in a thread of its own and is drawn with GDI+ into a picture that Windows lays over the game.
#include "hold.h"
#include <cstdarg>
#include <objidl.h>
#include <gdiplus.h>
namespace ui {
using namespace Gdiplus;
static HANDLE thread; static HWND wnd, gameWnd, shade, toast; static bool parked, behind; static volatile ULONGLONG beat; static volatile LONG step, turn; static ULONG_PTR token; static volatile LONG open_, quitting; static ULONGLONG closedAt, takenAt, openedAt; static float K = 1; static int hot = -1, picked = -1, wait_ = -1, pressed = -1; static HMODULE self_; static POINT origin;
enum { W = 392, H = 492, ROWS = 6 };                                         // before it is scaled
enum { CLOSE = 0, PREV = 10, NEXT = 20, KEY = 30, OFF = 40, RESET = 50, NEWS = 60, HOME = 80 };       // what can be clicked: + 0, 1 the side, + 0, 1, 2 the key
struct Spot { int id; float x, y, w, h; };
static void tell(const char *); static bool busy(); static void note(const char *, ...);
static float rowY(int r) { return r < 2 ? 88.f + r * 46 : r < 5 ? 224.f + (r - 2) * 43 : 396.f; }
static int spots(Spot *s) {
  int n = 0; s[n++] = {CLOSE, W - 44.f, 6, 34, 32};
  for (int i = 0; i < 2; i++) { s[n++] = {PREV + i, 118, rowY(i), 36, 34}; s[n++] = {NEXT + i, W - 18 - 36.f, rowY(i), 36, 34}; }
  for (int i = 0; i < 3; i++) { s[n++] = {KEY + i, 208, rowY(2 + i), i < 2 ? 124.f : 166.f, 34}; if (i < 2) s[n++] = {OFF + i, W - 18 - 34.f, rowY(2 + i), 34, 34}; }
  s[n++] = {NEWS, W - 18 - 76.f, rowY(5), 76, 34}; s[n++] = {HOME, W - 18 - 76.f, 364, 76, 26};
  s[n++] = {RESET, 18, H - 38.f, 116, 26}; return n;
}
static const wchar_t *say_(int k) {
  static const wchar_t *EN[] = {L"Side windows", L"Left", L"Right", L"Keys", L"Next window, left", L"Next window, right", L"Open these settings", L"Press a key …", L"Default keys", L"Click a key to change it", L"Press the new key · Esc cancels", L"none", L"That key was in use: the two are swapped", L"Updates", L"Tell me about new versions", L"On", L"Off"};
  return EN[k];
}
static const wchar_t *kindName(int k) {
  static const wchar_t *EN[] = {L"Fuel and AdBlue", L"Fuel consumption", L"Weights", L"Brake air pressure", L"Coolant, oil, battery", L"Destination and rest", L"Trip", L"Empty"};  return k < 0 || k >= panels::KINDS ? L"" : EN[k];
}
static void keyName(int k, wchar_t *o, size_t n) {
  if (!k) { wcsncpy(o, say_(11), n - 1); o[n - 1] = 0; return; } o[0] = 0; const int v = k & 255; wchar_t b[24] = L""; if (k & panels::CTRL) wcscat(o, L"Ctrl + "); if (k & panels::ALT) wcscat(o, L"Alt + "); if (k & panels::SHIFT) wcscat(o, L"Shift + ");
  static const struct { int k; const wchar_t *s; } N[] = {{0x20, L"Space"}, {9, L"Tab"}, {13, L"Enter"}, {8, L"Backspace"}, {0x2d, L"Insert"}, {0x2e, L"Delete"}, {0x24, L"Home"}, {0x23, L"End"}, {0x21, L"Page Up"}, {0x22, L"Page Down"}, {0x25, L"←"}, {0x26, L"↑"}, {0x27, L"→"}, {0x28, L"↓"}, {0x13, L"Pause"}, {0x91, L"Scroll Lock"}, {0x14, L"Caps Lock"}, {0x6a, L"Num *"}, {0x6b, L"Num +"}, {0x6d, L"Num −"}, {0x6e, L"Num ."}, {0x6f, L"Num /"}, {4, L"Mouse 3"}, {5, L"Mouse 4"}, {6, L"Mouse 5"}};
  for (auto &x : N) if (x.k == v) wcscpy(b, x.s);
  if (!b[0]) { if (v >= 0x70 && v < 0x88) swprintf(b, 24, L"F%d", v - 0x6f); else if (v >= 0x60 && v < 0x6a) swprintf(b, 24, L"Num %d", v - 0x60); else { const UINT c = MapVirtualKeyW(v, 2) & 0xffff; if (c > 32) b[0] = (wchar_t)c, b[1] = 0; else swprintf(b, 24, L"#%d", v); } }
  if (wcslen(o) + wcslen(b) < n) wcscat(o, b);
}
static void round_(GraphicsPath &p, float x, float y, float w, float h, float r) { p.AddArc(x, y, r * 2, r * 2, 180, 90); p.AddArc(x + w - r * 2, y, r * 2, r * 2, 270, 90); p.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0, 90); p.AddArc(x, y + h - r * 2, r * 2, r * 2, 90, 90); p.CloseFigure(); }
static ULONGLONG swappedAt;
static void draw(Graphics &g) {
  g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.ScaleTransform(K, K);
  const Color BACK(244, 11, 14, 21), LINE(255, 40, 47, 62), BOX(255, 24, 29, 40), HOT(255, 38, 46, 62), INK(255, 226, 234, 246), SOFT(255, 134, 145, 165), TEAL(255, 28, 196, 166), DARK(255, 6, 30, 26);
  const auto fill = [&](Color c, float x, float y, float w, float h, float r) { GraphicsPath p; round_(p, x, y, w, h, r); SolidBrush b(c); g.FillPath(&b, &p); }; const auto edge = [&](Color c, float x, float y, float w, float h, float r, float t) { GraphicsPath p; round_(p, x, y, w, h, r); Pen q(c, t); g.DrawPath(&q, &p); };
  static const wchar_t *FACE = nullptr; if (!FACE) { FontFamily s(L"Segoe UI"); FACE = s.IsAvailable() ? L"Segoe UI" : L"Arial"; }
  const auto put = [&](const wchar_t *s, float x, float y, float w, float h, float size, Color c, int al = 0, bool bold = false) { FontFamily f(FACE); const FontFamily *u = f.IsAvailable() ? &f : FontFamily::GenericSansSerif(); Font n(u, size, bold ? FontStyleBold : FontStyleRegular, UnitPixel); StringFormat a(StringFormatFlagsNoWrap); a.SetAlignment(al == 1 ? StringAlignmentCenter : al == 2 ? StringAlignmentFar : StringAlignmentNear); a.SetLineAlignment(StringAlignmentCenter); a.SetTrimming(StringTrimmingEllipsisCharacter); SolidBrush b(c); g.DrawString(s, -1, &n, RectF(x, y, w, h), &a, &b); };
  fill(BACK, 1, 1, W - 2.f, H - 2.f, 12); edge(LINE, 1, 1, W - 2.f, H - 2.f, 12, 1.2f); fill(TEAL, 18, 15, 4, 16, 2); put(L"Realistic Scania Smart Dash", 28, 6, 300, 34, 16, INK, 0, true);
  { const float x = W - 27.f, y = 22; Pen p(hot == CLOSE ? INK : SOFT, 1.8f); g.DrawLine(&p, x - 5, y - 5, x + 5, y + 5); g.DrawLine(&p, x - 5, y + 5, x + 5, y - 5); } { Pen p(LINE, 1); g.DrawLine(&p, 1.f, 44.f, W - 1.f, 44.f); g.DrawLine(&p, 18.f, 188.f, W - 18.f, 188.f); g.DrawLine(&p, 18.f, 358.f, W - 18.f, 358.f); g.DrawLine(&p, 1.f, H - 48.f, W - 1.f, H - 48.f); }
  put(say_(0), 18, 54, 300, 26, 12.5f, TEAL, 0, true); put(say_(3), 18, 194, 300, 26, 12.5f, TEAL, 0, true);
  const auto arrow = [&](float x, float y, int d, Color c) { Pen p(c, 2); p.SetLineCap(LineCapRound, LineCapRound, DashCapFlat); g.DrawLine(&p, x - 2.5f * d, y - 5, x + 2.5f * d, y); g.DrawLine(&p, x + 2.5f * d, y, x - 2.5f * d, y + 5); };
  const auto mark = [&](int row) { if (picked == row) edge(TEAL, 10, rowY(row) - 4, W - 20.f, 42, 8, 1.2f); };          // chosen with the arrow keys
  for (int i = 0; i < 2; i++) { const float y = rowY(i); mark(i); put(say_(1 + i), 18, y, 98, 34, 14, INK); fill(BOX, 118, y, W - 18 - 118.f, 34, 6); if (hot == PREV + i) fill(HOT, 118, y, 36, 34, 6); if (hot == NEXT + i) fill(HOT, W - 18 - 36.f, y, 36, 34, 6); arrow(136, y + 17, -1, hot == PREV + i ? INK : SOFT); arrow(W - 36.f, y + 17, 1, hot == NEXT + i ? INK : SOFT); put(kindName(panels::kind[i]), 154, y, W - 18 - 36 - 154.f, 34, 14, panels::kind[i] == panels::NONE ? SOFT : INK, 1); }
  for (int i = 0; i < 3; i++) { const float y = rowY(2 + i), w = i < 2 ? 124.f : 166.f; mark(2 + i); put(say_(4 + i), 18, y, 186, 34, 14, INK); const bool on = wait_ == i; fill(on ? TEAL : hot == KEY + i ? HOT : BOX, 208, y, w, 34, 6); wchar_t s[64]; keyName(panels::keysWanted[i], s, 64); put(on ? say_(7) : s, 210, y, w - 4, 34, on ? 12.5f : 14, on ? DARK : panels::keysWanted[i] ? INK : SOFT, 1, !on);
    if (i < 2) { fill(hot == OFF + i ? HOT : BOX, W - 18 - 34.f, y, 34, 34, 6); const float x = W - 18 - 17.f, m = y + 17; Pen p(hot == OFF + i ? INK : SOFT, 1.7f); g.DrawEllipse(&p, x - 6, m - 6, 12.f, 12.f); g.DrawLine(&p, x - 4.2f, m - 4.2f, x + 4.2f, m + 4.2f); } }
  { wchar_t v[48]; put(say_(13), 18, 364, 90, 26, 12.5f, TEAL, 0, true); swprintf(v, 48, L"Current version %hs", VERSION); put(v, 108, 364, 180, 26, 12, SOFT, 2);
    fill(hot == HOME ? HOT : BOX, W - 18 - 76.f, 364, 76, 26, 6); put(L"GitHub", W - 18 - 76.f, 364, 76, 26, 12, hot == HOME ? INK : SOFT, 1);
    const float y = rowY(5); mark(5); put(say_(14), 18, y, 260, 34, 14, INK); fill(hot == NEWS ? HOT : BOX, W - 18 - 76.f, y, 76, 34, 6); put(say_(news::on ? 15 : 16), W - 18 - 76.f, y, 76, 34, 14, news::on ? INK : SOFT, 1, news::on != 0); }
  fill(hot == RESET ? HOT : BOX, 18, H - 38.f, 116, 26, 6); put(say_(8), 18, H - 38.f, 116, 26, 12, hot == RESET ? INK : SOFT, 1); const bool swapped = GetTickCount64() - swappedAt < 3500 && swappedAt; put(say_(wait_ >= 0 ? 10 : swapped ? 12 : 9), 138, H - 38.f, W - 138 - 14.f, 26, 11.f, swapped ? TEAL : SOFT, 2);
}
enum { TW = 236, TH = 58 };
static void drawNews(Graphics &g) {                                          // the note about a newer version
  g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.ScaleTransform(K, K); GraphicsPath p; round_(p, 1, 1, TW - 2.f, TH - 2.f, 12); SolidBrush back(Color(236, 11, 14, 21)), teal(Color(255, 28, 196, 166)), ink(Color(255, 226, 234, 246)); Pen line(Color(255, 40, 47, 62), 1.2f); g.FillPath(&back, &p); g.DrawPath(&line, &p); GraphicsPath q; round_(q, 16, 14, 4, 30, 2); g.FillPath(&teal, &q);
  FontFamily s(L"Segoe UI"), a(L"Arial"); const FontFamily *f = s.IsAvailable() ? &s : &a; Font big(f, 13.5f, FontStyleBold, UnitPixel), low(f, 12, FontStyleRegular, UnitPixel); g.DrawString(L"Realistic Scania Smart Dash", -1, &big, PointF(28, 9), &ink); g.DrawString(L"A new update is available", -1, &low, PointF(28, 30), &teal);
}
static void show(bool note_ = false) {                                       // the picture to the screen
  const HWND wnd = note_ ? toast : ui::wnd; if (!wnd) return; const int w = (int)((note_ ? TW : W) * K + .5f), h = (int)((note_ ? TH : H) * K + .5f); HDC sc = GetDC(nullptr), dc = CreateCompatibleDC(sc); BITMAPINFO bi = {}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}; void *px = nullptr; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &px, nullptr, 0);
  if (bm && px) { memset(px, 0, (size_t)w * h * 4); { Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)px); Graphics g(&b); if (note_) drawNews(g); else draw(g); g.Flush(FlushIntentionSync); } HGDIOBJ old = SelectObject(dc, bm); SIZE s = {w, h}; POINT z = {}; BLENDFUNCTION f = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; UpdateLayeredWindow(wnd, sc, nullptr, &s, dc, &z, 0, &f, ULW_ALPHA); SelectObject(dc, old); }
  if (bm) DeleteObject(bm); DeleteDC(dc); ReleaseDC(nullptr, sc);
}
static int at(LPARAM l) { const float x = (short)LOWORD(l) / K, y = (short)HIWORD(l) / K; Spot s[16]; const int n = spots(s); for (int i = 0; i < n; i++) if (x >= s[i].x && x < s[i].x + s[i].w && y >= s[i].y && y < s[i].y + s[i].h) return s[i].id; return -1; }
static void close_() { if (!open_) return; step = 4; hold::close(false); open_ = 0; wait_ = -1; closedAt = GetTickCount64(); if (gameWnd && IsWindow(gameWnd)) SetForegroundWindow(gameWnd); ShowWindow(shade, SW_HIDE); ShowWindow(wnd, SW_HIDE); }          // the game first, then away: otherwise Windows may bring another program to the front
static void setKey(int i, int k) { int *w = panels::keysWanted; if (k) for (int j = 0; j < 3; j++) if (j != i && w[j] == k) { if (j == 2 && !w[i]) { wait_ = -1; return; } w[j] = w[i]; swappedAt = GetTickCount64(); } w[i] = k; wait_ = -1; takenAt = GetTickCount64(); panels::remember(true); }          // a key that is in use changes places; the one for this window can not be lost
static void click(int id) {
  if (id == CLOSE) { close_(); return; } if (id >= PREV && id < PREV + 2) panels::choose(id - PREV, -1); if (id >= NEXT && id < NEXT + 2) panels::choose(id - NEXT, 1); if (id >= KEY && id < KEY + 3) { wait_ = wait_ == id - KEY ? -1 : id - KEY; swappedAt = 0; } if (id >= OFF && id < OFF + 2) setKey(id - OFF, 0);
  if (id == NEWS) { news::on = !news::on; panels::remember(true); if (news::on) news::tidy(), news::start(); } if (id == HOME) news::open();
  if (id == RESET) { wait_ = -1; swappedAt = 0; memcpy(panels::keysWanted, panels::USUAL, sizeof panels::USUAL); panels::remember(true); }
}
// The key of the settings is also caught where Windows hands out the keys, before any other program gets them: some plugin kept it to itself while one drives. Only this one key is looked at and only while the game is in front;
// it goes no further, so that the game does not do something of its own with it
static HHOOK tap; static bool eaten; static ULONGLONG tapAt, modAt[3]; static bool modDown[3];
static LRESULT CALLBACK tapped(int code, WPARAM w, LPARAM l) {
  if (code != HC_ACTION) return CallNextHookEx(nullptr, code, w, l); const auto *e = (const KBDLLHOOKSTRUCT *)l; const int v = (int)e->vkCode; const bool up = (e->flags & LLKHF_UP) != 0; const ULONGLONG t = GetTickCount64();
  const int m = v == 0x10 || v == 0xa0 || v == 0xa1 ? 2 : v == 0x11 || v == 0xa2 || v == 0xa3 || v == 0x19 ? 0 : v == 0x12 || v == 0xa4 || v == 0xa5 ? 1 : -1; if (m >= 0) { modDown[m] = !up; modAt[m] = t; return CallNextHookEx(nullptr, code, w, l); }
  const int own = panels::keysWanted[2], usual = panels::USUAL[2]; if (v != (own & 255) && v != (usual & 255)) return CallNextHookEx(nullptr, code, w, l);
  if (up) { if (eaten) { eaten = false; return 1; } return CallNextHookEx(nullptr, code, w, l); } if (eaten) return 1;          // held down: it repeats
  static const int VK[3] = {0x11, 0x12, 0x10}, BIT[3] = {panels::CTRL, panels::ALT, panels::SHIFT}; int k = v; for (int i = 0; i < 3; i++) if (panels::isDown(VK[i]) || (modDown[i] && t - modAt[i] < 3000)) k |= BIT[i];
  const bool here = panels::looked(), mine = k == own || (k == usual && panels::keysWanted[0] != usual && panels::keysWanted[1] != usual); static int left = 30; if (here && left > 0) { left--; note("[LaneAssist] settings: key %x pressed%s", k, mine ? ", ours" : ""); }
  if (!here || !mine || busy()) return CallNextHookEx(nullptr, code, w, l); eaten = true; PostMessageW(wnd, WM_APP + 3, 0, 0); return 1;
}
static void listen(bool here) {                                            // with the timer. Whoever came last is asked first: so it is put in anew every two seconds, and taken out while another program is in front
  const ULONGLONG t = GetTickCount64(); if (!here) { if (tap) UnhookWindowsHookEx(tap), tap = nullptr; eaten = false; return; } if (tap && (t - tapAt < 2000 || eaten)) return; tapAt = t;
  const HHOOK n = SetWindowsHookExW(WH_KEYBOARD_LL, tapped, self_, 0); static bool said; if (!said) { said = true; note(n ? "[LaneAssist] settings: listening for the key" : "[LaneAssist] settings: no listening for the key (%lu)", GetLastError()); } if (n) { if (tap) UnhookWindowsHookEx(tap); tap = n; }
}
// In the middle at the top of the game's first screen as long as one is there, gone while something loads and never after one has got into the truck. It takes no click and no key
static void tellNews(bool here, HWND f) {
  static ULONGLONG since, last, seen, gone; static bool done, said, on; static long long was = -9; static int left = 14; const ULONGLONG t = GetTickCount64(); const LONG r = news::found; const ULONGLONG gap = last ? t - last : 0; last = t; if (done) return;
  if (!said && r) { said = true; note(r == 3 ? "[LaneAssist] news: GitHub was not reached" : "[LaneAssist] news: this is version %s, the newest is %s", VERSION, news::latest); }
  const long long p = news::looked ? news::pointer() : -1; if (news::looked && p != was && left > 0) { was = p; left--; note("[LaneAssist] news: pointer %d after %llu s", (int)p, GetTickCount64() / 1000 % 100000); }
  if (panels::begun) { done = true; if (toast) ShowWindow(toast, SW_HIDE); if (seen) note("[LaneAssist] news: shown for %llu ms", seen); return; }
  const bool menu = r == 1 && news::on && !open_ && here && (p == 2 || p == -2); if (!menu) { since = 0; if (!gone) gone = t; if (on && (open_ || t - gone > 300)) on = false, ShowWindow(toast, SW_HIDE); return; } gone = 0; if (!since) since = t; if (on) seen += gap; if (t - since < (p == -2 ? 6000 : 1200) || !toast || on) return;
  RECT q; if (!GetWindowRect(f, &q) || q.bottom - q.top < 480) return; K = (q.bottom - q.top) / 1080.f; K = K < .85f ? .85f : K > 3 ? 3 : K; const int w = (int)(TW * K + .5f), h = (int)(TH * K + .5f); on = true; SetWindowPos(toast, HWND_TOPMOST, (q.left + q.right - w) / 2, q.top + (int)(142 * (q.bottom - q.top) / 1080.f), w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW); show(true);
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (wnd && h != wnd) return DefWindowProcW(h, m, w, l);          // a window of a thread that has been given up
  switch (m) {
  case WM_NCHITTEST: { POINT p = {(short)LOWORD(l), (short)HIWORD(l)}; ScreenToClient(h, &p); return p.y < 44 * K && p.x < (W - 50) * K ? HTCAPTION : HTCLIENT; }
  case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, (LPCWSTR)(LOWORD(l) == HTCLIENT && hot >= 0 ? IDC_HAND : IDC_ARROW))); return TRUE;
  case WM_MOUSEMOVE: { const int was = hot; hot = at(l); if (picked >= 0) picked = -1, show(); if (hot != was) show(); TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); return 0; }
  case WM_MOUSELEAVE: case WM_NCMOUSEMOVE: if (hot >= 0) hot = -1, show(); return 0;
  case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: pressed = at(l); if (wait_ >= 0 && pressed != KEY + wait_) wait_ = -1, show(); return 0;
  case WM_LBUTTONUP: if (const int id = at(l); id >= 0 && id == pressed) click(id); pressed = -1; if (open_) show(); return 0;
  case WM_XBUTTONUP: case WM_MBUTTONUP: if (wait_ >= 0) { setKey(wait_, (m == WM_MBUTTONUP ? 4 : HIWORD(w) == 1 ? 5 : 6) | (panels::isDown(0x11) ? panels::CTRL : 0) | (panels::isDown(0x12) ? panels::ALT : 0) | (panels::isDown(0x10) ? panels::SHIFT : 0)); show(); } return TRUE;
  case WM_KEYDOWN: case WM_SYSKEYDOWN: { const int v = (int)w; if (v == 0x10 || v == 0x11 || v == 0x12 || v == 0x5b || v == 0x5c || (l & 0x40000000)) return 0; const int k = v | (GetKeyState(0x11) < 0 ? panels::CTRL : 0) | (GetKeyState(0x12) < 0 ? panels::ALT : 0) | (GetKeyState(0x10) < 0 ? panels::SHIFT : 0);
    if (wait_ >= 0) { if (v == VK_ESCAPE) wait_ = -1; else if (v != 0xe5 && v != 0x15 && v != 0x19) setKey(wait_, k); show(); return 0; }          // not the keys that switch the writing (Korean, Chinese)
    const bool own = k == panels::keysWanted[2] || k == panels::USUAL[2]; if (own && GetTickCount64() - openedAt < 400) return 0;          // the press that has opened it
    if (own) { close_(); return 0; } if (v == VK_ESCAPE) return 0;          // like the windows of other plugins: only its key and the cross close it
    if (v == VK_DOWN) picked = picked < 0 ? 0 : (picked + 1) % ROWS; else if (v == VK_UP) picked = picked <= 0 ? ROWS - 1 : picked - 1; else if ((v == VK_LEFT || v == VK_RIGHT) && picked >= 0 && picked < 2) panels::choose(picked, v == VK_LEFT ? -1 : 1); else if ((v == VK_LEFT || v == VK_RIGHT) && picked == 5) click(NEWS); else if ((v == VK_RETURN || v == VK_SPACE) && picked >= 0) { if (picked < 2) panels::choose(picked, 1); else click(picked == 5 ? (int)NEWS : KEY + picked - 2); } else if (v == VK_DELETE && picked > 1 && picked < 4) setKey(picked - 2, 0); show(); return 0; }
  case WM_SYSCHAR: case WM_SYSCOMMAND: if (m == WM_SYSCHAR || (w & 0xfff0) == SC_KEYMENU) return 0; break;
  case WM_TIMER: { beat = GetTickCount64(); step = 1; { static bool was; const int *k = panels::keysWanted, u = panels::USUAL[2]; const bool d = panels::held(k[2]) || (k[0] != u && k[1] != u && panels::held(u));
      if (d && !was && !open_ && !busy() && GetTickCount64() - closedAt > 400 && panels::looked()) SendMessageW(h, WM_APP, 0, 0); else if (d && !was && open_ && !behind && wait_ < 0 && !busy() && GetTickCount64() - openedAt > 400) close_(); was = d; }          // the key is looked at here and not with the frames of the game: they stand still in its menu. The usual key opens it as well, whatever has been chosen: nobody is to be locked out
    static int seen[8]; int now[8] = {panels::kind[0], panels::kind[1], panels::keysWanted[0], panels::keysWanted[1], panels::keysWanted[2], swappedAt && GetTickCount64() - swappedAt < 3500, (int)news::found, (int)news::on}; if (open_ && memcmp(now, seen, sizeof now)) { memcpy(seen, now, sizeof now); show(); }
    const UINT z = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;
    DWORD id = 0; const HWND f = GetForegroundWindow(); if (f) GetWindowThreadProcessId(f, &id); const bool here = f && id == GetCurrentProcessId(); listen(here); tellNews(here, f);
    if (open_ && here && behind) behind = false, SetWindowPos(shade, HWND_TOPMOST, 0, 0, 0, 0, z | SWP_SHOWWINDOW), SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, z);                     // back at the game
    if (open_ && here && f == gameWnd && GetTickCount64() - openedAt > 250) step = 2, SetForegroundWindow(h), step = 1;          // it stays in front of the game until it is closed
    if (parked && !open_ && here) { SendMessageW(h, WM_APP, 1, 0); return 0; }
    if (open_ && f && !here) {                                                          // another program is in front: the settings stay on the game, but under that program. Only when the game itself has gone (full screen, minimized) do they go too
      if (!gameWnd || IsIconic(gameWnd)) { hold::close(false); open_ = 0; wait_ = -1; behind = false; parked = true; tell("the game is minimized, hidden so long"); ShowWindow(shade, SW_HIDE); ShowWindow(h, SW_HIDE); }
      else if (!behind) { behind = true; if (wait_ >= 0) wait_ = -1, show(); if (!(GetWindowLongW(gameWnd, GWL_EXSTYLE) & WS_EX_TOPMOST)) { ShowWindow(shade, SW_HIDE); SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, z); SetWindowPos(h, GetAncestor(f, GA_ROOT), 0, 0, 0, 0, z); } } } return 0; }
  case WM_APP: {                                                               // open
    note("[LaneAssist] settings: opening"); step = 3; parked = behind = false; gameWnd = GetForegroundWindow(); RECT r = {0, 0, 1920, 1080}; if (gameWnd) GetWindowRect(gameWnd, &r); if (r.bottom - r.top < 480 || r.right - r.left < 640 || r.left < -20000) { MONITORINFO mi = {}; mi.cbSize = sizeof mi; if (GetMonitorInfoW(MonitorFromWindow(gameWnd, MONITOR_DEFAULTTOPRIMARY), &mi)) r = mi.rcMonitor; }          // some small window of another program is in front: the whole screen
    K = (r.bottom - r.top) / 1080.f; K = K < .85f ? .85f : K > 3 ? 3 : K; hot = picked = wait_ = pressed = -1; swappedAt = 0; open_ = 1; openedAt = GetTickCount64();
SetWindowPos(shade, HWND_TOPMOST, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOACTIVATE | SWP_SHOWWINDOW); SetWindowPos(h, HWND_TOPMOST, r.left + (r.right - r.left) / 22, r.top + (r.bottom - r.top) / 9, (int)(W * K + .5f), (int)(H * K + .5f), SWP_SHOWWINDOW | (w ? SWP_NOMOVE : 0)); show(); ClipCursor(nullptr); for (int i = 0; i < 20 && ShowCursor(TRUE) < 0; i++); SetForegroundWindow(h); SetFocus(h); hold::close(true); tell(hold::ready ? "opened" : "opened, but the game's mouse and keys could not be held"); return 0; }
  case WM_APP + 1: close_(); return 0;
  case WM_APP + 2: if (!open_ && GetTickCount64() - closedAt > 400) SendMessageW(h, WM_APP, 0, 0); return 0;
  case WM_APP + 3: if (open_) { if (!behind && wait_ < 0 && GetTickCount64() - openedAt > 400) close_(); } else if (GetTickCount64() - closedAt > 400) SendMessageW(h, WM_APP, 0, 0); return 0;          // the key
  case WM_CLOSE: close_(); return 0;
  case WM_DESTROY: if (!quitting) note("[LaneAssist] settings: the window was destroyed by somebody"); return 0; }
  return DefWindowProcW(h, m, w, l);
}
// Behind the settings the whole game lies under a sheet that is as good as clear and takes every click: a click beside them does nothing
static LRESULT CALLBACK sheet(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) { case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW)); return TRUE; case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: if (wait_ >= 0) wait_ = -1, show(); if (GetForegroundWindow() != wnd) SetForegroundWindow(wnd); return 0; case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; } case WM_CLOSE: return 0; }
  return DefWindowProcW(h, m, w, l);
}
static DWORD WINAPI run(void *ready) {
  const LONG mine = turn; ULONG_PTR tok = 0; GdiplusStartupInput in; if (GdiplusStartup(&tok, &in, nullptr) != Ok) { SetEvent((HANDLE)ready); return 0; }
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = self_; c.lpszClassName = L"SmartDashDriveSettings"; c.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW); c.style = CS_DBLCLKS; RegisterClassW(&c); WNDCLASSW b = {}; b.lpfnWndProc = sheet; b.hInstance = self_; b.lpszClassName = L"SmartDashDriveSheet"; RegisterClassW(&b);
  const HWND a = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, c.lpszClassName, L"Realistic Scania Smart Dash", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, self_, nullptr), d = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, b.lpszClassName, L"", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, self_, nullptr);
  const HWND e = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, L"Static", L"", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, self_, nullptr); toast = e;
  if (d) SetLayeredWindowAttributes(d, 0, 1, LWA_ALPHA); wnd = a; shade = d; beat = GetTickCount64(); SetEvent((HANDLE)ready); int quits = 0;
  if (a) { SetTimer(a, 1, 40, nullptr); MSG m; for (;;) { step = 0; const BOOL g = GetMessageW(&m, nullptr, 0, 0); if (quitting || turn != mine || !IsWindow(a)) break; if (g <= 0) { if (++quits > 50) break; if (quits == 1) note("[LaneAssist] settings: somebody told the thread to end (%d), it goes on", (int)g); continue; } TranslateMessage(&m); DispatchMessageW(&m); } }
  if (turn == mine && tap) UnhookWindowsHookEx(tap), tap = nullptr;
  if (turn == mine) toast = nullptr; if (e) DestroyWindow(e); if (d) DestroyWindow(d); if (a && IsWindow(a)) DestroyWindow(a); if (turn == mine) shade = wnd = nullptr, open_ = 0; GdiplusShutdown(tok); return 0;
}
// What is to stand in the game's log: noted here, written with the next frame, as only the game's own thread may write there
static char notes[16][240]; static volatile LONG noted; static LONG written;
static void note(const char *f, ...) { va_list a; va_start(a, f); const LONG n = noted; if (n - written < 16) { vsnprintf(notes[n & 15], sizeof notes[0], f, a); InterlockedExchange(&noted, n + 1); } va_end(a); }
static bool told(char *o, size_t n) { if (written == noted) return false; strncpy(o, notes[written & 15], n - 1); o[n - 1] = 0; written++; return true; }
static void tell(const char *what) { RECT r = {}, g = {}; if (wnd) GetWindowRect(wnd, &r); if (gameWnd) GetWindowRect(gameWnd, &g); const HWND f = GetForegroundWindow(); note("[LaneAssist] settings: %s; at %ld %ld, %ld x %ld, seen %d, in front: %s; the game %ld %ld, %ld x %ld", what, r.left, r.top, r.right - r.left, r.bottom - r.top, wnd ? (int)IsWindowVisible(wnd) : 0, f == wnd ? "ours" : f == gameWnd ? "the game" : "another", g.left, g.top, g.right - g.left, g.bottom - g.top); }
static bool busy() { const ULONGLONG t = GetTickCount64(); return wait_ >= 0 || t - takenAt < 500; }          // a new key is being taken: it does nothing yet
static void ask() { if (wnd && !open_ && !busy() && GetTickCount64() - closedAt > 400) PostMessageW(wnd, WM_APP + 2, 0, 0); }
static void start() {
  if (thread) return; quitting = 0; HANDLE e = CreateEventW(nullptr, TRUE, FALSE, nullptr); thread = CreateThread(nullptr, 0, run, e, 0, nullptr); if (thread) WaitForSingleObject(e, 1500); CloseHandle(e); if (!wnd) tell("the window could not be made"); else note("[LaneAssist] settings: the keys are %x, %x, %x", panels::keysWanted[0], panels::keysWanted[1], panels::keysWanted[2]); }
// With the frames of the game: does the thread still live? One that has ended or stands still (seen for three seconds) is left alone and a new one takes its place
static void watch() {
  static ULONGLONG since, last; static int again; const ULONGLONG t = GetTickCount64(); if (!thread || t - last < 250) return; const bool gap = t - last > 1500; last = t; const bool ended = WaitForSingleObject(thread, 0) == WAIT_OBJECT_0, lost = ended || !wnd || !IsWindow(wnd); if (!lost && (t - beat < 1500 || gap)) { since = 0; return; }
  if (!lost) { if (!since) since = t; if (t - since < 3000) return; } since = 0; if (again >= 6) return; again++;
  note("[LaneAssist] settings: the thread %s (step %d, last seen %llu ms ago, open %d), a new one starts", ended ? "has ended" : lost ? "has lost its window" : "stands still", (int)step, t - beat, (int)open_);
  hold::close(false); turn++; const HWND a = wnd, d = shade; if (toast) ShowWindowAsync(toast, SW_HIDE); toast = nullptr; wnd = shade = nullptr; open_ = 0; parked = behind = false; wait_ = -1; if (a) PostMessageW(a, WM_NULL, 0, 0); if (d) ShowWindowAsync(d, SW_HIDE); if (a) ShowWindowAsync(a, SW_HIDE); CloseHandle(thread); thread = nullptr; start();
}
static void stop() { if (!news::stop()) { HMODULE m; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)&show, &m); } quitting = 1; hold::close(false); if (thread) { if (wnd) PostMessageW(wnd, WM_NULL, 0, 0); WaitForSingleObject(thread, 3000); CloseHandle(thread); thread = nullptr; } hold::remove(self_); }
}
