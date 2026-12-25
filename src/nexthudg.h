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
// M TrackView, the band at the top: in the torque's and the lines' place. Three rows beside the ring, from its top (59) to its foot
// (132): the G now, then the last minute's most, or from 300 m on the turn (t): its arrow and distance, and the road
void gRoad(int x, const char *road) {  // kSmall 296/256 as large; too long: scrolling, as textFit
  const int k = 296, room = 258 - x, w = textWidth(kSmall, road) * k >> 8;
  const Glyph *z = glyph(kSmall, 0xB85C);  // "로": the numbers' font has another foot
  int y = 130 - ((z ? z->y + (int)z->h : 20) * k >> 8), l = g_clipL, r = g_clipR;
  int off = w > room ? scrollOff(strHash(2166136261u, road), w) : 0;
  g_clipL = x, g_clipR = x + room;
  textSmall(kSmall, x - off, y, road, kWhite, k, 65536 / k);
  if (off && x - off + w + 40 < x + room)
    textSmall(kSmall, x - off + w + 40, y, road, kWhite, k, 65536 / k);
  g_clipL = l, g_clipR = r;
  if (w > room)
    endsFade(x, y, room, (int)kSmall.height * k >> 8, off != 0);
}
void gTrack(u32 now, const State *t) {
  alignas(8) static u32 at = 0;
  alignas(8) static int shown = 0;
  bool ok = gStep(now);
  gDial(82, 96, 37, ok);
  const int x = 130, gk = 170, dk = 230, lk = 226, top = glyph(kMid, '8')->y, figs = footOf(kMid) - top;
  const int gh = figs * gk >> 8, foot = 59 + gh + (74 - gh - 20 - (figs * dk >> 8)) / 2 + (figs * dk >> 8);  // the middle row's: the same space above and below it
  if (ok) {
    if (!at || now - at >= 200)
      at = now, shown = gRoot((u32)(g_gX * g_gX + g_gY * g_gY)) / 16;
    alignas(8) char s[8];
    snprintf(s, sizeof s, "%d.%02d", shown / 100, shown % 100);
    int w = textSmall(kMid, x, 58 - (top * gk >> 8), s, kWhite, gk, 65536 / gk);
    text(kUn[1], x + w + 3, 58 + gh, "G", unitCol(kWhite));
  }
  if (t) {
    int a = hasDir(*t) ? 26 : 0;
    if (a)
      dirArrow(x + 18, foot, 20, *t, kCyan);
    int w = textSmall(kMid, x + a, foot - (footOf(kMid) * dk >> 8), t->distS, kWhite, dk, 65536 / dk);
    text(kUn[2], x + a + w + 3, foot, unitName(t->units), unitCol(kWhite));
    gRoad(x, t->road);
    return;
  }
  for (int i = 0; ok && i < 2; i++) {
    int f = i ? 132 : foot;
    diskBlend((x + 4) * 8, (f - 7) * 8, 17, 0, kWhite, 256);
    textSmall(kSmall, x + 13, f - (footOf(kSmall) * lk >> 8), i ? "앞뒤" : "좌우", kUnit, lk, 65536 / lk);
    const int *m = g_gTop + i * 2;
    gFigure(x + 54, f, m[0] > m[1] ? m[0] : m[1], kWhite, 240, false);
  }
}
