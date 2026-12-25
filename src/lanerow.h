// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// lanerow: a row of lane arrows anywhere on the iDrive screen, whatever its place and colours (docs/design/lane-guidance.md): TMAP draws it in its
// card, in a bar under the car or in a bubble at the junction. As lines of letters are found in pictures (Yi and Tian 2011; Epshtein et al. 2010):
// the picture in two, light and dark; its connected pieces of an arrow's size; those as tall as each other, on one line and close together, on one
// plain ground. The net (lanenet.c) then has to know each for an arrow, two at least.
//
// Freestanding, no floating point, no division by a variable: see kombidec.h.
#pragma once
#include "lanecard.h"

namespace lb {

const u32 kPieces = 12000, kLine = 1024, kTries = 48;
struct Piece { kd::u16 x0, y0, x1, y1, up; u8 light; };  // in steps of 2 screen points; up: the piece it belongs to

struct Tone {  // one piece as the net wants it: white on black, whatever its colours
  const Pic &p;
  int lo, hi;
  bool light;
  u32 per;
  Tone(const Pic &pic, const Box &b, bool l) : p(pic), lo(255), hi(0), light(l) {
    u32 m = (b.y1 - b.y0) >> 3;  // with some of its ground
    for (u32 y = b.y0 > m ? b.y0 - m : 0; y < b.y1 + m && y < p.sh; y++)
      for (u32 x = b.x0 > m ? b.x0 - m : 0; x < b.x1 + m && x < p.sw; x++) {
        int v = p.top(x, y);
        lo = v < lo ? v : lo, hi = v > hi ? v : hi;
      }
    int d = hi > lo ? hi - lo : 0;  // off the ground's own unevenness, as lanecard.h's ink
    (light ? lo : hi) += light ? d >> 2 : -(d >> 2);
    per = udiv(255u << 16, hi > lo ? (u32)(hi - lo) : 1u);
  }
  int ink(u32 x, u32 y) const {
    int v = light ? p.top(x, y) - lo : hi - p.top(x, y);
    return v < 0 ? 0 : v > hi - lo ? 255 : (int)((u32)v * per >> 16);
  }
};

inline u32 rootOf(Piece *a, u32 i) {
  while (a[i].up != i)
    i = a[i].up = a[a[i].up].up;
  return i;
}
// The pieces of the picture, every second point of every second line; their number
inline u32 pieces(const Pic &p, Piece *a) {
  alignas(8) static kd::u16 line[2][kLine];
  u32 n = 0, w = p.sw >> 1 < kLine ? p.sw >> 1 : kLine;
  for (u32 y = 0; y < p.sh >> 1; y++) {
    kd::u16 *now = line[y & 1], *old = line[~y & 1];
    bool was = false;
    for (u32 x = 0; x < w; x++) {
      bool light = p.top(x * 2, y * 2) > 149;
      u32 i = kPieces;
      if (x && light == was)
        i = now[x - 1];
      if (y && (a[old[x]].light != 0) == light) {
        u32 j = rootOf(a, old[x]);
        if (i < kPieces && (i = rootOf(a, i)) != j) {  // two that meet here
          Piece &s = a[i], &t = a[j];
          t.x0 = s.x0 < t.x0 ? s.x0 : t.x0, t.x1 = s.x1 > t.x1 ? s.x1 : t.x1, t.y0 = s.y0 < t.y0 ? s.y0 : t.y0, t.y1 = s.y1 > t.y1 ? s.y1 : t.y1;
          s.up = (kd::u16)j;
        }
        i = j;
      }
      if (i == kPieces) {
        if (n == kPieces)
          return 0;  // a picture of specks
        i = n++;
        Piece b = { (kd::u16)x, (kd::u16)y, (kd::u16)(x + 1), (kd::u16)(y + 1), (kd::u16)i, (u8)light };
        a[i] = b;
      }
      Piece &c = a[i];
      c.x0 = x < c.x0 ? (kd::u16)x : c.x0, c.x1 = x + 1 > c.x1 ? (kd::u16)(x + 1) : c.x1, c.y1 = (kd::u16)(y + 1);
      now[x] = (kd::u16)i;
      was = light;
    }
  }
  return n;
}
inline bool beside(const Piece &a, const Piece &b) {  // b: the next one to the right of a on its line
  u32 h = (u32)(a.y1 - a.y0), g = (u32)(b.y1 - b.y0), t = h > g ? h : g, s = h + g - t;
  int d = a.y1 - b.y1;
  return a.light == b.light && b.x0 >= a.x1 && (u32)(b.x0 - a.x1) <= t + (t >> 1) && s * 4 >= t * 3 && (u32)(d < 0 ? -d : d) * 6 <= t;
}
inline bool ground(const Pic &p, u32 x, u32 y, const u8 *c) {
  const u8 *q = p.at(x, y);
  bool s = true;
  for (u32 i = 0; i < 3; i++)
    s = s && q[i] <= c[i] + 16 && q[i] + 16 >= c[i];
  return s;
}
// Is the ground between and around the arrows of one colour? Then b grows to the sides as far as it goes: the arrows not lit, the distance
inline bool plain(const Pic &p, Box &b, bool light) {
  u32 sum[3] = { 0, 0, 0 }, n = 0, off = 0, h = b.y1 - b.y0, m = h >> 3;
  Box r = { b.x0 > m ? b.x0 - m : 0, b.y0 > m ? b.y0 - m : 0, b.x1 + m < p.sw ? b.x1 + m : p.sw, b.y1 + m < p.sh ? b.y1 + m : p.sh };
  alignas(4) u8 c[4];
  for (int k = 0; k < 2; k++) {
    for (u32 y = r.y0; y < r.y1; y += 2)
      for (u32 x = r.x0; x < r.x1; x += 2) {
        int v = p.top(x, y);
        if (light ? v > 110 : v < 190)
          continue;  // an arrow, or its edge
        const u8 *q = p.at(x, y);
        if (!k)
          sum[0] += q[0], sum[1] += q[1], sum[2] += q[2], n++;
        else
          off += !ground(p, x, y, c);
      }
    if (!n)
      return false;
    for (u32 i = 0; i < 3 && !k; i++)
      c[i] = (u8)udiv(sum[i], n);
  }
  if (off * 8 >= n)
    return false;
  for (int side = 0; side < 2; side++)
    for (u32 k = 1, gone = 0; k < h * 12 && gone <= h >> 2; k++) {  // over an arrow's stem
      u32 e = side ? b.x1 : b.x0, some = 0;
      if (side ? e + gone >= p.sw : e < gone + 1)
        break;
      for (u32 y = r.y0; y < r.y1; y++)
        some += ground(p, side ? e + gone : e - gone - 1, y, c);
      gone++;
      if (some * 6 >= r.y1 - r.y0) {
        (side ? b.x1 : b.x0) = side ? e + gone : e - gone;
        gone = 0;
      }
    }
  return true;
}

// The piece out to its faint edge: a picture's second points miss the tips of the head
inline void whole(const Pic &p, Box &b, bool light) {
  const Tone t(p, b, light);
  for (u32 k = (b.y1 - b.y0) >> 3; k; k--) {
    bool l = false, r = false, u = false, d = false;
    for (u32 y = b.y0; y < b.y1; y++)
      l = l || (b.x0 && t.ink(b.x0 - 1, y) > 100), r = r || (b.x1 < p.sw && t.ink(b.x1, y) > 100);
    for (u32 x = b.x0; x < b.x1; x++)
      u = u || (b.y0 && t.ink(x, b.y0 - 1) > 100), d = d || (b.y1 < p.sh && t.ink(x, b.y1) > 100);
    b.x0 -= l, b.x1 += r, b.y0 -= u, b.y1 += d;
  }
}

// The row with the most arrows: their number (0: none), the box they are in, in screen points. p: the whole screen (w: the points from one line to the next).
inline u32 findArrows(const Pic &p, Box &out) {
  alignas(8) static Piece a[kPieces];
  alignas(8) static kd::u16 fit1[512];
  u32 n = pieces(p, a), m = 0, tries = 0, best = 0;
  for (u32 i = 0; i < n && m < 512; i++) {
    const Piece &c = a[i];
    u32 h = (u32)(c.y1 - c.y0) * 2, w = (u32)(c.x1 - c.x0) * 2;
    if (c.up == i && h * 40 >= p.sh && h * 9 <= p.sh && w * 5 >= h && w * 2 <= h * 3 && c.x0 && c.y0 && c.x1 * 2u + 2 < p.sw && c.y1 * 2u + 2 < p.sh)
      fit1[m++] = (kd::u16)i;
  }
  for (u32 s = 0; s < m; s++) {
    u32 c = fit1[s], many = 0;
    bool first = true;
    for (u32 j = 0; j < m && first; j++)
      first = !beside(a[fit1[j]], a[c]);
    Box row = { 0, 0, 0, 0 };
    for (u32 next = c; next < kPieces; c = next) {
      const Piece &q = a[c];
      next = kPieces;
      for (u32 j = 0; j < m; j++)
        if (beside(q, a[fit1[j]]) && (next == kPieces || a[fit1[j]].x0 < a[next].x0))
          next = fit1[j];
      if (!first || (next == kPieces && !many) || tries == kTries)
        break;
      Box b = { q.x0 * 2u - 1, q.y0 * 2u - 1, q.x1 * 2u + 1, q.y1 * 2u + 1 };
      alignas(8) u8 g[kGrid * kGrid];
      int lead = 0;
      tries++;
      whole(p, b, q.light != 0);
      fit(Tone(p, b, q.light != 0), b, g);
      bool arrow = laneNet(g, &lead) > 0 && lead * 2 >= kLead;  // less sure will do: they stand in a row on one ground
      if (arrow) {
        if (!many)
          row = b;
        many++;
        row.x1 = b.x1, row.y0 = b.y0 < row.y0 ? b.y0 : row.y0, row.y1 = b.y1 > row.y1 ? b.y1 : row.y1;
      }
      if ((!arrow || next == kPieces) && many) {
        if (many > 1 && many > best && plain(p, row, q.light != 0))
          best = many, out = row;
        many = 0;
      }
    }
  }
  return best;
}

}  // namespace lb
