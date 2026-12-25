// nexthud-aa: the cyberpunk theme's looks (menu: HUD theme > Cyberpunk look, nexthud_neon_style): 0 lightning, 1 hologram, 2 flames,
// 3 the city at night, drawn over NEXTHUD's own screens; 4 is NEXTHUD's neon theme with a car of its own (neonCar). Included by nexthud.h
// (patches/nexthud-09-v0.2.11-cyber.patch). docs/design/cyberpunk.md. Whole numbers only and no division by a variable but hud::udiv, as nexthud.h.
#pragma once

alignas(8) int g_cyber = 0;     // 0 not on (another theme, or neon), 1 lightning, 2 hologram, 3 flames, 4 the city at night
alignas(8) int g_cyK = 215;     // the car's size (of 256): room round it for the effects
alignas(8) int g_cyMid = 138;   // the road's middle at the horizon: its lights' colours left and right of it
alignas(8) u32 g_cyA = 256;     // the arrow being drawn: its strength in the running light
alignas(8) u32 g_cyFrom = 0;    // the greeting's end: the car settles from its full size
extern int g_roadX, g_roadBottom, g_chevDx, g_chevF[2], g_chevLean;
extern Rgb g_arrowCol;
bool neonOwn() { return g_theme == 1 && !g_cyber; }  // NEXTHUD's own neon look; its car: neonCar
alignas(8) int g_neonView = 0;    // neonCar's: 1 the front with its lamps, 2 the rear with its lamps, 0 neither (it drives in or turns)
alignas(8) u32 g_neonE = 256;     // its headlights' strength (the greeting's flash)

alignas(8) const Rgb kCyTeal = { 30, 255, 214 }, kCyMag = { 255, 50, 190 }, kCyOr = { 255, 120, 30 }, kCyYel = { 255, 214, 40 }, kCyWh = { 255, 255, 255 },
                     kCyPu = { 165, 75, 255 }, kCyBlue = { 60, 140, 235 }, kCySky = { 110, 200, 255 }, kCyCyan = { 60, 225, 255 }, kCyGreen = { 70, 255, 120 };
void cyberSet(u32 theme, u32 style) {  // style: the value kept, 0 .. 4 (above); the menu's order is its own (cpm.cpp); the neon colours NEXTHUD's own drawings use, by the look
  alignas(8) static const Rgb kC[5][3] = { { { 255, 60, 200 }, { 40, 240, 255 }, { 150, 70, 255 } },  // NEXTHUD's: pink, cyan, violet
                                           { kCyMag, kCyTeal, { 20, 170, 143 } }, { kCyMag, kCyCyan, kCyPu }, { { 255, 36, 150 }, { 255, 92, 40 }, kCyPu }, { kCyMag, kCyOr, kCyPu } };
  g_cyber = theme == 1 && style < 4 ? (int)style + 1 : 0;
  kNeonPink = kC[g_cyber][0], kNeonCyan = kC[g_cyber][1], kNeonViolet = kC[g_cyber][2];
}

// --- colours by the place
Rgb cyRamp(const Rgb *c, int n, int t) {  // t 0 .. 256 over n colours
  t = (t < 0 ? 0 : t > 256 ? 256 : t) * (n - 1);
  int i = t >> 8;
  if (i > n - 2)
    i = n - 2;
  int f = t - (i << 8);
  return { (u8)((c[i].r * (256 - f) + c[i + 1].r * f) >> 8), (u8)((c[i].g * (256 - f) + c[i + 1].g * f) >> 8), (u8)((c[i].b * (256 - f) + c[i + 1].b * f) >> 8) };
}
inline Rgb cyMix(Rgb a, Rgb b, u32 f) {  // f of 256: b
  return { (u8)((a.r * (256 - f) + b.r * f) >> 8), (u8)((a.g * (256 - f) + b.g * f) >> 8), (u8)((a.b * (256 - f) + b.b * f) >> 8) };
}
Rgb cyHolo(int u) {  // every colour round, u of 256, running with the time (4 s)
  alignas(8) static const Rgb k[6] = { { 70, 240, 235 }, { 120, 190, 255 }, { 200, 140, 255 }, { 255, 120, 215 }, { 255, 205, 135 }, { 70, 240, 235 } };
  return cyRamp(k, 6, (u - (int)((g_now % 4000u) * 256u / 4000u)) & 255);
}
inline int cyDrift() { return (hud::isin((int)(g_now % 4000u) * 360 / 4000) >> 8) * 2; }  // the hologram's colours sway; in steps, so that the car kept is drawn anew 4 times a second at most
Rgb cyCarCol(int x, int y) {  // the car's lines; x from its middle
  alignas(8) static const Rgb kB[4] = { { 90, 240, 240 }, { 130, 160, 255 }, { 215, 130, 255 }, { 255, 160, 200 } }, kC[4] = { { 255, 92, 40 }, { 255, 48, 110 }, { 255, 44, 180 }, { 180, 90, 255 } };
  int u = (x + 54) * 606 >> 8;
  if (g_cyber == 1)  // silver, its colour in the glow only (the driver, 2026-12-24: the teal was too strong)
    return { 205, 226, 232 };
  if (g_cyber == 5) {  // the neon look's: a dimmed blue, the ground's pink on its lower part
    int t = (y - 72) * 9;
    return cyMix(Rgb{ 62, 106, 182 }, Rgb{ 255, 70, 185 }, (u32)(t < 0 ? 0 : t > 150 ? 150 : t));
  }
  if (g_cyber == 2)
    return cyRamp(kB, 4, 8 + (u * 240 >> 8) + cyDrift());
  if (g_cyber == 3)
    return cyRamp(kC, 4, (90 - y) * 874 >> 8);
  return { 208, 212, 228 };  // the city: silver too
}
Rgb cyWetCol(int x) {  // the city: its colours on the wet road under the car
  alignas(8) static const Rgb kL[4] = { kCyMag, kCyOr, kCyOr, kCyMag };
  return cyRamp(kL, 4, (x + 54) * 606 >> 8);
}
Rgb cyRoadCol(int x, int y) {
  alignas(8) static const Rgb kC[3] = { { 255, 92, 40 }, { 255, 36, 150 }, { 175, 95, 255 } }, kL[2] = { kCyOr, kCyYel }, kR[2] = { kCyMag, kCyPu };
  if (g_cyber == 1)
    return kCyTeal;
  if (g_cyber == 2)
    return cyHolo((117 - y) * 4);
  if (g_cyber == 3)
    return cyRamp(kC, 3, (117 - y) * 9);
  // the city: lights running along the lines, orange on the left, magenta to violet on the right
  int s = hud::isin((int)((y * 14 + (x < g_cyMid ? 0 : 90) + 360000 - (int)(g_now % 3000u) * 360 / 1500) % 360));
  return cyMix(Rgb{ 0, 0, 0 }, cyRamp(x < g_cyMid ? kL : kR, 2, (y - 84) * 8), (u32)(130 + (s > 0 ? s * 126 >> 10 : 0)));
}

// --- drawing: light over what is there (the brighter of the two), so that lines may cross
inline void cyLit(int x, int y, Rgb c, u32 a) {  // a of 256
  if (x < 7 || y < 0 || x > 269 || y > 148 || x < g_clipL || x >= g_clipR)
    return;
  a = a > 256 ? 256 : a;
  u8 *p = g_hud + (y * W + x) * 4;
  u32 b = c.b * a >> 8, g = c.g * a >> 8, r = c.r * a >> 8;
  p[0] = p[0] > b ? p[0] : (u8)b, p[1] = p[1] > g ? p[1] : (u8)g, p[2] = p[2] > r ? p[2] : (u8)r;
}
struct CyPen {
  int hw, glow;  // half its width (1/8 px), the glow round it (px)
  u32 a, ga;     // their strengths (of 256)
  int kind;      // the colour: 0 c, 1 cyHolo by the place, 2 the flames' by the row, 3 the road's, out of the dark from row 86
  Rgb c;
};
void cyLine(P8 a, P8 b, const CyPen &p) {  // 1/8 px
  int dx = b.x - a.x, dy = b.y - a.y, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
  bool st = ay > ax;  // steep: a pixel row at a time, else a column
  if (st ? dy < 0 : dx < 0) {
    P8 t = a;
    a = b, b = t;
  }
  int mj = st ? ay : ax, mn = st ? ax : ay, m0 = st ? a.y : a.x, n0 = st ? a.x : a.y, nd = st ? b.x - a.x : b.y - a.y;
  if (mj < 1)
    return;
  int slope = (int)hud::udiv((u32)mn << 10, (u32)mj), cs = (int)hud::udiv((u32)mj << 8, (u32)(mj + (mn * 3 >> 3)));  // cs: across the line
  slope = nd < 0 ? -slope : slope;
  int gl = p.glow * 8, ext = (int)hud::udiv((u32)(p.hw + gl + 8) * 32, (u32)cs) + 1;
  u32 inv = gl ? hud::udiv(1u << 16, (u32)(gl * gl)) : 0;
  int s0 = (m0 + 3) >> 3, s1 = (m0 + mj + 3) >> 3;  // the pixels whose middle lies on it, at least one
  if (s1 <= s0)
    s1 = s0 + 1;
  for (int m = s0; m < s1; m++) {
    int n = n0 + (int)((long long)(m * 8 + 4 - m0) * slope >> 10), c0 = n >> 3;
    for (int q = c0 - ext; q <= c0 + ext; q++) {
      int d = q * 8 + 4 - n;
      d = (d < 0 ? -d : d) * cs >> 8;
      u32 v = d <= p.hw - 4 ? 256u : d < p.hw + 4 ? (u32)(p.hw + 4 - d) * 32 : 0u;
      v = v * p.a >> 8;
      if (d < p.hw + gl) {
        u32 t = (u32)(p.hw + gl - d), g = d <= p.hw ? p.ga : (t * t * inv >> 8) * p.ga >> 8;
        v = v > g ? v : g;
      }
      if (v < 6)
        continue;
      int x = st ? q : m, y = st ? m : q;
      alignas(8) static const Rgb kF[3] = { { 255, 92, 40 }, { 255, 36, 150 }, { 175, 95, 255 } };
      cyLit(x, y, p.kind == 1 ? cyHolo((x * 312 + y * 252) >> 8) : p.kind == 2 ? cyRamp(kF, 3, (84 - y) * 7) : p.kind == 3 ? cyRoadCol(x, y) : p.c, p.kind == 3 && y < 98 ? v * (u32)(y < 86 ? 0 : (y - 86) * 21) >> 8 : v);
    }
  }
}
inline u32 cyRnd(u32 &s) {
  s ^= s << 13, s ^= s >> 17, s ^= s << 5;
  return s;
}
inline int cyRnds(u32 &s) { return (int)(cyRnd(s) >> 9 & 511) + (int)(cyRnd(s) >> 9 & 511) - 511; }  // -511 .. 511, mostly small
inline u32 cySeed(u32 a, u32 b) { return (a * 2654435761u ^ (b + 77u) * 1597334677u) | 1u; }
void cyBolt(u32 &s, P8 a, P8 b, int amp, u32 k) {  // a lightning from a to b; amp: how far off the straight way (1/8 px)
  alignas(8) P8 p[9];
  p[0] = a, p[8] = b;
  for (int st = 8; st > 1; st >>= 1, amp = amp * 9 >> 4)
    for (int i = 0; i < 8; i += st)
      p[i + (st >> 1)] = { ((p[i].x + p[i + st].x) >> 1) + (cyRnds(s) * amp >> 8), ((p[i].y + p[i + st].y) >> 1) + (cyRnds(s) * amp >> 8) };
  for (int i = 0; i < 8; i++)
    cyLine(p[i], p[i + 1], CyPen{ 5, 3, k, k * 110 >> 8, 0, { 255, 130, 220 } });
}

// a flash of lightning from a to b with two branches; amp: how far off the straight way (1/8 px), w: half its width
void cyFlash(u32 &s, P8 a, P8 b, int amp, u32 k, int w) {
  int side = s >> 9 & 1 ? 1 : -1;
  alignas(8) P8 p[17];
  p[0] = a, p[16] = b;
  for (int st = 16; st > 1; st >>= 1, amp = amp * 9 >> 4)
    for (int i = 0; i < 16; i += st)
      p[i + (st >> 1)] = { ((p[i].x + p[i + st].x) >> 1) + (cyRnds(s) * amp >> 8), ((p[i].y + p[i + st].y) >> 1) + (cyRnds(s) * amp >> 10) };
  for (int i = 0; i < 32; i++)  // a violet glow, then the white core
    cyLine(p[i & 15], p[(i & 15) + 1], i < 16 ? CyPen{ w, 6, k, k * 150 >> 8, 0, { 150, 70, 255 } } : CyPen{ w, 1, k, k >> 1, 0, { 240, 228, 255 } });
  if (w > 5)
    for (int j = 5; j <= 10; j += 5, side = -side)
      cyFlash(s, p[j], P8{ p[j].x + side * (130 + (int)(cyRnd(s) >> 9 & 63)), p[j].y + 170 }, amp + 26, k * 150 >> 8, 4);
}
// --- the glow: strands of light that flow out of it, waving wider towards their ends; not a fire (the driver, 2026-12-25)
alignas(8) const Rgb kGlow[12] = { { 255, 120, 200 }, { 255, 36, 150 }, { 255, 40, 170 }, { 235, 50, 220 },  // hot pink, from a strand's root to its end
                                  { 245, 120, 255 }, { 190, 70, 255 }, { 150, 70, 255 }, { 110, 80, 255 },  // violet
                                  { 255, 150, 90 }, { 255, 84, 30 }, { 255, 64, 40 }, { 255, 40, 90 } };  // red towards orange
struct CyStrand {
  short x, y, bx, by, ex, ey, vi;  // its root, the bend and its end (px); vi: its colour (kGlow)
};
void cyGlow(int x8, int y8, int r, int g, Rgb c, u32 k) {  // a round light: r its core, g its halo's end (1/8 px)
  int r2 = r * r, g2 = g * g;
  u32 in = hud::udiv(70u << 12, (u32)r2), out = hud::udiv(1u << 20, (u32)(g2 - r2));
  for (int y = (y8 - g) >> 3; y <= (y8 + g) >> 3; y++)
    for (int x = (x8 - g) >> 3; x <= (x8 + g) >> 3; x++) {
      int dx = x * 8 + 4 - x8, dy = y * 8 + 4 - y8, d = dx * dx + dy * dy;
      if (d >= g2)
        continue;
      if (d < r2) {
        u32 v = (u32)d * in >> 12;
        cyLit(x, y, cyMix(c, Rgb{ 255, 235, 250 }, 70 - v), (256 - v) * k >> 8);
      } else {
        u32 v = (u32)(g2 - d) * out >> 12;
        cyLit(x, y, c, (v * v >> 8) * k * 186 >> 16);
      }
    }
}
void cyFlow(P8 a, P8 b, P8 e, int wave, int z, int w, int vi, u32 k) {  // a strand from a to e, bent towards b; wave: how far it sways (1/8 px), z: its own beat, w: its core at the root (1/8 px)
  int t = (int)(g_now % 36000u), beat = (int)(g_now % 1280u) / 5;
  auto s = [](int v) { return hud::isin((v + 36000) % 360); };
  k = k * (u32)(216 + (s(t / 10 + z * 77) * 40 >> 10)) >> 8;
  const int n = 44;
  for (int i = 0; i <= n; i++) {
    int u = i * 256 / n, v = 256 - u, p = v * v >> 8, q = 2 * u * v >> 8, r = u * u >> 8;
    int o = (s(u * 9 / 8 - t / 5 + z * 131) * 7 + s(u * 2 - t * 2 / 5 + z * 53)) * wave / 8192 * u / 256;  // it runs outwards
    int run = (u - beat + z * 90) & 255;  // and a brighter spot with it
    u32 f = k * (u32)(u < 150 ? 256 : (276 - u) * 256 / 126) / 256 * (u32)(200 + (run < 56 ? 56 - run : run > 200 ? run - 200 : 0)) >> 8;
    int h = w * (290 - u) / 290;
    cyGlow((a.x * p + b.x * q + e.x * r) / 256 + o, (a.y * p + b.y * q + e.y * r) / 256 + o / 4, h < 5 ? 5 : h, h * 2 + 22, cyRamp(kGlow + vi * 4, 4, u), f);
  }
}
void cySpark(u32 z, int x, int y, int dx, int up, u32 ms) {  // a small spark drifting off
  u32 sd = cySeed(z, 9u), t = (g_now + (cyRnd(sd) >> 9 & 4095)) % ms, f = t * 256u / ms, a = 220 - f * 200 / 256;
  x += (int)(cyRnd(sd) >> 9 & 15) + (dx * (int)f >> 8) + (hud::isin((int)(f * 2 + z * 50) % 360) >> 9), y -= (up * (int)f >> 8) + (int)(cyRnd(sd) >> 9 & 7);
  Rgb c = z & 1 ? kGlow[2] : kGlow[6];
  cyLit(x, y, c, a), cyLit(x + 1, y, c, a >> 1), cyLit(x, y - 1, c, a >> 1);
}

// --- the car, already drawn grey with its lamps in their own colours: smaller, in the look's colours, its glow and the effects
void cyHouses(int l, int r) {  // the city: the houses left and right of the car
  alignas(8) static const u8 kH[6][3] = { { 4, 20, 46 }, { 27, 13, 26 }, { 43, 16, 58 }, { 214, 14, 40 }, { 231, 17, 22 }, { 251, 20, 52 } };  // x, width, top
  int right = g_gauge == 1 ? 232 : 270;  // the rev counter at the right edge
  for (int i = 0; i < 6; i++) {
    int x0 = kH[i][0], x1 = x0 + kH[i][1], t = kH[i][2];
    if (x1 > right || (x1 > l - 3 && x0 < r + 3))
      continue;
    for (int y = t; y < 88; y++) {
      Rgb c = cyMix(kCyPu, kCyMag, (u32)(i < 3 ? 40 : 110));
      u32 a = (u32)(130 - (y - t) * 80 / 88);
      cyLit(x0, y, c, a), cyLit(x1, y, c, a);
      if (y == t)
        for (int x = x0; x < x1; x++)
          cyLit(x, y, c, a);
      if (y < t + 5 || (y - t - 5) % 6 > 1)
        continue;
      for (int x = x0 + 3; x < x1 - 2; x++) {
        int col = (x - x0 - 3) >> 2, row = (y - t - 5) / 6;
        if (((x - x0 - 3) & 3) < 2 && (cySeed((u32)(i * 9 + col), (u32)row) >> 11 & 7) < 3)
          cyLit(x, y, (col + row) % 3 ? kCyCyan : kCyMag, 120);
      }
    }
  }
}
void cyLights(int l, int r) {  // and the lights running past on the ground
  int right = g_gauge == 1 ? 232 : 270;
  int hw = (r - l) >> 1, mid = (l + r) >> 1;
  for (int z = 0; z < 10; z++) {
    int ph = (int)((g_now % 2000u) * 256u / 2000u + (u32)z * 95u) & 255, sd = z & 1 ? -1 : 1;
    int x = mid + sd * (hw - 8 + ((ph * ph >> 8) * 88 >> 8)), len = 4 + (ph * 18 >> 8);
    for (int d = -len; d <= len; d++) {
      int px = x + d, py = 88 + (z % 3 ? 0 : 1);
      if (px > right || (px > l && px < r))
        continue;
      u32 a = (90u + (u32)ph * 5 / 8) * (u32)(len + 1 - (d < 0 ? -d : d)) / 14u;
      cyLit(px, py, sd < 0 ? kCyOr : kCyMag, a), cyLit(px, py - 1, sd < 0 ? kCyOr : kCyMag, a >> 1), cyLit(px, py + 1, sd < 0 ? kCyOr : kCyMag, a >> 1);
    }
  }
}
void cyCarDraw(u8 (*im)[W][3], int &l, int &r, int cx, int k, bool lamps) {  // im: its lines without the glow (r, g, b)
  const int B = kCarBottom + 1;
  alignas(8) static u16 sum[W * 3];
  memset(im, 0, 96 * W * 3);
  int s = (int)hud::udiv(65536u, (u32)k);
  l = W, r = 0;
  for (int y = 0; y < B; y++) {  // smaller about its wheels' middle: every new pixel the mean of the old ones it covers
    int a = B * 256 - (B - y) * s, b = a + s;
    if (b <= 0)
      continue;
    a = a < 0 ? 0 : a;
    memset(sum, 0, sizeof sum);
    for (int i = a >> 8; i <= (b - 1) >> 8; i++) {
      int w = ((i + 1) * 256 < b ? (i + 1) * 256 : b) - (i * 256 > a ? i * 256 : a);
      const u8 *p = g_hud + i * W * 4;
      for (int x = 0; x < W; x++, p += 4)
        if (p[0] | p[1] | p[2])
          sum[x * 3] = (u16)(sum[x * 3] + (p[2] * w >> 3)), sum[x * 3 + 1] = (u16)(sum[x * 3 + 1] + (p[1] * w >> 3)), sum[x * 3 + 2] = (u16)(sum[x * 3 + 2] + (p[0] * w >> 3));
    }
    for (int x = 7; x < 270; x++) {
      int c0 = cx * 256 + (x - cx) * s, c1 = c0 + s;
      if (c0 < 0 || c1 > W * 256)
        continue;
      u32 v[3] = { 0, 0, 0 };
      for (int i = c0 >> 8; i <= (c1 - 1) >> 8; i++) {
        u32 w = (u32)(((i + 1) * 256 < c1 ? (i + 1) * 256 : c1) - (i * 256 > c0 ? i * 256 : c0));
        v[0] += sum[i * 3] * w, v[1] += sum[i * 3 + 1] * w, v[2] += sum[i * 3 + 2] * w;
      }
      if (!(v[0] | v[1] | v[2]))
        continue;
      u32 mx = 0, mi = 255;
      for (int c = 0; c < 3; c++) {
        v[c] = ((v[c] >> 13) * (u32)k >> 8) * (u32)k >> 8;               // the mean ..
        v[c] = v[c] * (u32)(256 + (256 - k) * 3 / 2) >> 8;              // .. and the thin lines' brightness back
        v[c] = v[c] > 255 ? 255 : v[c];
        mx = v[c] > mx ? v[c] : mx, mi = v[c] < mi ? v[c] : mi;
      }
      Rgb o = { (u8)v[0], (u8)v[1], (u8)v[2] };
      if (mx - mi < 16)  // grey: a line; else a lamp
        o = metalTint(cyCarCol(x - cx, y), mx);
      im[y][x][0] = o.r, im[y][x][1] = o.g, im[y][x][2] = o.b;
      if (mx > 100)
        l = x < l ? x : l, r = x > r ? x : r;
    }
  }
  for (int y = 0; y < 95; y++)
    for (int x = 0; x < W; x++) {
      u8 *p = g_hud + (y * W + x) * 4;
      p[0] = im[y][x][2], p[1] = im[y][x][1], p[2] = im[y][x][0];
    }
  if (l >= r)
    return;
  // the headlights' own glow, where no signal or warning needs them
  if (lamps) {
    Rgb c = g_cyber == 2 ? Rgb{ 215, 170, 255 } : g_cyber == 4 ? Rgb{ 235, 225, 255 } : kCyWh;
    for (int sd = -1; sd <= 1; sd += 2)
      for (int dy = -6; dy <= 6; dy++)
        for (int dx = -15; dx <= 15; dx++) {
          int w = 256 - dx * dx - dy * dy * 7, x = cx + sd * 43 + dx, y = B - 35 + dy;
          if (w > 0) {
            u8 *p = g_hud + (y * W + x) * 4;
            u32 v = p[0] > p[1] ? p[0] : p[1];
            v = v > p[2] ? v : p[2];
            cyLit(x, y, c, ((v * 230 >> 8) + 60) * (u32)(w * w >> 8) >> 8);
          }
        }
  }
  if (g_cyber != 3) {  // the glow: a 7 x 7 mean of it, under it; the silver cars': weak, teal or violet
    alignas(8) static const u8 kG[6][3] = { { 0 }, { 2, 9, 8 }, { 18, 18, 18 }, { 0 }, { 8, 4, 10 }, { 1, 2, 5 } };
    alignas(8) static u16 row[W][3];
    int x0 = l - 6 < 10 ? 10 : l - 6, x1 = r + 6 > 266 ? 266 : r + 6;
    memset(row, 0, sizeof row);
    for (int y = -3; y < 95; y++) {
      for (int x = x0 - 3; x <= x1 + 3; x++)
        for (int c = 0; c < 3; c++)
          row[x][c] = (u16)(row[x][c] + (y + 3 < 95 ? im[y + 3][x][c] : 0) - (y - 4 >= 0 ? im[y - 4][x][c] : 0));
      if (y < 0)
        continue;
      u32 a[3] = { 0, 0, 0 };
      for (int x = x0 - 3; x < x0 + 3; x++)
        a[0] += row[x][0], a[1] += row[x][1], a[2] += row[x][2];
      for (int x = x0; x <= x1; x++) {
        u8 *p = g_hud + (y * W + x) * 4;
        for (int c = 0; c < 3; c++) {
          a[c] += row[x + 3][c];
          u32 v = p[2 - c] + (a[c] * kG[g_cyber][c] >> 10);  // 18: /49 x 0.86
          p[2 - c] = (u8)(v > 255 ? 255 : v);
          a[c] -= row[x - 3][c];
        }
      }
    }
  }
}
// the neon look's car (the driver, 2026-12-24, after photos): dimmed blue, its lamps in their own shapes, over a wide pink light on a wet
// ground. im: its lines, l .. r its ends, cx its middle, k its size (of 256)
void neonGround(const u8 (*im)[W][3], int l, int r, int cx, int k) {
  const int up = (256 - k) * 5 / 41, foot = 90 - up;  // up: smaller, it stands higher: room for the ground
  for (int y = 0; up && y < 95; y++)
    if (y + up < 95)
      memcpy(g_hud + y * W * 4, g_hud + (y + up) * W * 4, W * 4);
    else
      memset(g_hud + y * W * 4, 0, W * 4);
  if (l >= r)
    return;
  g_fastUntil = g_now + 200;
  const Rgb pink = { 255, 40, 170 }, pale = { 255, 205, 236 };
  int mid = (l + r) >> 1, hw = ((r - l) >> 1) + 46;
  u32 inv = hud::udiv(1u << 24, (u32)(hw * hw)), br = 215 + (u32)((hud::isin((int)(g_now % 3000u) * 360 / 3000) + 1024) * 40 >> 11);  // it breathes a little
  for (int dy = -5; dy <= 15; dy++) {
    int wet = dy < 2 ? 256 : 200 + (hud::isin((dy * 113 + (int)(g_now % 4000u) * 360 / 4000) % 360) * 56 >> 10);  // rows darker and brighter in turn
    int dv = dy < 0 ? dy * dy * 256 / 36 : dy * dy;
    for (int x = mid - hw; x <= mid + hw; x++) {
      int dx = x - mid, d = 256 - (int)((u32)(dx * dx) * inv >> 16) - dv;
      if (d <= 0 || (dy < (x > l + 17 && x < r - 17 ? -3 : -1) && x > l && x < r))  // not on its face and its wheels
        continue;
      cyLit(x, foot + dy, pink, ((u32)(d * (d + 128)) / 384 * (u32)wet >> 8) * br * 215 >> 16);
    }
  }
  for (int x = l + 15; x <= r - 15; x++) {  // the light itself, between the wheels
    int e = x - l - 15 < r - 15 - x ? x - l - 15 : r - 15 - x;
    u32 a = br * (u32)(e > 12 ? 12 : e) / 12;
    cyLit(x, foot - 2, cyMix(pink, pale, 150), a), cyLit(x, foot - 1, pink, a);
  }
  auto sway = [](int q, int n) { return hud::isin((q * n + (int)(g_now % 2000u) * 360 / 2000) % 360) * 3; };
  for (int q = 0; q < 13; q++)  // its lower part in the wet ground
    for (int x = l; x <= r; x++)
      if (im[89 - q * 2][x][0] > 80)
        cyLit(x + (sway(q, 97) >> 11), foot + 2 + q, cyMix(pink, pale, 90), (u32)im[89 - q * 2][x][0] * (u32)(210 - q * 15) >> 8);
  if (!g_neonView)
    return;
  // the lamps (half their width, from, to: 1/8 px, outwards from the middle, at size 215): in front two hexagons; behind an L lying
  // down and two bars, and above them the turn signal, a band of its own
  alignas(8) static const short kFront[10][5] = { { 6, 357, 370, 364, 394 }, { 6, 364, 394, 353, 428 }, { 6, 353, 428, 314, 432 }, { 6, 314, 432, 298, 407 }, { 6, 288, 382, 297, 398 }, { 6, 297, 398, 285, 435 }, { 6, 285, 435, 250, 438 }, { 6, 250, 438, 232, 412 }, { 6, 232, 412, 198, 412 }, { 6, 198, 412, 196, 428 } };
  alignas(8) static const short kRear[8][5] = { { 5, 310, 322, 324, 330 }, { 5, 324, 330, 323, 352 }, { 6, 323, 352, 304, 366 }, { 8, 304, 368, 246, 368 }, { 4, 306, 328, 288, 348 }, { 4, 288, 348, 246, 348 }, { 4, 236, 348, 156, 348 }, { 8, 236, 368, 148, 368 } };
  alignas(8) static const short kTurn[5][5] = { { 7, 324, 303, 282, 299 }, { 7, 282, 299, 254, 315 }, { 6, 298, 313, 253, 319 }, { 6, 244, 318, 204, 326 }, { 4, 204, 326, 163, 332 } };
  alignas(8) static const short kBar[2][5] = { { 7, 384, 354, 318, 362 }, { 7, 318, 362, 204, 379 } };  // the front's turn signal: the bar over them
  bool front = g_neonView == 1;
  const short(*seg)[5] = front ? kFront : kRear;
  int n = front ? 10 : 8, f = k * 256 / 215, back = (int)hud::udiv(215u << 8, (u32)k);
  auto at = [&](int sd, int x, int y) { return P8{ cx * 8 + 4 + sd * (x * f >> 8), (foot + 1) * 8 + ((y - 688) * f >> 8) }; };
  auto lamp = [&](const short(*s)[5], int m, int sd, u32 a, u32 ga, int glow, Rgb gl, Rgb li) {
    for (int pass = 0; pass < 2; pass++)
      for (int i = 0; i < m; i++) {
        int w = s[i][0];
        cyLine(at(sd, s[i][1], s[i][2]), at(sd, s[i][3], s[i][4]), pass ? CyPen{ w > 5 ? w - 1 : w, 0, a, 0, 0, li } : CyPen{ w, glow, a, a * ga >> 8, 0, gl });
      }
  };
  for (int sd = -1; sd <= 1; sd += 2) {
    for (int x = (front ? 25 : 17) * f >> 8; x <= (front ? 48 : 42) * f >> 8; x++) {  // the picture's own lamps out, a dark glass in
      int d = x * back >> 8;
      int y0 = front ? 46 - (d - 25) * 4 / 22 : d > 35 ? 36 + (d - 35) * 2 / 5 : d > 31 ? 36 + (35 - d) * 3 / 5 : 38 + (31 - d) / 5;
      int y1 = front ? 55 - (d > 43 ? d - 43 : 0) : 47 - (d > 40 ? d - 40 : 0);
      for (int y = foot + 1 + ((y0 - 86) * f >> 8); y <= foot + 1 + ((y1 - 86) * f >> 8); y++) {
        int px = cx + sd * x;
        if (px < 7 || px > 269)
          continue;
        u8 *p = g_hud + (y * W + px) * 4;
        p[0] = p[1] = p[2] = 0;
        cyLit(px, y, front ? Rgb{ 10, 60, 170 } : Rgb{ 170, 10, 20 }, front ? 110 : 55);
      }
    }
    bool turn = g_blinkLit && (g_turnNow == 3 || g_turnNow == (sd < 0 ? 1 : 2));
    const Rgb am = { 255, 120, 0 }, amL = { 255, 176, 40 };
    if (!front) {
      lamp(kRear, n, sd, 200u + (g_brakeE * 56 >> 8), 50u + (g_brakeE * 160 >> 8), g_brakeE ? 2 : 1, Rgb{ 255, 16, 24 }, cyMix(Rgb{ 255, 52, 56 }, Rgb{ 255, 205, 195 }, g_brakeE));
      if (turn)
        lamp(kTurn, 5, sd, g_blinkE, 120, 3, am, amL);
      continue;
    }
    if (g_lampWarn)  // a speed warning: red, under the limit green, blinking (headSteady's)
      lamp(seg, n, sd, g_lampRed, 130, 3, g_lampGreen ? Rgb{ 40, 230, 110 } : Rgb{ 255, 30, 30 }, g_lampGreen ? Rgb{ 170, 255, 200 } : Rgb{ 255, 150, 140 });
    else
      lamp(seg, n, sd, g_neonE, 130, 3, Rgb{ 30, 120, 255 }, Rgb{ 190, 232, 255 });
    if (turn)
      lamp(kBar, 2, sd, g_blinkE, 150, 4, am, amL);
    else  // not lit: as the car's own lines
      for (const auto &b : kBar)
        cyLine(at(sd, b[1], b[2]), at(sd, b[3], b[4]), CyPen{ 5, 1, 256, 60, 0, { 70, 119, 204 } });
  }
  if (front && g_lampWarn)
    return;
  for (int q = 0; q < 14; q++) {  // the lamps in the wet ground, in front broken columns, ragged further down
    u32 sq = cySeed((u32)q, g_now / 240), a = front ? (u32)(256 - q * 15) * g_neonE >> 8 : (110 + (g_brakeE * 146 >> 8)) * (u32)(256 - q * 18) >> 8;
    int hx = front ? 12 - (q >> 2) - (q > 3 ? (int)(cyRnd(sq) >> 9 & 3) : 0) : 10, sh = sway(q, 131) >> 10;
    a = q % 4 == 3 ? a * 150 >> 8 : a;
    for (int sd = -1; sd <= 1; sd += 2)
      for (int d = -hx; d <= hx; d++) {
        int e = d < 0 ? -d : d, x = cx + sd * ((front ? 36 : 31) * f >> 8) + sh + d;
        if (front)
          cyLit(x, foot + 2 + q, e < 5 ? Rgb{ 150, 215, 255 } : Rgb{ 50, 150, 255 }, a * (u32)(hx - e > 3 ? 256 : (hx - e + 1) * 64) >> 8);
        else
          cyLit(x, foot + 2 + q, Rgb{ 255, 30, 30 }, a * (u32)(11 - e) >> 3);
      }
  }
}
// the hologram's ground: thin sheets of light that wave past behind the car, bright where they fold; im: its lines, l .. r its ends
void cyWaves(const u8 (*im)[W][3], int l, int r) {
  alignas(8) static const short kW[3][8] = { { 46, 20, 15, 7, 3, 58, 2, 12 }, { 30, 14, 11, 12, 2, 40, 3, 14 }, { 66, 13, 17, 9, 2, 72, 3, 9 } };  // one edge: its row, height, way across, speed; the other
  alignas(8) static const Rgb kM[3] = { { 70, 190, 255 }, { 130, 80, 255 }, { 255, 32, 44 } };  // M's colours, a wave each
  alignas(8) static u8 lr[92][2];
  for (int y = 0; y < 92; y++) {
    int a = l, b = r;
    while (a < b && !(im[y][a][0] | im[y][a][2]))
      a++;
    while (b > a && !(im[y][b][0] | im[y][b][2]))
      b--;
    lr[y][0] = (u8)a, lr[y][1] = (u8)b;
  }
  int t = (int)(g_now / 40u % 36000u), x1 = g_gauge == 1 ? 232 : 269;
  auto s = [](int a) { return hud::isin((a + 36000) % 360); };
  for (int w = 0; w < 3; w++) {
    const short *q = kW[w];
    for (int x = 8; x < x1; x++) {
      int a = q[0] * 8 + (s(x * q[4] / 2 + t * q[3] / 8 + w * 120) * q[1] >> 7) + (s(x * 3 - t * q[3] / 9) * q[1] >> 9);
      int b = q[5] * 8 + (s(x * q[6] / 2 - t * q[3] / 10 + w * 75) * q[7] >> 7) + (s(x * 2 + t * q[3] / 7 + 50) * q[7] >> 9);
      int lo = a < b ? a : b, hi = a < b ? b : a, n = hi - lo;
      int fade = x < 40 ? (x - 8) * 8 : x > x1 - 33 ? (x1 - x) * 8 : 256;
      u32 fold = (u32)(n < 32 ? 150 : 150 * 32 / n);  // narrow: more of it one behind the other
      int m = n / 44 + 1;  // its threads, 5 px apart
      for (int y = (lo >> 3) - 1; y <= (hi >> 3) + 1; y++) {
        if (y < 4 || y > 91)
          continue;
        int p = y * 8 + 4, da = p - a, db = p - b;
        da = da < 0 ? -da : da, db = db < 0 ? -db : db;
        u32 v = 0;
        if (p > lo && p < hi) {  // a sheet: light gathers along its edges, more along the first
          int ga = 96 - da, gb = 64 - db, u = (p - lo) * m * 256 / n & 255;
          v = fold / 2 + 30 + (ga > 0 ? ga * ga / 84 : 0) + (gb > 0 ? gb * gb / 60 : 0);
          v += (u32)(u < 128 ? 128 - u : u - 128) / 6;
        }
        u32 e = da < 12 ? (u32)(12 - da) * 21 : 0, g = db < 12 ? (u32)(12 - db) * 15 : 0;
        v = v > e ? v : e, v = v > g ? v : g;
        if (x >= lr[y][0] && x <= lr[y][1] && lr[y][1] > lr[y][0])
          v = v * 5 >> 4;  // through the car
        if (v)
          cyLit(x, y, kM[w], v * (u32)fade >> 8);
      }
    }
  }
}
void cyCar(bool fx, bool front) {
  const int B = kCarBottom + 1;  // the row under its wheels
  int cx = W / 2 + g_carDx, k = g_cyber == 3 ? 192 : g_cyK;
  if (fx && g_now - g_cyFrom < 600)  // after the greeting
    k = 256 - (256 - k) * (int)(g_now - g_cyFrom) / 600, g_smoothUntil = g_now + 100;
  alignas(8) static u8 im[96][W][3];  // r, g, b
  alignas(8) static u8 done[W * 95 * 4];   // the car as shown at last: kept while nothing about it changes (it stands still)
  alignas(8) static int l = W, r = 0;      // its left and right end
  alignas(8) static u32 was = 0;
  bool lamps = fx && front && !g_turnNow && !g_lampWarn;
  u32 h = (u32)(k * 64 + g_cyber * 8 + (lamps ? 4 : 0) + (g_gauge == 1 ? 2 : 0) + (fx ? 1 : 0)) * 2654435761u ^ (u32)(cx * 64 + (g_cyber == 2 ? cyDrift() : 0));
  for (int i = 0; i < W * B * 4; i += 4)
    h = (h ^ (g_hud[i] | g_hud[i + 1] << 8 | g_hud[i + 2] << 16)) * 16777619u;
  if (h == was)
    memcpy(g_hud, done, sizeof done);
  else {
    was = h;
    cyCarDraw(im, l, r, cx, k, lamps);
    if (fx && g_cyber == 4 && l < r)
      cyHouses(l, r);
    memcpy(done, g_hud, sizeof done);
  }
  if (g_cyber == 5) {
    neonGround(im, l, r, cx, k);
    return;
  }
  if (!fx || l >= r)
    return;
  g_fastUntil = g_now + 200;
  if (g_cyber == 1) {  // every 3 s lightning strikes the ground beside the car, left and right in turn: it flickers once and fades
    u32 t = g_now % 3000u, turn = g_now / 3000u, sd = cySeed(90u, turn), k = t < 70 ? 256 : t < 120 ? 70 : t < 190 ? 230 : t < 430 ? 230 * (430 - t) / 240 : 0;
    if (!k)
      return;
    int x = (turn & 1 ? r + 14 : 24) + (int)(cyRnd(sd) >> 9 & 31), right = g_gauge == 1 ? 230 : 266;
    if (x > right - 8)
      x = right - 8;
    int x0 = x + (cyRnds(sd) >> 5);
    cyFlash(sd, P8{ x0 * 8, 2 * 8 }, P8{ x * 8, 89 * 8 }, 80, k, 7);
    for (int d = -34; d <= 34; d++)  // its light on the ground
      if (x + d < right && (x + d < l || x + d > r)) {
        u32 a = k * (u32)(35 - (d < 0 ? -d : d)) / 40;
        cyLit(x + d, 89, Rgb{ 170, 110, 255 }, a), cyLit(x + d, 90, Rgb{ 170, 110, 255 }, a >> 1);
      }
  } else if (g_cyber == 3) {
    // up from its wheels, its sides and both ends of its roof; from its middle and its feet
    alignas(8) static const CyStrand kS[14] = { { -46, -2, -78, -6, -66, -30, 2 }, { -47, -6, -52, -28, -76, -40, 1 }, { -48, -24, -76, -44, -50, -66, 0 }, { -47, -34, -58, -50, -60, -74, 2 }, { -34, -52, -12, -76, -40, -88, 1 }, { -30, -58, -30, -72, -28, -86, 0 }, { -10, -66, -24, -68, -18, -82, 2 },
                                                { 46, -2, 74, -4, 68, -28, 0 }, { 47, -6, 54, -28, 76, -42, 1 }, { 48, -26, 72, -44, 54, -68, 2 }, { 40, -46, 46, -66, 68, -78, 1 }, { 32, -54, 28, -72, 42, -86, 2 }, { 10, -66, 40, -66, 32, -88, 0 }, { 24, -62, 34, -70, 22, -84, 1 } };  // where a picture the driver chose has them; the roof's middle stays free
    int c = (l + r) >> 1, rt = (g_gauge == 1 ? 238 : 266) - c;
    for (int i = 0; i < 14; i++) {
      const CyStrand &q = kS[i];
      auto at = [&](int x, int y) { return P8{ (c + (x > 54 && rt < 98 ? 54 + (x - 54) * (rt - 54) / 44 : x)) * 8, (90 + y) * 8 }; };  // no wider than there is room
      cyFlow(at(q.x, q.y), at(q.bx, q.by), at(q.ex, q.ey), 30, i * 7, i % 7 < 1 ? 19 : i % 7 & 1 ? 12 : 16, q.vi, 256);
    }
    for (u32 z = 0; z < 10; z++)
      cySpark(z, z & 1 ? r - 2 : l - 14, 84 - (int)(z * 5), z & 1 ? 26 : -26, 26, 1900 + z * 130);
  } else if (g_cyber == 2) {
    cyWaves(im, l, r);
  } else {  // a wet road: its lower lines again under it, broken
    for (int q = 0; q < 7; q++) {
      int sy = 90 - q * 2, sh = hud::isin((q * 97 + (int)(g_now % 2000u) * 360 / 2000) % 360) * 3 >> 11;
      for (int x = l; x <= r; x++)
        cyLit(x + sh, 92 + q, metalTint(cyWetCol(x - cx), im[sy][x][1]), (u32)(155 - q * 14));
    }
    cyLights(l, r);
  }
}
void neonCar(int view, bool fx) {  // the neon look's car, already drawn grey without its lamps
  g_neonView = view, g_cyber = 5;
  cyCar(fx, false);
  g_cyber = 0;
}
// --- a guidance
void cyRoad() {  // the road just drawn (rows from the horizon down) in the look's colours
  g_cyMid = g_roadX;
  for (int y = 40; y < g_roadBottom + 1; y++)
    for (int x = 7; x < 270; x++) {
      u8 *p = g_hud + (y * W + x) * 4;
      u32 v = p[0] > p[1] ? p[0] : p[1];
      v = v > p[2] ? v : p[2];
      if (!v)
        continue;
      Rgb c = cyRoadCol(x, y);
      p[0] = (u8)(c.b * v >> 8), p[1] = (u8)(c.g * v >> 8), p[2] = (u8)(c.r * v >> 8);
    }
}
void cyGround(u32 now) {  // under the floating arrows where no lanes are known: two lines to the horizon, the lightning's grid, the city's more lights
  int cx = g_cyMid = W / 2 + g_chevDx;
  auto up = [&](int j, const CyPen &p) { cyLine(P8{ cx * 8 + j * 9, 86 * 8 }, P8{ cx * 8 + j * 42, (g_roadBottom - 1) * 8 }, p); };  // j: 1/8 of a grid line
  for (int sg = -1; sg <= 1; sg += 2)
    up(sg * 16, CyPen{ 8, 3, 250, 120, 3, kCyWh });
  if (g_cyber == 4)
    for (int sg = -1; sg <= 1; sg += 2)
      up(sg * 23, CyPen{ 6, 2, 190, 80, 3, kCyWh }), up(sg * 30, CyPen{ 4, 2, 140, 60, 3, kCyWh });
  if (g_cyber != 1)
    return;
  for (int j = -6; j <= 6; j++)
    up(j * 8, CyPen{ 4, 0, 90, 0, 3, kCyWh });
  for (int i = 0; i < 6; i++) {  // coming towards the car
    int z = i * 256 + 256 - (int)(now % 800u) * 256 / 800, y = 86 + (int)hud::udiv(37u * 1536u, (u32)(1536 + z * 5)) - 6;
    for (int x = 34; x < 268 && y < g_roadBottom; x++) {
      int d = x < cx ? cx - x : x - cx;
      if (d < 130)
        cyLit(x, y, kCyTeal, (u32)((130 - d) * (y - 86) * 90 / 1600));
    }
  }
}
inline P8 chevPt(int cx, int cy, int dir, int al, int ac);
inline u32 cyPulse(int i) {  // the light running through the row, one round a second; 118 .. 256
  int p = (int)((g_now % 1000u) * 256u / 1000u) - i * 51;
  p = (p & 255) - 90;
  p = 256 - ((p < 0 ? -p : p) * 410 >> 8);
  return (u32)(p < 118 ? 118 : p);
}
// one floating arrow as one shape, by how far a pixel is from its nearest line, in a single pass: no seams where its lines meet, its ends
// round. o: that far along it, q: its size (of 256), rim: not its lines but the outline that far round them (1/8 px)
inline bool cySlant(int dir) { return dir == 3 && g_chevF[1] < -200; }  // a slight turn: sharper, its arms shorter (at 45 degrees the usual one reads as a corner)
void cyBent(int cx, int cy, int h8, int dir, int o, int q, int rim, const CyPen &p) {
  bool slant = cySlant(dir);
  int h = h8 * q >> 8, hs = h * (slant ? 108 : 107) >> 8, ux = slant ? 784 : 657, uy = slant ? 658 : 786, len = h * (slant ? 1127 : 1335) >> 10;  // the tip; an arm's way (x1024) and length
  int fx = dir == 3 ? g_chevF[0] : dir == 2 ? 0 : dir * 1024, fy = dir == 3 ? g_chevF[1] : dir == 2 ? -1024 : 0;
  int gl = p.glow * 8, lim = rim + p.hw + gl + 4, ext = (h + hs + (o < 0 ? -o : o) + lim) >> 3;
  u32 inv = gl ? hud::udiv(1u << 16, (u32)(gl * gl)) : 0;
  alignas(8) static const Rgb kF[3] = { { 255, 92, 40 }, { 255, 36, 150 }, { 175, 95, 255 } };
  for (int y = (cy >> 3) - ext; y <= (cy >> 3) + ext; y++)
    for (int x = (cx >> 3) - ext; x <= (cx >> 3) + ext; x++) {
      int dx = x * 8 + 4 - cx, dy = y * 8 + 4 - cy;
      int al = (dx * fx + dy * fy) >> 10, ac = dir == 2 ? dx - (al * g_chevLean >> 10) : (dy * fx - dx * fy) >> 10;
      ac = ac < 0 ? -ac : ac;  // both arms are one
      al = hs + o - al;        // back from the tip
      int t = (al * ux + ac * uy) >> 10, d = (al * uy - ac * ux) >> 10, e = t < 0 ? -t : t > len ? t - len : 0;
      d = d < 0 ? -d : d;
      if (e)  // past an end: the way to its point
        d = d > e ? (d * 245 + e * 102) >> 8 : (e * 245 + d * 102) >> 8;
      if (d >= lim)
        continue;
      d = d < rim ? rim - d : d - rim;
      u32 v = d <= p.hw - 4 ? 256u : d < p.hw + 4 ? (u32)(p.hw + 4 - d) * 32 : 0u;
      v = v * p.a >> 8;
      if (d < p.hw + gl) {
        u32 r = (u32)(p.hw + gl - d), g = d <= p.hw ? p.ga : (r * r * inv >> 8) * p.ga >> 8;
        v = v > g ? v : g;
      }
      if (v >= 6)
        cyLit(x, y, p.kind == 1 ? cyHolo((x * 312 + y * 252) >> 8) : p.kind == 2 ? cyRamp(kF, 3, (84 - y) * 7) : p.c, v);
    }
}
void cyChev(int cx, int cy, int h8, int dir, bool red, u32 k) {  // the floating arrow; k its strength (of 256)
  int hs = h8 * 107 >> 8, vs = cySlant(dir) ? h8 * 181 >> 8 : h8;  // half its length and height
  auto bent = [&](int o, int q, const CyPen &p) { cyBent(cx, cy, h8, dir, o, q, 0, p); };
  int wide = h8 * 52 >> 8, core = h8 * 19 >> 8;
  core = core < 5 ? 5 : core;
  if (red) {  // a warning: as NEXTHUD's, red
    bent(0, 256, CyPen{ wide, 5, k * 220 >> 8, k * 110 >> 8, 0, { 255, 50, 40 } });
    bent(0, 240, CyPen{ core, 0, k * 200 >> 8, 0, 0, { 255, 215, 210 } });
  } else if (g_cyber == 1) {
    bent(0, 256, CyPen{ wide, 5, k * 150 >> 8, k * 130 >> 8, 0, kCyMag });
    cyBent(cx, cy, h8, dir, 0, 256, wide, CyPen{ 6, 2, k, k * 150 >> 8, 0, { 255, 190, 238 } });
    u32 sd = cySeed((u32)(cx + cy * 5), (g_now / 80) / 3);
    for (int sg = -1; sg <= 1; sg += 2)
      if ((cyRnd(sd) >> 9 & 255) < 40 + (k >> 1))
        cyBolt(sd, chevPt(cx, cy, dir, -hs, sg * vs), chevPt(cx, cy, dir, hs, 0), h8 >> 2, k);
    if ((cyRnd(sd) >> 9 & 255) < 110)
      cyBolt(sd, chevPt(cx, cy, dir, hs, 0), chevPt(cx, cy, dir, hs + h8, cyRnds(sd) * h8 >> 9), h8 >> 2, k * 200 >> 8);
  } else if (g_cyber == 2) {
    bent(0, 256, CyPen{ wide, 6, k * 125 >> 8, k * 130 >> 8, 1, kCyWh });  // a pane: clear within, its rim bright, a glint along it
    cyBent(cx, cy, h8, dir, 0, 256, wide, CyPen{ 7, 2, k, k * 150 >> 8, 1, kCyWh });
    bent(-(h8 >> 4), 236, CyPen{ 4, 0, k * 200 >> 8, 0, 0, kCyWh });
  } else if (g_cyber == 3) {
    int z = cx >> 5;
    for (int sg = -1; sg <= 1; sg += 2) {  // a strand off each arm, back and up
      P8 a = chevPt(cx, cy, dir, -hs, sg * vs);
      bool low = dir != 2 && a.y > cy;  // the lower arm's: a hint, or it reads as a hook
      int up = low ? h8 / 2 : h8, bk = dir == 2 ? sg * h8 / 3 : (chevPt(cx, cy, dir, -h8, 0).x - cx) * (low ? 2 : 3) / 4;
      cyFlow(a, P8{ a.x + bk * 4 / 3, a.y - up / 4 }, P8{ a.x + bk, a.y - up }, h8 / 5, z + sg * 3, h8 * (low ? 20 : 28) >> 8, sg > 0 ? 2 : z & 1, k * (low ? 130 : 230) >> 8);
    }
    bent(0, 256, CyPen{ wide, 5, k * 210 >> 8, k * 120 >> 8, 2, kCyWh });
    bent(0, 240, CyPen{ core, 0, k * 225 >> 8, 0, 0, { 255, 226, 244 } });
  } else {
    for (int i = 3; i > 0; i--)  // its light trail
      bent(-i * (h8 >> 2), 256, CyPen{ 8, 0, k * (u32)(5 - i) >> 4, 0, 0, i == 3 ? kCyOr : i == 2 ? kCyMag : kCyPu });
    bent(0, 256, CyPen{ h8 * (dir == 2 ? 52 : 72) >> 8, 6, k * 190 >> 8, k * 130 >> 8, 0, { 80, 160, 255 } });  // the widest arrow: blue is dim on the glass
    bent(0, 246, CyPen{ h8 * (dir == 2 ? 24 : 38) >> 8, 0, k, 0, 0, kCyWh });
  }
}
void cyArrowsDone() {  // the arrows of this frame drawn: its sparks
  if (g_cyber != 3 || (g_arrowCol.r == kRed.r && g_arrowCol.g == kRed.g))
    return;
  for (u32 z = 0; z < 5; z++)
    cySpark(z, 60 + (int)(z * 34), 104, 14, 40, 3400 + z * 170);
}
