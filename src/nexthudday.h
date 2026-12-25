// nexthud-aa: seven seconds after the start's entrance, on some days (dayToday). Drawn in the plain screen's place, so reverse, a
// warning and a route come first by themselves and end it. Included by nexthud.h before run().
#include "nexthuddaypic.h"
alignas(8) u32 g_dayAt = 0;  // since when; 0: not now
const u32 kDayMs = 7000;
bool dayToday() {
  u32 d = (epochSec() + cfgNum("kombi_clock_utc", 9, 14) * 3600) / 86400;  // days since 1970
  return d - 20819u < 7 || d - 20849u < 15;
}
bool dayOn(u32 now) {
  alignas(8) static u32 last = 0;
  if (g_dayAt && (now - g_dayAt >= kDayMs || g_w.on || (last && last - g_dayAt < kDayMs && now - last > 1000)))
    g_dayAt = 0;  // over, or something else was shown meanwhile
  last = now;
  return g_dayAt != 0;
}
int daySin(u32 p) {  // 1024 a turn: -1024 .. 1024
  int q = p & 511, v = q * (512 - q) >> 6;
  return p & 512 ? -v : v;
}
int dayPop(int t) {  // 0 .. 350 ms: 0 .. 1.18 .. 1, x1024
  return t <= 0 ? 0 : t < 210 ? 1208 * t / 210 : t < 350 ? 1208 - 184 * (t - 210) / 140 : 1024;
}
void dayPic(int n, int x8, int y8, int sc, bool mirror = false) {
  if (sc > 20)
    leadCarPic(kDayPic[n].p, x8, y8, sc / 2, mirror, 0, kDayPic[n].pal);
}
void dayStar(int x, int y, int r, int c) {  // 1/8 px
  alignas(8) static const Rgb kCol[4] = { { 255, 212, 94 }, { 108, 200, 255 }, { 255, 95, 162 }, { 255, 255, 255 } };
  int k = r / 4;
  P8 a[4] = { { x, y - r }, { x + k, y }, { x, y + r }, { x - k, y } }, b[4] = { { x - r, y }, { x, y - k }, { x + r, y }, { x, y + k } };
  fillConvex(a, 4, kCol[c]), fillConvex(b, 4, kCol[c]);
}
void dayScreen(u32 now) {
  int t = (int)(now - g_dayAt);
  int f = t < 1250 ? 1024 - t * 1024 / 1250 : 0, e = 1024 - ((f * f >> 10) * f >> 10);  // the drive in, slowing down
  int z = 225 + (799 * e >> 10), cx = W * 4, y = 736 + (368 * e >> 10);                    // its size x1024, its foot 1/8 px
  auto at = [&](int v) { return v * 8 * z >> 10; };
  if (t > 1500)
    dayPic(3, cx, 688 + (1024 - (t < 1710 ? dayPop(t - 1500) * 1024 / 1208 : 1024)) * 320 / 1024, 922);
  int wave = t > 1300 ? daySin((u32)t * 1331 / 1000) : 0, pose = 4 + (wave + 1024 + 256) / 512;
  dayPic(pose, cx - at(66), y - at(41), z), dayPic(pose, cx + at(66), y - at(41), z, true);
  int bob = t > 1200 ? 13 : 0;
  dayPic(1, cx - at(38), y - at(65) + (daySin((u32)t * 1075 / 1000) * bob >> 10), z);
  dayPic(2, cx + at(38), y - at(65) + (daySin((u32)t * 1075 / 1000 + 484) * bob >> 10), z);
  dayPic(0, cx, y, z);
  if ((t >= 1050 && t < 1210) || (t >= 1350 && t < 1510) || (t >= 4600 && t < 4760) || (t >= 4900 && t < 5060))  // the headlights
    for (int q = -1; q <= 1; q += 2)
      for (int r = 5; r <= 17; r += 4)
        diskBlend(cx + q * at(43), y - at(27), at(r), 0, Rgb{ 190, 225, 255 }, 70);
  int s = t - 1700;
  if (s > 0 && s < 1300)
    for (int i = 0; i < 26; i++) {
      const short *k = kDaySpark[i];
      dayStar(cx + k[0] * s / 125, 464 + k[1] * s / 125 + s * s / 1786, 3 + k[2] * (1300 - s) / 1300, k[3]);
    }
  alignas(8) static const short kAt[8][2] = { { 20, 52 }, { 252, 50 }, { 62, 48 }, { 214, 46 }, { 14, 96 }, { 263, 92 }, { 96, 46 }, { 181, 48 } };
  for (int i = 0; i < 8 && s > 600; i++) {
    int v = daySin((u32)s * 563 / 1000 + (u32)i * 189);
    if (v > 100)
      dayStar(kAt[i][0] * 8, kAt[i][1] * 8, 27 * v >> 10, i & 3);
  }
  alignas(8) static const short kX[9] = { 17, 41, 75, 108, 133, 166, 191, 215, 240 };  // the letters' left ends
  for (int i = 0; i < 9; i++) {
    int sc = dayPop(t - 1950 - i * 110), hop = t > 3850 + i * 90 ? daySin((u32)(t - 3850 - i * 90) * 563 / 1000) : 0;
    hop = hop > 0 ? hop * hop >> 10 : 0;
    int gap = 1024 - sc;
    dayPic(9 + i, kX[i] * 8 + (gap * 80 >> 10), 64 + (gap * 96 >> 10) - (17 * (hop * hop >> 10) >> 10), sc);
  }
  if (t > (int)kDayMs - 500)
    dimHud((u32)((int)kDayMs - t) * 16 / 500);
  g_smoothUntil = now + 100;
}
