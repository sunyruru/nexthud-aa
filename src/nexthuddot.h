// nexthud-aa: the dot theme (nexthud_theme 9, "거리의싸움꾼"): the basic theme's rules (g_theme 0) in large dots. Driving: a brawler and
// a nameless 90s car, a blow every 10 s until it is a wreck and its owner weeps, then a new one; a route: the basic road in 3 px dots.
// The pictures: nexthuddotpic.h (tools/dots.py). Included by nexthud.h (patches/nexthud-z-dot.patch). docs/design/dot-theme.md
// Whole numbers only and no division by a variable.
#pragma once
#include "nexthuddotpic.h"

extern int g_gRpm;  // nexthudgauge.h
int rpmAt(int rpm);

alignas(8) const Rgb kDotGreen = { 90, 226, 90 }, kDotYel = { 255, 214, 60 }, kDotOr = { 255, 140, 40 }, kDotRed = { 232, 50, 40 }, kDotGrey = { 120, 124, 136 }, kBlack = { 0, 0, 0 };
inline Rgb dotDim(Rgb c, int k) { return Rgb{ (u8)(c.r * k >> 8), (u8)(c.g * k >> 8), (u8)(c.b * k >> 8) }; }
// ---- the figures, 7 dots high, a dot k px -------------------------------------------------------------------------------------------
const DotCh *dotCh(char c) {
  for (const DotCh &d : kDotCh)
    if (d.c == (c == ',' ? '.' : c))
      return &d;
  return 0;
}
int dotWidth(const char *s, int k) {  // 0: a letter it has not
  int w = 0;
  for (; *s; s++) {
    const DotCh *d = dotCh(*s);
    if (!d)
      return 0;
    w += (d->n + 1) * k;
  }
  return w;
}
int dotText(int x, int y, const char *s, int k, Rgb c, Rgb low) {  // low: its lower half
  int x0 = x;
  for (; *s; s++) {
    const DotCh *d = dotCh(*s);
    if (!d)
      continue;
    for (int j = 0; j < 7; j++)
      for (int i = 0; i < d->n; i++)
        if (d->r[j] >> (4 - i) & 1)
          rect(x + i * k, y + j * k, x + i * k + k + (k > 1), y + j * k + k, j < 4 ? c : low);
    x += (d->n + 1) * k;
  }
  return x - x0;
}
void dotCells(int x0, int y0, int x1, int y1, Rgb c) {  // what is drawn there again in 2 px dots of c
  for (int y = y0 < 0 ? 0 : y0; y < y1; y += 2)
    for (int x = x0 < 7 ? 7 : x0; x < x1; x += 2) {
      int n = 0;
      for (int k = 0; k < 4; k++) {
        const u8 *p = g_hud + ((y + (k >> 1)) * W + x + (k & 1)) * 4;
        n += p[0] > 60 || p[1] > 60 || p[2] > 60;
      }
      rect(x, y, x + 2, y + 2, n >= 2 ? c : kBlack);
    }
}
// ---- the road, after it is drawn ----------------------------------------------------------------------------------------------------
alignas(8) bool g_arrText = false;  // the arrival's word lies there: the letters stay whole
void dotRoad(const State &st) {
  if (!g_dot || g_routeArrow == 2)
    return;
  alignas(8) static const Rgb kC[3][5] = { { { 0, 0, 0 }, { 18, 64, 120 }, { 28, 128, 200 }, { 70, 206, 246 }, { 190, 250, 255 } },
                                           { { 0, 0, 0 }, { 90, 16, 16 }, { 170, 34, 30 }, { 240, 70, 50 }, { 255, 190, 160 } },
                                           { { 0, 0, 0 }, { 60, 62, 72 }, { 110, 112, 124 }, { 170, 172, 184 }, { 240, 240, 240 } } };
  alignas(8) static const u8 kB[4] = { 2, 10, 14, 6 };  // a chequer between two steps
  const int n = st.nl > 0 || st.type == 10 || st.type == 12 || st.type == 24 || st.type == 25 || st.type == 27 ? 2 : 3;  // finer: the lanes' arrows, the arrival's car
  int top = g_arrText ? 56 : 40;
  g_arrText = false;
  for (int j = 0, y = top; y + n - 1 <= g_roadBottom; j++, y += n)
    for (int i = 0, x = 6; x < 270; i++, x += n) {
      int r = 0, g = 0, b = 0;
      for (int v = 0; v < n; v++)
        for (int u = 0; u < n; u++) {
          const u8 *p = g_hud + ((y + v) * W + x + u) * 4;
          b += p[0], g += p[1], r += p[2];
        }
      int hi = r > g ? r : g, lo = r < g ? r : g;
      hi = b > hi ? b : hi, lo = b < lo ? b : lo;
      int q = (kDotLv[n == 2 ? hi >> 2 : hi / 9] + kB[(j & 1) * 2 + (i & 1)]) >> 4;
      rect(x, y, x + n, y + n, kC[(hi - lo) * 5 < hi ? 2 : r > b ? 1 : 0][q > 4 ? 4 : q]);
    }
}
// ---- the gauges, as a fighting game's energy ----------------------------------------------------------------------------------------
Rgb dotStep(int pos) { return pos < 1840 ? kDotGreen : pos < 3150 ? kDotYel : pos < 3600 ? kDotOr : kDotRed; }  // pos 0 .. 4095
const int kDotFoot = 116;  // the standing ones' foot; 11 blocks high, under the road's name and the next guidance
inline int dotColY(int pos) { return kDotFoot - 5 - pos * 64 / 4095; }
// gBar's kinds: 0, 2 the way left (standing at the left, going down), 1 the engine speed standing at the right, 3 along the bottom
void dotBar(int kind, int head, int hot, int lv, bool turn, bool lamp) {
  alignas(8) const Rgb frame = { 236, 236, 236 }, amber = { 255, 150, 24 };
  Rgb f = hot == 3 ? dotDim(kDotRed, lv) : turn || lamp ? (g_blinkLit ? amber : lamp ? dotDim(amber, 90) : frame) : frame;
  bool way = kind != 1 && kind != 3;
  int full = way ? (head < 0 ? 4095 : 4095 - head) : head;
  auto col = [&](int pos) {
    Rgb c = hot >= 2 ? dotDim(kDotRed, lv) : way ? (pos < 820 ? kDotRed : pos < 1640 ? kDotYel : kDotGreen) : dotStep(pos);
    return pos <= full || (way && pos < 400) ? c : dotDim(dotStep(way ? 0 : pos), 40);
  };
  if (kind == 3) {
    rect(52, 113, 242, 126, f);  // the corner right of it is hidden (docs/design/hud-area.md)
    rect(54, 115, 240, 124, kBlack);
    for (int i = 0; i < 26; i++) {
      int x = 56 + i * 7;
      rect(x, 117, x + 6, 122, col((i * 2 + 1) * 4095 / 52));
    }
    return;
  }
  int x = kind == 1 || lamp ? 257 : 8, n = 11, top = kDotFoot - n * 6 - 6;
  rect(x, top, x + 12, kDotFoot, f);
  rect(x + 2, top + 2, x + 10, kDotFoot - 2, kBlack);
  for (int i = 0; i < n; i++) {
    int y = kDotFoot - 8 - i * 6;
    if (!lamp || g_blinkLit)
      rect(x + 4, y, x + 8, y + 4, lamp ? amber : col((i * 2 + 1) * 186));
  }
}
void dotFigure(int i, int pos, bool side, Rgb c) {  // the engine speed's figure i at its place
  alignas(8) const char s[2] = { (char)('0' + i), 0 };
  int k = i && i == (g_gRpm + 500) / 1000 ? 2 : 1, w = 5 * k;  // the nearest one large, always (by f none was between two)
  if (side && k == 1) {  // no room for all of them, nor beside the large one
    int gap = dotColY(pos) - dotColY(rpmAt((g_gRpm + 500) / 1000 * 1000));
    if (i == 4 || i == 6 || (g_gRpm && gap < 12 && gap > -12))
      return;
  }
  c = k == 2 ? c : kDotGrey;
  if (side)
    dotText(254 - w, dotColY(pos) - 7 * k / 2, s, k, c, c);
  else
    dotText(56 + pos * 182 / 4095 - w / 2 - (i == 7 ? 2 : 0), k == 2 ? 127 : 130, s, k, c, c);
}
// ---- driving ------------------------------------------------------------------------------------------------------------------------
void dotPic(const DotPic &p, int x, int y) {  // x, y: in dots of 2 px
  const u8 *d = p.d;
  int kind = modeKind(g_driveMode), n = 0, v = 0;
  for (int j = 0; j < p.h; j++)
    for (int i = 0; i < p.w; i++) {
      if (!n)
        n = d[0], v = d[1], d += 2;
      n--;
      if (!v)
        continue;
      Rgb c = kDotPal[v & 63];
      int l = v >> 6, b = v & 63;
      if (l == 3 && g_lampRed)
        c = g_lampGreen ? kDotGreen : kDotRed;
      else if (l == 3 && g_lights)
        c = Rgb{ 255, 250, 214 };
      else if ((l == 1 || l == 2) && g_blinkLit && (g_turnNow == 3 || g_turnNow == l))
        c = kDotYel;
      else if (b <= 5 && kind == 1)  // sport: the car red; eco: blue
        c = Rgb{ c.b, (u8)(c.b * 60 >> 8), (u8)(c.b * 52 >> 8) };
      else if (b <= 5 && kind == 2)
        c = Rgb{ (u8)(c.b * 90 >> 8), (u8)(c.b * 180 >> 8), c.b };
      int px = (x + p.x + i) * 2, py = (y + p.y + j) * 2;
      rect(px, py, px + 2, py + 2, c);
    }
}
void dotScene(u32 now) {
  alignas(8) static const DotPic *const kCar[5] = { &kDotCar0, &kDotCar1, &kDotCar2, &kDotCar3, &kDotCar4 };
  alignas(8) static const DotPic *const kOwn[5] = { &kDotOwner0, &kDotOwner1, &kDotOwner2, &kDotOwner3, &kDotOwner4 };
  u32 c = now % 50000u, u = c % 10000u;
  int s = (int)(c / 10000u), fx = g_gauge == 1 ? 14 : 24, cx = g_gauge == 1 ? 29 : 46, G = 45;  // beside the standing gauge: closer together
  bool blow = s && u < 900, hit = blow && u >= 200 && u < 450;
  if (u < 900 || u > 9300)
    g_fastUntil = now + 200;  // the blow smooth; between two only a slow breath
  for (int x = 5; x < 134; x++) {
    if (!(x / 3 & 1))
      rect(x * 2, G * 2, x * 2 + 2, G * 2 + 2, Rgb{ 96, 70, 60 });
    if (x % 4 == 3)
      rect(x * 2, G * 2 + 2, x * 2 + 2, G * 2 + 4, Rgb{ 70, 50, 44 });
  }
  dotPic(*kCar[blow && u < 200 ? s - 1 : s], cx + (hit ? ((u / 80) & 1 ? 1 : -1) : 0), 6);
  if (s >= 3)
    for (int k = 0; k < 3; k++) {  // smoke
      int q = (int)((now / 400 + (u32)k * 3) % 9u), r = 2 + q / 3, v = 150 - q * 11;
      for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
          if (x * x + y * y <= r * r + 1) {
            int px = (cx + 50 + k * 4 + q / 2 + x) * 2, py = (7 - q * 2 + y) * 2;
            rect(px, py, px + 2, py + 2, Rgb{ (u8)v, (u8)v, (u8)(v + 8) });
          }
    }
  if (s == 4 && u >= 4000)
    dotPic(*kOwn[now / 400 % 5u], fx, G);
  else if (blow)
    dotPic(s & 1 ? kDotPunch : kDotKick, fx + (s & 1 ? 2 : 0), G);
  else
    dotPic(s == 4 ? kDotWin : now / 500 & 1 ? kDotIdleB : kDotIdleA, fx, G);
  if (hit)
    dotPic((u / 80) & 1 ? kDotSparkB : kDotSparkA, fx + (s & 1 ? 28 : 25), s & 1 ? 23 : 21);
  if (s == 4 && u >= 450 && u < 4000 && u / 400 % 4u != 3) {
    for (int y = 0; y < 30; y++)
      for (int x = cx * 2 + 12; x < cx * 2 + 78; x++)
        blend(x, y, kBlack, 16);
    dotText(cx * 2 + 26, 8, "K.O.", 3, kDotYel, kDotOr);  // the rows 0 .. 4 are hidden
  }
}
