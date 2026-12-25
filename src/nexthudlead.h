// nexthud-aa: the floating route guidance as a car driving ahead (docs/design/turn-arrows.md): a white coupe in front of us and
// three stripes of light behind it, hot pink, blue, sky blue (all red over the limit). It never goes out:
// from 300 m it turns to the turn's side with that turn signal on and comes nearer; it straightens by as much as our car has come
// round, and swings straight over to the other side when the next turn is there. Integers only, as all of NEXTHUD's drawing.
// With lanes it drives over the lane to take, a little smaller, and its stripes come up out of that lane.
// Included by nexthud.h (patches/nexthud-15-v0.4.0-lead.patch) after fillQuadW and edge8; the pictures: tools/leadcar.py.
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
// turn: its angle (right +), 0 straight on; dm metres to it; bottom: the stripes' last row; n: how long they are, 3 or 4, with lanes 1 or 2
void leadCar(int turn, int dm, u32 now, int bottom, int n) {
  alignas(8) static int pose = 0, ppm = 312;  // the car's heading (degrees x16, right +), px a metre x16
  alignas(8) static u32 last = 0;
  alignas(8) static int over8 = 0;  // how far (of 256) the car has moved over the lane to take
  bool lanes = n < 3;
  if (lanes)
    bottom = g_roadBottom < 117 ? g_roadBottom : 117, n += 2;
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
  wP = g_nameY && lanes ? wP * 10 >> 4 : g_nameY || lanes ? wP * 13 >> 4 : wP;  // a warning: the road's name stands on the second line, the car stays under it
  u32 dt = now - last;
  last = now;
  if (dt > 1000)
    pose = want, ppm = wP, over8 = lanes ? 256 : 0, dt = 0;
  int d = want - pose, ad = d < 0 ? -d : d;
  int st = (ad * 3 > 65 * 16 ? 65 * 16 : ad * 3 < 10 * 16 ? 10 * 16 : ad * 3) * (int)dt / 1000;  // 10 .. 65 degrees a second: smooth between the course's values, one a second
  st = st ? st : 1;
  pose += ad <= st ? d : d < 0 ? -st : st;
  int e = (wP - ppm) * (int)(dt > 250 ? 250 : dt);
  ppm += e / 800 ? e / 800 : e > 0 ? 1 : e < 0 ? -1 : 0;
  int go = (int)(dt > 250 ? 250 : dt) * 256 / 600;  // there and back in 0.6 s
  over8 = lanes ? (over8 + go > 256 ? 256 : over8 + go) : (over8 - go < 0 ? 0 : over8 - go);
  g_fastUntil = now + 400;
  struct Dir { int s, c; };
  auto dir = [](int h) -> Dir {  // the sine and cosine (x1024) of h (degrees x16)
    int g = h >> 4, f = h & 15, s0 = hud::isin(g), c0 = hud::icos(g);
    Dir q = { s0 + ((hud::isin(g + 1) - s0) * f >> 4), c0 + ((hud::icos(g + 1) - c0) * f >> 4) };
    return q;
  };
  // the way behind the car, bent from its heading to straight on at our end; lengths in 1/1024 m, x right, y ahead, from the car's nose side
  int kM = (int)hud::udiv(35102u * 16u, (u32)ppm), len = n * kM;  // the same on the screen at every size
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
  int pa = pose < 0 ? -pose : pose, k = (pa * 19 + 58 * 8) / (58 * 16);
  k = k > 19 ? 19 : k;
  At c = back(2509);
  P8 t = scr(c.x, c.y);
  const int N = 24;
  alignas(8) static P8 l[N + 1], r[N + 1], l0, l1, l2;  // the way's two sides, from the car to us; l0 .. l2: a bend from the lane to take up to the car
  if (lanes) {
    P8 a = gp(g_straightU, 262), b = gp(g_straightU, 1280);
    a.x = laneX8(a.x), b.x = laneX8(b.x);
    auto on = [&](int y) -> P8 { P8 q = { a.x + (b.x - a.x) * (y * 8 - a.y) / (b.y - a.y), y * 8 }; return q; };
    const LeadPic &q = kLeadPic[k];
    int sc = ppm * 1786 >> 10, rt = (pose < 0 ? q.ox : q.w - q.ox) * sc >> 7, lt = (pose < 0 ? q.w - q.ox : q.ox) * sc >> 7;
    int lo = (g_gauge ? 38 : 18) * 8 + lt, hi = (g_gauge == 1 ? 233 : g_gauge ? 246 : 258) * 8 - rt;  // between the gauges and the turn signals
    l0 = on(100), l1 = on(82), l2 = on(g_nameY ? 80 : 74);
    l2.x += dir(pose).s * 160 / 1024;
    l2.x = l2.x > hi ? hi : l2.x < lo ? lo : l2.x;
  }
  auto mix = [&](P8 a, P8 b) -> P8 { P8 q = { a.x + ((b.x - a.x) * over8 >> 8), a.y + ((b.y - a.y) * over8 >> 8) }; return q; };
  for (int j = 0; j <= N; j++) {
    At p = back(2600 + (len + 1900 - 2600) * j / N);
    Dir w = dir(p.h);
    l[j] = scr(p.x - w.c, p.y + w.s), r[j] = scr(p.x + w.c, p.y - w.s);
    if (over8) {
      int v = j * 256 / N, u = 256 - v;
      P8 m = { (v * v * l0.x + 2 * u * v * l1.x + u * u * l2.x) >> 16, (v * v * l0.y + 2 * u * v * l1.y + u * u * l2.y) >> 16 };
      int dx = v * (l1.x - l0.x) + u * (l2.x - l1.x), dy = v * (l1.y - l0.y) + u * (l2.y - l1.y), ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
      int d = (ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8) + 1, sx = -dy * 86 / d, sy = dx * 54 / d;
      l[j] = mix(l[j], P8{ m.x - sx, m.y - sy }), r[j] = mix(r[j], P8{ m.x + sx, m.y + sy });
    }
  }
  t = over8 ? mix(t, l2) : t;
  int y1 = (l[N].y > r[N].y ? l[N].y : r[N].y) + 7 >> 3, y0 = (l[0].y < r[0].y ? l[0].y : r[0].y) >> 3;
  bool over = g_arrowCol.r == kRed.r && g_arrowCol.g == kRed.g && g_arrowCol.b == kRed.b;  // too fast: all of them red, as before
  alignas(8) const Rgb cols[3] = { { 255, 72, 156 }, { 64, 124, 255 }, { 104, 206, 255 } }, red = { 255, 30, 40 };
  for (int s = 0; s < 3; s++) {  // each stripe as one shape: no seams between its pieces
    auto at = [&](int j, int v) -> P8 {  // v: across, -1024 .. 1024
      P8 q = { l[j].x + ((r[j].x - l[j].x) * (v + 1024) >> 11), l[j].y + ((r[j].y - l[j].y) * (v + 1024) >> 11) };
      return q;
    };
    g_layerSum = true;
    layerBegin();
    for (int j = 0; j < N; j++) {
      P8 z[4];
      for (int e = 0; e < 4; e++) {  // narrower at the car
        int i = j + (e == 1 || e == 2), a = -620 + s * 440 + (e > 1 ? 360 : 0), b = -840 + s * 600 + (e > 1 ? 480 : 0);
        z[e] = at(i, a + (b - a) * i / N);
      }
      fillQuadW(z, red, 16);
    }
    g_layerOn = g_layerSum = false;
    for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < 149; y++) {
      int v = (y - y0) * 256 / (y1 - y0 + 1), f = (int)((now / 3 + (u32)v) & 255);
      f = f < 128 ? f : 255 - f;  // the light runs up to the car
      u32 a = (u32)((250 - (190 * v >> 8)) * (200 + f * 56 / 127) >> 8);
      for (int x = 7; x < 270; x++)
        if (const u8 *p = g_layer[y * W + x] ? g_hud + (y * W + x) * 4 : nullptr; p && p[0] < 100 && p[1] < 100 && p[2] < 100)  // the lanes' arrows, in any road colour, stay on top
          blend256(x, y, over ? red : cols[s], a * g_layer[y * W + x] >> 4);
    }
  }
  bool on = turn && now % 700u < 380u && g_turned * 5 < at * 4;  // its turn signal, until the turn is nearly made
  leadCarPic(kLeadPic[k], t.x, t.y, ppm * 1786 >> 10, pose < 0, on ? turn > 0 ? 1 : -1 : 0);
}
