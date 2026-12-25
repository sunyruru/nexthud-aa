// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
// Required Notice: Copyright (c) 2026 G30-ID6 - NEXTHUD (https://github.com/G30-ID6/NEXTHUD)
//
// What the relay (adapter.h) keeps of nbt-aad's route guidance while NEXTHUD has the HUD, so that nbt-aad's own arrows can be
// put back when NEXTHUD is switched off. nbt-aad sends (j29_graph.hpp, j29_display.cpp):
//   a route start  destination info (method 9, model type 17) x3, guidance state 1, the whole graph; ends with state 2
//   a maneuver     from the text resource of maneuver 0 (method 3, type 3, index 0) to state 2
//   single frames  the distance (method 0x0A, type 29, index 0) or the car's position (method 9, type 17), about once a second
//   the cancel     state 7, 5, 0 and three frames more
// Kept: the route start, the last maneuver, the last distance and position after it: sent again in that order they give the same
// picture. A burst comes back to back (each frame waits for our reply), so a pause (kGapMs) tells a maneuver or a single frame
// from the same models inside a route start.
#pragma once
#include "kombidec.h"

namespace rl {

using kd::u8;
using kd::u32;

const u32 kGapMs = 300;

struct Part {  // whole SOME/IP messages one after another, each after its length (2 bytes)
  u8 *b;
  u32 cap, n;
};
inline bool add(Part &p, const u8 *m, u32 total) {
  if (p.n + 2 + total > p.cap)
    return false;
  p.b[p.n] = (u8)(total >> 8);
  p.b[p.n + 1] = (u8)total;
  for (u32 i = 0; i < total; i++)
    p.b[p.n + 2 + i] = m[i];
  p.n += 2 + total;
  return true;
}

struct Kept {
  Part pre, start, man, dist, pos;
  bool up;       // a route start is kept
  bool inMan;    // a maneuver came after it
  bool singles;  // single frames since then
  bool over;     // did not fit: not sent again (the next route start is kept afresh)
  u32 last;      // when the last frame was handled
  alignas(8) u8 bPre[1024];
  alignas(8) u8 bStart[16384];
  alignas(8) u8 bMan[4096];
  alignas(8) u8 bDist[512];
  alignas(8) u8 bPos[512];
};

inline void clear(Kept &k) {
  k.pre.b = k.bPre, k.pre.cap = sizeof k.bPre;
  k.start.b = k.bStart, k.start.cap = sizeof k.bStart;
  k.man.b = k.bMan, k.man.cap = sizeof k.bMan;
  k.dist.b = k.bDist, k.dist.cap = sizeof k.bDist;
  k.pos.b = k.bPos, k.pos.cap = sizeof k.bPos;
  k.pre.n = k.start.n = k.man.n = k.dist.n = k.pos.n = 0;
  k.up = k.inMan = k.singles = k.over = false;
}

enum What { kOther, kStart, kEnd };  // a route start's state 1, the cancel's state 0

// One whole request (header and body) of service 0xB006 at nowMs.
inline What keep(Kept &k, const u8 *m, u32 total, u32 nowMs) {
  const u8 *b = m + 16;
  bool model = total >= 16 + 9;  // method 4 has the handle only
  u32 method = ((u32)m[2] << 8) | m[3], type = model ? b[8] : 0, idx = model ? kd::be32(b + 4) & 0xFFFFFF : 0;
  bool gap = nowMs - k.last >= kGapMs;
  bool isPos = method == 9 && type == 17;
  if (method == 9 && type == 33 && total > 16 + 30) {
    if (b[30] == 1) {
      u32 n = k.pre.n;
      clear(k);
      for (u32 i = 0; i < n; i++)
        k.bStart[i] = k.bPre[i];
      k.start.n = n;
      k.up = true;
      k.over = !add(k.start, m, total);
      return kStart;
    }
    if (b[30] == 0) {
      clear(k);
      return kEnd;
    }
  }
  if (!isPos)
    k.pre.n = 0;
  else {
    if (gap)
      k.pre.n = 0;
    if (!add(k.pre, m, total))
      k.pre.n = 0;
  }
  if (!k.up)
    return kOther;
  bool isDist = method == 0x0A && type == 29 && idx == 0;
  if ((isPos || isDist) && (gap || k.singles)) {
    Part &p = isPos ? k.pos : k.dist;
    k.singles = true;
    p.n = 0;
    k.over = !add(p, m, total) || k.over;
    return kOther;
  }
  if (method == 3 && type == 3 && idx == 0 && (gap || k.inMan)) {
    k.inMan = true;
    k.singles = false;
    k.man.n = k.dist.n = k.pos.n = 0;
  }
  k.over = !add(k.inMan ? k.man : k.start, m, total) || k.over;
  return kOther;
}

}  // namespace rl
