// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// lanecard: TMAP's lanes read off the iDrive screen (docs/design/lane-guidance.md). TMAP gives Android Auto no lanes, but draws them in the top
// row of its green guidance card: an arrow for each, the ones to take orange, the others white, then the distance. The arrows are told apart by
// a small net (lanenet.c); anything unsure: no lanes rather than wrong ones.
//
// Freestanding, no floating point, no division by a variable (the head unit's libc has no __aeabi_uidiv): see kombidec.h.
#pragma once
#include "kombidec.h"

extern "C" int laneNet(const unsigned char *g, int *lead);  // lanenet.c

namespace lb {

using kd::u8;
using kd::u32;

const u32 kGrid = 28, kMaxInk = 24;
const int kLead = 200;  // the class leads the next one by this (x 100), else not known

struct Row {
  u32 n;  // 0 = none
  kd::Lane lanes[kd::kMaxLanes];
};
enum { kNoCard, kNoRow, kUnsure, kRead };
struct Report {  // what the reader (aa_qnx.cpp) sends for one look at the screen
  u32 ms;        // how long it took
  u32 saw;       // kNoCard ..
  Row row;
};
struct Box { u32 x0, y0, x1, y1; };

inline bool same(const Row &a, const Row &b) {
  bool s = a.n == b.n;
  for (u32 i = 0; s && i < a.n; i++)
    s = a.lanes[i].kind == b.lanes[i].kind && a.lanes[i].arrow == b.lanes[i].arrow && a.lanes[i].more == b.lanes[i].more;
  return s;
}
inline u32 udiv(u32 a, u32 b) {
  u32 q = 0, r = 0;
  for (int i = 31; i >= 0; i--) {
    r = (r << 1) | ((a >> i) & 1);
    if (r >= b)
      r -= b, q |= 1u << i;
  }
  return q;
}

struct Pic {  // the screen's upper left part, 4 bytes a pixel (red and blue in either order)
  const u8 *px;
  u32 w, h, sw, sh;  // its size; the whole screen's
  u32 tone;          // the card's own green as found (findTone), its bytes as in px; 0: any green like it
  const u8 *at(u32 x, u32 y) const { return px + (y * w + x) * 4; }
  int top(u32 x, u32 y) const { const u8 *p = at(x, y); int v = p[0] > p[1] ? p[0] : p[1]; return v > p[2] ? v : p[2]; }
  int floor() const {  // where ink begins: well above a light card
    int c = (int)(tone >> 8 & 255) + 30;
    return c > 90 ? c : 90;
  }
  bool ground(u32 x, u32 y, bool foot = false) const {  // the card: (17, 73, 50); foot: or its darker part
    const u8 *p = at(x, y);
    if (tone) {
      bool near = true;
      for (u32 i = 0; i < 3; i++) {
        int c = (int)(tone >> i * 8 & 255);
        near = near && p[i] <= c + 16 && p[i] >= (foot ? c / 2 : c) - 16;
      }
      return near;
    }
    return p[1] < 150 && p[1] >= p[0] + 10 && p[1] >= p[2] + 10 && p[1] * 2 >= p[0] + p[2] + 40;
  }
  int ink(u32 x, u32 y) const { int v = (top(x, y) - floor()) * 255 / 150; return v < 0 ? 0 : v > 255 ? 255 : v; }
  bool on(u32 x, u32 y) const { return ink(x, y) > 100; }
  bool orange(u32 x, u32 y) const {
    const u8 *p = at(x, y);
    int d = p[0] - p[2];
    return on(x, y) && (d > 80 || d < -80);
  }
};

// The card's ground along one line: its longest run (over specks of up to 3 pixels)
inline u32 groundRun(const Pic &p, u32 y, u32 &x0, u32 &x1) {
  x0 = x1 = 0;
  for (u32 x = 0, s = 0, e = 0; x < p.w; x++)
    if (p.ground(x, y)) {
      s = x > e + 3 ? x : s;
      e = x + 1;
      if (e - s > x1 - x0)
        x0 = s, x1 = e;
    }
  return x1 - x0;
}
// The card's own green, lighter by day and darker by night: the commonest of the picture's dark greens (in 8 steps a channel) that ends at both
// sides all the way down, as a card does and a park on the map does not. valinet/nbt-aacp takes the commonest greys for Waze's card in the same way.
inline bool findTone(Pic &p) {
  alignas(8) static u32 some[512];
  u32 in = udiv(p.sh, 90), deep = udiv(p.sh, 10);
  auto bin = [&](u32 x, u32 y) {  // 0: no dark green
    const u8 *q = p.at(x, y);
    return q[1] < 150 && q[1] >= q[0] + 8 && q[1] >= q[2] + 6 ? (u32)(q[0] >> 5 << 6 | q[1] >> 5 << 3 | q[2] >> 5) : 0u;
  };
  for (u32 i = 0; i < 512; i++)
    some[i] = 0;
  for (u32 y = 0; y < p.h; y += 2)
    for (u32 x = 0; x < p.w; x += 2)
      some[bin(x, y)]++;
  some[0] = 0;
  for (u32 k = 0; k < 3; k++) {
    u32 best = 0, sum[3] = { 0, 0, 0 };
    for (u32 i = 1; i < 512; i++)
      best = some[i] > some[best] ? i : best;
    u32 n = some[best];
    if (n * 100 < p.w * p.h)  // 4 % of the points looked at
      break;
    some[best] = 0;
    for (u32 y = 0; y < p.h; y += 2)
      for (u32 x = 0; x < p.w; x += 2)
        for (u32 i = 0; bin(x, y) == best && i < 3; i++)
          sum[i] += p.at(x, y)[i];
    p.tone = 1u << 24 | udiv(sum[0], n) | udiv(sum[1], n) << 8 | udiv(sum[2], n) << 16;
    u32 y = 0, a, b, x0 = p.w, x1 = 0, sides = 0;
    while (y <= p.sh >> 3 && groundRun(p, y, a, b) < p.sw >> 3)
      y++;
    for (u32 j = y += in; j < y + deep && j < p.h; j++)  // its corners are round, and letters break its lines
      if (groundRun(p, j, a, b) >= p.sw >> 3)
        x0 = a < x0 ? a : x0, x1 = b > x1 ? b : x1;
    for (u32 j = y; x0 >= 6 && x1 > x0 && x1 + 6 <= p.w && j < y + deep && j < p.h; j++)
      sides += p.ground(x0 + 3, j) && p.ground(x1 - 4, j) && !p.ground(x0 - 6, j) && !p.ground(x1 + 5, j);
    if (sides * 4 >= deep * 3)
      return true;
  }
  p.tone = 0;
  return false;
}
// The top row of the card: the first lines with something bright in them
inline u32 findRow(Pic &p, Box &r) {
  if (!p.tone)
    findTone(p);
  u32 y = 0, a, b, in = udiv(p.sh, 90);
  while (y + in < p.h && (groundRun(p, y, a, b) < p.sw >> 3 || groundRun(p, y + in, r.x0, r.x1) < p.sw >> 3))
    y++;
  if (y + in >= p.h || y > p.sh >> 3)
    return kNoCard;
  r.x0 += 3, r.x1 -= 3;
  bool any = false;
  for (y += in; y < p.h; y++) {
    bool now = false;
    for (u32 x = r.x0; x < r.x1 && !now; x++)
      now = p.on(x, y);
    if (now && !any)
      r.y0 = y;
    if (!now && any)
      break;
    any = any || now;
  }
  r.y1 = y;
  return any && y < p.h && r.y1 - r.y0 >= p.sh >> 5 && r.y1 - r.y0 <= p.sh >> 3 ? kUnsure : kNoRow;
}

// The card's darker foot below the row r: the turn after this one, its arrow and distance (no road name there). A line is told by most of its
// points, not by one: the screen is a video, with specks around the letters.
inline bool findNext(const Pic &p, const Box &r, Box &n) {
  u32 sum = 0, some = 0, wide = r.x1 - r.x0, end = r.y1;
  for (u32 x = r.x0; x < r.x1; x++)
    if (p.ground(x, r.y0))
      sum += p.at(x, r.y0)[1], some++;
  u32 dark = udiv(sum * 4, some * 5 + 1);
  bool foot = false;
  n.x0 = r.x0, n.x1 = r.x1;
  for (u32 y = r.y1; y < p.h && y < end + 4; y++) {
    u32 card = 0, low = 0;
    for (u32 x = r.x0; x < r.x1; x++)
      if (p.ground(x, y, true))
        card++, low += p.at(x, y)[1] < dark;
    if ((foot ? low : card) * 2 < wide)
      continue;
    if (!foot && low * 2 >= wide)
      foot = true, n.y0 = y;
    end = y + 1;
  }
  n.y1 = end;
  return foot && end - n.y0 >= p.sh >> 5 && end - n.y0 <= p.sh >> 3;  // taller: a dark map runs on below it
}

// A glyph's box onto the net's grid: 24 points for its longer side, in the middle (tools/lanenet.py fit)
template <class P> inline void fit(const P &p, const Box &b, u8 *g) {
  int w = (int)(b.x1 - b.x0), h = (int)(b.y1 - b.y0), s = w > h ? w : h;
  for (u32 j = 0; j < kGrid; j++)
    for (u32 i = 0; i < kGrid; i++) {
      u32 sum = 0;
      for (u32 k = 0; k < 4; k++) {
        int qx = (int)(((i * 2 + (k & 1)) * 2 + 1) * (u32)s * 65536u / 96u) - 2 * s * 65536 / 24, qy = (int)(((j * 2 + (k >> 1)) * 2 + 1) * (u32)s * 65536u / 96u) - 2 * s * 65536 / 24;
        int x = (qx + w * 32768 - s * 32768) >> 16, y = (qy + h * 32768 - s * 32768) >> 16;
        if (x >= 0 && x < w && y >= 0 && y < h)
          sum += (u32)p.ink(b.x0 + (u32)x, b.y0 + (u32)y);
      }
      g[j * kGrid + i] = (u8)(sum >> 2);
    }
}

// The lanes of the row r (kUnsure from findRow). kNoRow: nothing orange in it, so no lanes (the turn's own arrow comes there without them).
inline u32 readRow(const Pic &p, const Box &r, Row &out) {
  static const u8 kDir[15][2] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 1, 6 }, { 1, 7 }, { 6, 7 }, { 8, 6 }, { 9, 7 }, { 1, 2 }, { 1, 3 } };
  alignas(8) Box ink[kMaxInk];
  u32 n = 0, tall = 0;
  out.n = 0;
  bool any = false, open = false, sure = true, ended = false;
  for (u32 x = r.x0; x <= r.x1; x++) {  // what stands apart from its neighbours
    u32 y0 = r.y1, y1 = r.y0;
    for (u32 y = r.y0; x < r.x1 && y < r.y1; y++)
      if (p.on(x, y)) {
        y0 = y < y0 ? y : y0, y1 = y + 1;
        any = any || p.orange(x, y);
      }
    if (y1 <= y0) {
      n += open;
      open = false;
      continue;
    }
    if (n == kMaxInk)
      return any ? kUnsure : kNoRow;
    if (!open)
      ink[n].x0 = x, ink[n].y0 = y0, ink[n].y1 = y1;
    open = true;
    ink[n].x1 = x + 1;
    ink[n].y0 = y0 < ink[n].y0 ? y0 : ink[n].y0, ink[n].y1 = y1 > ink[n].y1 ? y1 : ink[n].y1;
  }
  if (!any)
    return kNoRow;
  bool take = false;
  for (u32 i = 0; i < n && sure; i++) {
    const Box &b = ink[i];
    alignas(8) u8 g[kGrid * kGrid];
    u32 lit = 0, all = 0, ahead = 0, side = 0, high = b.y1 - b.y0;
    int lead = 0;
    fit(p, b, g);
    int c = laneNet(g, &lead);
    bool known = c > 0 && lead >= kLead;
    for (u32 y = b.y0; y < b.y1; y++)
      for (u32 x = b.x0; x < b.x1; x++)
        if (p.on(x, y))
          all++, lit += p.orange(x, y);
    if (!known) {  // the distance after the lanes: small and white
      sure = i > 0 && high * 4 < tall * 3 && lit * 8 < all;
      ended = true;
      continue;
    }
    if (ended || out.n == kd::kMaxLanes) {
      sure = false;
      break;
    }
    tall = high > tall ? high : tall;
    kd::Lane &l = out.lanes[out.n++];
    l.arrow = kDir[c][0], l.more = kDir[c][1];
    l.kind = lit * 8 >= all ? 1 : 2;
    take = take || l.kind == 1;
    if (l.kind == 1 && l.arrow == 1 && l.more) {  // two directions, one lit: it goes first, NEXTHUD marks the first
      bool right = l.more == 7 || l.more == 3;
      u32 w = b.x1 - b.x0;
      for (u32 y = b.y0; y < b.y1; y++)
        for (u32 x = b.x0; x < b.x1; x++)
          if (p.orange(x, y)) {
            ahead += (y - b.y0) * 5 < high;
            side += right ? (x - b.x0) * 5 >= w * 4 : (x - b.x0) * 5 < w;
          }
      if (side >= 6 && ahead < 6)
        l.arrow = l.more, l.more = 1;
    }
  }
  if (sure && take)
    return kRead;
  out.n = 0;
  return kUnsure;
}

}  // namespace lb
