#include "emu/desk.h"
// What a label says is what the key does. Every screen, state and button set: read the label, press the key, look at what changed.
// Then the hard moments: shaking contacts, keys during an animation, while it falls asleep and while it wakes.

struct State { const char* name; Screen s; void (*prep)(); };
static void nets(int n) { u.netCount = n; u.busy = false; for (int i = 0; i < n; i++) { sprintf(u.nets[i].ssid, "Net %d", i); u.nets[i].auth = 0; } u.sel = 0; dirty = true; }
static void devs(int n) { u.devCount = n; u.busy = false; bleStop(); dirty = true; }
static void saved(int n) { knownCount = n; for (int i = 0; i < n; i++) { sprintf(known[i].ssid, "Saved %d", i); strcpy(known[i].pass, "password1"); } setVals(); dirty = true; }
static void tag() { rt.trk[0] = {}; rt.trk[0].tag = 1; rt.trkN = 1; rt.trkAlert = 0; trkUi(); dirty = true; }
static void web(uint8_t st) { webSt = WEB_OFF; webFrom = S_SETTINGS; u.webFor = SET_HOLD; u.webState = st; webSt = st == WEB_NONE || st == WEB_CONN ? WEB_OFF : WEB_JOIN; dirty = true; }   // the states of the page itself are tested with a real server in the other tests
static void cnt(uint32_t n, uint8_t sel, uint32_t was = 0) { rt.cnt.n = n; rt.cnt.sel = sel; rt.cnt.was = was; rt.cnt.reps = 10; rt.cnt.sets = 3; cntUi(); }
static void tmr(uint32_t left, bool run) { rt.timer.total = 300; rt.timer.left = left; rt.timer.run = run; rt.timer.end = nowS() + left; runNow(); }
static void pomo(uint32_t left, bool run, bool brk = false) { auto& q = rt.pomo; q.run = run; q.brk = brk; q.total = pomoDur(brk); q.left = left; q.end = nowS() + left; pomoUi(); }
static void sw(uint32_t ms, bool run) { rt.swMs = ms; rt.swRun = run; rt.swBase = nowMs(); rt.lapCount = 0; rt.lapFrom = 0; }
static void noCast();
static void casts(int n) { noCast(); for (int i = 0; i < n; i++) { ChromeDev d; d.id = "id" + std::to_string(i); d.name = "TV " + std::to_string(i); d.ip[3] = 50 + i; W.casts.push_back(d); } saved(1); strcpy(known[0].ssid, "Home"); W.aps.assign(1, Ap{"Home", "password1"}); go(S_CAST); until([] { return u.castState == CS_LIST; }, 30000); W.casts.clear(); }
static void noCast() { castEnd = true; until([] { return !castOn; }, 20000); }   // the far end is made up here; the real one is in test_cast.cpp
static void tv() { u.gtvState = 1; W.nvs["nimble"]["bond"] = {1}; tvLink(true); until([] { return u.gtvState == 2; }, 3000); }
static void memo(bool has) { u.memoHas = has; }
static void rec(bool stop) { if (u.memoState == 1 || (stop && u.memoHas)) return; lastTouch = millis(); press(KEY1); until([] { return u.memoState == 1; }, 3000); run(1500); if (stop) { press(KEY1); until([] { return !u.memoState; }, 5000); } }
static void sky(bool wifi, int known_) { rt.sleepAt = 0; wx.at = 0; saved(known_); strcpy(known[0].ssid, "Home"); if (wifi) W.aps.assign(1, Ap{"Home", "password1"}); go(S_WEATHER); until([] { return !todo && !wxRun; }, 30000); wxUi(); }
static const State STATES[] = {
  {"clock", S_FACE, [] { cfg.hold = 0; }}, {"clock with a shortcut", S_FACE, [] { cfg.hold = MENU_TIMER + 1; }},
  {"menu", S_MENU, [] { u.menu = 11; }}, {"menu at the last app", S_MENU, [] { u.menu = MENU_COUNT - 1; }},
  {"Wi-Fi with 3 networks", S_WIFI, [] { nets(3); }}, {"Wi-Fi with nothing", S_WIFI, [] { nets(0); }}, {"Wi-Fi while it scans", S_WIFI, [] { u.busy = true; }},
  {"a network of 3", S_WDETAIL, [] { nets(3); }}, {"a network of 1", S_WDETAIL, [] { nets(1); }},
  {"guard", S_GUARD, nullptr}, {"channels", S_CHAN, [] { u.busy = false; }},
  {"Bluetooth with 3", S_BLE, [] { devs(3); }}, {"Bluetooth with nothing", S_BLE, [] { devs(0); }},
  {"trackers", S_TRACK, [] { rt.trkAlert = -1; trkUi(); u.busy = false; }}, {"a tracker that follows", S_TRACK, tag},
  {"infrared", S_REMOTE, [] { u.fn = 0; }}, {"infrared at learn", S_REMOTE, [] { u.fn = 5; }}, {"learn", S_LEARN, nullptr}, {"sound", S_SOUND, nullptr}, {"steps", S_STEPS, nullptr}, {"battery", S_BATT, nullptr}, {"battery voltage", S_BATT, [] { u.batPage = 1; }},
  {"memo, none yet", S_MEMO, [] { memo(false); }}, {"stopwatch at zero", S_STOPW, [] { sw(0, false); }}, {"stopwatch running", S_STOPW, [] { sw(5000, true); }}, {"stopwatch stopped", S_STOPW, [] { sw(5000, false); }},
  {"timer full", S_TIMER, [] { tmr(300, false); }}, {"timer running", S_TIMER, [] { tmr(200, true); }}, {"timer stopped halfway", S_TIMER, [] { tmr(200, false); }},
  {"pomodoro fresh", S_POMO, [] { pomo(0, false); }}, {"pomodoro running", S_POMO, [] { pomo(900, true); }}, {"pomodoro stopped halfway", S_POMO, [] { pomo(900, false); }}, {"pomodoro break", S_POMO, [] { pomo(200, true, true); }},
  {"counter at zero", S_COUNT, [] { cnt(0, 0); }}, {"counter at 1", S_COUNT, [] { cnt(1, 0); }}, {"counter at 5", S_COUNT, [] { cnt(5, 0); }}, {"counter in a set", S_COUNT, [] { cnt(12, 1); }}, {"counter just cleared", S_COUNT, [] { cnt(0, 0, 7); }},
  {"dice", S_DICE, nullptr}, {"weather without a place", S_WEATHER, [] { cfg.locSet = LOC_NONE; wxUi(); }},
  {"weather", S_WEATHER, [] { if (u.wxState != WXS_OK) sky(true, 1); }}, {"weather at the last page", S_WEATHER, [] { if (u.wxState != WXS_OK) sky(true, 1); u.wxPage = wxStep(u.wx, WXP_MAIN, -1); }}, {"weather that failed", S_WEATHER, [] { if (u.wxState != WXS_FAIL) sky(false, 1); }}, {"weather without Wi-Fi", S_WEATHER, [] { sky(false, 0); }},
  {"memo with a recording", S_MEMO, [] { rec(true); }}, {"memo while recording", S_MEMO, [] { rec(false); }}, {"pairing", S_PAIR, [] { until([] { return u.pairState == PS_QR; }, 10000); }},
  {"saved networks at add", S_NETS, [] { saved(2); u.savedSel = 0; }}, {"saved networks at the first", S_NETS, [] { saved(2); u.savedSel = 1; }}, {"no saved networks", S_NETS, [] { saved(0); u.savedSel = 0; }}, {"forget?", S_FORGET, [] { saved(2); u.savedSel = 1; }},
  {"settings at theme", S_SETTINGS, [] { u.setSel = SET_THEME; }}, {"settings at alarm time", S_SETTINGS, [] { u.setSel = SET_ATIME; }}, {"settings at networks", S_SETTINGS, [] { u.setSel = SET_NETS; }},
  {"to the phone, connecting", S_WEB, [] { web(WEB_CONN); }}, {"to the phone, no Wi-Fi", S_WEB, [] { web(WEB_NONE); }}, {"to the phone, code", S_WEB, [] { web(WEB_CODE); }}, {"to the phone, help", S_WEB, [] { web(WEB_HELP); }}, {"to the phone, page open", S_WEB, [] { web(WEB_HERE); }}, {"to the phone, saved", S_WEB, [] { web(WEB_SAVED); }},
  {"Chromecast search", S_CAST, [] { noCast(); u.castState = CS_SEARCH; }}, {"Chromecast none found", S_CAST, [] { noCast(); u.castState = CS_NONE; }}, {"Chromecast list of 3", S_CAST, [] { casts(3); }}, {"Chromecast on", S_CAST, [] { noCast(); u.castState = CS_ON; u.castCan = 0xFF; }}, {"Chromecast can't do this", S_CAST, [] { noCast(); u.castState = CS_ON; u.castCan = 0; }},
  {"Google TV connecting", S_GTV, [] { u.gtvState = 1; u.gtvSlow = false; }}, {"Google TV slow", S_GTV, [] { u.gtvState = 1; u.gtvSlow = true; }}, {"Google TV on", S_GTV, tv},
};
static const State ONE[] = {{"clock with one face left", S_FACE, [] { cfg.faceHide = FACE_ALL & ~1; cfg.face = u.face = 0; }}, {"Wi-Fi with 1 network", S_WIFI, [] { nets(1); }}, {"Bluetooth with 1", S_BLE, [] { devs(1); }}};
// Everything a key can change.
struct Snap { Screen scr; int cur, n; uint8_t face, font, theme, webState; uint32_t cntN, swMs, tTotal, tLeft; bool swRun, tRun, pRun, pBrk, fresh; uint8_t laps, pSel, cSel, dice, knownN, memo, castState; int scans, ir, cast, gtv, joins; int8_t alert; bool follow, roll, ask; uint32_t guard; uint8_t set[SET_COUNT]; };
static int cursorOf(int& n) { switch (scr) {
    case S_FACE: n = FACE_COUNT - __builtin_popcount(cfg.faceHide); return cfg.face; case S_MENU: n = MENU_COUNT; return u.menu; case S_WIFI: case S_WDETAIL: n = u.netCount; return u.sel; case S_BLE: n = u.devCount; return u.sel; case S_REMOTE: n = 6; return u.fn; case S_LEARN: n = 5; return u.learnFn; case S_BATT: n = 2; return u.batPage;
    case S_TIMER: n = 11; { static const uint16_t p[] = {60, 120, 180, 240, 300, 600, 900, 1800, 2700, 3600, 5400}; for (int i = 0; i < 11; i++) if (p[i] == rt.timer.total) return i; } return -1; case S_POMO: n = POMO_SETS; return cfg.pomoSel; case S_COUNT: n = CNT_SETS + 1; return rt.cnt.sel; case S_DICE: n = DICE_MODES; return rt.dice;
    case S_NETS: n = u.savedCount + 1; return u.savedSel; case S_SETTINGS: n = SET_COUNT; return u.setSel; case S_CAST: n = u.castState == CS_LIST ? u.castCount : CAST_FN; return u.castState == CS_LIST ? u.castSel : u.castFn; case S_GTV: n = 12; return u.gfn; case S_WEATHER: n = WXP_COUNT; return u.wxPage; default: n = 0; return 0; } }
static Snap snap() { Snap s; memset(&s, 0, sizeof s); s.scr = scr; s.cur = cursorOf(s.n); s.face = cfg.face; s.font = cfg.font; s.theme = cfg.theme; s.webState = scr == S_WEB ? u.webState : 0; s.cntN = rt.cnt.n; s.swMs = rt.swMs; s.tTotal = rt.timer.total; s.tLeft = rt.timer.run ? 0 : rt.timer.left ? rt.timer.left : rt.timer.total; s.swRun = rt.swRun; s.tRun = rt.timer.run; s.pRun = rt.pomo.run; s.pBrk = rt.pomo.brk; s.fresh = !rt.pomo.run && !rt.pomo.left; s.laps = rt.lapCount; s.pSel = cfg.pomoSel; s.cSel = rt.cnt.sel; s.dice = rt.dice; s.knownN = knownCount; s.memo = u.memoState; s.castState = scr == S_CAST ? u.castState : 0;
  s.scans = count("wifi scan") + count("bluetooth scan") + count("wifi listening"); s.ir = W.ir.size(); s.alert = rt.trkAlert; s.follow = follow; s.roll = diceRun || u.diceLit; s.ask = u.wxMark; memcpy(s.set, u.setAt, sizeof s.set); return s; }
static std::string diff(const Snap& a, const Snap& b) { std::string s; auto d = [&](const char* n, long x, long y) { if (x != y) s += std::string(s.empty() ? "" : ", ") + n + " " + std::to_string(x) + ">" + std::to_string(y); };
  d("screen", a.scr, b.scr); if (a.scr == b.scr) d("choice", a.cur, b.cur); d("font", a.font, b.font); d("theme", a.theme, b.theme); d("web", a.webState, b.webState); d("count", a.cntN, b.cntN); d("stopwatch", a.swRun, b.swRun); if (!a.swRun && !b.swRun) d("stopwatch ms", a.swMs, b.swMs); d("laps", a.laps, b.laps); d("timer", a.tRun, b.tRun); d("timer total", a.tTotal, b.tTotal); if (!a.tRun && !b.tRun) d("timer left", a.tLeft, b.tLeft); d("pomodoro", a.pRun, b.pRun); d("fresh", a.fresh, b.fresh); d("preset", a.pSel, b.pSel); d("set", a.cSel, b.cSel); d("dice", a.dice, b.dice); d("networks", a.knownN, b.knownN); d("memo", a.memo, b.memo); d("cast", a.castState, b.castState);
  d("scans", a.scans, b.scans); d("ir", a.ir, b.ir); d("alert", a.alert, b.alert); d("follow", a.follow, b.follow); d("roll", a.roll, b.roll); for (int i = 0; i < SET_COUNT; i++) if (a.set[i] != b.set[i]) s += std::string(s.empty() ? "" : ", ") + setName(i); return s; }
static Screen above(Screen s) { return s == S_WDETAIL ? S_WIFI : s == S_LEARN ? S_REMOTE : s == S_FORGET ? S_NETS : s == S_NETS || s == S_PAIR || s == S_WEB ? S_SETTINGS : s == S_MENU ? S_FACE : S_MENU; }
// Where the choice should go: one on or one back, past what is hidden, round at the end.
static int beside(const Snap& a, int dir) { switch (a.scr) { case S_FACE: return faceStep(cfg.faceHide, a.cur, dir); case S_MENU: return menuStep(cfg.hide, a.cur, dir); case S_SETTINGS: return setStep(a.cur, dir, cfg.autoRot); case S_WEATHER: return wxStep(u.wx, a.cur, dir); default: return (a.cur + dir + a.n) % a.n; } }
// Did the key do what its label says?
static bool did(const char* w, const Snap& a, const Snap& b) { auto is = [&](int i) { return !strcmp(w, wd(i)); }; const bool same = a.scr == b.scr;
  if (is(W_NEXT) || is(W_PREV)) return same ? a.n > 1 && b.cur == beside(a, is(W_NEXT) ? 1 : -1) : a.scr == S_WEB && b.scr == S_SETTINGS && u.setSel == setStep(SET_THEME, 1, cfg.autoRot);   // on S_WEB it goes on in the settings
  if (is(W_BACK)) return a.scr == S_WEB && a.webState == WEB_HELP ? b.webState == WEB_CODE : b.scr == above(a.scr); if (is(W_CLOCK)) return b.scr == S_FACE; if (!strcmp(w, "Menu")) return b.scr == S_MENU; if (is(W_OPEN)) return !same && b.scr != S_FACE && b.scr != S_MENU; if (is(W_CHANGE)) return same && memcmp(a.set, b.set, sizeof a.set); if (is(W_APP)) return b.scr == APPS[cfg.hold - 1];
  if (is(W_RESET)) return same && (a.scr == S_STOPW ? !b.swMs && !b.swRun && !b.laps : a.scr == S_COUNT ? !b.cntN : a.scr == S_TIMER ? b.tLeft == b.tTotal && b.tTotal == a.tTotal : a.scr == S_POMO && b.fresh && !b.pBrk && b.pSel == a.pSel);
  if (is(W_SEND)) return same && a.cur == b.cur && (a.scr != S_REMOTE || b.ir > a.ir); if (is(W_LEARN)) return b.scr == S_LEARN; if (is(W_CHOOSE)) return same && b.castState != a.castState; if (is(W_SCAN)) return same && b.scans > a.scans; if (is(W_AGAIN)) return same && b.castState < CS_ON; if (is(W_REDO)) return same && b.scans > a.scans;
  if (is(W_FIND)) return same && b.follow; if (is(W_IGNORE)) return same && b.alert < 0 && !b.follow; if (is(W_PAIR)) return a.scr == S_GTV ? same : b.scr == S_PAIR; if (is(W_RECORD)) return b.memo == 1; if (is(W_PLAY)) return b.memo == 2; if (is(W_UPDATE)) return same && b.ask; if (is(W_LAP)) return b.laps == a.laps + 1 && b.swRun; if (is(W_ROLL)) return b.roll; if (is(W_SETUP)) return b.scr == S_WEB || b.scr == S_PAIR;
  if (is(W_FORGET)) return a.scr == S_NETS ? b.scr == S_FORGET : b.scr == S_NETS && b.knownN == a.knownN - 1; if (is(W_KEEP)) return b.scr == S_NETS && b.knownN == a.knownN; if (is(W_DETAILS)) return b.scr == S_WDETAIL; if (is(W_THEME)) return b.theme != a.theme; if (is(W_DIGITS)) return b.font != a.font; if (is(W_UNDO)) return b.cntN > a.cntN; if (is(W_HELP)) return b.webState == WEB_HELP; if (is(W_DONE)) return b.scr == S_SETTINGS; if (is(W_ADD)) return b.scr == S_WEB || b.scr == S_PAIR;
  if (!strcmp(w, "+1")) return b.cntN == a.cntN + 1; if (!strcmp(w, "−1")) return b.cntN == a.cntN - 1;
  if (!strcmp(w, wStart)) return a.scr == S_STOPW ? b.swRun : a.scr == S_TIMER ? b.tRun : b.pRun; if (!strcmp(w, wStop)) return a.scr == S_STOPW ? a.swRun && !b.swRun : a.scr == S_TIMER ? a.tRun && !b.tRun : a.scr == S_POMO ? a.pRun && !b.pRun : a.scr == S_MEMO ? a.memo && !b.memo : b.scr == S_SETTINGS; return false; }
static void back0() { if (follow) { follow = false; } webSt = WEB_OFF; cfg.faceHide = 0; cfg.face = u.face = 0; cfg.hold = 0; cfg.locSet = LOC_OWN; rt.trkAlert = -1; rt.timer.run = rt.pomo.run = rt.swRun = false; rt.cnt = {}; u.memoState = 0; castOn = false; saved(1); cfg.theme = 1; u.menu = 0; u.setSel = 0; cfgApply(); guideReset(); go(S_FACE); run(700); }
template <size_t N> static void allLabels(const State (&list)[N], uint8_t keys) {
  start({.keys = keys}); W.aps.clear(); cfg.sound = 0; for (const State& s : list) for (int k = 1; k <= 2; k++) for (int lng = 0; lng < 2; lng++) {
    W.aps.clear(); back0(); open(s.s); if (s.s == S_SETTINGS) u.setSel = SET_THEME; if (s.prep) s.prep(); cfgApply(); setVals(); run(60); if (s.prep && s.s != S_WEB) s.prep(); if (scr != s.s) { failed(__FILE__, __LINE__, std::string(s.name) + ": could not get there", false); continue; }
    const View v = view(); const char *w, *no = nullptr; int ms = 80; if (keys == KEYS_GUIDE) { const Act a = lng ? v.hold[k - 1] : v.tap[k - 1]; w = a.word; no = a.no; if (lng) ms = (a.ms ? a.ms : 1200) + 150; if (lng && !w && scr == S_FACE) w = v.tap[k - 1].word; }   // nothing to hold for on the clock: then a long press is still a press
    else { w = keys == KEYS_LAUNCHER ? stepWord(k, lng) : actWord(k, lng); if (k == 2 && lng && cfg.hold && scr == S_FACE) w = wd(W_APP); if (lng) ms = holdMs(k) + 150; }
    const Snap a = snap(); down(k); run(ms); up(k); run(600); const Snap b = snap(); const std::string what = diff(a, b), at = std::string(s.name) + ", " + (lng ? "hold KEY" : "KEY") + char('0' + k);
    if (no && !what.empty()) failed(__FILE__, __LINE__, at + ": says \"" + no + "\", but changes " + what, false); if (!no && w && !did(w, a, b)) failed(__FILE__, __LINE__, at + ": says \"" + w + "\", but " + (what.empty() ? "nothing happens" : "changes " + what), false); if (!w && !what.empty()) failed(__FILE__, __LINE__, at + ": no label, but changes " + what, false); } }
TEST("default: every label says what the key does") { allLabels(STATES, KEYS_GUIDE); }
TEST("launcher: every label says what the key does") { allLabels(STATES, KEYS_LAUNCHER); }
TEST("classic: every label says what the key does") { allLabels(STATES, KEYS_CLASSIC); }
TEST("default: no Next with one face, network or device") { allLabels(ONE, KEYS_GUIDE); }
TEST("launcher: no Next or Previous with one face or device") { allLabels(ONE, KEYS_LAUNCHER); }
TEST("classic: no Next with one face, network or device") { allLabels(ONE, KEYS_CLASSIC); }

// ---- Hard moments ------------------------------------------------------------------------------------------------------------------
static void shaky(int k, double ms, double gap) { for (int i = 0; i < 2; i++) { down(k); run(gap); up(k); run(gap); } down(k); run(ms); up(k); run(gap); down(k); run(gap); up(k); run(250); }   // contacts that shake when they close and open
template <uint8_t K, int KEY> static void shakes() { start({.keys = K}); open(S_MENU); u.menu = 2; for (int gap : {1, 2, 5, 9, 13}) { const int was = u.menu; shaky(KEY, 90, gap); if (u.menu != was + 1) failed(__FILE__, __LINE__, std::to_string(gap) + " ms: " + std::to_string(u.menu - was) + " steps", false); } }
TEST("default: a shaking contact is one press") { shakes<KEYS_GUIDE, KEY2>(); }
TEST("launcher: a shaking contact is one press") { shakes<KEYS_LAUNCHER, KEY1>(); }
TEST("classic: a shaking contact is one press") { shakes<KEYS_CLASSIC, KEY2>(); }
template <uint8_t K> static void quick() { start({.keys = K}); const int next = K == KEYS_LAUNCHER ? KEY1 : KEY2; open(S_MENU); u.menu = 0; run(500); for (int i = 0; i < 6; i++) { down(next); run(45); up(next); run(60); } run(300); CHECK_EQ((int)u.menu, 6); }
TEST("default: fast presses all count, also while the menu rolls") { quick<KEYS_GUIDE>(); }
TEST("launcher: fast presses all count, also while the menu rolls") { quick<KEYS_LAUNCHER>(); }
TEST("classic: fast presses all count, also while the menu rolls") { quick<KEYS_CLASSIC>(); }
TEST("two presses right after each other open the menu and then the app") { for (uint8_t keys : {KEYS_GUIDE, KEYS_CLASSIC}) { if (!W.nvs.count("diag")) start(); cfg.keys = keys; cfgApply(); guideSwitch(); keysPower(); go(S_FACE); u.menu = 11; run(600); down(KEY1); run(50); up(KEY1); run(70); down(KEY1); run(50); up(KEY1); run(700); CHECK_EQ(scr, S_STEPS); } }
TEST("a short tap of 20 ms counts") { start(); open(S_MENU); u.menu = 0; for (int i = 1; i <= 8; i++) { down(KEY2); run(20); up(KEY2); run(200 + i * 7); CHECK_EQ((int)u.menu, i); } }
TEST("default: letting go before the ring is full does nothing") { start(); open(S_STEPS); press(KEY1, 700); CHECK_EQ(scr, S_STEPS); press(KEY1, 900); CHECK_EQ(scr, S_MENU); }
TEST("default: clearing takes 1.2 s, and not less") { start(); open(S_COUNT); press(KEY1); press(KEY1); CHECK_EQ((int)rt.cnt.n, 2); hold(KEY2, 1100); CHECK_EQ((int)rt.cnt.n, 2); hold(KEY2, 1300); CHECK_EQ((int)rt.cnt.n, 0); }
TEST("holding keeps the count safe for a second in classic and launcher") { start({.keys = KEYS_CLASSIC}); open(S_COUNT); press(KEY1); press(KEY1); press(KEY1, 900); CHECK_EQ((int)rt.cnt.n, 3); press(KEY1, 1100); CHECK_EQ((int)rt.cnt.n, 0); }

// Both keys: the picture of all buttons, and nothing else.
template <uint8_t K> static void help() { start({.keys = K}); for (Screen s : {S_FACE, S_MENU, S_STOPW, S_COUNT, S_SETTINGS, S_DICE, S_REMOTE, S_NETS, S_STEPS}) { open(s); const Snap a = snap(); both(300); run(300); CHECK(guideInfo()); press(KEY1); press(KEY2); CHECK(guideInfo()); both(300); run(300); CHECK(!guideInfo()); const std::string d = diff(a, snap()); if (!d.empty()) failed(__FILE__, __LINE__, "screen " + std::to_string(s) + " changed: " + d, false); } CHECK_EQ((int)W.ir.size(), 0); }
TEST("default: both keys open the help and close it, and do nothing else") { help<KEYS_GUIDE>(); }
TEST("launcher: both keys open the help and close it, and do nothing else") { help<KEYS_LAUNCHER>(); }
TEST("classic: both keys open the help and close it, and do nothing else") { help<KEYS_CLASSIC>(); }
TEST("the help closes with the key that means back, on every screen") { start(); for (Screen s : {S_FACE, S_MENU, S_STEPS}) { open(s); both(); CHECK(guideInfo()); hold(KEY1, 1000); run(300); CHECK(!guideInfo()); CHECK_EQ(scr, s); } }
TEST("rolling from one key to the other is two presses, not the help") { start({.keys = KEYS_LAUNCHER}); open(S_MENU); u.menu = 5; down(KEY1); run(70); down(KEY2); run(30); up(KEY1); run(60); up(KEY2); run(200); CHECK(!guideInfo()); CHECK_EQ((int)u.menu, 5); }

// The press that wakes it.
template <uint8_t K> static void wakes() { start({.keys = K}); for (int k : {KEY1, KEY2}) for (int ms : {60, 400, 900, 2500}) { REQUIRE(sleepNow()); run(5000); const Snap a = snap(); down(k); run(ms); up(k); run(600); CHECK(!asleep()); CHECK_EQ(backlight(), 95); CHECK_EQ(scr, S_FACE); if (cfg.face != a.face || cfg.theme != a.theme || cfg.font != a.font) failed(__FILE__, __LINE__, "key " + std::to_string(k) + ", " + std::to_string(ms) + " ms: the waking press did something else too", false); K == KEYS_LAUNCHER ? hold(KEY1, 650) : press(KEY1); run(300); CHECK_EQ(scr, S_MENU); go(S_FACE); } }
TEST("default: the press that wakes it does nothing else, however long") { wakes<KEYS_GUIDE>(); }
TEST("launcher: the press that wakes it does nothing else, however long") { wakes<KEYS_LAUNCHER>(); }
TEST("classic: the press that wakes it does nothing else, however long") { wakes<KEYS_CLASSIC>(); }

// Presses around the moment it goes to sleep. known_(): all labels learned, so it sleeps at the same moment every time.
static void known_() { memset(guideKept.n, GUIDE_DONE, sizeof guideKept.n); guideKept.back = 2; guideSave(true); guideReset(); }
// After a cold start it stays on for 45 s, so sleep once first.
static double toSleep(Screen s) { open(s); lastTouch = millis(); const int64_t t = trueMs(); sleepNow(); return trueMs() - t; }   // how long it takes from the last touch
template <uint8_t K, int KEY> static void around(Screen s, int ms, int from, int to, int step) { start({.keys = K, .tweak = known_}); sleepNow(); press(KEY2); run(400); const double d = toSleep(s); CHECK_NEAR(d, s == S_FACE ? 5000 : 20000, 700); int lost = 0; std::string when;
  for (int off = from; off <= to; off += step) { if (asleep()) { press(KEY2); run(400); } open(s); lastTouch = millis(); run(d + off); down(KEY); run(ms); up(KEY); run(1200); if (asleep() || backlight() < 95) { lost++; when += " " + std::to_string(off); } run(100); } if (lost) failed(__FILE__, __LINE__, std::to_string(lost) + " presses lost, ms from falling asleep:" + when, false); }
TEST("default: KEY1 while the screen dims keeps it on") { around<KEYS_GUIDE, KEY1>(S_FACE, 80, -1600, -360, 40); }
TEST("default: KEY1 while the light fades out keeps it on, and later wakes it") { around<KEYS_GUIDE, KEY1>(S_FACE, 80, -200, 300, 10); }
TEST("default: KEY2 while the light fades out keeps it on, and later wakes it") { around<KEYS_GUIDE, KEY2>(S_STEPS, 80, -200, 300, 10); }
TEST("launcher: KEY1 while the light fades out keeps it on, and later wakes it") { around<KEYS_LAUNCHER, KEY1>(S_FACE, 80, -200, 300, 10); }
TEST("classic: KEY2 while the light fades out keeps it on, and later wakes it") { around<KEYS_CLASSIC, KEY2>(S_FACE, 80, -200, 300, 10); }
TEST("default: KEY1 just as the light starts to fade keeps it on") { around<KEYS_GUIDE, KEY1>(S_FACE, 80, -340, -200, 2); }

// ---- Screens where any key will do, the help, and what was learned --------------------------------------------------------------------
TEST("any key stops the alarm, in every set, and does nothing else") { start(); for (uint8_t keys : {KEYS_GUIDE, KEYS_LAUNCHER, KEYS_CLASSIC}) for (int k : {KEY1, KEY2, POWER}) { cfg.keys = keys; cfgApply(); guideSwitch(); keysPower(); open(S_FACE); const int f = cfg.face; if (keys == KEYS_CLASSIC && k == POWER) continue; alarmNow("Test"); run(1500); CHECK_EQ(scr, S_ALARM); const size_t n = W.tones.size(); CHECK(n > 0); press(k); run(300); CHECK_EQ(scr, S_FACE); CHECK_EQ((int)cfg.face, f); W.tones.clear(); run(2500); CHECK_EQ((int)W.tones.size(), 0); } }
TEST("the alarm lights a dark screen and goes back to the clock after a minute") { start(); plug(true); run(2500); press(POWER); run(1000); CHECK_EQ(backlight(), 0); alarmNow("Test"); run(500); CHECK_EQ(backlight(), 95); run(61000); CHECK_EQ(scr, S_FACE); }
TEST("the help stays for a minute, and then it sleeps") { start({.tweak = known_}); sleepNow(); press(KEY2); run(300); both(); run(55000); CHECK(!asleep()); CHECK(guideInfo()); run(8000); CHECK(asleep()); }
TEST("default: labels keep coming until they are learned, and then stay away") { start({.tweak = [] { tipsSet(true); guideSave(true); }}); open(S_MENU); run(1000); CHECK(guideBusy()); press(KEY2); press(KEY2); press(KEY2); guideKept.back = 2; guideKept.n[S_MENU][0] = GUIDE_DONE; go(S_FACE); run(2000); go(S_MENU); run(2500); CHECK(!guideBusy()); CHECK_EQ((int)guideKept.n[S_MENU][1], (int)GUIDE_DONE); }
TEST("every button set remembers what was learned, also after power off") { start({.tweak = [] { tipsSet(true); guideSave(true); }}); guideKept.n[S_DICE][1] = GUIDE_DONE; guideSave(false); cfg.keys = KEYS_LAUNCHER; guideSwitch(); cfgSave(); CHECK_EQ((int)guideKept.n[S_DICE][1], 0); guideKept.n[S_TIMER][0] = GUIDE_DONE; guideSave(false); cfg.keys = KEYS_GUIDE; guideSwitch(); cfgSave(); CHECK_EQ((int)guideKept.n[S_DICE][1], (int)GUIDE_DONE); CHECK_EQ((int)guideKept.n[S_TIMER][0], 0); on(); run(300); CHECK_EQ((int)guideKept.n[S_DICE][1], (int)GUIDE_DONE); }
TEST("turning the tips on again forgets what was learned in every set") { start({.tweak = known_}); cfg.keys = KEYS_CLASSIC; guideSwitch(); known_(); tipsSet(false); CHECK(guideKept.tips == TIPS_OFF); tipsSet(true); cfg.keys = KEYS_GUIDE; guideSwitch(); CHECK_EQ((int)guideKept.n[S_MENU][0], 0); CHECK_EQ((int)guideKept.back, 0); }
TEST("what a test version of 1.5.4 learned is taken along, and nonsense is not") { start(); GuideSaved g = {}; g.ver = GUIDE_OLD; g.click = 0; g.tips = TIPS_OFF; g.n[S_MENU][1] = GUIDE_DONE; auto& w = W.nvs["watch"]; w.erase("btn2"); w["btn"] = Bytes((uint8_t*)&g, (uint8_t*)(&g + 1)); on(); CHECK_EQ((int)guideKept.n[S_MENU][1], (int)GUIDE_DONE); CHECK_EQ((int)guideKept.click, 0); CHECK(guideKept.tips == TIPS_OFF); w.erase("btn2"); w["btn"] = Bytes(400, 0xFF); on(); CHECK_EQ((int)guideKept.click, 1); CHECK(guideKept.tips == TIPS_ON); CHECK_EQ((int)guideKept.n[S_MENU][1], 0); }
TEST("changing the button set with a key doesn't press anything in the new set") { start(); open(S_SETTINGS); u.setSel = SET_KEYS; cfg.face = u.face = 3; for (int i = 0; i < 7; i++) { const uint8_t was = cfg.keys; was == KEYS_LAUNCHER ? hold(KEY1, 700) : press(KEY1); run(400); CHECK_EQ((int)cfg.keys, setAfter(SET_KEYS, was)); CHECK_EQ(scr, S_SETTINGS); CHECK_EQ((int)u.setSel, (int)SET_KEYS); } }
TEST("the clock shortcut opens its app in every set, and a hidden app too") { start(); cfg.hide = 1u << MENU_TIMER; cfg.hold = MENU_TIMER + 1; for (uint8_t keys : {KEYS_GUIDE, KEYS_LAUNCHER, KEYS_CLASSIC}) { cfg.keys = keys; cfgApply(); guideSwitch(); keysPower(); open(S_FACE); hold(KEY2, 1000); run(300); CHECK_EQ(scr, S_TIMER); } }
