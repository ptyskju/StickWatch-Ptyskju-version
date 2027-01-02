#include "emu/desk.h"
// Films a clock face while StickDesk is turned. Started by gif.py, which makes a GIF of it; no test.
// GIF_SET: face, background, theme, position before, position after. GIF_OUT: per picture 4 bytes with the angle of the device in degrees, then the glass, 135 x 240 pixels of 16 bits.

static int set_(int i) { int v[5] = {FACE_DIGI, 1, THEME_NEON, 3, 0}; if (const char* s = getenv("GIF_SET")) sscanf(s, "%d,%d,%d,%d,%d", v, v + 1, v + 2, v + 3, v + 4); return v[i]; }
static FILE* out_; static float angle_;                     // 0: KEY1 below, clockwise is positive
static void tilt(float deg) { angle_ = deg; const float a = deg * (float)M_PI / 180; W.acc[0] = (int16_t)lroundf(-8192 * cosf(a)); W.acc[1] = (int16_t)lroundf(-8192 * sinf(a)); W.acc[2] = 0; }
static void film(double ms, float to) { enum { STEP = 40 }; const float from = angle_; const int n = ms / STEP; for (int i = 1; i <= n; i++) { const float p = i / (float)n; tilt(from + (to - from) * p * p * (3 - 2 * p)); lastTouch = millis(); run(STEP); const auto g = glass(); fwrite(&angle_, 4, 1, out_); fwrite(g.data(), 2, g.size(), out_); } }

TEST("film") {
  REQUIRE(getenv("GIF_OUT")); static const float AT[4] = {-90, 180, 90, 0};   // cfg.rot to the angle of the device
  start({.tweak = [] { memset(guideKept.n, GUIDE_DONE, sizeof guideKept.n); guideKept.back = 2; guideSave(true); cfg.off = 2; cfg.autoRot = 1; cfg.motion = 1; cfg.nred = 0; cfg.face = set_(0); cfg.bg = set_(1); cfg.theme = set_(2); cfg.rot = set_(3); }});
  out_ = fopen(getenv("GIF_OUT"), "wb"); REQUIRE(out_);   // not before the start: that clears all variables
  W.pct = 82; date("2026-12-22 15:51:36"); deviceClock(); u.face = cfg.face; tilt(AT[set_(3)]); { int16_t a[3]; memcpy(a, W.acc, 6); turnTo(set_(3)); CHECK(!memcmp(a, W.acc, 6)); } open(S_FACE); run(800); CHECK_EQ((int)cfg.rot, set_(3));
  float to = AT[set_(4)]; while (to - angle_ > 180) to -= 360; while (to - angle_ < -180) to += 360; film(1600, angle_); film(std::max(200.f, fabsf(to - angle_) * 5), to); film(2800, to); CHECK_EQ((int)cfg.rot, set_(4)); fclose(out_); }
