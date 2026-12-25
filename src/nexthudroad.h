// nexthud-aa: the basic theme's road (the close-up, 7, has the same) in another colour (menu: HUD theme > Road colour, nexthud_road_color): the way, its arrow and the
// lanes to take, all drawn in kCyan, changed after they are drawn; grey, white, red and amber stay. Included by nexthud.h
// (patches/nexthud-11-v0.2.11-road.patch). docs/design/road-color.md. Whole numbers only and no division by a variable but hud::udiv.
#pragma once

alignas(8) u32 g_roadCol = 0;  // 0 Sky (as NEXTHUD draws it), 1 Ice White, 2 BMW Blue, 3 M Color, 4 Hot Pink, 5 ALPINA Green, 6 Sunset
struct RoadCol {
  Rgb acc;   // the small arrow beside the distance
  u8 n;      // how many colours, near to far (M Color: left to right)
  Rgb c[7];
};
alignas(8) const RoadCol kRoadCol[6] = {
  { { 225, 238, 255 }, 2, { { 225, 238, 255 }, { 225, 238, 255 } } },
  { { 110, 200, 255 }, 3, { { 125, 212, 255 }, { 60, 150, 255 }, { 25, 85, 235 } } },
  { { 90, 190, 255 }, 7, { { 95, 190, 255 }, { 95, 190, 255 }, { 50, 70, 190 }, { 60, 50, 150 }, { 120, 40, 110 }, { 235, 45, 55 }, { 235, 45, 55 } } },
  { { 255, 60, 175 }, 3, { { 255, 35, 150 }, { 255, 45, 205 }, { 150, 60, 255 } } },
  { { 130, 230, 100 }, 4, { { 165, 235, 85 }, { 25, 205, 125 }, { 15, 140, 165 }, { 45, 75, 205 } } },
  { { 255, 175, 50 }, 3, { { 255, 205, 50 }, { 255, 120, 60 }, { 255, 70, 150 } } },
};
inline bool roadColOn() { return (g_theme == 0 || g_theme == 7) && !g_dot && g_roadCol && g_routeArrow != 2; }  // not the cards: their pictures have their own colours
inline Rgb roadAcc(Rgb c) { return roadColOn() ? kRoadCol[g_roadCol - 1].acc : c; }
// the rows from the horizon to the road's bottom, before the gauges and the next guidance are drawn; early: before the car driving ahead,
// whose stripes keep their own colours: this picture's later call then does nothing
void roadColour(const State &st, bool early = false) {
  alignas(8) static bool done = false;
  bool was = done;
  done = early;
  if ((was && !early) || !roadColOn())
    return;
  const RoadCol &rc = kRoadCol[g_roadCol - 1];
  alignas(8) static u16 inv[256];  // 65535 / v
  if (!inv[1])
    for (u32 v = 1; v < 256; v++)
      inv[v] = (u16)hud::udiv(65535u, v);
  int turn = 0;
  bool uturn = false;
  bool flat = g_routeArrow == 1 || !turnOf(st, turn, uturn);  // no road running off (the floating arrows, a U-turn, a roundabout): the near colours
  for (int y = 40; y <= g_roadBottom && y < H; y++) {
    u8 *row = g_hud + y * W * 4;
    // how cyan a pixel is, of 256 (kCyan itself 256); 0: another colour, kept
    auto cyan = [&](const u8 *p) -> u32 {
      u32 v = p[0] > p[1] ? p[0] : p[1];
      if (v < 6 || p[1] < p[2] || p[0] <= p[2])
        return 0;
      u32 s = (v - p[2]) * inv[v] >> 8;  // the saturation, of 256
      return s < 56 ? 0u : s * 97 >> 6 > 256 ? 256u : s * 97 >> 6;
    };
    int a = W, b = 0;
    if (g_roadCol == 3)  // across the way, from its left to its right end in this row
      for (int x = 7; x < 270; x++)
        if ((row[x * 4] > 30 || row[x * 4 + 1] > 30) && cyan(row + x * 4))
          a = x < a ? x : a, b = x;
    u32 step = b > a ? hud::udiv(65536u, (u32)(b - a)) : 0;
    Rgb c = cyRamp(rc.c, rc.n, (114 - y) * 273 >> (flat ? 7 : 6));
    for (int x = 7; x < 270; x++) {
      u8 *p = row + x * 4;
      u32 k = cyan(p);
      if (!k)
        continue;
      if (g_roadCol == 3)
        c = cyRamp(rc.c, rc.n, x < a ? 0 : (int)((u32)(x - a) * step >> 8));
      u32 v = (p[0] > p[1] ? p[0] : p[1]) * 280 >> 8;  // kCyan's 234 to the colour's full strength
      v = v > 256 ? 256 : v;
      p[2] = (u8)((c.r * k + 245 * (256 - k)) * v >> 16), p[1] = (u8)((c.g * k + 250 * (256 - k)) * v >> 16), p[0] = (u8)((c.b * k + 255 * (256 - k)) * v >> 16);
    }
  }
}
