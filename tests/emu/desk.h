// Include this first in a test file: it puts the whole main program in the test, so a test can look at everything that is static in desk.cpp (cfg, rt, u, scr, go(), ...).
#pragma once
#include "emu.h"
#include "../../StickDesk/desk.cpp"
using namespace emu;
// A StickDesk that has been set up: it knows the network "Home", the time and the place, and shows the clock, on battery. tweak runs before the last save, for other settings.
struct Setup { bool wifi = true, place = true; uint8_t keys = KEYS_GUIDE; const char* tz = "CET-1CEST,M3.5.0,M10.5.0/3"; void (*tweak)() = nullptr; };
static void start(const Setup& s = {}) {
  if (s.wifi) { if (W.aps.empty()) W.aps.push_back({"Home", "password1"}); Known k[1] = {}; strcpy(k[0].ssid, W.aps[0].ssid.c_str()); strcpy(k[0].pass, W.aps[0].pass.c_str()); auto& q = W.nvs["wifi"]; q["n"] = {1}; q["k"] = Bytes((uint8_t*)k, (uint8_t*)(k + 1)); }
  Cfg c = cfg; c.autoRot = 0; c.region = 1; c.keys = s.keys; strlcpy(c.tz, s.tz, sizeof c.tz); if (s.place) { c.locSet = LOC_OWN; c.lat = 52.1f; c.lon = 5.3f; strcpy(c.place, "Test"); } W.nvs["watch"]["cfg"] = Bytes((uint8_t*)&c, (uint8_t*)(&c + 1)); W.nvs["diag"];
  const uint32_t was = trueMs() / 1000 - 60; W.nvs["watch"]["t"] = Bytes((uint8_t*)&was, (uint8_t*)(&was + 1));   // it was used before: the clock starts a minute behind
  on(); if (!s.wifi) { go(S_FACE); deviceClock(); } if (s.tweak) { s.tweak(); cfgApply(); cfgSave(); setVals(); } run(600); stats(true); W.log.clear(); }
static int64_t nextAlarm() { return !cfg.alarmOn ? 0 : agAlarm(rt.alarmSeen, nowS(), cfg.alarmH, cfg.alarmM, cfg.alarmDays); }
static bool sleepNow() { return until([] { return asleep(); }, 300000); }   // leave it alone until it sleeps
static void open(Screen s) { lastTouch = millis(); if (dark) lightUp(); go(s); run(500); }   // straight to a screen, the way openApp() does it
