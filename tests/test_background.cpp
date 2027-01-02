#include "emu/desk.h"
// The moving backgrounds, as you see them on the glass: which way they move, in every position of StickDesk.

static void moving_() { memset(guideKept.n, GUIDE_DONE, sizeof guideKept.n); guideKept.back = 2; guideSave(true); cfg.off = 2; cfg.autoRot = 1; cfg.motion = 1; cfg.nred = 0; cfg.face = FACE_WOORD; }
static int rgb(uint16_t a, uint16_t b) { const int r = (a >> 11) - (b >> 11), g = ((a >> 5 & 63) - (b >> 5 & 63)) / 2, v = (a & 31) - (b & 31); return r * r + g * g + v * v; }
// How badly b fits a moved by (dx, dy), over the pixels that changed: 0 is exactly.
static double misfit(const Picture& a, const Picture& b, int dx, int dy) { enum { M = 18 }; double e = 0; int n = 0; for (int y = M; y < a.h - M; y++) for (int x = M; x < a.w - M; x++) { const int i = y * a.w + x; if (a.px[i] == b.px[i]) continue; e += rgb(b.px[i], a.px[(y - dy) * a.w + x - dx]); n++; } return n ? e / n : 1e9; }
// Code rain lights up characters that don't move themselves, and every column has its own speed. So per column of 10 pixels: does the light go down or up? Counts the columns.
static void rain(const Picture& a, const Picture& b, double* sum) { enum { CW = 10, CH = 8 }; const int x0 = (a.w % CW + 4) / 2, rows = a.h / CH; auto light = [&](const Picture& p, int c, int r) { int l = 0; for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { const uint16_t v = p.px[(r * CH + y) * p.w + std::min(p.w - 1, x0 + c * CW + x)]; l += (v >> 11) + (v >> 6 & 31) + (v & 31); } return l; };
  for (int c = 0; c < a.w / CW; c++) { double best[2] = {1e9, 1e9}; for (int d = 1; d <= 4; d++) for (int w = 0; w < 2; w++) { double e = 0; for (int r = 4; r < rows - 4; r++) { const double q = light(b, c, r) - light(a, c, w ? r + d : r - d); e += q * q; } best[w] = std::min(best[w], e); } if (best[0] != best[1]) sum[best[0] < best[1]]++; } }
static const char* const WAY[] = {"down", "up", "left", "right"};
static std::string way(int bg, int rot) {                   // where most of the picture goes, seen with this side up
  cfg.bg = bg; u.face = cfg.face; setVals(); date("2026-12-22 15:00:10"); deviceClock(); turnTo(rot); open(S_FACE); REQUIRE(until([rot] { return cfg.rot == rot; }, 2000)); run(800); double sum[4] = {};
  for (int i = 0; i < 12; i++) { lastTouch = millis(); const Picture a = held(); run(400); const Picture b = held(); REQUIRE(a.w == b.w && (a.w < 200) == (rot & 1)); CHECK(a.px != b.px); if (bg == BG_CODE) { rain(a, b, sum); sum[2] = sum[3] = 1e9; continue; } for (int w = 0; w < 4; w++) { double best = 1e9; for (int d = 2; d <= 16; d++) best = std::min(best, misfit(a, b, w == 2 ? -d : w == 3 ? d : 0, w == 0 ? d : w == 1 ? -d : 0)); sum[w] += best; } }
  if (getenv("EMU_LOG")) printf("    %s, position %d: misfit down %.1f up %.1f left %.1f right %.1f\n", bgName(bg), rot, sum[0] / 12, sum[1] / 12, sum[2] / 12, sum[3] / 12);
  return WAY[std::min_element(sum, sum + 4) - sum]; }
static void goes(int bg, const char* to, const char* tall = nullptr) { start({.tweak = moving_}); for (int r : {3, 0, 1, 2}) { const std::string w = way(bg, r); const char* want = tall && r & 1 ? tall : to; if (w != want) failed(__FILE__, __LINE__, std::string(bgName(bg)) + " goes " + w + " in position " + std::to_string(r) + ", not " + want, false); } }

TEST("snow falls, whichever side is up") { goes(BG_SNEEUW, "down"); }
TEST("code rain falls, whichever side is up") { goes(BG_CODE, "down"); }
TEST("stars fall when upright, and drift to the left when sideways") { goes(BG_STERREN, "left", "down"); }
TEST("waves roll to the left, whichever side is up") { goes(BG_GOLVEN, "left"); }
// Aurora doesn't slide, it sways. What tells up from down is its shape: a curtain is brightest near its lower edge and fades out upwards.
TEST("aurora moves, and fades out upwards, whichever side is up") { start({.tweak = moving_}); for (int r : {3, 0, 1, 2}) { way(BG_LICHT, r); const Picture a = held(); cfg.bg = BG_UIT; setVals(); open(S_FACE); run(500); const Picture b = held(); int good = 0, bad = 0;
    for (int x = 0; x < a.w; x++) { int top = -1, low = 0, peak = 0, most = 0; bool text = false; for (int y = 0; y < a.h; y++) { const int i = y * a.w + x, l = rgb(a.px[i], b.px[i]); text |= b.px[i] != b.px[0]; if (!l) continue; if (top < 0) top = y; low = y; if (l > most) { most = l; peak = y; } } if (!text && most > 20) (peak - top > low - peak ? good : bad)++; }   // only columns without text
    CHECK(good > 5 && good > 4 * bad); } }
TEST("with movement off the background stands still") { start({.tweak = [] { moving_(); cfg.motion = 0; }}); u.face = cfg.face; for (int bg = 1; bg < BG_COUNT; bg++) { cfg.bg = bg; setVals(); date("2026-12-22 15:00:10"); deviceClock(); open(S_FACE); run(500); lastTouch = millis(); const uint32_t a = picture(); run(2000); CHECK_EQ(a, picture()); } }
