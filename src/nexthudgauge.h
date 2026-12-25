// nexthud-aa (patches/nexthud-06-v0.2.7-view.patch includes it in NEXTHUD's nexthud.h, inside its namespace): the distance to this guidance and the engine speed as gauges (nexthud_gear_line): 1 both at the sides, angular < >, as
// the M instrument cluster's; 2 toothed bars as M TrackView's: the distance standing at the left, the engine speed along the bottom
// nexthudgshape.h (included before the drive mode's name): tools/gauges.py: each pixel's place on its bar (0 .. 4095) and how much of it is body, line and teeth, zone, rim
alignas(8) int g_gRpm = 0, g_gDist = 0;
#include "nexthudgfill.h"
alignas(8) GLeg g_gLeg = { -1, 0, 0 };

Rgb gMix(Rgb a, Rgb b, int f) {  // f 0 .. 256
  return Rgb{ (u8)(a.r + ((b.r - a.r) * f >> 8)), (u8)(a.g + ((b.g - a.g) * f >> 8)), (u8)(a.b + ((b.b - a.b) * f >> 8)) };
}
int rpmAt(int rpm) {  // its place: 0 .. 3000 the first 60 %, 3000 .. 7000 the rest (the driver: hardly over 3000)
  return (rpm <= 3000 ? rpm / 5 : 600 + (rpm - 3000) / 10) * 4095 / 1000;
}
struct GLook {
  bool side;      // the angular one: the light behind the cursor grows old, red ahead of it
  int hot;        // 0 white, 1 past the yellow mark, 2 past the red one, 3 speeding
  int lv;         // the light's level now (blinking), of 256
  bool turn;      // the turn signal
  bool lamp;      // the signal alone, mirrored to the right edge: a dim outline while it is on, amber when lit
};
// head 0 .. 4095, -1 none
void gBar(int kind, int head, const GLook &k) {
  if (g_dot && kind < 4) {  // the dot theme's own
    dotBar(kind, head, k.hot, k.lv, k.turn, k.lamp);
    return;
  }
  alignas(8) const Rgb red = { 255, 40, 28 }, yellow = { 255, 200, 40 }, amber = { 255, 150, 24 }, white = { 250, 251, 255 };
  alignas(8) const Rgb trackS = { 9, 15, 30 }, trackB = { 40, 42, 48 }, rim = { 92, 100, 116 };
  const GShape &g = kGShape[kind];
  const bool way = kind == 0 || kind == 2 || kind == 4;  // the distance: no red but a speeding's
  int px16 = (int)hud::udiv((u32)g.len * 65536u, 4096u);  // pos * px16 >> 12: 1/16 px along the bar
  for (int y = 0; y < g.h; y++)
    for (int x = 0; x < g.w; x++) {
      const GPix &p = g.px[y * g.w + x];
      int sx = k.lamp ? W - 1 - g.x - x : g.x + x, sy = g.y + y;
      if (!p.clr || sx < 7 || sx > 269)
        continue;
      u8 *q = g_hud + (sy * W + sx) * 4;
      for (int c = 0; c < 3; c++)
        q[c] = (u8)(q[c] * (255 - p.clr) / 255);
      int d = head < 0 ? 99999 : ((int)p.pos - head) * px16 >> 12;  // 1/16 px ahead of the cursor
      u32 on = 0;
      if (k.turn) {  // three parts one after another from the top
        u32 t0 = (u32)((4095 - p.pos) * 3 >> 12) * 90;
        on = g_blinkT >= 350 ? g_blinkE : g_blinkT < t0 ? 0u : 256u;
      }
      if (k.lamp) {
        alignas(8) const Rgb dim = { 104, 66, 20 }, black = { 0, 0, 0 };
        Rgb fill = gMix(black, amber, on * 240 >> 8);
        blend256(sx, sy, fill, (u32)p.body * 257 >> 8);
        blend256(sx, sy, fill, (u32)p.zone * 257 >> 8);
        blend256(sx, sy, gMix(dim, amber, on), (u32)p.line * 257 >> 8);
        continue;
      }
      if (p.body) {
        Rgb c = k.side ? trackS : trackB;
        if (d <= 0) {
          int age = -d;  // fresh: a deep white; long passed: a faint one
          int f = !k.side ? 236 : age < 96 ? 256 : age > 900 ? 84 : 256 - (age - 96) * 172 / 804;
          Rgb w = k.hot == 1 ? gMix(yellow, white, age > 640 ? 200 : age * 200 / 640) : k.hot >= 2 ? red : white;
          c = gMix(Rgb{ 0, 0, 0 }, w, k.hot >= 2 ? (k.side ? 128 + f / 2 : 256) * k.lv >> 8 : f);
        } else if (k.side && !way && d < 480)  // the red ahead of it, dying away
          c = gMix(c, Rgb{ 214, 14, 44 }, (480 - d) * (480 - d) / 900 * 220 >> 8);
        if (k.turn)
          c = gMix(c, amber, on * (d > 0 ? 150 : 200) >> 8);
        int ed = d < 0 ? -d : d, cw = k.side ? 22 : 26;  // the cursor: a red line (white on a red bar)
        if (ed < cw + 16) {
          Rgb cc = k.hot >= 2 || way ? white : Rgb{ 255, 48, 32 };
          c = gMix(c, cc, ed < cw ? 256 : (cw + 16 - ed) * 16);
        }
        blend256(sx, sy, c, (u32)p.body * 257 >> 8);
      }
      if (p.rim)
        blend256(sx, sy, rim, (u32)p.rim * 257 >> 8);
      if (p.zone)
        blend256(sx, sy, p.pos >= g.z1 ? red : k.side ? Rgb{ 255, 140, 30 } : yellow, (u32)p.zone * 257 >> 8);
      if (p.line) {
        Rgb c = k.hot == 3 ? gMix(white, red, k.lv) : Rgb{ 226, 230, 238 };
        blend256(sx, sy, k.turn ? gMix(c, amber, on) : c, (u32)p.line * 257 >> 8);
      }
    }
}
int gearNow(char *t) {
  bool digit = g_gear >= '1' && g_gear <= '8';
  t[0] = digit || g_gear == 'D' ? (g_manual ? 'M' : 'D') : g_gear;
  t[1] = digit ? g_gear : 0;
  t[2] = 0;
  return 0;
}
void drawGear(int x, int y, bool right) {  // the gear alone, as M TrackView's: the letter grey, its number white
  alignas(8) char t[4];
  if (g_gear == '-')
    return;
  gearNow(t);
  if (g_dot) {
    int w = t[1] ? 26 : 12, y0 = y + footOf(kNum) - 14;
    x = right ? x - w : x + 2;
    dotText(x, y0, t, 2, t[1] ? kUnit : kWhite, t[1] ? kUnit : kWhite);
    if (t[1])
      rect(x + 12, y0, x + 26, y0 + 14, kBlack), dotText(x + 13, y0, t + 1, 2, kWhite, kWhite);
    return;
  }
  alignas(8) char l[2] = { t[0], 0 };
  if (right)
    x -= textWidth(kNum, t);
  text(kNum, x, y, l, t[0] == 'M' ? kMtvLight : t[1] ? Rgb{ 170, 176, 188 } : kWhite);
  if (t[1])
    text(kNum, x + textWidth(kNum, t) - textWidth(kNum, t + 1), y, t + 1, kWhite);
}
int gaugeWay(const State &st) { return legFill(g_gLeg, st.type * 1024 + st.angle * 4 + st.side, shownM(st)); }
void drawGauges(const State &st, bool route, bool blinkEdge, u32 now) {
  extern int g_rpm;
  int target = g_rpm > 0 ? (g_rpm > 7000 ? 7000 : g_rpm) : 0, was = g_gRpm;
  g_gRpm += (target - g_gRpm) * 96 >> 8;
  if (target - g_gRpm < 20 && g_gRpm - target < 20)
    g_gRpm = target;
  if (g_gRpm != was)
    g_fastUntil = now + 200;
  bool card = route && g_routeArrow == 2, side = g_gauge == 1 && !card, over = mtvSpeeding(st.speed) || (g_w.on && g_w.red);
  int slow = (now / 300) & 1 ? 90 : 256;
  if (over)
    g_fastUntil = now + 40;
  bool l = blinkEdge && (g_turnNow == 1 || g_turnNow == 3), rt = blinkEdge && (g_turnNow == 2 || g_turnNow == 3);
  // the distance: each guidance from 1/5 to full (nexthudgfill.h); teeth at every fifth
  if (route) {
    int want = gaugeWay(st) * 4, dw = g_gDist;
    g_gDist += (want - g_gDist) / 6;
    if (want - g_gDist < 6 && g_gDist - want < 6)
      g_gDist = want;
    if (dw != g_gDist)
      g_fastUntil = now + 200;
    gBar(card ? 4 : side ? 0 : 2, g_gDist > 0 ? g_gDist / 4 : -1, GLook{ side, over ? 3 : 0, over ? slow : 256, l, false });
    if (!side && !card && (g_turnNow == 2 || g_turnNow == 3))  // no gauge at the right edge: the left one's shape as a lamp
      gBar(2, -1, GLook{ false, 0, 256, true, true });
  }
  bool shift = g_gRpm >= 6000;  // the shift's blink quick, the speed's slow
  if (shift)
    g_fastUntil = now + 40;
  gBar(card ? 5 : side ? 1 : 3, g_gRpm > 0 ? rpmAt(g_gRpm) : -1, GLook{ side, over ? 3 : shift ? 2 : g_gRpm >= 5000 ? 1 : 0, shift ? ((now / 120) & 1 ? 90 : 256) : over ? slow : 256, rt && (side || card), false });
  if (card)  // the cards (nexthudcard.h): no figures
    return;
  for (int i = side || g_dot ? 0 : 1; i <= 7; i++) {  // (no 0 along the bottom: it lay under the bar's bend) the figures: small and grey, large and white as the cursor comes to them
    int dd = g_gRpm - i * 1000;
    dd = dd < 0 ? -dd : dd;
    bool close = side && g_gRpm > 2300;  // the upper figures of the angle stand 8 px apart: a shorter way to grow, the next ones away
    int far = close ? 586 : 700,  // two figures pass each other at 30 % of the growth (close), else at half
         f = !g_gRpm || dd > far ? 0 : dd < 300 ? 256 : (far - dd) * 256 / (far - 300);
    int k = side ? 92 + (f * 124 >> 8) : 122 + (f * (i ? 108 : 0) >> 8);  // the angle's stand close together: smaller
    int vis = !close || i < 3 || (i == 3 && g_gRpm <= 3000) || dd <= 500 || dd >= 1500 ? 256 : dd < 700 ? (700 - dd) * 256 / 200 : dd > 1300 ? (dd - 1300) * 256 / 200 : 0;
    if (!vis)
      continue;
    alignas(8) const char s[2] = { (char)('0' + i), 0 };
    const Glyph *gl = glyph(kNum, (u32)s[0]);
    if (!gl)
      continue;
    int mid = ((gl->y * 2 + (int)gl->h) * k) >> 9, w = textWidth(kNum, s) * k >> 8;
    Rgb fc = gMix(gMix(Rgb{ 0, 0, 0 }, side ? (i > 3 ? Rgb{ 70, 74, 82 } : Rgb{ 88, 93, 102 }) : Rgb{ 104, 109, 118 }, vis), i >= 6 ? Rgb{ 255, 90, 70 } : i == 5 ? Rgb{ 255, 205, 50 } : kWhite, f);
    if (g_dot) {
      dotFigure(i, rpmAt(i * 1000), side, i >= 6 ? Rgb{ 255, 90, 70 } : i == 5 ? Rgb{ 255, 205, 50 } : kWhite);
      continue;
    }
    int step = (int)hud::udiv(65536u, (u32)k);
    if (side)
      textSmall(kNum, (kGFig[i][0] >> 4) - w, (kGFig[i][1] >> 4) - mid, s, fc, k, step);
    else
      textSmall(kNum, (kGFigB[i] >> 4) - w / 2 - (i == 7 ? 4 : 0), 132 - mid, s, fc, k, step);  // all on one middle
  }
  if (side)
    drawGear(234, kSongY, true);  // the corner right of it is hidden (docs/design/hud-area.md)
  else
    drawGear(10, 109, false);  // the rows from 134 on fade there
}
// the lanes' picture narrower, between the bars (rows y0 .. y1 of the screen from x 7 .. 270 into l .. r)
void squeeze(int l, int r, int y0, int y1) {
  alignas(8) static u8 row[W * 4];
  int step = (int)hud::udiv(263u << 8, (u32)(r - l));
  for (int y = y0; y < y1; y++) {
    u8 *p = g_hud + y * W * 4;
    memcpy(row, p, sizeof row);
    memset(p, 0, sizeof row);
    for (int x = l; x < r; x++) {
      int a = (7 << 8) + (x - l) * step;
      for (int c = 0; c < 4; c++)
        p[x * 4 + c] = (u8)((row[(a >> 8) * 4 + c] * (256 - (a & 255)) + row[((a >> 8) + 1) * 4 + c] * (a & 255)) >> 8);
    }
  }
}
