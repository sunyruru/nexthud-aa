// nexthud-aa: the cyberpunk theme's looks (menu: HUD theme > Cyberpunk look, nexthud_neon_style): 0 lightning, 1 hologram, 2 flames,
// 3 the city at night, drawn over NEXTHUD's own screens; 4 is NEXTHUD's neon theme with a car of its own (neonCar). Included by nexthud.h
// (patches/nexthud-z-cyber.patch). docs/design/cyberpunk.md. Whole numbers only and no division by a variable but hud::udiv, as nexthud.h.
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
                                           { kCyMag, kCyTeal, { 20, 170, 143 } }, { kCyMag, kCyCyan, kCyPu }, { kCyOr, kCyYel, kCyMag }, { kCyMag, kCyOr, kCyPu } };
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
  alignas(8) static const Rgb k[7] = { kCyMag, kCyOr, kCyYel, kCyGreen, kCyCyan, kCyPu, kCyMag };
  return cyRamp(k, 7, (u - (int)((g_now % 4000u) * 256u / 4000u)) & 255);
}
inline int cyDrift() { return (hud::isin((int)(g_now % 4000u) * 360 / 4000) >> 8) * 2; }  // the hologram's colours sway; in steps, so that the car kept is drawn anew 4 times a second at most
Rgb cyCarCol(int x, int y) {  // the car's lines; x from its middle
  alignas(8) static const Rgb kB[4] = { kCyBlue, kCyPu, kCyMag, kCyOr }, kC[4] = { kCyYel, kCyOr, kCyMag, kCyMag };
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
  alignas(8) static const Rgb kC[3] = { kCyYel, kCyOr, kCyMag }, kL[2] = { kCyOr, kCyYel }, kR[2] = { kCyMag, kCyPu };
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
      alignas(8) static const Rgb kF[3] = { kCyYel, kCyOr, kCyMag };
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
// --- the flames: each step the heat a row up, cooler and a little to the side
void cyFlames(int x0, int x1, int y0, int y1, int cool, u32 k) {  // over what g_haloTmp marks 255 (the caller's: where it burns), columns x0 .. x1, rows y0 .. y1
  alignas(8) static u8 heat[W * 96];
  alignas(8) static const Rgb kF[6] = { { 0, 0, 0 }, { 110, 20, 190 }, { 255, 40, 150 }, kCyOr, kCyYel, { 255, 250, 220 } };
  alignas(8) static u32 tWas = 0, s = 2463534242u;
  alignas(8) static int xWas = 0;
  if (g_now - tWas > 1000 || xWas != x0)
    memset(heat, 0, sizeof heat);
  xWas = x0;
  for (int it = 0; it < 2 && g_now != tWas; it++)
    for (int y = y0; y < y1; y++) {
      u32 r = 0;
      for (int x = x0; x < x1; x++) {
        if (!(x & 3) || x == x0)
          r = cyRnd(s);  // tongues 4 px wide
        int h = 0;
        if (g_haloTmp[y * W + x])
          h = 255;
        else if (y + 1 < y1) {
          const u8 *b = heat + (y + 1) * W + x + (int)(r >> 12 & 1) - (int)(r >> 17 & 1);
          h = ((b[-1] + 2 * b[0] + b[1]) >> 2) - (int)((r >> 20 & 255) * (u32)cool >> 7);
        }
        heat[y * W + x] = (u8)(h < 0 ? 0 : h);
      }
    }
  tWas = g_now;
  for (int y = y0; y < y1 - 1; y++)
    for (int x = x0; x < x1; x++) {
      const u8 *b = heat + y * W + x;
      int h = (2 * b[0] + b[-1] + b[1] + 2 * b[W] + b[W - 1] + b[W + 1]) >> 3;
      if (h > 12 && !g_haloTmp[y * W + x])
        cyLit(x, y, cyRamp(kF, 6, h * 5 >> 3), (u32)(h > 128 ? 256 : h * 2) * k >> 8);
    }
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
void cyCar(bool fx, bool front) {
  const int B = kCarBottom + 1;  // the row under its wheels
  int cx = W / 2 + g_carDx, k = g_cyK;
  if (fx && g_now - g_cyFrom < 600)  // after the greeting
    k = 256 - (256 - g_cyK) * (int)(g_now - g_cyFrom) / 600, g_smoothUntil = g_now + 100;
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
    memset(g_haloTmp, 0, W * 61);  // NEXTHUD's scratch for its halo
    for (int x = l; x <= r; x++)
      for (int y = 14; y < 60; y++)
        if ((im[y][x][0] | im[y][x][2]) > 90) {  // the first line from above burns
          g_haloTmp[y * W + x] = 255;
          break;
        }
    cyFlames(l - 6 < 9 ? 9 : l - 6, r + 7 > 268 ? 268 : r + 7, 2, 60, 21, 150);
  } else {  // a wet road: its lower lines again under it, broken
    for (int q = 0; q < 7; q++) {
      int sy = 90 - q * (g_cyber == 2 ? 4 : 2), sh = hud::isin((q * 97 + (int)(g_now % 2000u) * 360 / 2000) % 360) * 3 >> 11;
      for (int x = l; x <= r; x++)
        cyLit(x + sh, 92 + q, g_cyber == 4 ? metalTint(cyWetCol(x - cx), im[sy][x][1]) : Rgb{ im[sy][x][0], im[sy][x][1], im[sy][x][2] }, (u32)(155 - q * 14));
    }
    if (g_cyber == 4)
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
  alignas(8) static const Rgb kF[3] = { kCyYel, kCyOr, kCyMag };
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
    bent(0, 256, CyPen{ wide, 7, k * 225 >> 8, k * 120 >> 8, 1, kCyWh });
    bent(0, 240, CyPen{ core, 0, k * 215 >> 8, 0, 0, kCyWh });
  } else if (g_cyber == 3) {
    bent(0, 256, CyPen{ wide, 4, k * 200 >> 8, k * 80 >> 8, 2, kCyWh });
    bent(0, 240, CyPen{ core, 0, k * 215 >> 8, 0, 0, { 255, 245, 200 } });
  } else {
    for (int i = 3; i > 0; i--)  // its light trail
      bent(-i * (h8 >> 2), 256, CyPen{ 8, 0, k * (u32)(5 - i) >> 4, 0, 0, i == 3 ? kCyOr : i == 2 ? kCyMag : kCyPu });
    bent(0, 256, CyPen{ h8 * (dir == 2 ? 52 : 72) >> 8, 6, k * 190 >> 8, k * 130 >> 8, 0, { 80, 160, 255 } });  // the widest arrow: blue is dim on the glass
    bent(0, 246, CyPen{ h8 * (dir == 2 ? 24 : 38) >> 8, 0, k, 0, 0, kCyWh });
  }
}
void cyArrowsDone() {  // the arrows of this frame drawn: the flames on them, and its embers
  if (g_cyber != 3 || (g_arrowCol.r == kRed.r && g_arrowCol.g == kRed.g))
    return;
  for (int y = 36; y < 96; y++)
    for (int x = 0; x < W; x++) {
      const u8 *p = g_hud + (y * W + x) * 4;
      g_haloTmp[y * W + x] = x > 32 && x < 268 && y > 41 && p[2] > 150 ? 255 : 0;
    }
  cyFlames(9, 268, 38, 96, 42, 140);
  for (u32 z = 0; z < 5; z++) {
    u32 sd = cySeed(z, 5u), t = g_now % 4000u + (cyRnd(sd) >> 9 & 4095);
    int up = (int)((t % 4000u) * 45u / 4000u), x = 70 + (int)(cyRnd(sd) >> 9 & 127) + (hud::isin((up * 24 + (int)z * 50) % 360) >> 8), y = 112 - up;
    cyLit(x, y, kCyOr, (u32)(250 - up * 5)), cyLit(x + 1, y, kCyOr, (u32)(125 - up * 2)), cyLit(x, y - 1, kCyOr, (u32)(125 - up * 2));
  }
}
