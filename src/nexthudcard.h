// nexthud-aa (patches/nexthud-22-v0.5.0-screen.patch includes it before screenRoute): the cards' route guidance (docs/design/cards.md) in place of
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
  if (waySign(st, cx, cy + 30, 60, c))
    return;
  const int hw = 44, tall = 472;  // 1/8 px: half the line, the whole height
  int turn = 0, hl = 168, hh = 148;  // ... the head's length and half its width
  bool u = false;
  CardBox bb;
  auto snap = [](int v, int w) { return v - ((v + w) & 7); };  // the line's sides on whole pixels
  g_layerSum = true;  // one shape: no seams between the pieces, no bumps
  if (st.type == 4 || st.type == 18 || st.type == 26) {  // a U-turn, to the left where one drives on the right
    const int sx = st.side == 1 ? 1 : -1, r = 120, mx = snap(cx * 8 + sx * (hw - hh) / 2, hw), top = cy * 8 - tall / 2, y = top + r + hw;
    const int xs = mx - sx * r, xh = mx + sx * r, yh = y + 100;
    P8 s[4] = { { xs - hw, y }, { xs + hw, y }, { xs + hw, top + tall }, { xs - hw, top + tall } }, d[4] = { { xh - hw, y }, { xh + hw, y }, { xh + hw, yh }, { xh - hw, yh } },
       h[3] = { { xh - hh, yh }, { xh + hh, yh }, { xh, yh + hl } };
    layerBegin();
    fillConvexA(s, 4, c, 16), ringBand(mx, y, r, hw, -90, 90, c), fillConvexA(d, 4, c, 16), fillConvexA(h, 3, c, 16);
    layerEnd(c, 256, 256);
  } else if (st.type == 6 || st.type == 7 || st.type == 19 || (st.type >= 28 && st.type <= 46)) {  // a roundabout: its ring, the way round it
    const int rw = 40, r = 112, arm = r + 48, l = 136, hf = 120, m = st.side == 1 ? -1 : 1, way = hud::rbArc(st.angle * m), e = (180 - way) * m;
    const int dx = hud::isin(e), dy = -hud::icos(e), ex = dx * arm / 1024, ey = dy * arm / 1024, nx = -dy * rw / 1024, ny = dx * rw / 1024;
    P8 h[3] = { { ex + dx * l / 1024, ey + dy * l / 1024 }, { ex - dy * hf / 1024, ey + dx * hf / 1024 }, { ex + dy * hf / 1024, ey - dx * hf / 1024 } };
    P8 a[4] = { { dx * r / 1024 + nx, dy * r / 1024 + ny }, { ex + nx, ey + ny }, { ex - nx, ey - ny }, { dx * r / 1024 - nx, dy * r / 1024 - ny } },
       s[4] = { { -rw, r }, { rw, r }, { rw, r + 92 }, { -rw, r + 92 } }, o[2] = { { -r - rw, -r - rw }, { r + rw, r + rw } };
    bb.add(h, 3), bb.add(s, 4), bb.add(o, 2);
    int mx = snap(cx * 8 - (bb.l + bb.r) / 2, rw), my = snap(cy * 8 - (bb.t + bb.b) / 2, rw);
    layerBegin();
    ringBand(mx, my, r, rw, 0, 360, c);
    layerEnd(Rgb{ 96, 104, 114 }, 256, 256);
    layerBegin();
    cardFill(s, 4, mx, my, c), disc8(mx, my + r, rw, rw, c, 16), disc8(mx + dx * r / 1024, my + dy * r / 1024, rw, rw, c, 16), ringBand(mx, my, r, rw, m > 0 ? e : 180, m > 0 ? 180 : 180 + way, c), cardFill(a, 4, mx, my, c), cardFill(h, 3, mx, my, c);
    layerEnd(c, 256, 256);
  } else if (!turnOf(st, turn, u) || u) {  // a ferry ...: the flat picture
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
    const bool slant = turn && turn != 90 && turn != -90;  // 45 or 135 degrees: a right-angled head, its edges straight up and across
    const int arm = slant ? (turn > 90 || turn < -90 ? 247 : 156) : turn ? 164 : 44;  // past the bend: the head's edges on whole pixels
    if (slant)
      hl = hh = 156;
    int dx = hud::isin(turn), dy = -hud::icos(turn), ex = dx * arm / 1024, ey = dy * arm / 1024, nx = -dy * hw / 1024, ny = dx * hw / 1024;
    P8 h[3] = { { ex + dx * hl / 1024, ey + dy * hl / 1024 }, { ex - dy * hh / 1024, ey + dx * hh / 1024 }, { ex + dy * hh / 1024, ey - dx * hh / 1024 } };
    P8 a[4] = { { nx, ny }, { ex + nx, ey + ny }, { ex - nx, ey - ny }, { -nx, -ny } }, o[12];
    for (int i = 0; i < 12; i++)
      o[i] = P8{ hud::isin(i * 30) * hw / 1024, -hud::icos(i * 30) * hw / 1024 };
    bb.add(h, 3), bb.add(a, 4), bb.add(o, 12);
    int foot = bb.t + tall > bb.b ? bb.t + tall : bb.b;
    P8 s[4] = { { -hw, 0 }, { hw, 0 }, { hw, foot }, { -hw, foot } };
    bb.add(s, 4);
    int mx = snap(cx * 8 - (bb.l + bb.r) / 2, hw), my = snap(cy * 8 - (bb.t + bb.b) / 2, hw);
    s[2].y = s[3].y = foot - ((foot + my) & 7);
    layerBegin();
    cardFill(h, 3, mx, my, c), cardFill(a, 4, mx, my, c), cardFill(o, 12, mx, my, c), cardFill(s, 4, mx, my, c);
    layerEnd(c, 256, 256);
  }
  g_layerSum = false;
}
// the arrow just drawn, flat on black: a soft light from the upper left, brighter at the head than at the foot, its shade falling off gently
// over the whole width of the line
void cardRelief(int cx, int cy, bool across) {  // across: a U-turn, its head at the left
  const int bw = 100, bh = 72, x0 = cx - bw / 2, y0 = cy - bh / 2;
  alignas(8) static u8 cv[bw * bh], hi[2][bw * bh];
  int top = bw, foot = 0;
  for (int y = 0; y < bh; y++)
    for (int x = 0; x < bw; x++) {
      const u8 *p = g_hud + ((y0 + y) * W + x0 + x) * 4;
      u8 v = p[0] > p[1] ? p[0] : p[1];
      cv[y * bw + x] = v = v > p[2] ? v : p[2];
      int e = across ? x : y;
      if (v > 60)
        top = e < top ? e : top, foot = e > foot ? e : foot;
    }
  if (foot <= top)
    return;
  memset(hi, 0, sizeof hi);
  memcpy(hi[0], cv, sizeof cv);
  for (int n = 0; n < 6; n++) {  // the height: rounded over the line's whole width (6 px), so the shade has no edge of its own
    const u8 *a = hi[n & 1];
    const int d = n & 1 ? bw : 1;
    for (int i = 2 * bw; i < (bh - 2) * bw; i++)
      hi[~n & 1][i] = (u8)((a[i - 2 * d] + a[i - d] + a[i] + a[i + d] + a[i + 2 * d]) * 205 >> 10);
  }
  const u32 step = hud::udiv(65536u, (u32)(foot - top));
  for (int y = 3; y < bh - 3; y++)
    for (int x = 3; x < bw - 3; x++) {
      const int i = y * bw + x, v = cv[i], e = across ? x : y;
      if (!v)
        continue;
      u8 *p = g_hud + ((y0 + y) * W + x0 + x) * 4;
      int t = e <= top ? 0 : (int)((u32)(e - top) * step >> 8);
      t = t > 256 ? 256 : t;
      const int l = hi[0][i + 2 * bw + 2] - hi[0][i - 2 * bw - 2];  // lit > 0, in shade < 0
      int f = 256 - (t * 76 >> 8), w = (256 - t) * 44 >> 8;  // from the head to the foot 256 to 180; toward white at the head
      if (l > 0)
        w += l * 70 >> 8;
      else
        f = f * (256 + l * 80 / 256) >> 8;
      for (int c = 0; c < 3; c++) {
        int q = p[c] * f >> 8;
        q += (v - q) * w >> 8;
        p[c] = (u8)(c == 2 ? q * (256 - (t * 60 >> 8)) >> 8 : q);
      }
    }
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
  const int xl = 26, xr = 250, line = 36, mid = 76, xd = 124, yb = kSongY - 5;  // the line's ends and row, the middle under it, the distance's left, the bottom line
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
    const char *t = warnText(130);
    right -= warnDraw(0, 0, t, kRed, false);
    warnDraw(right, yt, t, g_w.red ? kRed : kAmber);
    right -= 10;
  }
  snprintf(street, sizeof street, "%s", st.road);
  u32 n = routeItems(st, in, 1, street, "");
  drawItems(n, in.rmode[0], xl, right - xl, yt, 2, strHash(lineKey(st, in, 1), street), now);
  rect(xl, line, xr, line + 1, mtvSpeeding(st.speed) || (g_w.on && g_w.red) ? kRed : Rgb{ 150, 156, 166 });
  // under it: the way, its distance, and the lanes, or the guidance after it
  if (arriving(st)) {  // the destination: the car and the pin as on the other screens
    int gy = line + 5 - (g1->y * kBk >> 8), f = line + 5 + ((int)g1->h * kBk >> 8), x = xl + textSmall(kBig, xl - (g0 ? g0->x : 0), gy, num, kWhite, kBk, kBs) + 1;
    x += text(kUn[2], x, f, unitName(st.units), unitCol(kWhite));
    text(kSmall, x + 8, f - footOf(kSmall), "도착", kWhite);
    arriveSide(st, shownM(st), now, yb - 3);
  } else {
  int nl = st.laneOwn != 2 ? st.nl : 0, dh = (int)g1->h, lh = nl > 6 ? 16 : 20;
  bool next = !nl && g_nextMode != 2 && st.nextType && st.nextS[0];
  int y = mid - (dh + (nl ? 12 + lh : next ? 26 : 0)) / 2;
  cardArrow(st, 72, mid, roadAcc(accent()));
  cardRelief(72, mid, st.type == 4 || st.type == 18 || st.type == 26);
  int x = xd - (g0 ? g0->x : 0);
  x += text(kBig, x, y - g1->y, num, kWhite) + 1;
  x += text(kUn[2], x, y + dh, unitName(st.units), unitCol(kWhite));
  if (isExit(st))
    text(kSmall, x + 8, y + dh - footOf(kSmall), "\uE004", kWhite);
  if (nl)
    cardLanes(st, nl, xd, y + dh + 11 + lh, lh, nl > 6 ? 15 : nl > 4 ? 20 : 26);
  else if (next)
    nextGuide(st, xd + 13, xd + 19, y + dh + 25);
  }
  // the bottom line, all on one foot
  drawItems(routeItems(st, in, 2, "", ""), in.rmode[1], g_gauge ? 34 : 50, g_gauge ? 168 : 178, yb, 0, lineKey(st, in, 2), now);
  if (g_gauge) {
    drawGauges(st, true, g_blinkLit, now);
    drawGear(234, yb + foot - gd->y - (int)gd->h, true);  // where the upright gauge has it
  }
}
