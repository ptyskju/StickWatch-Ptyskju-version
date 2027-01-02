#include "emu/desk.h"
// Does the emulator itself behave? These tests lean on paths that are known to work, so a failure here is most likely in tests/emu.

TEST("a new StickDesk starts with pairing") { on(); run(1500); CHECK_EQ(scr, S_PAIR); CHECK(backlight() > 0); }
TEST("starts on the clock, gets the time and goes to sleep") { start(); CHECK_EQ(scr, S_FACE); CHECK_NEAR(deviceMs(), trueMs(), 1000); CHECK(picture() != 0); CHECK(sleepNow()); CHECK_EQ(backlight(), 0); }
TEST("a button wakes it and the clock is right") { start(); sleepNow(); run(20 * 60000); press(KEY1); run(500); CHECK(!asleep()); CHECK_EQ(scr, S_FACE); CHECK_EQ(backlight(), 95); CHECK_NEAR(deviceMs(), trueMs(), 1500); }
TEST("deep sleep wipes variables, RTC memory stays") { start(); lastDraw = 12345678; rt.steps = 777; u.steps = 777; sleepNow(); run(3600000); CHECK(rt.steps == 777); CHECK(lastDraw != 12345678); CHECK(stats().wakes >= 1); }
TEST("classic: a click on Power restarts a sleeping StickDesk") { start({.keys = KEYS_CLASSIC}); sleepNow(); stats(true); press(POWER); run(8000); CHECK_EQ((int)stats().boots, 1); CHECK_NEAR(deviceMs(), trueMs(), 1000); }
TEST("default: a click on Power wakes it without a restart") { start(); sleepNow(); stats(true); press(POWER); run(1500); CHECK_EQ((int)stats().boots, 0); CHECK(!asleep()); CHECK(backlight() > 0); }
TEST("default: holding Power turns it off, and a press turns it on again") { start(); hold(POWER, 3500); run(3000); CHECK(off()); press(POWER); run(4000); CHECK(!off()); CHECK_EQ(scr, S_FACE); }
TEST("a wrist turn wakes it") { start(); sleepNow(); wrist(); run(1000); CHECK(!asleep()); CHECK(backlight() > 0); }
TEST("the timer rings while it sleeps") { start(); open(S_TIMER); press(KEY1); CHECK(rt.timer.run); sleepNow(); W.tones.clear(); run(300000); CHECK_EQ(scr, S_ALARM); CHECK(W.tones.size() > 0); }
TEST("the settings page answers over Wi-Fi") { start(); open(S_SETTINGS); u.setSel = SET_WEB; press(KEY1); REQUIRE(until(pageUp, 10000)); Reply r = http("GET", "/set.json"); CHECK_EQ(r.code, 200); CHECK(r.body.find("\"theme\"") != std::string::npos); r = http("POST", "/set", {{"goal", "9000"}}); CHECK_EQ(r.code, 200); run(300); CHECK_EQ((int)cfg.goal, 9000); }
TEST("weather comes in and shows") { start(); run(200); open(S_WEATHER); CHECK(until([] { return u.wxState == WXS_OK; }, 15000)); CHECK_EQ(u.wx.t, 40); }
TEST("the display starts after the power was really off") {
  start(); CHECK(displayOk()); hold(POWER, 3500); run(3000); REQUIRE(off()); press(POWER); run(4000); CHECK(!off()); CHECK(displayOk()); CHECK(backlight() > 0);
  sleepNow(); press(KEY1); run(1000); CHECK(displayOk()); reset(); run(3000); CHECK(displayOk());
  hold(POWER, 3500); run(3000); REQUIRE(off()); plug(true); run(6000); CHECK(!off()); CHECK(displayOk()); CHECK(backlight() > 0); }
TEST("turned off, the display's supply is held off; running, the chip lets go of it") { start(); CHECK(!(pm(0x07) & 4)); hold(POWER, 3500); run(3000); REQUIRE(off()); CHECK(pm(0x07) & 4); CHECK(pm(0x10) & 4); CHECK(!(pm(0x11) & 4)); press(POWER); run(5000); CHECK(!off()); CHECK(!(pm(0x07) & 4)); CHECK(pm(0x11) & 4); CHECK(displayOk()); }
