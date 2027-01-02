#include "emu/desk.h"
// What does a day cost? The budgets are a little above what it costs now, so a change that wakes StickDesk more often shows up here. mAh from assumed currents, see emu.h; the battery holds 250.

struct Day { const char* name; double hours, budget; int looks; void (*before)(); };
static Stats live(const Day& d) { W.mA.led = 0; start(); date("2026-12-22 07:00:00"); deviceClock(); if (d.before) d.before(); cfgApply(); cfgSave(); sleepNow(); stats(true); W.log.clear();
  const double part = d.hours * 3600000. / (d.looks + 1); for (int i = 0; i <= d.looks; i++) { run(part); if (i < d.looks) { press(KEY1); CHECK(sleepNow()); } } const Stats s = stats();
  printf("    %-44s %5.2f mAh | %3u wakes, %5.0f s awake, %5.0f s lit, %4.0f s fast | %2u joins, %2u scans, %4.0f s wifi, %4.0f s bluetooth | %3u flash\n", d.name, s.mAh, s.wakes, s.awakeS, s.litS, s.fastS, s.joins, s.scans, s.wifiS, s.bleS, s.flash); return s; }
static void away() { for (Ap& a : W.aps) a.up = false; }
static void noNight() { date("2026-12-22 22:00:00"); deviceClock(); }
#define DAY(name, hours, looks, budget, before) TEST(name) { const Stats s = live({name, hours, budget, looks, before}); CHECK(s.mAh < budget); }
DAY("a day on the desk, nobody looks", 24, 0, 3.3, nullptr)
DAY("a day with three looks", 24, 3, 3.5, nullptr)
DAY("a day with thirty looks", 24, 30, 5.6, nullptr)
DAY("a night, 22 to 6", 8, 0, 1.1, noNight)
DAY("a day away from every known network", 24, 0, 3.5, away)
DAY("a day near a hidden network, away from five known ones", 24, 0, 5, [] { away(); W.aps.push_back({"Hidden", "password2", -60, 6}); W.aps.back().hidden = true; for (int i = 1; i < 5; i++) { known[i] = known[0]; sprintf(known[i].ssid, "Place %d", i); } knownCount = 5; const uint8_t* k = (const uint8_t*)known; W.nvs["wifi"]["n"] = {5}; W.nvs["wifi"]["k"].assign(k, k + sizeof(Known) * 5); })
DAY("a day without weather", 24, 0, 3, [] { cfg.wxEvery = 0; })
DAY("a day with Trackers on, nobody walks", 24, 0, 6.5, [] { cfg.trackers = 1; })
DAY("a day with everything off", 24, 0, 3, [] { cfg.wxEvery = cfg.sync = cfg.trackers = 0; })
DAY("a night with a book on KEY1", 8, 0, 2, [] { noNight(); down(KEY1); })
TEST("a day with Trackers on and 6000 steps") { W.mA.led = 0; start({.tweak = [] { cfg.trackers = 1; }}); date("2026-12-22 07:00:00"); deviceClock(); sleepNow(); stats(true); for (int i = 0; i < 288; i++) { if (i >= 12 && i < 180 && i % 7 < 3) walk(83); run(300000); } const Stats s = stats(); printf("    %-44s %5.2f mAh | %3u wakes, %5.0f s awake, %4.0f s bluetooth\n", "a day with Trackers on and 6000 steps", s.mAh, s.wakes, s.awakeS, s.bleS); CHECK(s.mAh < 12); }

// ---- The percentage while charging -----------------------------------------------------------------------------------------------------------
static void at(double pct) { plug(false); W.liftMv = 110; start(); W.pct = pct; rt.bat = 0; run(20000); press(KEY1); run(16000); }   // awake on battery, and it has seen this charge
TEST("plugging in doesn't make the battery look fuller than it is") { for (double lift : {30., 110., 170.}) for (int pct : {7, 15, 25, 40, 60, 80}) { at(pct); W.liftMv = lift; const int was = u.bat; CHECK_NEAR(was, pct, 2); plug(true); run(60000); CHECK_NEAR(u.bat, batteryPct(), 3); CHECK(u.bat <= was + 3); } }
TEST("also when the voltage needs a few seconds to rise, and when it is plugged in asleep") { at(7); W.liftMv = 40; plug(true); run(8000); W.liftMv = 110; run(50000); CHECK_NEAR(u.bat, batteryPct(), 2); at(25); CHECK(sleepNow()); plug(true); run(60000); CHECK_NEAR(u.bat, batteryPct(), 4); }
TEST("started by the charger, without knowing what it was before, it is a little off but not 8% too high") { at(7); plug(true); on(); CHECK_EQ((int)restMv, 0); run(60000); CHECK_NEAR(u.bat, batteryPct(), 3); }
TEST("from empty to full the percentage follows the charge, and only the charger says it is full") { at(7); plug(true); run(20000); int was = u.bat; while (batteryPct() < 97) { run(120000); CHECK_NEAR(u.bat, batteryPct(), 6); CHECK(u.bat >= was); CHECK(u.bat <= 98); was = u.bat; } CHECK(until([] { return batteryPct() >= 100; }, 7200000)); run(20000); CHECK_EQ((int)u.bat, 100); }
TEST("unplugged halfway it shows what is in it, and plugging in again is right too") { at(30); for (int i = 0; i < 2; i++) { plug(true); run(20 * 60000.); CHECK_NEAR(u.bat, batteryPct(), 4); plug(false); press(KEY1); run(16000); CHECK_NEAR(u.bat, batteryPct(), 3); } }
// At 4.2 V the charger holds the voltage, and the current falls with what is left between that and the battery's own voltage. 120 mV is the full 180 mA.
static void chargeTo(double pct) { at(85); W.liftMv = 120; W.afterMv = 0; W.chargeMa = 180; plug(true); run(60000); while (batteryPct() < pct) { const double own = 4080 + (batteryPct() - 93) * 10; W.chargeMa = 180 * std::min(1., (4200 - own) / 120); run(60000); CHECK_NEAR(u.bat, batteryPct(), 4); } }
TEST("nearly full it doesn't stay at 91%") { chargeTo(99); CHECK(u.bat >= 96); W.chargeMa = 180; }
TEST("unplugging doesn't make it jump to 100%") { for (int pct : {90, 94, 97}) { chargeTo(pct); const int was = u.bat; W.afterMv = 60; plug(false); press(KEY1); run(16000); CHECK(u.bat <= was); CHECK_NEAR(u.bat, was, 2); run(300000); press(KEY1); run(16000); CHECK(u.bat <= was);
  W.afterMv = 0; run(600000); press(KEY1); run(16000); CHECK_NEAR(u.bat, batteryPct(), 3); W.chargeMa = 180; } }

// ---- Full ------------------------------------------------------------------------------------------------------------------------------------
static void filled(double top) { W.topMv = top; at(90); plug(true); REQUIRE(until([] { return batteryPct() >= 100; }, 7200000)); run(20000); }
TEST("when the charger is done it says 100%, wherever this battery rests, and stays there") { for (double top : {4150., 4100., 4060.}) { filled(top); CHECK(!ledLit()); CHECK_EQ((int)u.bat, 100); for (int i = 0; i < 20; i++) { run(60000); CHECK_EQ((int)u.bat, 100); } plug(false); press(KEY1); run(16000); CHECK(u.bat >= 98); W.topMv = 4100; } }
TEST("turned off and on with a full battery on the cable: still about 100%") { filled(4070); run(1200000); reset(); run(25000); CHECK(u.bat >= 97); W.topMv = 4100; }
TEST("a charger that does nothing is not a full battery, also after an update") {   // seen on a real one: 85% became 100% by installing an update
  for (double top : {4150., 4080.}) { W.topMv = top; at(85); run(16000); const int was = u.bat, full_ = fullMv; W.lazy = true; plug(true); for (int i = 0; i < 8; i++) { run(10000); CHECK(u.bat <= was + 3); } reset(); for (int i = 0; i < 8; i++) { run(10000); CHECK(u.bat <= was + 3); } CHECK_EQ((int)fullMv, full_); plug(false); press(KEY1); run(20000); CHECK(u.bat <= was + 3); W.lazy = false; W.topMv = 4100; } }
TEST("full at a charger that never gets above 4.14 V counts as full too") { W.topMv = 4095; W.liftMv = 45; start(); W.pct = 88; plug(true); REQUIRE(until([] { return batteryPct() >= 100; }, 7200000)); run(20000); CHECK_EQ((int)u.bat, 100); plug(false); press(KEY1); run(16000); CHECK(u.bat >= 97); W.topMv = 4100; W.liftMv = 110; }
TEST("installing an update on the cable keeps the percentage, once it knows what the charger adds") { for (double lift : {50., 110.}) { at(80); W.liftMv = lift; plug(true); run(60000); plug(false); press(KEY1); run(700000); press(KEY1); run(16000); const int was = u.bat; plug(true); run(3000); reset(); run(30000); CHECK_NEAR(u.bat, was, 4); W.liftMv = 110; } }
TEST("a full voltage that a test version got wrong is forgotten") { start({.tweak = [] { Preferences p; p.begin("diag", false); p.putUShort("full", 4050); p.end(); }}); CHECK_EQ((int)fullMv, 4100); }
TEST("it remembers how high this battery gets, also after the power was off") { filled(4070); run(1200000); plug(false); press(KEY1); run(3000); hold(POWER, 3500); run(3000); REQUIRE(off()); press(POWER); run(20000); CHECK(u.bat >= 97); W.pct = 90; run(0); press(KEY1); run(40000); CHECK_NEAR(u.bat, 90, 5); W.topMv = 4100; }

// ---- The voltage page --------------------------------------------------------------------------------------------------------------------
TEST("the second page of Battery shows what is measured, every second, and where the percentage comes from") {
  at(60); open(S_BATT); CHECK_EQ((int)u.batPage, 0); const uint32_t first = picture(); press(KEY2); run(400); CHECK_EQ((int)u.batPage, 1); CHECK(picture() != first); CHECK_NEAR(u.batMv, batteryMv(), 3); CHECK_EQ((int)u.batUsb, 0); CHECK_NEAR(u.batCalc, u.batMv, 15); CHECK(u.batFull >= 4050 && u.batFull <= 4150);
  const int before = u.batMv; plug(true); run(2500); CHECK_NEAR(u.batUsb, 5000, 1); CHECK(u.batMv > before + 60); CHECK(u.charging); for (int i = 0; i < 4; i++) { run(10000); lastTouch = millis(); } /* without touches it goes to the clock */ CHECK(u.batCalc < u.batMv - 50);
  plug(false); W.pct = 30; run(2500); CHECK_EQ((int)u.batUsb, 0); CHECK(u.batMv < before); press(KEY2); run(400); CHECK_EQ((int)u.batPage, 0); press(KEY2); run(400); open(S_FACE); open(S_BATT); CHECK_EQ((int)u.batPage, 0); }
