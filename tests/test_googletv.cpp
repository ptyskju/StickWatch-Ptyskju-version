#include "emu/desk.h"
// Google TV: StickDesk is a Bluetooth remote with 12 keys.

static void pair_() { start(); open(S_GTV); run(500); REQUIRE(u.gtvState == 0); tvLink(true); run(500); REQUIRE(u.gtvState == 2); }

TEST("first time: how to pair, and once the TV connects the keys") { start(); open(S_GTV); run(500); CHECK_EQ((int)u.gtvState, 0); CHECK(!gtvKey(0)); tvLink(true); run(500); CHECK_EQ((int)u.gtvState, 2); CHECK(radioBusy); }
TEST("all 12 keys send the code that Google TV expects, and release it") { pair_(); const uint16_t want[12] = {0x30, 0xE9, 0xEA, 0xE2, 0x223, 0x224, 0x41, 0xCD, 0x44, 0x42, 0x43, 0x45}; for (int i = 0; i < 12; i++) { CHECK_EQ((int)u.gfn, i); press(KEY1); run(200); CHECK_EQ(tvKeys().size(), (size_t)i + 1); CHECK_EQ(tvKeys().back(), want[i]); press(KEY2); } CHECK_EQ((int)u.gfn, 0); }
TEST("known TV: it connects again by itself, also after a night of sleep") { pair_(); hold(KEY1, 900); run(600); CHECK(sleepNow()); run(8 * 3600000.); press(KEY1); run(800); open(S_GTV); run(300); CHECK_EQ((int)u.gtvState, 1); tvLink(true); run(700); CHECK_EQ((int)u.gtvState, 2); }
TEST("the TV goes away: the screen says so, no key is sent, and it comes back") { pair_(); tvLink(false); run(300); CHECK_EQ((int)u.gtvState, 1); const size_t n = tvKeys().size(); press(KEY1); CHECK_EQ(tvKeys().size(), n); tvLink(true); run(700); CHECK_EQ((int)u.gtvState, 2); press(KEY1); CHECK_EQ(tvKeys().size(), n + 1); }
TEST("pair again is offered after 8 seconds and not before") { pair_(); tvLink(false); run(300); CHECK(!u.gtvSlow); run(6000); CHECK(!u.gtvSlow); hold(KEY2, 1400); CHECK_EQ((int)u.gtvState, 1); run(2000); CHECK(u.gtvSlow); hold(KEY2, 1400); run(300); CHECK_EQ((int)u.gtvState, 0); tvLink(true); run(700); CHECK_EQ((int)u.gtvState, 2); }
TEST("leaving turns Bluetooth off, whatever the state") { for (int i = 0; i < 4; i++) { start(); open(S_GTV); run(i ? 300 : 0); if (i > 1) { tvLink(true); run(700); } if (i > 2) tvLink(false); go(S_MENU); run(600); CHECK_EQ(count("bluetooth on"), count("bluetooth off")); CHECK(!radioBusy); CHECK(!gtvKey(0)); CHECK(sleepNow()); } }
TEST("connected and not touched it sleeps after 45 seconds") { pair_(); run(40000); CHECK(!asleep()); CHECK(until([] { return asleep(); }, 10000)); CHECK_EQ(count("bluetooth on"), count("bluetooth off")); }
TEST("waiting for a TV that never comes stops within 2.5 minutes") { start(); open(S_GTV); CHECK(until([] { return asleep(); }, 150000)); CHECK_EQ(count("bluetooth on"), count("bluetooth off")); }
