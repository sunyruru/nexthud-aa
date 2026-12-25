// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the phone's guidance messages hold that nbt-aad does not pass on: how many turns, and whether what is left of the route comes
// (docs/design/next-guidance.md, issues 5 and 11). Read, never written, from nbt-aad's memory (/proc/<pid>/as): it keeps the last
// messages whole. Only counts, kinds and yes/no go to the log: no road, no place, no distance; what is left of the route goes to
// NEXTHUD's state file. Only for the official v1.9.133, known
// by its code in memory; with any other nothing is read. Message fields: nbt-aad proto/aa_nav.proto.
#pragma once
#include "kombidec.h"

namespace np {

using kd::u8;
using kd::u32;

const u32 kCode = 0x1B2A68, kCodeN = 64, kCodeSum = 0x00BE5B4F;  // KombiNav::navStatusCallback's first bytes, FNV-1a
const u32 kObj = 0x25D370;    // g_kombiNav's messages: five byte vectors of 16, five flags at +0x50, three counts at +0x58
const u32 kMaxBody = 4096;

typedef long (*ReadMem)(int pid, u32 at, void *buf, u32 n);

struct Facts {  // compared as bytes: no padding
  u8 steps, kind[3];     // turns in the message, the first three's kinds (androidx Maneuver TYPE_*)
  u8 stepRoads, places;  // turns with a road's name; destinations
  u8 left, leftM, leftS, eta;  // destination distances; one with metres, seconds, a clock time
  u8 steps06, pos07, old;      // which messages came: 0x8006, 0x8007, the older 0x8004
};

struct Left {  // what is left to the last destination: metres and seconds, 0 not told
  u32 m, s;
};

struct Pb {  // one field after the other; false at the end or at anything unreadable
  const u8 *p, *e;
  u32 no, val, n;
  const u8 *d;  // a length-delimited field's bytes, else 0
  bool varint(u32 &v) {
    v = 0;
    for (u32 sh = 0; p < e && sh < 70; sh += 7) {
      u8 b = *p++;
      if (sh < 32)
        v |= (u32)(b & 0x7f) << sh;
      if (!(b & 0x80))
        return true;
    }
    return false;
  }
  bool next() {
    u32 k;
    if (p >= e || !varint(k))
      return false;
    no = k >> 3, d = 0, n = val = 0;
    if ((k & 7) == 0)
      return varint(val);
    if ((k & 7) == 2) {
      if (!varint(n) || n > (u32)(e - p))
        return false;
      d = p;
      p += n;
      return true;
    }
    u32 fix = (k & 7) == 5 ? 4 : (k & 7) == 1 ? 8 : 0;
    if (!fix || fix > (u32)(e - p))
      return false;
    p += fix;
    return true;
  }
};
inline Pb pb(const u8 *d, u32 n) {
  Pb r = { d, d + n, 0, 0, 0, 0 };
  return r;
}

inline void readState(Facts &f, const u8 *b, u32 n) {  // 0x8006
  for (Pb m = pb(b, n); m.next();) {
    if (m.no == 2 && m.d)
      f.places++;
    if (m.no != 1 || !m.d)
      continue;
    for (Pb s = pb(m.d, m.n); s.next();) {
      if (s.no == 1 && s.d && f.steps < 3)
        for (Pb t = pb(s.d, s.n); t.next();)
          if (t.no == 1 && !t.d)
            f.kind[f.steps] = (u8)t.val;
      if (s.no == 2 && s.d && s.n > 2)
        f.stepRoads++;
    }
    f.steps++;
  }
}
inline void readPosition(Facts &f, Left &l, const u8 *b, u32 n) {  // 0x8007
  for (Pb m = pb(b, n); m.next();) {
    if (m.no != 2 || !m.d)
      continue;
    f.left++;
    l.m = l.s = 0;
    for (Pb s = pb(m.d, m.n); s.next();) {
      if (s.no == 1 && s.d)
        for (Pb t = pb(s.d, s.n); t.next();)
          if (t.no == 1 && !t.d)
            l.m = t.val;
      f.eta |= s.no == 2 && s.d && s.n;
      if (s.no == 3 && !s.d)
        l.s = s.val;
    }
    f.leftM |= l.m != 0, f.leftS |= l.s != 0;
  }
}

// 1 = f and l are filled, 0 = not now (nbt-aad was writing, or nothing came yet), -1 = not the program known here
inline int peek(ReadMem read, int pid, Facts &f, Left &l) {
  alignas(8) static u8 body[kMaxBody];
  alignas(8) u32 a[25], again[25];
  if (read(pid, kCode, body, kCodeN) != (long)kCodeN)
    return -1;
  u32 sum = 2166136261u;
  for (u32 i = 0; i < kCodeN; i++)
    sum = (sum ^ body[i]) * 16777619u;
  if (sum != kCodeSum)
    return -1;
  if (read(pid, kObj, a, sizeof a) != (long)sizeof a)
    return 0;
  const u8 *has = (const u8 *)&a[20];
  const u8 zero[sizeof(Facts)] = {};
  for (u32 i = 0; i < sizeof f; i++)
    ((u8 *)&f)[i] = zero[i];
  l.m = l.s = 0;
  f.steps06 = has[1] != 0, f.pos07 = has[2] != 0, f.old = has[3] != 0;
  for (u32 v = 1; v < 3; v++) {  // vector v: allocator, begin, end, end of its room
    u32 from = a[v * 4 + 1], n = a[v * 4 + 2] - from;
    if (!has[v] || !n)
      continue;
    if (!from || a[v * 4 + 2] < from || n > kMaxBody || read(pid, from, body, n) != (long)n)
      return 0;
    v == 1 ? readState(f, body, n) : readPosition(f, l, body, n);
  }
  if (read(pid, kObj, again, sizeof again) != (long)sizeof again)
    return 0;
  for (u32 i = 4; i < 25; i++)  // the vectors and the counts as before: whole messages
    if (i != 20 && i != 21 && a[i] != again[i])
      return 0;
  return f.steps06 || f.pos07 || f.old;
}

}  // namespace np
