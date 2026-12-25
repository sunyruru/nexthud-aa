// nexthud-aa: the G meter (beta): sideways and along, from the car's own acceleration (cpm.cpp "carx", m/s2 x 100; about three a
// second, so the dot glides between them). M TrackView's third gauge, and in the sport modes in the car's place on the sport screen.
// The outer ring is 1.0 G, the inner one 0.5. The dot goes where the body is pushed: down speeding up, up braking (the signs are a
// guess until a drive tells them: docs/design/car-info.md). Included by nexthud.h after nexthudsport.h.
alignas(8) int g_gX = 0, g_gY = 0, g_gTx = 0, g_gTy = 0;  // the dot and its slower tail, 1/16 of 0.01 G
alignas(8) short g_gMax[60][4];                          // each of the last 60 s: the most to the left, right, up, down
alignas(8) int g_gTop[4];                                // ... of them all, 0.01 G
bool gGlide(int &v, int to, int k) {
  int d = to - v;
  v = d < 6 && d > -6 ? to : v + d * k / 256;
  return v != to;
}
bool gStep(u32 now) {  // false: no value came
  alignas(8) static u32 sec = 0;
  if (g_carx[kXAcross] == -9999 || g_carx[kXAlong] == -9999)
    return false;
  int x = g_carx[kXAcross] * 100 / 981, y = g_carx[kXAlong] * 100 / 981;
  u32 s = now / 1000;
  if (!sec || s - sec > 60)
    sec = s - 60;
  while (sec != s) {
    sec++;
    for (int i = 0; i < 4; i++)
      g_gMax[sec % 60][i] = 0;
  }
  const int v[4] = { -x, x, -y, y };
  for (int i = 0; i < 4; i++) {
    short &m = g_gMax[s % 60][i];
    m = v[i] > m ? (short)v[i] : m;
    g_gTop[i] = 0;
    for (int k = 0; k < 60; k++)
      g_gTop[i] = g_gMax[k][i] > g_gTop[i] ? g_gMax[k][i] : g_gTop[i];
  }
  bool a = gGlide(g_gX, x * 16, 64), b = gGlide(g_gY, y * 16, 64), c = gGlide(g_gTx, g_gX, 80), d = gGlide(g_gTy, g_gY, 80);
  if (a || b || c || d)
    g_fastUntil = now + 200;
  return true;
}
int gRoot(u32 v) {
  u32 r = 0;
  for (u32 b = 1u << 15; b; b >>= 1)
    if ((r + b) * (r + b) <= v)
      r += b;
  return (int)r;
}
// the dot's colour: speeding up (down) red > hot pink > purple, braking (up) red > orange > yellow; v: 0.01 G down
Rgb gColour(int v) {
  alignas(8) static const short kC[7][4] = { { -70, 255, 226, 40 }, { -45, 255, 190, 30 }, { -20, 255, 120, 20 }, { 0, 255, 40, 30 }, { 18, 255, 30, 110 }, { 32, 255, 40, 200 }, { 50, 160, 60, 255 } };
  v = v < -70 ? -70 : v > 49 ? 49 : v;
  int i = 0;
  while (v >= kC[i + 1][0])
    i++;
  int k = (int)hud::udiv((u32)((v - kC[i][0]) * 256), (u32)(kC[i + 1][0] - kC[i][0]));
  return gMix(Rgb{ (u8)kC[i][1], (u8)kC[i][2], (u8)kC[i][3] }, Rgb{ (u8)kC[i + 1][1], (u8)kC[i + 1][2], (u8)kC[i + 1][3] }, k);
}
void gDial(int cx, int cy, int r, bool ok) {
  alignas(8) const Rgb line = { 120, 128, 142 }, faint = { 74, 80, 92 };
  diskBlend(cx * 8, cy * 8, r * 8, r * 8 - 9, line, 256);
  diskBlend(cx * 8, cy * 8, r * 4 + 4, r * 4 - 3, faint, 230);
  for (int i = -r; i <= r; i++)
    if (i < -3 || i > 3)
      blend256(cx + i, cy, faint, 150), blend256(cx, cy + i, faint, 150);
  if (!ok)
    return;
  for (int i = 0; i < 4; i++) {  // the last minute's most
    int d = (g_gTop[i] > 100 ? 100 : g_gTop[i]) * r * 8 / 100;
    if (d > r / 2)
      diskBlend(cx * 8 + (i == 0 ? -d : i == 1 ? d : 0), cy * 8 + (i == 2 ? -d : i == 3 ? d : 0), 19, 0, kWhite, 256);
  }
  auto dot = [&](int x, int y, int rad, u32 a, int white) {
    int m = gRoot((u32)(x * x + y * y));
    Rgb c = gColour(y / 16);
    if (m > 1600)  // past 1.0 G: on the ring
      x = x * (int)hud::udiv(1600u * 1024u, (u32)m) / 1024, y = y * (int)hud::udiv(1600u * 1024u, (u32)m) / 1024;
    diskBlend(cx * 8 + x * r / 200, cy * 8 + y * r / 200, rad, 0, white ? gMix(c, kWhite, white) : c, a);
  };
  for (int i = 0; i < 4; i++)
    dot(g_gTx + (g_gX - g_gTx) * i / 4, g_gTy + (g_gY - g_gTy) * i / 4, 24 + i, (u32)(40 + i * 25), 0);
  dot(g_gX, g_gY, 40, 256, 0);
  dot(g_gX, g_gY, 14, 256, 150);
}
void gFigure(int x, int foot, int v, Rgb c, int k, bool right) {  // 0.01 G as "0.6"
  alignas(8) char s[8];
  snprintf(s, sizeof s, "%d.%d", v / 100, v / 10 % 10);
  const Glyph *z = glyph(kNum, '0');
  textSmall(kNum, right ? x - (textWidth(kNum, s) * k >> 8) : x, foot - ((z ? z->y + (int)z->h : 20) * k >> 8), s, c, k, (int)hud::udiv(65536u, (u32)k));
}
void gSport(u32 now) {  // on the sport screen; the most to the left and the right beside it
  const int cx = W / 2, cy = 44, r = 41;
  bool ok = gStep(now);
  gDial(cx, cy, r, ok);
  if (ok)
    gFigure(cx - r - 9, cy + 6, g_gTop[0], kUnit, 200, true), gFigure(cx + r + 9, cy + 6, g_gTop[1], kUnit, 200, false);
}
void gTrack(u32 now) {  // M TrackView, the band at the top: in the torque's and the lines' place
  alignas(8) static u32 at = 0;
  alignas(8) static int shown = 0;
  bool ok = gStep(now);
  gDial(92, 96, 37, ok);
  if (!ok)
    return;
  if (!at || now - at >= 200)
    at = now, shown = gRoot((u32)(g_gX * g_gX + g_gY * g_gY)) / 16;
  alignas(8) char s[8];
  snprintf(s, sizeof s, "%d.%02d", shown / 100, shown % 100);
  int w = text(kMid, 146, 64, s, kWhite);
  text(kUn[2], 146 + w + 3, 64 + footOf(kMid), "G", unitCol(kWhite));
  for (int i = 0; i < 2; i++) {
    diskBlend(151 * 8, (109 + i * 18) * 8, 17, 0, kWhite, 256);
    textSmall(kSmall, 160, 96 + i * 18, i ? "앞뒤" : "좌우", kUnit, 176, 372);
    const int *m = g_gTop + i * 2;
    gFigure(192, 113 + i * 18, m[0] > m[1] ? m[0] : m[1], kWhite, 180, false);
  }
}
