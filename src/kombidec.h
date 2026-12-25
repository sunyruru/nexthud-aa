// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// kombidec: reads the KOMBI route-guidance graph that nbt-aad sends (BMW.IC.Guidance, SOME/IP service 0xB006; the frame
// layout is NBT-AAD's milestone-7/src/cluster/j29_graph.hpp) and keeps what the KOMBI would show: maneuver 0's direction,
// distance text, unit, red bar, road and lane row, maneuver 1's direction and road, and whether a route is up.
//
// Freestanding: no libc, no STL, no floating point, no allocation; every buffer is a fixed array. The caller hands in one
// request body at a time (the 16-byte SOME/IP header already taken off) with its method.
//
// Body layout of a model frame: [0:4] handle, [4:8] model id (type << 24 | index), [8] model type, [9:13] payload length,
// [13:17] tag, [17:] payload ([17] type again, [18:21] index, [21] type again for the 0x0A updates).
#pragma once

namespace kd {

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned u32;

const u32 kMaxLanes = 8;
const u32 kTextMax = 128;
const u32 kModels = 4;  // lane models remembered (nbt-aad sends one, 0x1B000000; the factory template more)

struct Lane {
  u8 kind;   // 1 = a lane to take, 2 = another lane
  u8 arrow;  // J29 direction enum (1 straight, 2/3 half left/right, 6/7 left/right, 8/9 U-turn, ...)
  u8 more;   // a second direction (lanecard.h), 0 = none
};

struct LaneModel {
  u32 id;  // 0 = free slot
  u32 n;
  Lane lanes[kMaxLanes];
};

struct Guide {
  u32 state;        // last guidance state (0x21 frame body[30]): 1 route start, 2 guiding, 7 / 5 / 0 the cancel; 255 none yet
  bool route;       // a route is up (state 1 or 2)
  int dir;          // maneuver 0 direction (J29 enum), -1 none yet
  int bar;          // maneuver 0 red bar 0..100, 255 hidden, -1 none yet
  char dist[32];    // maneuver 0 distance text as the KOMBI shows it, UTF-8 ("300", "1.2")
  int unit;         // the unit byte after it: 0 km, 1 mi, 3 m, 4 yd, 5 ft; -1 none
  char road[kTextMax];
  int nextDir;      // maneuver 1 direction, -1 none
  char nextRoad[kTextMax];
  u32 nl;           // maneuver 0's lane row (the lane model its node lists), left to right; 0 = none
  Lane lanes[kMaxLanes];
  u32 frames;       // frames read
  u32 changes;      // bumped whenever something above changed
  LaneModel models[kModels];
};

inline u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

inline void clearText(char *s) { s[0] = 0; }

inline bool sameText(const char *a, const char *b) {
  while (*a && *a == *b)
    a++, b++;
  return *a == *b;
}

inline void copyText(char *dst, u32 cap, const char *src) {
  u32 i = 0;
  for (; src[i] && i + 1 < cap; i++)
    dst[i] = src[i];
  dst[i] = 0;
}

inline void reset(Guide &g) {
  u8 *p = (u8 *)&g;
  for (u32 i = 0; i < sizeof g; i++)
    p[i] = 0;
  g.state = 255;
  g.dir = g.bar = g.unit = g.nextDir = -1;
}

// maneuver 0 and 1 forgotten (a route ended): the KOMBI shows nothing of it any more
inline void dropRoute(Guide &g) {
  g.route = false;
  g.dir = g.bar = g.unit = g.nextDir = -1;
  clearText(g.dist);
  clearText(g.road);
  clearText(g.nextRoad);
  g.nl = 0;
}

// UTF-16BE (n bytes) -> UTF-8 into out (cap bytes, NUL-terminated); control characters become spaces (the state file is
// one key per line). Unpaired surrogates become U+FFFD. Stops at a NUL code unit.
inline void utf16ToUtf8(const u8 *p, u32 n, char *out, u32 cap) {
  u32 o = 0;
  for (u32 i = 0; i + 1 < n;) {
    u32 c = ((u32)p[i] << 8) | p[i + 1];
    i += 2;
    if (!c)
      break;
    if (c >= 0xD800 && c <= 0xDBFF && i + 1 < n) {
      u32 lo = ((u32)p[i] << 8) | p[i + 1];
      if (lo >= 0xDC00 && lo <= 0xDFFF) {
        c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
        i += 2;
      } else
        c = 0xFFFD;
    } else if (c >= 0xD800 && c <= 0xDFFF)
      c = 0xFFFD;
    if (c < 0x20 || c == 0x7F)
      c = ' ';
    u32 k = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    if (o + k + 1 > cap)
      break;
    if (k == 1)
      out[o++] = (char)c;
    else if (k == 2) {
      out[o++] = (char)(0xC0 | (c >> 6));
      out[o++] = (char)(0x80 | (c & 0x3F));
    } else if (k == 3) {
      out[o++] = (char)(0xE0 | (c >> 12));
      out[o++] = (char)(0x80 | ((c >> 6) & 0x3F));
      out[o++] = (char)(0x80 | (c & 0x3F));
    } else {
      out[o++] = (char)(0xF0 | (c >> 18));
      out[o++] = (char)(0x80 | ((c >> 12) & 0x3F));
      out[o++] = (char)(0x80 | ((c >> 6) & 0x3F));
      out[o++] = (char)(0x80 | (c & 0x3F));
    }
  }
  out[o] = 0;
}

// The string at the first FEFF BOM from body[18] (j29_graph.hpp patchText): the length byte just before the BOM counts
// BOM + text + NUL. *after = the offset right after the string. False = none or it runs past the body.
inline bool textAt(const u8 *b, u32 len, char *out, u32 cap, u32 *after) {
  for (u32 i = 18; i + 1 < len; i++) {
    if (b[i] != 0xFE || b[i + 1] != 0xFF)
      continue;
    u32 slen = b[i - 1];
    if (slen < 4 || i + slen > len)
      return false;
    utf16ToUtf8(b + i + 2, slen - 4, out, cap);
    if (after)
      *after = i + slen;
    return true;
  }
  return false;
}

inline u32 setText(char *dst, u32 cap, const char *src) {
  if (sameText(dst, src))
    return 0;
  copyText(dst, cap, src);
  return 1;
}

// A lane model frame (method 0x0010): lanes = 1 | kind | 1 | u32 k + k arrows | u32 h + h bytes | u32 0 each.
inline bool readLaneModel(const u8 *b, u32 len, LaneModel &m) {
  if (len < 26 || b[8] != 0x1B || b[21] != 0x1B)
    return false;
  u32 bytes = be32(b + 22), p = 26, end = 26 + bytes;
  if (end > len)
    return false;
  m.id = be32(b + 4);
  m.n = 0;
  while (p < end) {
    if (p + 7 > end || m.n >= kMaxLanes)
      return false;
    u8 kind = b[p + 1];
    u32 k = be32(b + p + 3);
    p += 7;
    if (k < 1 || p + k + 4 > end)
      return false;
    u8 arrow = b[p];  // the factory and nbt-aad send one arrow per lane
    p += k;
    u32 h = be32(b + p);
    p += 4 + h;
    if (p + 4 > end)
      return false;
    p += 4;
    m.lanes[m.n].kind = kind;
    m.lanes[m.n].arrow = arrow;
    m.lanes[m.n].more = 0;
    m.n++;
  }
  return true;
}

inline void keepModel(Guide &g, const LaneModel &m) {
  u32 slot = kModels;
  for (u32 i = 0; i < kModels; i++)
    if (g.models[i].id == m.id)
      slot = i;
  for (u32 i = 0; i < kModels && slot == kModels; i++)
    if (!g.models[i].id)
      slot = i;
  if (slot == kModels) {  // full: the oldest goes
    for (u32 i = 0; i + 1 < kModels; i++)
      g.models[i] = g.models[i + 1];
    slot = kModels - 1;
  }
  g.models[slot] = m;
}

// maneuver 0's node lists lane model ids at body[54:58] (byte length) + the ids: the first one we know is its row
inline u32 laneRow(Guide &g, const u8 *b, u32 len) {
  u32 nl = 0;
  Lane row[kMaxLanes];
  if (len >= 58) {
    u32 n = be32(b + 54);
    for (u32 k = 0; k + 3 < n && 58 + k + 4 <= len && !nl; k += 4) {
      u32 id = be32(b + 58 + k);
      for (u32 i = 0; i < kModels; i++)
        if (g.models[i].id == id && g.models[i].n) {
          nl = g.models[i].n;
          for (u32 j = 0; j < nl; j++)
            row[j] = g.models[i].lanes[j];
        }
    }
  }
  bool same = nl == g.nl;
  for (u32 j = 0; same && j < nl; j++)
    same = row[j].kind == g.lanes[j].kind && row[j].arrow == g.lanes[j].arrow;
  if (same)
    return 0;
  g.nl = nl;
  for (u32 j = 0; j < nl; j++)
    g.lanes[j] = row[j];
  return 1;
}

// One request. Returns 1 when what the KOMBI would show changed.
inline u32 frame(Guide &g, u32 method, const u8 *b, u32 len) {
  g.frames++;
  if (len < 9)
    return 0;
  u32 type = b[8], idx = be32(b + 4) & 0xFFFFFF, ch = 0;
  if (method == 0x0009 && type == 33 && len > 30) {  // guidance state
    u32 s = b[30];
    bool was = g.route;
    g.state = s;
    if (s == 1 || s == 2)
      g.route = true;
    else if (s == 0 && was)
      dropRoute(g);
    else if (s == 0)
      g.route = false;
    ch = was != g.route;
  } else if (method == 0x0010) {
    LaneModel m;
    if (readLaneModel(b, len, m))
      keepModel(g, m);
  } else if (method == 0x000A && type == 15 && len > 33 && b[21] == 15) {  // maneuver description: direction, lanes
    if (idx == 0) {
      ch |= (int)b[33] != g.dir;
      g.dir = b[33];
      ch |= laneRow(g, b, len);
    } else if (idx == 1) {
      ch |= (int)b[33] != g.nextDir;
      g.nextDir = b[33];
    }
  } else if (method == 0x000A && type == 29 && idx == 0 && len > 22 && b[21] == 29) {  // distance: bar, text, unit
    char t[32];
    u32 after = 0;
    ch |= (int)b[22] != g.bar;
    g.bar = b[22];
    if (textAt(b, len, t, sizeof t, &after)) {
      ch |= setText(g.dist, sizeof g.dist, t);
      int u = after < len ? b[after] : -1;
      ch |= u != g.unit;
      g.unit = u;
    }
  } else if (method == 0x0003 && type == 3 && (idx == 0 || idx == 2)) {  // text resource: 0 = maneuver 0's road, 2 = maneuver 1's
    char t[kTextMax];
    if (textAt(b, len, t, sizeof t, 0)) {
      // nbt-aad patches the road only when the phone names one (j29_graph.hpp patch: !road.empty()); otherwise the
      // captured template's own text goes out unchanged. That placeholder is not a road of this route.
      if (idx == 0 && sameText(t, "Main Street"))
        t[0] = 0;
      ch |= idx == 0 ? setText(g.road, sizeof g.road, t) : setText(g.nextRoad, sizeof g.nextRoad, t);
    }
  }
  if (ch)
    g.changes++;
  return ch;
}

}  // namespace kd
