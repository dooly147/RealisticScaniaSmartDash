// The driving score, after Scania's own Driver Support: how hills are used, how gently the truck is slowed down, how early the driver sees that he has to. Each situation gives up to five stars, the per cent are the
// mean of the last ones. What a driver of the game cannot help is left out: below 15 km/h, with the cruise control, when the emergency brake warns. A hill that can hardly be seen on the screen only counts when it went well.
namespace score {
enum { HILL, BRAKE, AHEAD, ROWS }; constexpr int KEEP = 20;
struct In { double t; float kmh, limit, cruise, throttle, brake, y; int retarder; bool blink, alarm; float mass = 0, turn = 0, gap = 0; bool motor = false, helps = false, exit = false; float brow = 99, browGain = 0, rest = -1; };          // the pedals and the retarder are those of the driver, not what the truck makes of them. Tonnes (0 unknown), degrees, metres (0 nobody ahead); helps: the game puts its own retarder or engine brake to the foot brake; exit: the indicator to the side where one leaves the road; brow: seconds until it goes down steeply enough, from the map, and what that gives in ten seconds; rest: how much faster the way down makes it when he lets it roll to the end, from the map, -1 unknown
static signed char stars[ROWS] = {-1, -1, -1}; static unsigned char had[ROWS][KEEP]; static int count[ROWS]; static double at_[ROWS]; static bool fresh;          // half stars, 2 to 10; -1 none yet
static int percent(int r) { const int n = count[r] < KEEP ? count[r] : KEEP; if (!n) return -1; int s = 0; for (int i = 0; i < n; i++) s += had[r][i]; return (int)(s * 10.f / n + .5f); }
static void give(int r, float s, double t) { int h = (int)(s * 2 + .5f); h = h < 2 ? 2 : h > 10 ? 10 : h; stars[r] = (signed char)h; had[r][count[r] % KEEP] = (unsigned char)h; count[r]++; at_[r] = t; fresh = true; }
struct Sample { double t, d; float kmh, y, throttle; float down; }; constexpr int N = 256; static Sample ring[N]; static long long n_; static const Sample &back(int k) { return ring[(n_ - 1 - k + N * 4) % N]; }
static double lastT, dist, offAt, cruiseAt, blinkAt, alarmAt; static float offKmh; static bool pressed;
static struct { bool on, spoilt; double from, last, coast; float v0, v1, most, raw, aid; bool cruised, helped, cut; } b;
static struct { bool on, reached, fading, spoilt, quiet, failed, rolled, given; double from, press, roll, foot, free; float y0, low, steep, need, turn0, turned, v0; } h;
static float aided, handFrom, handBase, before_, mass_; static bool hand_, handCruised, handGiven, unrated; static double handAt;          // how much the driver has taken off with the retarder or the engine brake before he takes the foot
static float gap_, near_, closing; static double gapT, cutAt, tellAt, exitAt; static bool slow_; static int cue, cueAhead;          // the signs: 1 blinks in green, foot off the accelerator; 2 stays green, the truck rolls as it should
static bool early, queue_; static const char *why;          // a way down that was not rated: for the log
static double hintAt; static double handSecs;          // how long the retarder was pulled since the truck rolls
static void reset() { hintAt = -1000; queue_ = false; handSecs = 0; memset(ring, 0, sizeof ring); n_ = 0; lastT = dist = 0; offAt = 0; cruiseAt = blinkAt = alarmAt = -1000; pressed = false; b = {}; handGiven = false; handAt = 0; h = {}; cue = cueAhead = 0; why = nullptr; offKmh = 0; aided = handFrom = handBase = before_ = 0; hand_ = false; slow_ = false; gap_ = closing = 0; gapT = 0; cutAt = tellAt = exitAt = -1000; }
static double since() { return cruiseAt > offAt ? cruiseAt : offAt; }          // since when the truck rolls: while the cruise control drives, the foot is off the pedal too, but that is no looking ahead
static float slope(float span) { if (n_ < 8) return 0; const Sample &a = back(0); const int m = n_ < N ? (int)n_ : N; for (int k = 1; k < m; k++) { const double d = a.d - back(k).d; if (d >= span) { const float g = (float)((a.y - back(k).y) / d * 100); return g > 15 || g < -15 ? 0 : g; } } return 0; }          // per cent over the last metres
static float tonnes(float m) { return m > 3 ? m : 25; }
// What the retarder has to take off for a whole star more: the same way ahead for every weight, so the less the heavier the truck is
static float handGoal(float m) { const float g = 240 / tonnes(m); return g < 5 ? 5 : g > 16 ? 16 : g; }
static float handAlone(float m) { const float g = handGoal(m) * .65f; return g < 5 ? 5 : g; }          // enough for stars without the foot brake: before a bend it is seldom more
// The slope, in per cent, on which the truck keeps its speed without the accelerator: the tyres and the air
static float holds(float kmh, float m) { const float v = kmh < 30 ? 30 / 3.6f : kmh / 3.6f; return .5f + (271 / v + .0226f * v * v) / tonnes(m); }          // tyres, engine and air, fitted to a recorded drive (22.7 t: 1.6 per cent at 90 km/h, 1.5 at 80, 1.6 at 45)
// How much slower he has to get for it to count: the faster he was, the more. Slowly it counts once, then not again before he has been on the open road: in a queue nobody shall collect stars. A slam always counts
static float enough(float v) { return v > 80 ? 10 : v > 60 ? 8 : v > 40 ? 7 : v > 25 ? 6 : 5; }
static void slowed(double t, float m) {
  const float drop = b.v0 - b.v1; const float most = b.most, goal = handGoal(m); if (handGiven) b.aid = 0; b.on = false; hand_ = handGiven = false; aided = 0; const float whole = drop + b.aid; const float from = b.v0 + b.aid; const bool slow = whole < enough(from) || (from <= 40 && (queue_ || from < 15)); if (!b.spoilt && whole >= 3 && from >= 15) queue_ = queue_ || !slow; if (b.spoilt || (slow && b.most < 11)) { if (whole >= 3) unrated = true; return; }          // retarder and foot together
  float s = 5 - (most - 7) / 2.75f; if (s < 1) s = 1; s += b.aid >= goal ? 1 : b.aid >= goal / 2 || (b.helped && s >= 3) ? .5f : 0; give(BRAKE, s > 5 ? 5 : s, t);
  if (b.cut || slow) return;          // nobody foresees somebody who cuts in. Straight out of the cruise control onto the pedal is as if he had been on the accelerator: nothing was let roll
  float need = b.raw * .27f; if (need < .8f) need = .8f;
  { float fast = (b.v0 + b.aid - 30) / 50; fast = fast < 0 ? 0 : fast > 1 ? 1 : fast; float more = need * (1 + .6f * fast); if (more > 5) more = 5; if (more > need) need = more; }          // the faster he was, the earlier: gently from 80 km/h three seconds, from 30 two; five are always enough
  const float part = (float)b.coast / need; float a = 1 + 4 * (part > 1 ? 1 : part); if (b.raw <= 5 && whole / b.raw > 4 && a < 3) a = 3;          // hardly pressed at all and long: whoever can slow down like that has seen it coming, though he could have let it roll
  give(AHEAD, a, t);
}
static void passed(double t) {          // the way down is over, or it was driven down with the foot on the pedal
  h.given = true; why = h.spoilt ? "cruise control or too slow" : !h.rolled && !h.failed ? "below the limit" : nullptr; if (!h.reached) { if (!h.spoilt && !h.quiet && h.turned < 35 && h.roll > 1.5 && !h.foot && !h.free && !pressed && back(0).kmh > h.v0 - .7f) { give(HILL, 5, t); return; } why = "only a dip"; }          // the sign was lit, he rolled and the truck kept its speed: that was one, however flat
  if (why) return; const bool brief = t - h.from - h.free < 6; const double all = h.roll + h.foot, part = all > 0 ? h.roll / all : 0;
  float s = !h.rolled ? 1 : 1 + 4 * (float)(part > .9 ? 1 : part / .9); if (h.failed && s > 3) s = 3; if ((h.quiet || h.turned > 35) && s < 4) { why = "a bend"; return; } if (brief && (h.roll < 2.5 || s < 4)) { why = "too short"; return; }          // a short one can only do good: who has followed the sign gets his stars          // a slip road or a bend: it can only do good
  give(HILL, s, t);
}
static void step(const In &i) {
  if (lastT > 0 && (i.t - lastT > 1.5 || i.t < lastT)) reset(); if (lastT > 0 && i.t - lastT < .09) return; const double dt = lastT > 0 ? i.t - lastT : 0; lastT = i.t; dist += i.kmh / 3.6 * dt; mass_ = i.mass;
  if (n_ && fabsf(i.y - back(0).y) > 6) { reset(); lastT = i.t; }          // put somewhere else
  ring[n_ % N] = {i.t, dist, i.kmh, i.y, i.throttle}; n_++;
  if (i.kmh > 40) queue_ = false;
  if (i.cruise > .5f) cruiseAt = i.t; if (i.blink) blinkAt = i.t; if (i.exit) exitAt = i.t; if (i.alarm) alarmAt = i.t; const bool cruised = i.t - cruiseAt < 5, alarmed = i.t - alarmAt < 3;
  const bool gas = i.throttle > .05f, foot = i.brake > .02f; if (gas) pressed = true; else { if (pressed) offAt = i.t; pressed = false; }
  if (gas || i.cruise > .5f) handSecs = 0; else if (i.retarder > 0 && !foot) handSecs += dt;
  { const bool hand = (i.retarder > 0 || i.motor) && !gas && !foot && i.cruise < .5f, over_ = gas || i.cruise > .5f;
    if (hand) { if (!hand_ && !aided) handCruised = cruised; if (!hand_) handFrom = i.kmh, handBase = aided; const float a = handBase + handFrom - i.kmh; if (a > aided) aided = a; handAt = i.t; } hand_ = hand;
    // slowed down with the retarder alone, no foot brake at all: that is as good as it gets, and he has seen it coming, also when it has ended the cruise control: before a bend that is just what one does. It can only be a gain; less than the goal is not rated
    if (!b.on && !foot && !handGiven && aided >= handAlone(i.mass) && (over_ || i.t - handAt > 4 || i.kmh <= 15)) { handGiven = true; if (!alarmed) { b = {}; b.v0 = i.kmh + aided; b.v1 = i.kmh; b.aid = aided; b.coast = i.t - since(); b.cruised = handCruised; b.cut = i.t - cutAt < 6; give(BRAKE, 5, i.t); if (!b.cut) give(AHEAD, 5, i.t); } }
    if (over_ && !b.on && !handGiven && aided >= 3) { unrated = true; b = {}; b.v0 = i.kmh + aided; b.v1 = i.kmh; b.aid = aided; }
    if (over_) aided = 0, hand_ = handGiven = false; }
  // the vehicle ahead: how fast it comes nearer, and whether it has just cut in
  if (i.gap > 0) { const bool fresh_ = i.t - gapT > .7; if (i.gap < 40 && (fresh_ || gap_ - i.gap > 12)) cutAt = i.t; if (fresh_ || fabsf(gap_ - i.gap) > 12) closing = 0; else if (const double g_ = i.t - gapT; g_ > 0) { const float v = (float)((gap_ - i.gap) / g_), k = (float)(g_ / .6); closing += (v - closing) * (k > 1 ? 1 : k); } gap_ = i.gap; gapT = i.t; } else if (i.t - gapT > .7) closing = 0;
  // no sign for the vehicle ahead: that one he sees himself. Only the slope is hard to see
  // slowing down with the foot brake; pressed again within 2.5 seconds it is still the same one
  if (!b.on && foot && i.kmh > 5) { b = {}; b.on = true; b.from = b.last = i.t; b.v0 = b.v1 = i.kmh; b.aid = aided; b.cruised = cruised && handSecs < .3 && i.t - cruiseAt < .6; b.cut = i.t - cutAt < 6; b.coast = pressed || i.cruise > .5f ? 0 : i.t - since() - .6 * handSecs; if (b.coast < 0) b.coast = 0; }          // the retarder brakes too: of its time only two fifths count
  // a dab at the pedal only to end the cruise control: from there on the truck rolls, the braking comes later
  if (b.on && b.cruised && !foot && i.t - b.from < 1.2 && b.v0 - i.kmh < 5) b.on = false;
  if (b.on) { if (alarmed) b.spoilt = true; if (foot) b.last = i.t, b.v1 = i.kmh, b.helped |= i.helps;
    // slowly over half a second: from 15 km/h he stands before a whole one is over. No half star for the automatic retarder when he slams it
    // down to the standstill. The slower he goes the more he may: everybody presses a little to stop (whole from 30 km/h, 0.85 at the end), but nobody slams it to meet the line. From 60 to 80 km/h it grows a tenth stricter
    for (int k = 1; k < 30 && k < n_; k++) { const Sample &a = back(k); if (a.t < b.from - .4) break; if (i.t - a.t >= (a.kmh < 10 ? .28 : a.kmh < 18 ? .45 : .95)) { const float m = (float)((a.kmh - i.kmh) / (i.t - a.t)) * (i.kmh > 30 ? 1 : .85f + i.kmh * .005f); float fast = (a.kmh - 60) / 20; fast = 1 + .1f * (fast < 0 ? 0 : fast > 1 ? 1 : fast); if (m * fast > b.most) b.most = m * fast, b.raw = m; break; } }
    if (i.kmh < 1.5f || i.throttle > .25f || i.t - b.last > 2.5) slowed(i.t, i.mass); }
  // the way down: from where the truck keeps its speed by itself, how much of it is rolled. Three seconds to take the foot off, then it is over
  // well below the limit he may press to get there: that time is not looked at, neither for nor against him
  const float down = -slope(30), need = holds(i.kmh, i.mass); const bool drove = cruised && !(i.cruise < .5f && i.t - hintAt < 6);          // drove: the cruise control has driven, and not only until the sign told him to let it go
  // the top of the hill: how the road tilts under the truck now and how quickly it goes on tilting, a second ahead. So the sign comes as he goes over it (tried on a recorded drive: one to two seconds earlier than the 30 metres, no more false ones)
  float now = -slope(12), soon = now; ring[(n_ - 1) % N].down = now; for (int k = 5; k < 20 && k < n_ - 1; k++) if (const Sample &a = back(k); i.t - a.t >= .75) { const float g = (now - a.down) / (float)(i.t - a.t); if (g < 0 || now > 0) soon = now + (g > 1.5f ? 1.5f : g < -1.5f ? -1.5f : g); break; }
  { float gain = ((soon > now ? soon : now) - need) * 3.5f; for (int k = 5; k < 25 && k < n_; k++) if (const Sample &a = back(k); i.t - a.t >= .95) { const float g = (float)((i.kmh - a.kmh) / (i.t - a.t)) * 5; if (g > gain) gain = g; break; }          // not the speed he has but the one that he is about to have: what the slope alone gives in ten seconds, or what he gains now in five
    if (gain < 0) gain = 0; if (gain > 15) gain = 15; if (i.rest >= 0 && gain > i.rest) gain = i.rest; slow_ = i.limit > 20 && i.kmh + gain < i.limit - (slow_ ? 3 : 5); }
  if (!h.on && !drove && (soon > need + .2f || down > need + .2f) && i.kmh > 40) { h = {}; h.on = true; h.from = i.t; h.y0 = h.low = i.y; h.v0 = i.kmh; h.need = need; h.turn0 = i.turn; h.rolled = !gas; }
  // the three seconds count from where it is steep; if it has not become a hill after two seconds it was only a dip
  if (h.on) { if (drove || i.kmh < 25) h.spoilt = true; if (i.t - exitAt < 8) h.quiet = true; if (i.y < h.low) h.low = i.y; if (down > h.steep) h.steep = down; float a = fabsf(i.turn - h.turn0); if (a > 180) a = 360 - a; if (a > h.turned) h.turned = a;
    if (h.reached) h.fading = h.fading ? now < h.need + .1f || soon < h.need : soon < h.need - .2f && now < h.need + .3f;          // it levels out, perhaps to climb again: the sign goes out at once and he may press
    if (!h.given) { if (!gas) { h.press = 0; if (!h.failed) h.rolled = true; h.roll += dt; } else if ((slow_ || h.fading) && !h.failed) { h.press = 0; h.free += dt; } else { if (!h.press) h.press = i.t; if (h.rolled) h.foot += dt; if (i.t - h.press >= 3) h.failed = true; } }
    if (!h.reached && down >= h.need + .05f) { h.reached = true; if (h.press) h.press = i.t; } const bool ends = h.reached ? down < h.need - .1f : i.t - h.from > 2; if (!h.given && (ends || (h.failed && i.t - h.from - h.free >= 6) || i.t - h.from > 60)) passed(i.t); if (ends) h.on = false; }          // a long way down is one hill
  cue = !h.on || h.given || h.spoilt || h.failed || h.quiet || h.turned > 35 || h.fading || (gas && slow_) ? 0 : gas ? 1 : 2;
  // before the top already, where the map knows it. Only the sign: nothing is rated before the truck feels it, so a wrong one costs nobody anything
  early = !h.on && !drove && !foot && i.brow < 3 && i.brow > -1.5f && i.kmh > 40 && i.t - exitAt > 8 && !(gas && i.limit > 20 && i.kmh + i.browGain < i.limit - 5); if (early) cue = gas ? 1 : 2;
  // with the cruise control it blinks as well: let it go and roll. Who does gets his stars, who does not loses nothing
  if (i.cruise > .5f && !foot && !gas && i.brow < 3 && i.brow > -2 && i.kmh > 40 && i.t - exitAt > 8) cue = 1, hintAt = i.t;
}
}
