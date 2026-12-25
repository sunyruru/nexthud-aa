// nexthud-aa: the sport screen (sport, "Gear display" off, no route): NEXTHUD's sportPanel with its figures inside the rings in the
// chosen number font, small pale units, and M TrackView's colours, toned down, in both rings (docs/design/trackview.md). Included by
// nexthud.h after nexthudgauge.h (patches/nexthud-08-v0.2.9-beta-units.patch).
int mtvUnit(int nm, bool lb);  // nexthudtrack.h
// the gauges' colours at f (0 .. 1000 of the ring; the engine speed: 7000)
Rgb spColour(int f) {
  alignas(8) static const short kC[6][4] = { { 0, 84, 138, 196 }, { 280, 206, 222, 238 }, { 560, 232, 214, 158 }, { 710, 236, 178, 62 }, { 860, 232, 104, 30 }, { 930, 226, 40, 30 } };
  if (f >= 930)
    f = 929;
  int i = 0;
  while (i < 4 && f >= kC[i + 1][0])
    i++;
  int k = (int)hud::udiv((u32)((f - kC[i][0]) * 256), (u32)(kC[i + 1][0] - kC[i][0]));
  return gMix(Rgb{ (u8)kC[i][1], (u8)kC[i][2], (u8)kC[i][3] }, Rgb{ (u8)kC[i + 1][1], (u8)kC[i + 1][2], (u8)kC[i + 1][3] }, k);
}
void spRing(int cx, int cy, int r, int fill16, int peak, bool red, int lv) {  // red: all of it, at the light lv
  alignas(8) const Rgb grey = { 58, 63, 72 }, black = { 0, 0, 0 }, hot = { 226, 40, 30 };
  for (int i = 0; i < 30; i++) {
    int a = 135 + i * 9, b = a + 7, f = fill16 - i * 16;
    u32 a16 = f <= 0 ? 0u : f >= 16 ? 16u : (u32)f;
    Rgb c = spColour(i * 1000 / 30);
    if (red)
      c = gMix(black, hot, lv);
    ringSeg(cx, cy, r - 4, r, a, b, grey, 5);
    if (a16 || i == peak) {
      ringSeg(cx, cy, r - 4, r, a, b, c, a16 ? a16 : 9u);
      ringSeg(cx, cy, r, r + 2, a, b, c, (a16 ? a16 : 9u) >> 3);
    }
  }
}
int spText(const Font &f, int cx, int base, const char *s, Rgb c, int k, int maxW) {  // centred on cx, its feet on row base; k of 256, smaller when wider than maxW
  int w = textWidth(f, s);
  if (w * k >> 8 > maxW)
    k = (int)hud::udiv((u32)maxW * 256u, (u32)w);
  const Glyph *z = glyph(f, '0');
  int foot = z ? z->y + (int)z->h : 20;
  textSmall(f, cx - (w * k >> 9), base - (foot * k >> 8), s, c, k, (int)hud::udiv(65536u, (u32)k));
  return w * k >> 8;
}
void sportPanelAA(u32 now) {
  extern int g_rpm, g_torque, g_unit[2];
  extern bool g_torqueOk;
  g_fastUntil = now + 400;
  int target = g_rpm > 0 ? (g_rpm > 9999 ? 9999 : g_rpm) : 0;
  g_rpmShown += (target - g_rpmShown) * 96 >> 8;
  if (target - g_rpmShown < 30 && g_rpmShown - target < 30)
    g_rpmShown = target;
  if (g_rpmShown >= g_rpmPeak || now - g_rpmPeakT > 1000)
    g_rpmPeak = g_rpmShown, g_rpmPeakT = now;
  bool shift = g_rpmShown >= 6000;
  int lv = shift ? ((now / 120) & 1 ? 90 : 256) : 256;
  alignas(8) const Rgb red = { 255, 56, 40 };
  const int ly = 115, lx = 46, rx = W - 46, r = 25;  // the rows from 134 on fade at the left (docs/design/hud-area.md)
  alignas(8) char t[8];
  if (g_torqueOk) {
    alignas(8) static int full = 500;
    int tq = g_torque < 0 ? 0 : g_torque > 1999 ? 1999 : g_torque;
    while (tq > full)  // a stronger car
      full += 250;
    spRing(lx, ly, r, (int)hud::udiv((u32)(tq * 480), (u32)full), -1, false, 256);
    bool lb = g_unit[0] == 2;
    snprintf(t, sizeof t, "%d", mtvUnit(tq, lb));
    spText(kNum, lx, ly + 5, t, kWhite, 224, 34);
    spText(kNum, lx, ly + 18, lb ? "lb-ft" : "Nm", unitCol(kWhite), 128, 26);
  }
  int rr = rr2(g_rpmShown);
  spRing(rx, ly, r, rr * 480 / 7000, g_rpmPeak >= 7000 ? 29 : g_rpmPeak * 30 / 7000, shift, lv);
  if (g_gear != '-') {
    alignas(8) char l[4], d[2];
    gearNow(l);
    d[0] = l[1], d[1] = l[1] = 0;
    int k = 224, w1 = textWidth(kNum, l) * k >> 8, w2 = d[0] ? textWidth(kNum, d) * k >> 8 : 0;
    if (w1 + w2 > 34)
      k = 224 * 34 / (w1 + w2), w1 = textWidth(kNum, l) * k >> 8, w2 = d[0] ? textWidth(kNum, d) * k >> 8 : 0;
    const Glyph *a = glyph(kNum, (u8)l[0]), *b = d[0] ? glyph(kNum, (u8)d[0]) : a;
    int x = rx - (w1 + w2) / 2;
    if (a && b)  // the middle of what is seen, not of the advances; its feet on the torque's row: the middle of the ring's open arc
      x = rx - (((a->x + b->x + (int)b->w) * k >> 8) + (d[0] ? w1 : 0)) / 2;
    spText(kNum, x + w1 / 2, ly + 5, l, l[0] == 'M' ? kMtvLight : d[0] ? kUnit : kWhite, k, 99);
    if (d[0])
      spText(kNum, x + w1 + w2 / 2, ly + 5, d, kWhite, k, 99);
  }
  snprintf(t, sizeof t, "%d", g_rpmShown);
  spText(kMid, W / 2, 116, g_rpm >= 0 ? t : "-", shift ? gMix(Rgb{ 0, 0, 0 }, red, lv) : kWhite, 218, 92);
  spText(kNum, W / 2, 131, "rpm", unitCol(kWhite), 136, 60);
  int half = 46, lit = rr * half / 7000;
  for (int x = -half; x <= half; x++) {
    int d = x < 0 ? -x : x;
    bool on = d <= lit;
    Rgb c = !on ? Rgb{ 140, 146, 156 } : shift ? gMix(Rgb{ 0, 0, 0 }, red, lv) : spColour(d * 1000 / half);
    blend(W / 2 + x, 139, c, on ? 14u : 3u);
    if (on)
      blend(W / 2 + x, 138, c, 3), blend(W / 2 + x, 140, c, 3);
  }
}
