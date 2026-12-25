// nexthud-aa: the floating route guidance as a car driving ahead (docs/design/turn-arrows.md): a white coupe in front of us and glass
// arrowheads running up to it, hot pink next to it, then blue, sky blue nearest to us (all red over the limit). It never goes out:
// from 300 m it turns to the turn's side with that turn signal on and comes nearer; it straightens by as much as our car has come
// round, and swings straight over to the other side when the next turn is there. Integers only, as all of NEXTHUD's drawing.
// Included by nexthud.h (patches/nexthud-z-zlead.patch) after fillQuadW and edge8; the pictures: tools/leadcar.py.
#include "nexthudleadpic.h"
alignas(8) int g_turned = 0;  // how far (degrees) our car has come round the held turn (ownUpdate's hold)
// the picture p, its tail's middle on the ground at x8, y8 (1/8 px), sc: x1024 of its own size, area-averaged; blink: the lamp in amber
// (1 right, -1 left as seen, 0 none)
void leadCarPic(const LeadPic &p, int x8, int y8, int sc, bool mirror, int blink, const Rgb *from = kLeadPal) {
  alignas(8) static Rgb pal[16];
  for (int i = 0; i < 16; i++)
    pal[i] = from[i];
  if (blink) {
    int o = (blink > 0) != mirror ? 10 : 13;
    pal[o] = { 78, 34, 4 }, pal[o + 1] = { 190, 104, 14 }, pal[o + 2] = { 255, 176, 34 };
  }
  int step = (int)hud::udiv(1024u * 64u, (u32)sc);  // picture px (1/64) per screen px
  int x0 = (x8 - (p.ox * sc * 8 >> 10)) >> 3, x1 = (x8 + ((p.w - p.ox) * sc * 8 >> 10) >> 3) + 1;
  if (mirror)
    x0 = (x8 - ((p.w - p.ox) * sc * 8 >> 10)) >> 3, x1 = (x8 + (p.ox * sc * 8 >> 10) >> 3) + 1;
  int y0 = (y8 - (p.oy * sc * 8 >> 10)) >> 3, y1 = (y8 + ((p.h - p.oy) * sc * 8 >> 10) >> 3) + 1, stride = (p.w + 1) >> 1;
  for (int y = y0; y <= y1; y++) {
    int v0 = p.oy * 64 + ((y * 8 - y8) * step >> 3), v1 = v0 + step;
    v0 = v0 < 0 ? 0 : v0, v1 = v1 > p.h * 64 ? p.h * 64 : v1;
    if (v0 >= v1)
      continue;
    for (int x = x0; x <= x1; x++) {
      int d = (x * 8 - x8) * step >> 3, u0 = p.ox * 64 + (mirror ? -d - step : d), u1 = u0 + step;
      u0 = u0 < 0 ? 0 : u0, u1 = u1 > p.w * 64 ? p.w * 64 : u1;
      if (u0 >= u1)
        continue;
      u32 r = 0, g = 0, b = 0, cov = 0;
      for (int v = v0 >> 6; v << 6 < v1; v++) {
        int a = v << 6 < v0 ? v0 : v << 6, e = (v + 1) << 6 > v1 ? v1 : (v + 1) << 6;
        const u8 *row = p.px + v * stride;
        for (int u = u0 >> 6; u << 6 < u1; u++) {
          int i = u & 1 ? row[u >> 1] & 15 : row[u >> 1] >> 4;
          if (!i)
            continue;
          int c = u << 6 < u0 ? u0 : u << 6, f = (u + 1) << 6 > u1 ? u1 : (u + 1) << 6;
          u32 w = (u32)((e - a) * (f - c)) >> 4;
          r += pal[i].r * w, g += pal[i].g * w, b += pal[i].b * w, cov += w;
        }
      }
      if (!cov)
        continue;
      Rgb o = { (u8)hud::udiv(r, cov), (u8)hud::udiv(g, cov), (u8)hud::udiv(b, cov) };
      blend256(x, y, o, hud::udiv(cov * 256u, (u32)(step * step) >> 4));
    }
  }
}
// turn: its angle (right +), 0 straight on; dm metres to it; bottom: the last row for the arrowheads; n: how many places for them
void leadCar(int turn, int dm, u32 now, int bottom, int n) {
  alignas(8) static int pose = 0, ppm = 312;  // the car's heading (degrees x16, right +), px a metre x16
  alignas(8) static u32 last = 0;
  int want = 0, wP = 312, at = turn < 0 ? -turn : turn;
  if (turn) {
    int nq = 300 - (dm > 300 ? 300 : dm < 0 ? 0 : dm), a = at < 30 ? 30 : at > 90 ? 90 : at;
    int left = at - g_turned;
    left = left < 0 ? 0 : left;
    want = (34 * 16 + (nq > 240 ? 240 : nq) * 28 * 16 / 240) * (60 + a) / 150;  // 34 degrees far off .. 62 near a right angle; less for a slight turn
    want = (int)hud::udiv((u32)(want * left), (u32)at);
    want = turn < 0 ? -want : want;
    wP = 264 + (nq * nq / 300) * 112 / 300;  // smaller far off, growing faster near the turn
  }
  extern int g_nameY;
  wP = g_nameY ? wP * 13 >> 4 : wP;  // a warning: the road's name stands on the second line, the car stays under it
  u32 dt = now - last;
  last = now;
  if (dt > 1000)
    pose = want, ppm = wP, dt = 0;
  int d = want - pose, ad = d < 0 ? -d : d;
  int st = (ad * 3 > 65 * 16 ? 65 * 16 : ad * 3 < 10 * 16 ? 10 * 16 : ad * 3) * (int)dt / 1000;  // 10 .. 65 degrees a second: smooth between the course's values, one a second
  st = st ? st : 1;
  pose += ad <= st ? d : d < 0 ? -st : st;
  int e = (wP - ppm) * (int)(dt > 250 ? 250 : dt);
  ppm += e / 800 ? e / 800 : e > 0 ? 1 : e < 0 ? -1 : 0;
  g_fastUntil = now + 400;
  struct Dir { int s, c; };
  auto dir = [](int h) -> Dir {  // the sine and cosine (x1024) of h (degrees x16)
    int g = h >> 4, f = h & 15, s0 = hud::isin(g), c0 = hud::icos(g);
    Dir q = { s0 + ((hud::isin(g + 1) - s0) * f >> 4), c0 + ((hud::icos(g + 1) - c0) * f >> 4) };
    return q;
  };
  // the way behind the car, bent from its heading to straight on at our end; lengths in 1/1024 m, x right, y ahead, from the car's nose side
  int kM = (int)hud::udiv(35102u * 16u, (u32)ppm), len = n * kM;  // kM: from one arrowhead to the next, the same on the screen at every size
  struct At { int x, y, h; };
  auto back = [&](int q) -> At {
    At p = { 0, 0, 0 };
    int turnPer = (int)hud::udiv((u32)q << 10, (u32)len);  // q of the whole way, x1024
    for (int j = 0; j < 12; j++) {
      Dir w = dir(pose - (pose * ((2 * j + 1) * turnPer / 24) >> 10));
      p.x -= w.s * q / 12 >> 10, p.y -= w.c * q / 12 >> 10;
    }
    p.h = pose - (pose * turnPer >> 10);
    return p;
  };
  At end = back(len + 1946);
  int ox = (W / 2 + g_chevDx) * 8;
  auto scr = [&](int x, int y) -> P8 {
    int dy = y - end.y, k = 1024 - (dy * 46 >> 10);
    P8 q = { ox + (((x - end.x) * ppm >> 11) * k >> 10), bottom * 8 - (((dy * ppm >> 11) * 350 >> 10) * k >> 10) };
    return q;
  };
  bool over = g_arrowCol.r == kRed.r && g_arrowCol.g == kRed.g && g_arrowCol.b == kRed.b;  // too fast: all of them red, as before
  alignas(8) const Rgb cols[3] = { { 255, 72, 156 }, { 64, 124, 255 }, { 104, 206, 255 } }, red = { 255, 30, 40 };
  int ph = (int)(now % 1000u) * kM / 1000;
  for (int j = n; j >= 0; j--) {  // the arrowheads, the nearest to us first
    int q = 3789 + j * kM - ph, from = q - 3277, to = len + 1997 - q;
    if (from <= 0 || to <= 0)
      continue;
    int f = (int)hud::udiv((u32)from << 10, (u32)(len - 1946 > 512 ? len - 1946 : 512));
    f = f > 1024 ? 1024 : f;
    u32 a = (u32)((from < 461 ? from * 256 / 461 : 256) * (to < 819 ? to * 256 / 819 : 256) >> 8);
    a = a * (u32)(1024 - f * 184 / 1024) >> 10;
    int i = f >= 512 ? 1 : 0, m = (f * 2 - i * 1024 - 430) * 256 / 307;
    m = m < 0 ? 0 : m > 256 ? 256 : m;
    Rgb c0 = cols[i], c1 = cols[i + 1];
    Rgb c = { (u8)(c0.r + ((c1.r - c0.r) * m >> 8)), (u8)(c0.g + ((c1.g - c0.g) * m >> 8)), (u8)(c0.b + ((c1.b - c0.b) * m >> 8)) };
    c = over ? red : c;
    Rgb rim = { (u8)((c.r * 90 >> 8) + 165), (u8)((c.g * 90 >> 8) + 165), (u8)((c.b * 90 >> 8) + 165) };
    At p = back(q);
    Dir w = dir(p.h);
    auto pt = [&](int u, int v) -> P8 { return scr(p.x + ((w.s * u + w.c * v) >> 10), p.y + ((w.c * u - w.s * v) >> 10)); };  // u ahead, v to the right
    P8 o[3] = { pt(-742, -881), pt(742, 0), pt(-742, 881) }, in[3] = { pt(-1480, -819), pt(-84, 0), pt(-1480, 819) };
    auto mid = [](P8 s, P8 t, int k) -> P8 { P8 r = { s.x + ((t.x - s.x) * k >> 8), s.y + ((t.y - s.y) * k >> 8) }; return r; };
    P8 g[3] = { mid(o[0], in[0], 128), mid(o[1], in[1], 128), mid(o[2], in[2], 128) };
    for (int s = 0; s < 2; s++) {  // its glow
      edge8(g[s], g[s + 1], 44, c, a * 24 >> 12);
      edge8(g[s], g[s + 1], 28, c, a * 48 >> 12);
    }
    for (int k = 0; k < 4; k++)  // the glass: bright in front, darker to the back
      for (int s = 0; s < 2; s++) {
        P8 z[4] = { mid(o[s], in[s], k * 64), mid(o[s + 1], in[s + 1], k * 64), mid(o[s + 1], in[s + 1], k * 64 + 64), mid(o[s], in[s], k * 64 + 64) };
        fillQuadW(z, c, a * (u32)(15 - k * 3) >> 8);
      }
    for (int s = 0; s < 2; s++)
      edge8(o[s], o[s + 1], 6, rim, a >> 4);
  }
  int pa = pose < 0 ? -pose : pose, k = (pa * 19 + 58 * 8) / (58 * 16);
  k = k > 19 ? 19 : k;
  bool on = turn && now % 700u < 380u && g_turned * 5 < at * 4;  // its turn signal, until the turn is nearly made
  At c = back(2509);
  P8 t = scr(c.x, c.y);
  leadCarPic(kLeadPic[k], t.x, t.y, ppm * 1786 >> 10, pose < 0, on ? turn > 0 ? 1 : -1 : 0);
}
