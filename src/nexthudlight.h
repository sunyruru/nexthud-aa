// nexthud-aa: the basic theme's front car in light (docs/design/front-car.md): NEXTHUD's own drawing, its lines toned down; it drives in
// under one fluorescent lamp, wakes from the dark (its brows, its daytime lights, then the whole car) and light passes over it as it
// drives: a tunnel's lamps from the front to the back, a city's from the left and the right. By the drive mode: comfort silver, both in
// turn; eco pro peridot to ALPINA blue, the city's, slowly; sport raspberry to hot pink, the tunnel's, often. By day (the headlights
// off) its lines are brighter. In place of the drawing in one colour and its two flashes.
#pragma once
#include "nexthudlightpic.h"

const int kFlWake = 2300, kFlIntro = 1520;  // ms: it wakes; the part of that in the greeting's own loop
extern int g_carSpeed;  // km/h, -1 unknown
bool flOn() { return (g_theme == 0 || g_theme == 7) && !g_dot && !g_mtv && !g_cyber; }  // 7: the close-up theme, the same car nearer
struct FlSet {  // a size of it
  const Pic *pic;
  const u8 (*kind)[3], *px, *shine, *lamp;
  short w, h, top, lx, ly, lw, lh, z;  // top: its first row; the lamp's box, from the middle; z: its size x10, of the usual one's
};
alignas(8) const FlSet kFlSet[2] = {
  { &kCarOff140, kFlKind, kFlPx, kFlShine, kFlLamp[0], kFlW, kFlH, kCarY, kFlX, kFlY, kFlLW, kFlLH, 10 },
  { &kCloseOff, kFlCKind, kFlCPx, kFlCShine, kFlCLamp[0], kFlCW, kFlCH, 127 - kFlCH, kFlCX, kFlCY, kFlCLW, kFlCLH, 17 },
};
alignas(8) bool g_flNear = false;  // the close-up's size (drawClose)
alignas(8) bool g_flSlept = true;  // a route was shown: it wakes again after it
alignas(8) u32 g_flT = 0;          // when it woke
struct FlMode {
  short a[3], b[3];  // its lines at the left and the right end (r, g, b; more than 255 where they are dimmed further below)
  u8 la[3], lb[3];   // the light passing over it there
  Rgb fa, fb;        // its floor
  Rgb c1, c2;        // the city's lamps, left and right
  u8 what;           // the lights: 1 the tunnel's, 2 the city's, 3 both in turn
  u16 slow;          // the city's, of 256
  u16 rest;          // ms between two of them, up to 60 km/h (half from 120, twice standing still)
};
alignas(8) const FlMode kFlMode[3] = {
  { { 176, 190, 212 }, { 176, 190, 212 }, { 240, 247, 255 }, { 240, 247, 255 }, kCyan, kCyan, { 255, 236, 205 }, { 110, 205, 255 }, 3, 256, 3000 },
  { { 315, 56, 133 }, { 326, 95, 264 }, { 255, 214, 232 }, { 255, 214, 232 }, { 255, 46, 108 }, { 255, 74, 206 }, { 255, 236, 205 }, { 170, 140, 255 }, 1, 256, 1500 },
  { { 109, 316, 221 }, { 82, 164, 316 }, { 151, 188, 255 }, { 163, 255, 213 }, { 88, 255, 178 }, { 66, 132, 255 }, { 120, 170, 255 }, { 130, 255, 190 }, 2, 358, 3000 },
};
// 256 exp(-(d / s)^2), d and s in the same unit; inv = 4096 / s
int flBell(int d, int inv) {
  alignas(8) static const u16 k[40] = { 256, 255, 252, 247, 240, 232, 222, 211, 199, 187, 173, 160, 146, 132, 119, 106, 94, 83, 72, 63,
                                        54, 46, 39, 32, 27, 22, 18, 15, 12, 10, 8, 6, 5, 4, 3, 2, 2, 1, 1, 1 };
  d = (d < 0 ? -d : d) * inv >> 8;
  return d < 40 ? k[d] : 0;
}
int flClip(int v, int hi) { return v < 0 ? 0 : v > hi ? hi : v; }
int flEase(int t) { t = flClip(t, 256); return t * t * (768 - 2 * t) >> 16; }  // 0 .. 256
int flMix(int a, int b, int t) { return a + ((b - a) * t >> 8); }
int flKind() { return modeKind(g_driveMode); }
// the light under it, st of 256
void flFloor(const FlMode &m, int st) {
  floorGlow(kCarBottom - 1, 90, { 255, 255, 255 }, st);
  for (int x = 0; x < W; x++) {
    int f = flEase((x - g_carDx - 60) * 256 / 156);
    int c[3] = { flMix(m.fa.b, m.fb.b, f), flMix(m.fa.g, m.fb.g, f), flMix(m.fa.r, m.fb.r, f) };
    for (int y = kCarBottom - 11; y <= kCarBottom + 2; y++) {
      u8 *p = g_hud + (y * W + x) * 4;
      for (int i = 0; i < 3; i++)
        p[i] = (u8)(p[i] * c[i] >> 8);
    }
  }
}
struct FlLight {
  int wake = -1;                // ms since it woke; -1 awake
  int tun = -1;                 // the tunnel's, of 256 of its way; -1 none
  int city[2] = { -1, -1 };     // the city's left and right, of 256 of their way
  int red = -1;                 // a speed warning: its lamps red instead, of 256; -1 none
};
void flDraw(const FlMode &m, const FlMode &old, int reach, const FlLight &t, int a) {  // reach: the new mode's colour that far from the middle; a of 256
  alignas(8) static short amb[kFlW][3], lc[kFlW][3];
  alignas(8) static u8 dist[kFlH][kFlW / 2];  // from the lamp, wider than high
  alignas(8) static bool init = false;
  for (int y = 0; !init && y < kFlH; y++)
    for (int x = 0, r = 0; x < kFlW / 2; x++) {
      int dx = (x - 46) * 4 / 5, q = (dx * dx + (y - 46) * (y - 46)) * 4;
      for (r = 0; r * r < q; r++)
        ;
      dist[y][x] = (u8)r;  // 1/2 px
    }
  init = true;
  const FlSet &S = kFlSet[g_flNear];
  const int half = S.w / 2, left = W / 2 - half + g_carDx;
  auto unit = [&](int v) { return S.z == 10 ? v : (v * 20 + 10) / 34; };  // to the usual size's rows and columns, which the lights are in
  for (int x = 0; x < kFlW; x++) {
    int f = flEase((x - 10) * 256 / 120), w = flClip((reach - (x < 70 ? 69 - x : x - 70)) * 11, 256);
    for (int i = 0; i < 3; i++)
      amb[x][i] = (short)flMix(flMix(old.a[i], old.b[i], f), flMix(m.a[i], m.b[i], f), w),
      lc[x][i] = (short)flMix(flMix(old.la[i], old.lb[i], f), flMix(m.la[i], m.lb[i], f), w);
  }
  // waking: the brows, the daytime lights (once brighter), then light spreads from the lamps over the car
  int wk = t.wake, dr = 256, sw = 0, brow = 256, ring = 1000, fade = 0;
  if (wk >= 0) {
    brow = flEase((wk - 120) * 256 / 420), dr = flEase((wk - 420) * 256 / 380);
    sw = flBell(wk - 950, wk < 950 ? 12 : 7);
    ring = flEase((wk - 620) * 256 / 1450) * 216 >> 8;  // 1/2 px
    fade = ring > 0 && ring < 214 ? 218 - ring * 218 / 300 : 0;
  }
  int s = -563 + (t.tun < 0 ? 0 : t.tun) * 2099 / 222;  // 222: 1.9 of its 2.185 s
  int cy[2] = {}, cx[2] = {}, ce[2] = {};
  for (int c = 0; c < 2; c++)
    if (t.city[c] >= 0) {
      int p = t.city[c], e = p * (192 + (p >> 2)) >> 8;  // about p^1.25
      cy[c] = 72 - (76 * e >> 8), cx[c] = 60 - (29 * e >> 8), ce[c] = flClip(hud::isin(p * 180 / 256) * 3 / 8, 256);  // in and out
    }
  for (int row = S.top < 0 ? -S.top : 0; row < S.h && S.top + row < 91; row++) {
    const int y = unit(row);
    int g13[2] = {}, g20[2] = {};
    for (int c = 0; c < 2; c++)
      if (ce[c])
        g13[c] = flBell(y - cy[c], 315) * ce[c] >> 8, g20[c] = flBell(y - cy[c], 205) * ce[c] >> 8;
    int vy = (58 - y) * 1024 / 55;
    for (int col = left < 0 ? -left : 0; col < S.w && left + col < W; col++) {
      int i = row * S.w + col, x = unit(col), h = x < 70 ? 69 - x : x - 70, n = row * half + (col < half ? half - 1 - col : col - half);
      const u8 *kd = S.kind[S.px[i >> 1] >> (i & 1) * 4 & 15];
      int sh = (S.shine[n >> 1] >> (n & 1) * 4 & 15) * 67 / 15;  // of 256
      u32 pi = picIdx(*S.pic, (u32)col, (u32)row);
      int ln = pi ? S.pic->pal[pi * 4 + 1] * kd[0] / 245 : 0;  // of 255
      if (!ln && !sh)
        continue;
      int tone = flMix(kd[2], kd[1], (int)g_headE), L = 0, X[3] = { 0, 0, 0 };
      if (wk >= 0) {
        int d = dist[y][h];
        int ed = flClip((ring - d) * 256 / 40, 256), wave = flBell(d - ring + 16, 186) * fade >> 8;
        L = (wave * tone >> 8) * 333 >> 8;
        L += (flBell(d, 79) * sw >> 8) * dr * 154 >> 16;
        tone = tone * (70 + (186 * ed >> 8)) >> 8;
      }
      if (t.tun >= 0) {
        int sx = (x * 2 - 139) * 1024 / 140, v = vy + sx / 5 - (int)((u32)(sx * sx) >> 10) * 36 / 256;
        for (int q = 0; q < 2; q++) {
          int d = v - (s - q * 276), g = flBell(d, d > 0 ? 73 : 27);
          L += q ? g * 7 / 10 : g;
        }
      }
      if (sh && L > 0 && wk < 0)
        for (int c = 0; c < 3; c++)
          X[c] = (L * sh * 205 >> 16) * lc[x][c];
      for (int c = 0; c < 2; c++)
        if (ce[c]) {
          int sd = c ? 1 : -1, px = (x * 2 - 139) / 2 - sd * cx[c] - sd * (y - cy[c]) * 90 / 256;
          int g = flBell(px, 241) * g13[c] >> 8, side = flClip(128 + sd * (x * 2 - 139) * 358 / 140, 256) * g20[c] * 115 >> 16;
          int v = (ln * (g * 6 / 5 + side) >> 8) + (sh * g >> 8);
          const Rgb &q = c ? m.c2 : m.c1;
          X[0] += v * q.r, X[1] += v * q.g, X[2] += v * q.b;
        }
      u8 *p = g_hud + ((S.top + row) * W + left + col) * 4;
      for (int c = 0; c < 3; c++) {
        int v = ((ln * tone >> 8) * amb[x][c] + (ln * L * 269 >> 16) * lc[x][c] + X[c]) >> 8;
        v = flClip(v, 255) * a >> 8;
        p[2 - c] = p[2 - c] > v ? p[2 - c] : (u8)v;
      }
    }
  }
  const bool red = t.red >= 0;
  const int lamp[3] = { red ? 56 : 255, red ? 48 : 244, red ? 255 : 236 };  // b, g, r
  int glow = red ? 240 : 58 + (219 * sw >> 8);
  const int N = S.lw * S.lh;
  for (int y = 0; y < S.lh; y++)
    for (int x = 0; x < S.lw; x++)
      for (int sd = 0; sd < 2; sd++) {
        const u8 *l = S.lamp + y * S.lw + x;
        int e = red ? t.red : 256, g = l[N] * glow >> 8;
        int d = (l[0] > g ? l[0] : g) * dr >> 8, h = x + S.lx;
        g = wk >= 0 ? l[N * 3] * 2 / 5 : l[N * 3] * 3 / 10;  // the brow: from its outer end inwards
        int b = (l[N * 2] > g ? l[N * 2] : g) * flClip((brow * 7 / 5 - (62 - h * 10 / S.z) * 256 / 42) * 3, 256) >> 8, at = W / 2 + g_carDx + (sd ? h : -1 - h);
        if (at < 0 || at >= W)
          continue;
        d = (d > b * 243 >> 8 ? d : b * 243 >> 8) * e >> 8;
        u8 *p = g_hud + ((S.top + S.ly + y) * W + at) * 4;
        for (int c = 0; c < 3; c++) {
          int v = flClip(d * lamp[c] >> 8, 255) * a >> 8;
          p[c] = p[c] > v ? p[c] : (u8)v;
        }
      }
}
void flBrow(int sd, Rgb c, u32 e) {  // a turn signal: the brow of that side; its daytime light stays on (the driver)
  const FlSet &S = kFlSet[g_flNear];
  const u8 *l = S.lamp + S.lw * S.lh * 2;
  for (int i = 0, n = S.lw * S.lh; i < n; i++) {
    int v = l[i] > l[i + n] * 3 / 4 ? l[i] : l[i + n] * 3 / 4, h = i % S.lw + S.lx;
    if (v)
      blend256(W / 2 + g_carDx + (sd ? h : -1 - h), S.top + S.ly + i / S.lw, c, (u32)v * e >> 8);
  }
}
int flFloorWake(int ms) {
  int sw = flBell(ms - 950, ms < 950 ? 12 : 7), dr = flEase((ms - 420) * 256 / 380);
  return (31 + (97 * flEase((ms - 500) * 256 / 500) >> 8) + (154 * sw * dr >> 16)) * 164 >> 8;  // 82: as awake
}
void flWaking(int ms, int a = 256) {  // a frame of it waking, over what is there
  const FlMode &m = kFlMode[flKind()];
  FlLight t;
  t.wake = ms;
  if (a >= 256)
    flFloor(m, flFloorWake(ms));
  flDraw(m, m, 999, t, a);
}
// frame f of its way in (playFrontIntro, 40 ms each), drawn by introCar: in its colours, dark, under one lamp it passes
void flDrive(int f) {
  const FlMode &m = kFlMode[flKind()];
  g_headE = g_lights ? 256 : 0;  // lampEnvelopes does not run meanwhile
  const Pic &pc = *kIntroPic[kIntroPathCell[f]];
  int x0 = kIntroPathX[f] - (int)pc.w / 2, inv = (int)hud::udiv(1u << 18, pc.w), t = (f - 3) * 40;
  int s = -225 + 1659 * flClip(t - 160, 1950) / 1620;  // of 1024 of its length, from its nose
  int bs = 97 - (64 * flEase((t - 1500) * 256 / 600) >> 8);
  int lx = x0 + (s * (int)pc.w >> 10), pool = flClip(77 * (1900 - t) / 400, 77);
  for (int x = 7; x < 270; x++) {  // introCar's own columns
    int e = flEase((x - x0) * inv >> 10), bot = -1;
    int am[3], lc[3], c3[3] = { 200, 226, 255 };
    for (int i = 0; i < 3; i++)
      am[i] = flMix(m.a[i], m.b[i], e) * bs >> 8, lc[i] = flMix(m.la[i], m.lb[i], e);
    for (int y = 0; y < 98; y++) {
      const u8 *p = g_hud + (y * W + x) * 4;
      if (p[1] > 77)
        bot = y;
    }
    u32 sheen = 0;
    int px = flBell(x - lx, 89) * pool >> 8;
    for (int y = 0; y < 98; y++) {
      u8 *p = g_hud + (y * W + x) * 4;
      int v = p[1];
      if (!sheen && v > 77)
        sheen = 17000;  // .26 of 65536, fading down the body
      int d = ((x - x0) * inv >> 8) - s + (y - 46) * 13 / 4, L = flBell(d, d > 0 ? 53 : 20);
      int sh = y <= bot ? (int)(sheen * (u32)L >> 16) : 0, po = y > 86 ? (px * flBell(y - 93, 1138) >> 8) * (255 - v) >> 8 : 0;
      sheen = sheen * 237 >> 8;
      for (int i = 0; i < 3; i++) {
        int o = (v * (am[i] + (L * lc[i] * 282 >> 16)) >> 8) + (sh * lc[i] >> 8), q = po * c3[i] >> 8;
        p[2 - i] = (u8)flClip(o > q ? o : q, 255);
      }
    }
  }
  int k = flClip((f - 57) * 43, 256);  // the last quarter of a second: it is the front car, dark
  if (k) {
    for (int i = 0; i < W * 98 * 4; i++)
      g_hud[i] = (u8)(g_hud[i] * (256 - k) >> 8);
    flWaking(0, k);
  }
}
// the usual screen's car; sig: the turn signal lit now (1 left, 2 right, 3 both)
void flCar(int sig, int gps10, u32 now) {  // gps10: the GPS speed, km/h x10, -1 none
  alignas(8) static int kind = -1, was = 0, what = 0;  // what: the light passing now
  alignas(8) static u32 tMode = 0, tFx = 0, tNext = 0;
  int k = flKind();
  if (g_flSlept)
    g_flSlept = false, g_flT = now ? now : 1, what = 0;
  if (kind < 0 || (k != kind && now - g_flT < 1000u))
    kind = was = k;
  if (k != kind)
    was = kind, kind = k, tMode = now ? now : 1, what = 0, tNext = now + 1400;
  const FlMode &m = kFlMode[k];
  u32 el = tMode ? now - tMode : 99999u, up = now - g_flT;
  FlLight t;
  if (up < (u32)kFlWake) {
    t.wake = (int)up, what = 0, tNext = g_flT + (u32)kFlWake + 1000;
    g_fastUntil = g_smoothUntil = now + 200;
  }
  int v = g_carSpeed >= 0 ? g_carSpeed : gps10 < 0 ? -1 : gps10 / 10, rest = !v ? m.rest * 2 : v <= 60 ? m.rest : v >= 120 ? m.rest / 2 : m.rest - m.rest * (v - 60) / 120;
  if (sig || g_turnNow || g_lampWarn || warnOn())
    what = 0, tNext = now + (u32)rest;
  if (!what && (int)(now - tNext) >= 0) {  // standing still too, half as often (the driver)
    alignas(8) static int last = 2;
    what = last = m.what == 3 ? 3 - last : m.what;
    tFx = now;
  }
  if (what) {
    int p = (int)(now - tFx);
    if (what == 1)
      t.tun = p * 256 / 2185;
    else {
      p = (int)hud::udiv((u32)p << 8, m.slow);  // ms at its own pace
      t.city[0] = p < 1900 ? p * 256 / 1900 : -1;
      t.city[1] = p >= 1250 && p < 3150 ? (p - 1250) * 256 / 1900 : -1;
    }
    if (what == 1 ? p >= 2185 : p >= 3150)
      what = 0, t.tun = t.city[0] = t.city[1] = -1, tNext = now + (u32)rest;
    else
      g_fastUntil = now + 200;
  }
  if (g_lampWarn)
    t.red = (int)g_lampRed;
  if (!g_flNear)  // near, its wheels are out of the picture
    flFloor(m, t.wake < 0 ? 82 : flFloorWake(t.wake));
  int reach = 999;
  if (el < 1400)
    reach = sweepReach(el), g_fastUntil = g_smoothUntil = now + 200;
  flDraw(m, kFlMode[was], reach, t, 256);
  for (int sd = 0; sd < 2; sd++)
    if (sig & (sd ? 2 : 1))
      flBrow(sd, kLampAmber, g_blinkE);
}
// a drawing already there: its grey lines in its colours, w px wide in the middle, at t of 256
void flLines(int w, int t) {
  const FlMode &m = kFlMode[flKind()];
  for (int x = 0; x < W; x++) {
    int e = flEase((x - g_carDx - W / 2 + w / 2) * 256 / w), am[3];
    for (int i = 0; i < 3; i++)
      am[i] = flMix(m.a[i], m.b[i], e) * t >> 8;
    for (int y = 0; y <= kCarBottom; y++) {
      u8 *p = g_hud + (y * W + x) * 4;
      if (p[1] && p[0] - p[1] < 12 && p[1] - p[0] < 12 && p[2] - p[1] < 12 && p[1] - p[2] < 12)
        for (int i = 0, v = p[1]; i < 3; i++)
          p[2 - i] = (u8)flClip(v * am[i] >> 8, 255);
    }
  }
}
int flTone() { return flMix(210, 118, (int)g_headE); }  // of the whole, by day and at night
// its other drawings, already there (turning round for a turn signal, from behind): their lines in its colours too; the turn's tail lights, there one red
// area (the driver: too red), as those it ends with: a rim, the glass darker
void flBody() {
  const int red = 240;
  for (int i = 0; i < W * (kCarBottom + 2); i++) {
    const u8 *p = g_hud + i * 4;
    g_haloTmp[i] = p[2] > 60 && p[2] > p[1] * 3 && p[2] > p[0] * 3;
  }
  flLines(120, flTone());
  for (int x = 0; x < W; x++)
    for (int y = 0; y <= kCarBottom; y++) {
      u8 *p = g_hud + (y * W + x) * 4;
      const u8 *l = g_haloTmp + y * W + x;
      if (*l && y && x && x < W - 1) {
        int k = l[-1] && l[1] && l[-W] && l[W] ? 128 : red;
        for (int i = 0; i < 3; i++)
          p[i] = (u8)(p[i] * k >> 8);
      }
    }
}
// the close-up: the front car k of 256 of its way near, there or still coming (dark if it is to wake)
void flNear(int k, int sig, int gps10, u32 now) {
  g_flNear = k >= 256;
  if (k >= 256)
    flCar(sig, gps10, now);
  else if (k <= 0) {
    const FlMode &m = kFlMode[flKind()];
    FlLight t;
    if (g_flSlept)
      t.wake = 0;
    flFloor(m, g_flSlept ? flFloorWake(0) : 82);
    flDraw(m, m, 999, t, 256);
  }
  g_flNear = false;
}
