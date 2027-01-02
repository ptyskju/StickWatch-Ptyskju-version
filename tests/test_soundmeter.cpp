#include "emu/desk.h"
// Sound meter: the level of the last 50 ms in dB, an estimate (not calibrated), with the peak of 20 seconds and a history of 20 seconds.

static double loud = 0; static int16_t sine(double t) { return (int16_t)std::max(-32768., std::min(32767., loud * sin(t * 2 * PI * 440))); }
static double amp(double db) { return pow(10, (db + 5) / 20) * sqrt(2); }   // a sine that should read this
static void meter(double db) { W.mic = sine; start(); loud = amp(db); open(S_SOUND); run(5000); CHECK_NEAR(u.db, db, 2); }   // after start(): that is a cold boot, which clears loud too

TEST("quiet is the lower limit of 25 dB") { W.mic = sine; start(); open(S_SOUND); run(3000); CHECK_EQ((int)u.db, 25); CHECK_EQ((int)u.dbPeak, 25); }
TEST("coming from loud, the value is right to 1 dB") { meter(80); for (int db : {75, 60, 45, 30}) { loud = amp(db); run(3000); CHECK_NEAR(u.db, db, 1); } }
TEST("coming from quiet, the value is right to 1 dB") { meter(30); for (int db : {45, 60, 75}) { loud = amp(db); run(3000); CHECK_NEAR(u.db, db, 1); } }
TEST("twice the distance, 6 dB less") { meter(70); const int a = u.db; loud /= 2; run(3000); CHECK_NEAR(a - u.db, 6, 2); }
TEST("a constant offset of the microphone isn't sound") { W.mic = [](double) { return (int16_t)9000; }; start(); open(S_SOUND); run(3000); CHECK_EQ((int)u.db, 25); }
TEST("the loudest possible sound: a number, no nonsense") { W.mic = [](double t) { return (int16_t)(fmod(t * 1000, 2) < 1 ? 32767 : -32768); }; start(); open(S_SOUND); run(3000); CHECK(u.db >= 80 && u.db <= 110); CHECK(u.dbPeak >= 80 && u.dbPeak <= 110); }
TEST("the peak stays 20 seconds and then follows") { meter(40); loud = amp(80); run(300); loud = amp(40); run(15000); CHECK_NEAR(u.dbPeak, 80, 1); CHECK_NEAR(u.db, 40, 2); run(8000); CHECK_NEAR(u.dbPeak, 40, 2); }
TEST("the click of switching on isn't measured") { static double t0; t0 = 0; W.mic = [](double t) { if (!t0) t0 = t; return (int16_t)(t - t0 < .4 ? 30000 * sin(t * 3000) : 0); }; start(); t0 = 0; open(S_SOUND); run(2000); CHECK(u.dbPeak < 40); }
TEST("the history moves one bar per second") { meter(40); loud = amp(75); run(1500); loud = amp(40); run(5000); int n = 0; for (int i = 0; i < 20; i++) n += u.dbHist[i] > 65; CHECK(n >= 1 && n <= 3); CHECK(u.dbHist[19] < 45); }
TEST("the history starts with what is heard now, not with the last visit") { W.mic = sine; start(); loud = amp(80); open(S_SOUND); run(2350); go(S_MENU); run(500); loud = 0; open(S_SOUND); run(3000); for (int i = 0; i < 20; i++) CHECK(u.dbHist[i] < 60); }
TEST("microphone on, amplifier off, and both off after leaving") { meter(50); CHECK(M5.Mic.isRunning()); CHECK(!speakerOn()); press(KEY2); CHECK(M5.Mic.isRunning() == (scr == S_SOUND)); go(S_MENU); run(600); CHECK(!M5.Mic.isRunning()); }
TEST("it stops after two minutes on battery") { meter(50); CHECK(until([] { return asleep(); }, 125000)); }
