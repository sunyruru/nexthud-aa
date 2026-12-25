// nexthud-aa (patches/nexthud-z-zzzscreen.patch includes it before screenRoute): the cards' route guidance (docs/design/cards.md) in place of
// NEXTHUD's screenCards. One thin line parts it: over it the road's name and the camera's distance, under it the way, its distance and the
// lanes; below, the gear and the song. The straight gauges at the sides are drawGauges'
void drawGear(int x, int y, bool right);
bool mtvSpeeding(int speed10);
struct CardBox { int l = 1 << 20, t = 1 << 20, r = -(1 << 20), b = -(1 << 20);
  void add(const P8 *p, u32 n) { for (u32 i = 0; i < n; i++) l = p[i].x < l ? p[i].x : l, r = p[i].x > r ? p[i].x : r, t = p[i].y < t ? p[i].y : t, b = p[i].y > b ? p[i].y : b; } };
void cardFill(P8 *p, u32 n, int dx, int dy, Rgb c) {
  for (u32 i = 0; i < n; i++)
    p[i].x += dx, p[i].y += dy;
  fillConvexA(p, n, c, 16);
}
void cardArrow(const State &st, int cx, int cy, Rgb c) {
  int turn = 0;
  bool u = false;
  CardBox bb;
  g_layerSum = true;  // one sheet: no seams between the pieces
  if (!turnOf(st, turn, u) || u) {  // a U-turn, a roundabout, an arrival: the flat picture
    alignas(8) static hud::Shape s;
    alignas(8) static P8 q[hud::kPiecePts];
    s = hud::shapeOf((u32)st.type, st.angle, (u32)st.side);
    for (int pass = 2; pass >= 0; pass--) {  // measuring, the other roads (grey), the way
      layerBegin();
      for (u32 i = 0; i < s.n; i++) {
        u32 k = s.k[i] < hud::kPiecePts ? s.k[i] : hud::kPiecePts;
        for (u32 j = 0; j < k; j++)
          q[j].x = s.p[i][j].x * 168 * 8 / 240, q[j].y = s.p[i][j].y * 168 * 8 / 240;
        if (pass == 2)
          bb.add(q, k);
        else if ((s.t[i] == 1) == (pass == 1))
          cardFill(q, k, cx * 8 - (bb.l + bb.r) / 2, cy * 8 - (bb.t + bb.b) / 2, c);
      }
      if (pass < 2)
        layerEnd(pass ? Rgb{ 96, 104, 114 } : c, 256, 256);
    }
  } else {
    const int hw = 44, hl = 168, hh = 148, arm = turn ? 160 : 40, tall = 472;  // 1/8 px: half the line, the head's length and half its width, past the bend, the whole height
    int dx = hud::isin(turn), dy = -hud::icos(turn), ex = dx * arm / 1024, ey = dy * arm / 1024, nx = -dy * hw / 1024, ny = dx * hw / 1024;
    P8 h[3] = { { ex + dx * hl / 1024, ey + dy * hl / 1024 }, { ex - dy * hh / 1024, ey + dx * hh / 1024 }, { ex + dy * hh / 1024, ey - dx * hh / 1024 } };
    P8 a[4] = { { nx, ny }, { ex + nx, ey + ny }, { ex - nx, ey - ny }, { -nx, -ny } }, o[12];
    for (int i = 0; i < 12; i++)
      o[i] = P8{ hud::isin(i * 30) * hw / 1024, -hud::icos(i * 30) * hw / 1024 };
    bb.add(h, 3), bb.add(a, 4), bb.add(o, 12);
    int foot = bb.t + tall > bb.b ? bb.t + tall : bb.b;
    P8 s[4] = { { -hw, 0 }, { hw, 0 }, { hw, foot }, { -hw, foot } };
    bb.add(s, 4);
    int mx = cx * 8 - (bb.l + bb.r) / 2, my = cy * 8 - (bb.t + bb.b) / 2;
    layerBegin();
    cardFill(h, 3, mx, my, c), cardFill(a, 4, mx, my, c), cardFill(o, 12, mx, my, c), cardFill(s, 4, mx, my, c);
    layerEnd(c, 256, 256);
  }
  g_layerSum = false;
}
void cardLanes(const State &st, int n, int x, int foot, int h, int pitch) {  // from x
  alignas(8) static State m;
  for (int i = 0; i < n; i++, x += pitch) {
    const Lane &ln = st.lanes[i];
    m = st, m.type = 0, m.angle = ln.hl != 1000 ? ln.hl : ln.na ? ln.ang[0] : 0;
    dirArrow(x + 7 + h * (m.angle ? 45 : 30) / 100, foot, h, m, ln.status >= 1 ? kWhite : Rgb{ 84, 90, 100 });
    if (i)
      vLine8(x + 7 - pitch / 2, foot - h, x + 7 - pitch / 2, foot, 4, Rgb{ 70, 76, 86 }, 16);
  }
}
void screenCard(const State &st, const Info &in, u32 now) {
  alignas(8) char num[16];
  alignas(8) static char street[160];
  const int xl = 26, xr = 250, line = 32, mid = 75, xd = 124, yb = kSongY;  // the line's ends and row, the middle under it, the distance's left, the bottom line
  u32 k = 0;
  for (const char *p = st.distS; *p && k + 1 < sizeof num; p++)
    if ((*p >= '0' && *p <= '9') || *p == '.')
      num[k++] = *p;
  num[k] = 0;
  const Glyph *g1 = glyph(kBig, '1'), *g0 = glyph(kBig, (u32)num[0]), *gk = glyph(kSmall, 0xac00), *gd = glyph(kNum, 'D');
  if (!g1 || !gk || !gd)
    return;
  int foot = gk->y + (int)gk->h, yt = line - 5 - foot, right = xr;
  // over the line: the route's top items from the left, a warning at the right end
  if (g_w.on && g_w.text[0]) {
    const char *t = warnText(110);
    right -= unitText(kSmall, 0, 0, t, kRed, 256, false);
    unitText(kSmall, right, yt, t, g_w.red ? kRed : kAmber);
    right -= 10;
  }
  snprintf(street, sizeof street, "%s", st.road);
  u32 n = routeItems(st, in, 1, street, "");
  drawItems(n, in.rmode[0], xl, right - xl, yt, 2, strHash(lineKey(st, in, 1), street), now);
  rect(xl, line, xr, line + 1, mtvSpeeding(st.speed) || (g_w.on && g_w.red) ? kRed : Rgb{ 150, 156, 166 });
  // under it: the way, its distance, and the lanes, or the guidance after it
  int nl = st.laneOwn != 2 ? st.nl : 0, dh = (int)g1->h, lh = nl > 6 ? 16 : 20;
  bool next = !nl && g_nextMode != 2 && st.nextType && st.nextS[0];
  int y = mid - (dh + (nl ? 12 + lh : next ? 26 : 0)) / 2;
  cardArrow(st, 72, mid, roadAcc(accent()));
  int x = xd - (g0 ? g0->x : 0);
  x += text(kBig, x, y - g1->y, num, kWhite) + 2;
  x += text(kUn[2], x, y + dh, unitName(st.units), unitCol(kWhite));
  if (isExit(st))
    text(kSmall, x + 8, y + dh - footOf(kSmall), "\uE004", kWhite);
  if (nl)
    cardLanes(st, nl, xd, y + dh + 11 + lh, lh, nl > 6 ? 15 : nl > 4 ? 20 : 26);
  else if (next)
    nextGuide(st, xd + 13, xd + 19, y + dh + 25);
  // the bottom line, all on one foot
  drawItems(routeItems(st, in, 2, "", ""), in.rmode[1], g_gauge ? 34 : 50, g_gauge ? 168 : 178, yb, 0, lineKey(st, in, 2), now);
  if (g_gauge) {
    drawGauges(st, true, g_blinkLit, now);
    drawGear(234, yb + foot - gd->y - (int)gd->h, true);  // where the upright gauge has it
  }
}
