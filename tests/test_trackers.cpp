#include "emu/desk.h"
// Trackers: a loose tag that stays with you for 30 minutes, seen 3 times, while you walk 500 steps. Checked in the background every 15 minutes.

static Tag airtag(uint8_t id, int rssi = -60) { return {{id, 2, 3, 4, 5, 0xC6}, rssi, "", {0x4C, 0, 0x12, 0x19, 0x10}}; }
static Tag other(uint8_t id) { return {{id, 9, 9, 9, 9, 0x46}, -70, "", {0x4C, 0, 0x10, 5, 1}}; }
static void on_() { cfg.trackers = 1; cfg.wxEvery = 0; cfg.sync = 0; }   // only Trackers wakes it
static void begin_(std::vector<Tag> t = {airtag(1)}) { date("2026-12-22 09:00:00"); W.tags = std::move(t); start({.tweak = on_}); sleepNow(); W.tones.clear(); }
static bool warned(double ms) { const bool w = until([] { return !asleep() && scr == S_TRACK && u.trackFound && backlight() > 0; }, ms); run(300); return w; }
static bool walkOn(int quarters, uint32_t steps, int* at = nullptr) { for (int i = 0; i < quarters; i++) { walk(steps); if (warned(900000)) { if (at) *at = i; return true; } } return false; }
// Straight into the rule, without a scan: t in seconds after the start, tags by number
static uint32_t T0; static void see(uint32_t t, uint32_t steps, std::vector<uint8_t> tags) { timeval v = {(time_t)(T0 + t), 0}; settimeofday(&v, nullptr); rt.stepRaw = steps; seenCount = 0; for (uint8_t id : tags) { if (seenCount == 12) break; seen[seenCount] = {{id, 0, 0, 0, 0, 1}, TAG_FINDMY, -60}; seenCount = seenCount + 1; } trkMerge(); }
static void rule() { start(); T0 = nowS(); rt.trkN = 0; rt.trkAlert = -1; }

TEST("the rule: 3 times seen, 30 minutes, 500 steps; each of them counts") { rule(); see(0, 0, {1}); see(900, 300, {1}); CHECK_EQ((int)rt.trkAlert, -1); see(1799, 600, {1}); CHECK_EQ((int)rt.trkAlert, -1); see(1930, 600, {1}); CHECK_EQ((int)rt.trkAlert, 0); rule(); see(0, 0, {1}); see(2000, 900, {1}); CHECK_EQ((int)rt.trkAlert, -1); see(2121, 900, {1}); CHECK_EQ((int)rt.trkAlert, 0); rule(); for (int i = 0; i < 20; i++) see(i * 900, i ? 499 : 0, {1}); CHECK_EQ((int)rt.trkAlert, -1); }
TEST("steps from before the tag appeared don't count") { rule(); see(0, 5000, {1}); for (int i = 1; i < 10; i++) see(i * 900, 5400, {1}); CHECK_EQ((int)rt.trkAlert, -1); see(9000, 5500, {1}); CHECK_EQ((int)rt.trkAlert, 0); }
TEST("scans close together count once") { rule(); for (int i = 0; i < 30; i++) see(i * 60, i * 100, {1}); CHECK_EQ((int)rt.trk[0].n, 1); }
TEST("the alert ends an hour after the tag was last seen") { rule(); for (int i = 0; i < 4; i++) see(i * 900, i * 300, {1}); CHECK_EQ((int)rt.trkAlert, 0); rt.trkShown = true; see(2700 + 3599, 2000, {}); CHECK_EQ((int)rt.trkAlert, 0); see(2700 + 3600, 2000, {}); CHECK_EQ((int)rt.trkAlert, -1); CHECK(!rt.trkShown); }
TEST("an ignored tag stays quiet") { rule(); for (int i = 0; i < 4; i++) see(i * 900, i * 300, {1}); rt.trk[0].ignored = true; for (int i = 4; i < 30; i++) { see(i * 900, i * 300, {1}); CHECK_EQ((int)rt.trkAlert, -1); } }
TEST("hundreds of tags pass by: 12 are kept, and the one that stays is found") { rule(); for (int i = 0; i < 20; i++) { std::vector<uint8_t> v = {1}; for (int k = 0; k < 11; k++) v.push_back(2 + (i * 11 + k) % 250); see(i * 900, i * 200, v); CHECK(rt.trkN <= 12); } CHECK(rt.trkAlert >= 0); CHECK_EQ((int)rt.trk[rt.trkAlert].addr[0], 1); }
TEST("in a crowd of changing tags, the one that stays is found in time, whatever its place in the scan") { rule(); for (int i = 0; i < 4; i++) { std::vector<uint8_t> v; for (int k = 0; k < 11; k++) v.push_back(2 + i * 11 + k); v.insert(v.begin() + i * 3, 1); see(i * 900, i * 200, v); } REQUIRE(rt.trkAlert >= 0); CHECK_EQ((int)rt.trk[rt.trkAlert].addr[0], 1); }
TEST("a tag you ignored is still ignored after a walk through a crowd") { rule(); for (int i = 0; i < 4; i++) see(i * 900, i * 300, {1}); rt.trk[0].ignored = true; rt.trkAlert = -1; for (int i = 4; i < 8; i++) { std::vector<uint8_t> v; for (int k = 0; k < 12; k++) v.push_back(10 + i * 12 + k); see(i * 900, i * 300, v); } for (int i = 8; i < 14; i++) see(i * 900, i * 300, {1}); CHECK_EQ((int)rt.trkAlert, -1); }

TEST("a tag in your bag: StickDesk wakes, beeps and shows it after 30 minutes") { begin_(); int at = -1; CHECK(walkOn(6, 300, &at)); CHECK(at == 2 || at == 3); CHECK(W.tones.size() > 0); CHECK_EQ(u.trackKind, std::string("Find My tag")); CHECK_NEAR(u.trackMin, 30, 2); CHECK(sleepNow()); W.tones.clear(); CHECK(!walkOn(8, 300)); CHECK_EQ(W.tones.size(), (size_t)0); }   // one warning is enough
TEST("sitting next to someone with a tag is no alert") { begin_(); CHECK(!walkOn(16, 20)); CHECK(rt.trk[0].n >= 3); }
TEST("a tag that isn't around any more is no alert") { begin_(); walkOn(2, 300); W.tags.clear(); CHECK(!walkOn(12, 300)); }
TEST("no scans at night with Quiet hours, and again at 7") { begin_(); date("2026-12-22 21:30:00"); deviceClock(); press(KEY1); sleepNow(); run(60 * 60000); stats(true); run(7.4 * 3600000); CHECK_EQ((int)stats().bleScans, 0); run(3600000); CHECK(stats().bleScans >= 1); }
TEST("with Trackers off nothing scans") { start(); sleepNow(); stats(true); run(6 * 3600000.); CHECK_EQ((int)stats().bleScans, 0); }
TEST("below 8% it stops scanning") { begin_(); W.pct = 5; run(900000); stats(true); run(3 * 3600000.); CHECK_EQ((int)stats().bleScans, 0); }
TEST("changing Raise to wake restarts the step counter, and that is no alert") { begin_(); walkOn(1, 300); press(KEY1); cfg.wrist = 1; rt.imuOk = false; imuSoon = true; run(500); sleepNow(); CHECK(!walkOn(6, 10)); }
TEST("the alert comes with the Counter open too, and the count is kept") { begin_(); press(KEY1); open(S_COUNT); press(KEY1); press(KEY1); CHECK_EQ(rt.cnt.n, 2u); CHECK(sleepNow()); CHECK(walkOn(6, 300)); CHECK_EQ(rt.cnt.n, 2u); }
TEST("while you walk it scans every 15 minutes, 6 seconds of Bluetooth") { begin_(); stats(true); for (int i = 0; i < 72; i++) { walk(20); run(5 * 60000); } const Stats s = stats(); CHECK_NEAR(s.bleScans, 24, 1); CHECK_NEAR(s.bleS / s.bleScans, 6.1, .4); }
TEST("nobody walks: it scans once an hour") { begin_({}); run(3600000); stats(true); run(8 * 3600000.); CHECK_NEAR(stats().bleScans, 8, 1); }
TEST("nobody walks, but there is a new tag: it scans every 15 minutes until it has been seen for half an hour") { begin_({}); run(2 * 3600000.); stats(true); W.tags.push_back(airtag(7)); run(2 * 3600000.); CHECK_NEAR(stats(true).bleScans, 5, 1); run(4 * 3600000.); CHECK_NEAR(stats().bleScans, 4, 1); }

TEST("20 loose tags around: 12 are kept, nothing breaks") { for (int i = 0; i < 20; i++) W.tags.push_back(airtag(i)); start(); open(S_TRACK); press(KEY1); REQUIRE(until([] { return !u.busy; }, 8000)); CHECK_EQ((int)seenCount, 12); CHECK_EQ((int)rt.trkN, 12); CHECK(!u.trackFound); }
TEST("KEY1 looks now: no tag") { W.tags = {other(1)}; start(); open(S_TRACK); CHECK(!u.trackFound); press(KEY1); CHECK(u.busy); CHECK(until([] { return !u.busy; }, 8000)); CHECK(!u.trackFound); CHECK(!radioBusy); CHECK_EQ(count("bluetooth on"), count("bluetooth off")); CHECK(sleepNow()); }
static void found() { begin_(); REQUIRE(walkOn(6, 300)); run(600); W.tones.clear(); }
TEST("KEY1 follows the tag: closer is faster and higher") { found(); press(KEY1); W.tags[0].rssi = -90; run(3000); CHECK_NEAR(u.trackRssi, -90, 0); W.tones.clear(); run(10000); const size_t far_ = W.tones.size(); W.tags[0].rssi = -40; run(1000); W.tones.clear(); run(10000); CHECK(far_ >= 6 && far_ <= 12); CHECK(W.tones.size() > far_ * 3); CHECK_EQ((int)W.tones.back().hz, 2800); W.tags[0].near = false; run(5000); CHECK_EQ((int)u.trackRssi, 0); W.tones.clear(); run(5000); CHECK_EQ(W.tones.size(), (size_t)0); }
TEST("following ends after two minutes without a press, and Bluetooth is off") { found(); press(KEY1); CHECK(until([] { return asleep(); }, 125000)); CHECK_EQ(count("bluetooth on"), count("bluetooth off")); }
TEST("holding KEY2 ignores the tag") { found(); hold(KEY2, 1400); CHECK(!u.trackFound); CHECK(rt.trk[0].ignored); CHECK(sleepNow()); CHECK(!walkOn(8, 300)); }
TEST("ignoring a tag that you follow ends the radio time on the Battery screen") { found(); press(KEY1); run(3000); hold(KEY2, 1400); CHECK(!radioBusy); }

TEST("a press during a background scan turns the screen on") { begin_(); REQUIRE(until([] { return bleBusy(); }, 1000000)); run(1000); press(KEY1); CHECK(until([] { return backlight() > 0; }, 1500)); }
TEST("in a full train, with 24 phones around, the tag in your bag is found") { std::vector<Tag> t; for (int i = 0; i < 24; i++) t.push_back(other(i)); t.push_back(airtag(1)); begin_(t); CHECK(walkOn(8, 300)); }
TEST("a second tag that follows you is announced too") { begin_(); REQUIRE(walkOn(6, 300)); sleepNow(); W.tags.push_back(airtag(2)); W.tones.clear(); CHECK(walkOn(8, 300)); CHECK(W.tones.size() > 0); }
TEST("two tags follow you: after you ignored one, the other is announced") { begin_({airtag(1), airtag(2)}); REQUIRE(walkOn(6, 300)); run(600); hold(KEY2, 1400); REQUIRE(rt.trk[0].ignored != rt.trk[1].ignored); sleepNow(); W.tones.clear(); CHECK(walkOn(4, 300)); CHECK(W.tones.size() > 0); }
TEST("with background checks off, yesterday's tag isn't 'following you' today") { found(); hold(KEY1, 900); cfg.trackers = 0; cfgSave(); W.tags.clear(); sleepNow(); run(20 * 3600000.); press(KEY1); run(600); open(S_TRACK); run(300); CHECK(!u.trackFound); }
