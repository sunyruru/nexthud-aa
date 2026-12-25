// nexthud-aa: M TrackView's rev figures and torque line (docs/design/trackview.md; patches/nexthud-07-v0.2.8-viewtrack.patch). Included by
// nexthudmtv.h after its band and gear. The band's pictures without figures, to 7000 rpm: nexthudgmtv.h (tools/mtvband.py).
Rgb mtvRed(int lv) { return Rgb{ (u8)(255 * lv >> 8), (u8)(56 * lv >> 8), (u8)(40 * lv >> 8) }; }
const int kMtvTop = 6;  // the band's top with the gauge at the top (was 20: the torque line needs the room)
const int kMtvLow = 76;  // ... and at the bottom (its left end clear of the hidden rows: docs/design/hud-area.md)
// the figures 0 2 4 6 7: small and grey, larger and white as the engine speed comes to them, red from 6500
void mtvFigures(int rpm, int y0, bool red, int lv) {
  alignas(8) static const short kF[5][2] = { { 0, 27 }, { 2, 71 }, { 4, 141 }, { 6, 215 }, { 7, 253 } };
  for (int i = 0; i < 5; i++) {
    int n = kF[i][0], dd = rpm - n * 1000;
    dd = dd < 0 ? -dd : dd;
    int f = !rpm || dd > 1286 ? 0 : dd < 300 ? 256 : (1286 - dd) * 256 / 986;  // two pass each other at 30 %
    if (n == 7 || (n == 6 && rpm > 6000))
      f = dd > 700 ? 0 : dd < 300 ? 256 : (700 - dd) * 256 / 400;  // these two stand 1000 apart
    int k = 132 + (f * (n ? 124 : 0) >> 8);
    Rgb hot = n >= 6 && red ? mtvRed(lv) : n == 6 ? Rgb{ 255, 190, 60 } : kWhite, dim = { 128, 133, 142 };
    Rgb c = { (u8)(dim.r + ((hot.r - dim.r) * f >> 8)), (u8)(dim.g + ((hot.g - dim.g) * f >> 8)), (u8)(dim.b + ((hot.b - dim.b) * f >> 8)) };
    alignas(8) const char s[2] = { (char)('0' + n), 0 };
    const Glyph *gl = glyph(kNum, (u32)s[0]);
    if (!gl)
      continue;
    textSmall(kNum, kF[i][1] - (textWidth(kNum, s) * k >> 9), y0 + (n ? 16 : 49) - (gl->y * k >> 8), s, c, k, (int)hud::udiv(65536u, (u32)k));
  }
}
alignas(8) int g_mtvTq = 0, g_mtvPk = 0;  // the cursors' places, 1/16 px
alignas(8) short g_tqMax[60];  // the largest torque of each of the last 60 s
alignas(8) u32 g_pwMax[60];    // ... and the largest torque x engine speed (Nm x 1/min): the power
alignas(8) u32 g_tqSec = 0;
void vline(int x16, int y, int h, int w, Rgb c) {  // a cursor: its middle at x16 / 16, w px wide, soft at its sides
  for (int x = (x16 >> 4) - 3; x <= (x16 >> 4) + 3; x++) {
    int d = x * 16 + 8 - x16;
    d = (d < 0 ? -d : d) - w * 8 + 8;
    int a = d <= 0 ? 256 : d >= 16 ? 0 : (16 - d) * 16;
    if (a)
      for (int i = 0; i < h; i++)
        blend256(x, y + i, c, (u32)a);
  }
}
int mtvUnit(int nm, bool lb) { return lb ? (int)hud::udiv((u32)nm * 7376u + 5000u, 10000u) : nm; }
int mtvNum(int x, int foot, const char *s) {
  const Glyph *g = glyph(kTiny, '1');
  return text(kTiny, x, foot - (g ? g->y + (int)g->h : 17), s, kWhite);
}
void mtvTorque(int y, u32 now) {
  extern int g_torque, g_rpm;
  extern bool g_torqueCame;
  extern int g_unit[2];
  if (!g_torqueCame)
    return;
  int tq = g_torque < 0 ? 0 : g_torque > 1999 ? 1999 : g_torque;
  u32 sec = now / 1000;
  if (!g_tqSec || sec - g_tqSec > 60)
    g_tqSec = sec - 60;
  while (g_tqSec != sec) {
    g_tqSec++;
    g_tqMax[g_tqSec % 60] = 0, g_pwMax[g_tqSec % 60] = 0;
  }
  if (tq > g_tqMax[sec % 60])
    g_tqMax[sec % 60] = (short)tq;
  u32 pw = (u32)tq * (u32)(g_rpm > 0 && g_rpm < 10000 ? g_rpm : 0);
  if (pw > g_pwMax[sec % 60])
    g_pwMax[sec % 60] = pw;
  int pk = 0;
  pw = 0;
  for (int i = 0; i < 60; i++) {
    pk = g_tqMax[i] > pk ? g_tqMax[i] : pk;
    pw = g_pwMax[i] > pw ? g_pwMax[i] : pw;
  }
  const int x0 = 38, x1 = 238;  // from right of the figure 0 to left of the gear's number
  alignas(8) static int full = 400;  // the line's end: 400 Nm, more in a stronger car
  while (pk > full)
    full += 200;
  int a = (int)hud::udiv((u32)(tq * (x1 - x0) * 16), (u32)full), b = (int)hud::udiv((u32)(pk * (x1 - x0) * 16), (u32)full);
  int was = g_mtvTq + g_mtvPk;
  g_mtvTq += (a - g_mtvTq) * 80 >> 8;
  if (a - g_mtvTq < 6 && g_mtvTq - a < 6)
    g_mtvTq = a;
  if (b >= g_mtvPk)
    g_mtvPk = g_mtvTq > b ? g_mtvTq : g_mtvPk + ((b - g_mtvPk) * 110 >> 8) + (b > g_mtvPk);
  else
    g_mtvPk -= (g_mtvPk - b) / 8 + 1;
  if (was != g_mtvTq + g_mtvPk)
    g_fastUntil = now + 200;
  alignas(8) const Rgb dark = { 66, 70, 80 }, lit = { 214, 220, 232 }, red = { 255, 48, 32 };
  for (int x = x0; x <= x1; x++)  // the line, lit as far as the torque goes
    for (int i = 0; i < 2; i++)
      blend256(x, y + i, (x - x0) * 16 <= g_mtvTq ? lit : dark, i ? 150u : 256u);
  vline(x0 * 16 + 8, y - 2, 6, 1, lit);
  // the car's own units (its sport displays'): torque 2 lb-ft, else Nm; power 1 kW, else PS (the numbers' meaning: a guess, trackview.md)
  bool lb = g_unit[0] == 2, kw = g_unit[1] == 1;
  const char *ut = lb ? "lb-ft" : "Nm", *up = kw ? "kW" : "PS";
  const Rgb uc = unitCol(kWhite);
  const int foot = y + 16;
  alignas(8) char n1[8], n2[8];
  // under it, dots in the cursors' colours: red the torque now (every 0.2 s; its figures end at one place, so the unit stands still),
  // white the last minute's largest torque and power, at the right end
  alignas(8) static u32 shownMs = 0;
  alignas(8) static int shown = 0;
  if (!shownMs || now - shownMs >= 200)
    shownMs = now, shown = tq;
  snprintf(n1, sizeof n1, "%d", mtvUnit(shown, lb));
  int xu = x0 + 7 + textWidth(kTiny, full > 1000 ? "0000" : "000");
  diskBlend(x0 * 8 + 12, foot * 8 - 40, 17, 0, red, 256);
  mtvNum(xu - textWidth(kTiny, n1), foot, n1);
  text(kUt, xu + 2, foot, ut, uc);
  if (pk > 0) {
    vline(x0 * 16 + 8 + g_mtvPk, y - 3, 8, 2, kWhite);
    snprintf(n1, sizeof n1, "%d", mtvUnit(pk, lb));
    u32 div = kw ? 9549u : 7024u;
    snprintf(n2, sizeof n2, "%u", hud::udiv(pw + div / 2, div));
    int x = x1 - 8 - textWidth(kTiny, n1) - textWidth(kUt, ut) - (pw ? 9 + textWidth(kTiny, n2) + textWidth(kUt, up) : 0);
    diskBlend(x * 8 + 12, foot * 8 - 40, 17, 0, kWhite, 256);
    x += 7;
    x += mtvNum(x, foot, n1) + 2;
    x += text(kUt, x, foot, ut, uc) + 7;
    if (pw) {  // no engine speed: the torque alone
      x += mtvNum(x, foot, n2) + 2;
      text(kUt, x, foot, up, uc);
    }
  }
  vline(x0 * 16 + 8 + g_mtvTq, y - 3, 8, 3, red);
}
// a theme was chosen: its name and the route style that goes with it (cpm.cpp themeRoute), alone for 5 s
void themeNotice(bool hide, bool kombi) {
  textCentre(kSmall, W / 2, 26, g_mtv ? "M TrackView 테마" : g_dot ? "거리의싸움꾼 테마" : g_theme == 1 ? "사이버펑크 테마" : g_theme == 4 ? "카드형 테마" : g_closeOn ? "클로즈업 테마" : "기본 테마", kWhite, 250);
  const char *rn = hide ? g_mtv ? "회전 300 m 앞부터" : "표시 안 함" : kombi ? "순정 화살표" : g_routeArrow == 1 ? "플로팅" : g_routeArrow == 2 ? "카드형" : "기본";
  int w1 = textWidth(kSmall, "길안내 방식: "), x = (W - w1 - textWidth(kSmall, rn)) / 2;
  text(kSmall, x, 58, "길안내 방식: ", kUnit);
  text(kSmall, x + w1, 58, rn, kCyan);
  const char *t3 = "길안내 방식 메뉴에서 바꿀 수 있습니다";
  textSmall(kSmall, (W - (textWidth(kSmall, t3) * 176 >> 8)) / 2, 96, t3, kUnit, 176, 372);
}
