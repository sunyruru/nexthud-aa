// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
// Required Notice: Copyright (c) 2026 G30-ID6 - NEXTHUD (https://github.com/G30-ID6/NEXTHUD)
//
// The BMW navigation's own route, from the system log (`sloginfo -w`): NEXTHUD's RouteWatch (src/rgkombi.cpp), itself NBT-AAD's
// FactoryRouteWatch (cluster/nav_core.cpp). "RouteGuidanceStarted" = a route is active; it ends with "disable route: routeId N" for
// the route shown since that start ("NaviRouteVisibleInMap sourceHandle = N"). A start is followed ~1 s later by a disable of the OLD
// preview route, so a bare disable does not end it. Lines in the first settle ms after the log opens are its backlog and skipped.
//
// Why the adapter needs it: nbt-aad yields to an iDrive route by only stopping its frames ("YIELD (iDrive route active): stop
// writing, no cancel"), so the adapter alone would keep the last Android Auto arrow and NEXTHUD would cover the BMW route's arrows.
// With bmw=1 in the state file NEXTHUD closes ("a BMW route, no cancel") and the car's own arrows show. A new Android Auto route
// releases it, as in nbt-aad.
#pragma once

namespace rw {

typedef unsigned u32;

inline const char *findStr(const char *s, const char *p) {
  for (; *s; s++) {
    u32 i = 0;
    while (p[i] && s[i] == p[i])
      i++;
    if (!p[i])
      return s;
  }
  return 0;
}

struct RouteWatch {
  bool active, haveFirst;
  u32 tFirst, settleMs;
  char route[24];
  void reset(u32 settle) {
    active = haveFirst = false;
    route[0] = 0;
    settleMs = settle;
  }
  void release() {
    active = false;
    route[0] = 0;
  }
  // returns true when `active` changed
  bool line(const char *s, u32 now) {
    bool was = active;
    if (!haveFirst) {
      haveFirst = true;
      tFirst = now;
    }
    if (now - tFirst < settleMs)
      return false;
    if (findStr(s, "RouteGuidanceStarted")) {
      active = true;
      route[0] = 0;
      return !was;
    }
    static const char kVis[] = "NaviRouteVisibleInMap sourceHandle = ", kDis[] = "disable route: routeId ";
    const char *p = findStr(s, kVis);
    if (p && active) {
      p += sizeof kVis - 1;
      u32 n = 0;
      while (p[n] >= '0' && p[n] <= '9' && n + 1 < sizeof route) {
        route[n] = p[n];
        n++;
      }
      if (n)
        route[n] = 0;
      return false;
    }
    p = findStr(s, kDis);
    if (p && active && route[0]) {
      p += sizeof kDis - 1;
      u32 n = 0;
      while (route[n] && p[n] == route[n])
        n++;
      if (!route[n] && !(p[n] >= '0' && p[n] <= '9'))
        release();
    }
    return was != active;
  }
};

// Lines out of a byte stream (the sloginfo pipe).
struct LineReader {
  u32 n;
  char buf[512];
  void reset() { n = 0; }
  template <class F> void feed(const char *t, long len, F &&each) {
    for (long i = 0; i < len; i++) {
      if (t[i] == '\n') {
        buf[n] = 0;
        each(buf);
        n = 0;
      } else if (n + 1 < sizeof buf)
        buf[n++] = t[i];
    }
  }
};

}  // namespace rw
