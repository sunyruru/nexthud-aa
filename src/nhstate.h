// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright 2026 nbtevo-carplay-advanced contributors (NEXTHUD, github.com/G30-ID6/NEXTHUD)
//
// nhstate: kombidec's Guide -> NEXTHUD's state file (/dev/shmem/nexthud.state, read by NEXTHUD's readState): "key=value"
// lines, "end" last. The keys and their meaning are NEXTHUD's (src/rgkombi.cpp nhWrite); what Android Auto through the
// KOMBI graph cannot tell is left at "unknown": no remaining distance, no exit. The song comes from nbt-aad's music record,
// the speed and place from NEXTHUD's car file (Car), the car's warning from the BMW navigation's KOMBI messages (Warn), the
// phone's name from nbt-aad's log (PhoneScan).
// Freestanding like kombidec.h.
#pragma once
#include "kombidec.h"

namespace nh {

using kd::u32;

// J29 direction enum (nbt-aad nav_msg.hpp kombiDirection) -> NEXTHUD's maneuver: iAP2 RouteGuidanceManeuverType and the
// exit angle (0 straight on, positive to the right), as NEXTHUD's hudshapes.h shapeOf draws them.
struct Maneuver {
  int type, angle;
};
inline Maneuver maneuverOf(int dir) {
  Maneuver m = { 3, 0 };  // straight on
  switch (dir) {
    case 1: m.type = 3, m.angle = 0; break;       // STRAIGHT_ON
    case 2: m.type = 49, m.angle = -45; break;    // HALF_LEFT -> slight left
    case 3: m.type = 50, m.angle = 45; break;     // HALF_RIGHT -> slight right
    case 4: m.type = 47, m.angle = -135; break;   // TIGHT_LEFT -> sharp left
    case 5: m.type = 48, m.angle = 135; break;    // TIGHT_RIGHT -> sharp right
    case 6: m.type = 1, m.angle = -90; break;     // LEFT
    case 7: m.type = 2, m.angle = 90; break;      // RIGHT
    case 8: m.type = 4, m.angle = -180; break;    // UTURN_LEFT (NEXTHUD draws the U-turn by the driving side)
    case 9: m.type = 4, m.angle = 180; break;     // UTURN_RIGHT
    case 10: m.type = 12, m.angle = 0; break;     // the destination flag -> arrived
    case 14: m.type = 6, m.angle = 0; break;      // ROUNDABOUT_CW: entering a roundabout (the exit is not in the graph)
    case 15: m.type = 6, m.angle = 0; break;      // ROUNDABOUT_CCW
    case 25: m.type = 9, m.angle = -45; break;    // HIGHWAY_IN_LEFT -> on-ramp
    case 26: m.type = 9, m.angle = 45; break;     // HIGHWAY_IN_RIGHT
    case 28: m.type = 22, m.angle = -45; break;   // HIGHWAY_OUT_LEFT -> exit on the left
    case 29: m.type = 23, m.angle = 45; break;    // HIGHWAY_OUT_RIGHT
    case 32: m.type = 0, m.angle = -30; break;    // LANE_CHANGE_LEFT (Android Auto's merge): an arrow by the angle
    case 33: m.type = 0, m.angle = 30; break;     // LANE_CHANGE_RIGHT
    case 37: m.type = 13, m.angle = -30; break;   // FORK_LEFT -> keep left
    case 38: m.type = 14, m.angle = 30; break;    // FORK_RIGHT -> keep right
    default: break;
  }
  return m;
}

// a lane arrow's angle (the same enum)
inline int arrowAngle(int a) {
  switch (a) {
    case 2: return -45;
    case 3: return 45;
    case 4: return -135;
    case 5: return 135;
    case 6: return -90;
    case 7: return 90;
    case 8: return -180;
    case 9: return 180;
    default: return 0;
  }
}

// KOMBI unit byte -> iAP2 units (0 km, 1 mi, 2 m, 3 yd, 4 ft); -1 unknown
inline int unitsOf(int u) {
  switch (u) {
    case 0: return 0;
    case 1: return 1;
    case 3: return 2;
    case 4: return 3;
    case 5: return 4;
    default: return -1;
  }
}

// metres from the distance text and its units (as NEXTHUD's metersOf): "1.2" km -> 1200; -1 when there is no number
inline int metresOf(const char *s, int units) {
  int whole = 0, frac = 0, fd = 0;
  bool any = false, dot = false;
  for (; *s; s++) {
    if (*s >= '0' && *s <= '9') {
      any = true;
      if (!dot)
        whole = whole * 10 + (*s - '0');
      else if (fd < 2)
        frac = frac * 10 + (*s - '0'), fd++;
    } else if ((*s == '.' || *s == ',') && any)
      dot = true;
    else if (any && *s != ' ')
      break;
  }
  if (!any)
    return -1;
  int f1000 = fd == 0 ? 0 : fd == 1 ? frac * 100 : frac * 10;
  switch (units) {
    case 0: return whole * 1000 + f1000;
    case 1: return whole * 1609 + f1000 * 1609 / 1000;
    case 3: return whole * 914 / 1000;
    case 4: return whole * 305 / 1000;
    default: return whole;
  }
}

// The phone's music, from nbt-aad's /dev/shmem/nbt-aad-media (state=, song=, artist= lines): what CarPlay gives NEXTHUD's own
// writer (rgkombi.cpp: song=, artist=, play=; NEXTHUD shows the song while play is 1).
struct Media {
  char song[96], artist[96];
  bool playing;
};
// Reads the record (one key=value per line). Returns whether anything shown changed.
inline bool readMedia(Media &m, const char *t, u32 n) {
  Media r = {};
  for (u32 i = 0; i < n;) {
    u32 e = i;
    while (e < n && t[e] != '\n')
      e++;
    const char *l = t + i;
    u32 len = e - i;
    char *dst = 0;
    u32 k = 0;
    if (len >= 5 && l[0] == 's' && l[1] == 'o' && l[2] == 'n' && l[3] == 'g' && l[4] == '=')
      dst = r.song, k = 5;
    else if (len >= 7 && l[0] == 'a' && l[1] == 'r' && l[2] == 't' && l[3] == 'i' && l[4] == 's' && l[5] == 't' && l[6] == '=')
      dst = r.artist, k = 7;
    else if (len == 13 && l[0] == 's' && l[5] == '=' && l[6] == 'p' && l[7] == 'l' && l[8] == 'a' && l[9] == 'y')  // state=playing
      r.playing = true;
    if (dst) {
      u32 j = 0;
      for (; k < len && j + 1 < sizeof r.song; k++)
        if (l[k] != '\r')
          dst[j++] = l[k];
      dst[j] = 0;
    }
    i = e + 1;
  }
  bool changed = r.playing != m.playing;
  for (u32 j = 0; j < sizeof r.song && !changed; j++)
    changed = r.song[j] != m.song[j] || r.artist[j] != m.artist[j];
  m = r;
  return changed;
}

// The car's speed and place, from NEXTHUD's car file (/dev/shmem/nexthud.car, its CarPlayMenu plugin's record of the head unit's
// CDS values): what CarPlay gives NEXTHUD from the GPS sentences the car sends the iPhone (rghook.c nmea_scan, rgkombi.cpp):
// speed= km/h x10, lat= lon= 1e-5 degree, course= whole degrees clockwise from north. "cspeed <km/h> <count>" is NEXTHUD's own
// line (driving.speedActual); "cgps <JSON>" is navigation.GPSPosition (patches/nexthud-02-v0.1.0-car-gps.patch), latitude and longitude in
// degrees. The course is the way the car moved over the last kCourseMs (as GPRMC's), from 10 km/h; kept below that and while
// it stands (GPS drift).
struct Car {
  int kmh10;       // -1 unknown
  int lat7, lon7;  // 1e-7 degree; 0 0 unknown
  int course;      // -1 none yet
  int aLat7, aLon7;  // where the course is measured from (0 0 none)
  u32 aMs;           // and when
};
const u32 kCourseMs = 1000;  // the course every second: the car's GPS gives a new fix once a second
inline const char *carLine(const char *t, u32 n, const char *key) {  // the text after "key " at a line's start, 0 none
  for (u32 i = 0; i < n && t[i]; i++) {
    if (i && t[i - 1] != '\n')
      continue;
    u32 k = 0;
    while (key[k] && i + k < n && t[i + k] == key[k])
      k++;
    if (!key[k] && i + k < n && t[i + k] == ' ')
      return t + i + k + 1;
  }
  return 0;
}
// "<key>": <degrees> in the JSON line -> 1e-7 degree; false when not there or past max
inline bool jsonDeg7(const char *s, const char *key, int max7, int &out) {
  for (; *s && *s != '\n'; s++) {
    if (*s != '"')
      continue;
    u32 k = 0;
    while (key[k] && s[1 + k] == key[k])
      k++;
    if (key[k] || s[1 + k] != '"')
      continue;
    const char *v = s + 2 + k;
    while (*v == ' ' || *v == ':')
      v++;
    bool neg = *v == '-';
    if (neg)
      v++;
    if (*v < '0' || *v > '9')
      return false;
    int whole = 0, frac = 0, fd = 0;
    for (; *v >= '0' && *v <= '9'; v++)
      if ((whole = whole * 10 + (*v - '0')) > 180)
        return false;
    if (*v == '.')
      for (v++; *v >= '0' && *v <= '9'; v++)
        if (fd < 7)
          frac = frac * 10 + (*v - '0'), fd++;
    for (; fd < 7; fd++)
      frac *= 10;
    int d7 = whole * 10000000 + frac;
    if (d7 > max7)
      return false;
    out = neg ? -d7 : d7;
    return true;
  }
  return false;
}
// the bearing from north, clockwise, of a move dN north and dE east (any units): whole degrees, without libm (atan(z) ~
// 45z + 15.64z(1-z) degrees, within 0.3)
inline int bearingOf(int dN, int dE) {
  int y = dN < 0 ? -dN : dN, x = dE < 0 ? -dE : dE;
  int mx = y > x ? y : x, mn = y > x ? x : y;
  if (!mx)
    return -1;
  while (mx > 65535)
    mx >>= 1, mn >>= 1;
  int z = 16384, r = mn;  // mn * 16384 / mx by shifts: a division by a variable is a libc call (tools/qnx.sh allows none)
  if (mn < mx)
    for (int b = z = 0; b < 14; b++) {
      r <<= 1, z <<= 1;
      if (r >= mx)
        r -= mx, z |= 1;
    }
  int a = (4500 * z + 1564 * (z * (16384 - z) / 16384)) / 16384;  // atan(mn / mx), 1/100 degree
  int t = y >= x ? a : 9000 - a;                                  // from the north-south line
  t = dN >= 0 ? (dE >= 0 ? t : 36000 - t) : (dE >= 0 ? 18000 - t : 18000 + t);
  return (t + 50) / 100 % 360;
}
// cos(latitude) x 4096, from a 10 degree table
inline int cosLat4096(int lat7) {
  static const int kCos[10] = { 4096, 4034, 3849, 3547, 3138, 2633, 2048, 1401, 711, 0 };
  u32 a = (u32)(lat7 < 0 ? -lat7 : lat7);
  u32 i = a / 100000000u, r = a % 100000000u / 10000u;  // r: 1/1000 degree into the step
  if (i >= 9)
    return 0;
  return kCos[i] + (kCos[i + 1] - kCos[i]) * (int)r / 10000;
}
// Reads the car file. Returns whether anything written changed.
inline bool readCar(Car &c, const char *t, u32 n, u32 nowMs) {
  Car was = c;
  const char *sp = carLine(t, n, "cspeed");
  int v = -1;
  if (sp && *sp >= '0' && *sp <= '9') {  // "<km/h> <count>": a count of 0 is a value never sent
    int kmh = 0;
    for (; *sp >= '0' && *sp <= '9' && kmh < 1000; sp++)
      kmh = kmh * 10 + (*sp - '0');
    if (*sp == ' ' && sp[1] >= '1' && sp[1] <= '9')
      v = kmh * 10;
  }
  c.kmh10 = v;
  const char *gp = carLine(t, n, "cgps");
  int la = 0, lo = 0;
  if (!gp || !jsonDeg7(gp, "latitude", 900000000, la) || !jsonDeg7(gp, "longitude", 1800000000, lo) || (!la && !lo)) {
    c.lat7 = c.lon7 = c.aLat7 = c.aLon7 = 0;  // no fix: no course either
    c.course = -1;
  } else if (la != c.lat7 || lo != c.lon7) {
    c.lat7 = la, c.lon7 = lo;
    int dN = la - c.aLat7, dL = (int)((u32)lo - (u32)c.aLon7);
    if ((!c.aLat7 && !c.aLon7) || dN > 180000 || dN < -180000 || dL > 400000 || dL < -400000 ||
        (c.kmh10 >= 0 && c.kmh10 < 100)) {  // the first fix, a gap of 2 km, or under 10 km/h: start again here
      c.aLat7 = la, c.aLon7 = lo, c.aMs = nowMs;
    } else if (nowMs - c.aMs + 100 >= kCourseMs) {  // a second on (100 ms for the read's own timing): the way it went
      int b = bearingOf(dN, dL * cosLat4096(la) / 4096);  // 32-bit only (putInt): |dL| <= 400000
      if (b >= 0)
        c.course = b;
      c.aLat7 = la, c.aLon7 = lo, c.aMs = nowMs;
    }
  }
  return c.kmh10 != was.kmh10 || c.lat7 != was.lat7 || c.lon7 != was.lon7 || c.course != was.course;
}

// The car's own warning ("80 km/h구간", "과속주의 "): the BMW navigation's text to the KOMBI (client 0x0001, service 0xB006,
// method 0x0D, UTF-16), and the same message with an empty text when it goes. As NEXTHUD's CarPlay watch reads it (rgkombi.cpp
// Alert): warn=, warn_s=, and warn_n= the BMW navigation's 0x0A (its maneuver description) while the warning shows; a warning
// with no news for 5 minutes counts as ended (kombi.h kAlertMaxMs).
struct Warn {
  bool on;
  char s[96];
  u32 n, tLast;
  int dist;     // how far away the BMW navigation says it is, m (0 not told), and when it said so
  u32 tDist;
};
const u32 kWarnMaxMs = 300000;
// a 0x0D body's text (a UTF-16 string after its 4-byte length, from its byte-order mark) as UTF-8; its characters other than
// spaces, -1 = no text in it (NEXTHUD's Alert::text)
inline int bmwText(const kd::u8 *b, u32 n, char *o, u32 cap) {
  for (u32 i = 4; i + 1 < n; i++) {
    if (b[i] != 0xfe || b[i + 1] != 0xff)
      continue;
    u32 len = (u32)b[i - 4] << 24 | (u32)b[i - 3] << 16 | (u32)b[i - 2] << 8 | b[i - 1];
    if (len < 2 || len > 512)
      continue;
    u32 end = i + len < n ? i + len : n, k = 0;
    int chars = 0;
    for (u32 j = i + 2; j + 1 < end; j += 2) {
      u32 c = (u32)b[j] << 8 | b[j + 1];
      if (!c)
        break;
      if (c != ' ')
        chars++;
      if (c == '\n' || c == '\r')
        c = ' ';  // the state file's lines stay lines (NEXTHUD's nhWarnText)
      if (c < 0x80 && k + 1 < cap)
        o[k++] = (char)c;
      else if (c >= 0x80 && c < 0x800 && k + 2 < cap) {
        o[k++] = (char)(0xc0 | c >> 6);
        o[k++] = (char)(0x80 | (c & 0x3f));
      } else if (c >= 0x800 && k + 3 < cap) {
        o[k++] = (char)(0xe0 | c >> 12);
        o[k++] = (char)(0x80 | (c >> 6 & 0x3f));
        o[k++] = (char)(0x80 | (c & 0x3f));
      }
    }
    o[k] = 0;
    return chars;
  }
  return -1;
}
// The warning's distance (NEXTHUD v1.5, rgkombi.cpp warnDist): a 0x0A body of info 0x1D000006, "500" in UTF-16, a 0 and the unit
// byte 3 (m); it comes just before the warning's text and then every 50 m. Anything else (km, an average speed): 0
inline void bmwDist(Warn &w, const kd::u8 *b, u32 n, u32 now) {
  if (n <= 28 || b[4] != 0x1d || b[5] || b[6] || b[7] != 6)
    return;
  for (u32 i = 16; i + 5 < n; i++) {
    if (b[i] != 0xfe || b[i + 1] != 0xff)
      continue;
    int v = 0;
    u32 k = i + 2, digits = 0;
    for (; k + 2 < n && !b[k] && b[k + 1] >= '0' && b[k + 1] <= '9' && digits < 5; k += 2, digits++)
      v = v * 10 + (b[k + 1] - '0');
    w.dist = digits && k + 2 < n && !b[k] && !b[k + 1] && b[k + 2] == 3 && v >= 10 && v <= 3000 ? v : 0;
    w.tDist = now;
    return;
  }
}
inline const char *findIn(const char *s, const char *k) {
  for (; *s; s++) {
    u32 i = 0;
    while (k[i] && s[i] == k[i])
      i++;
    if (!k[i])
      return s;
  }
  return 0;
}
// The BMW navigation tells a saved place it comes near ("우리집") as it tells a camera, the same message and info: a camera's text has its limit or one of these
// words. shortcut: a warning worded otherwise is missed, look for a field that tells the two apart when a log has both
inline bool warnWords(const char *t) {
  static const char *const k[] = { "단속", "구간", "과속", "속도", "주의", "보호", "카메라", "경고", "peed", "amera" };
  for (const char *p = t; *p; p++)
    if (*p >= '0' && *p <= '9')
      return true;
  for (u32 i = 0; i < sizeof k / sizeof k[0]; i++)
    if (findIn(t, k[i]))
      return true;
  return false;
}
// One request of the BMW navigation's (method, body). Returns whether the warning changed.
inline bool bmwMessage(Warn &w, u32 method, const kd::u8 *b, u32 n, u32 now) {
  if (method == 0x0A)
    bmwDist(w, b, n, now);
  if (method == 0x0A && w.on) {  // its own description again while its warning shows: news of it, NEXTHUD redraws after it
    w.n++;
    w.tLast = now;
    return true;
  }
  if (method != 0x0D)
    return false;
  char t[96];
  int c = bmwText(b, n, t, sizeof t);
  if (c < 0)
    return false;
  if (c == 0 || !warnWords(t)) {
    bool was = w.on;
    w.on = false;
    w.dist = 0;
    return was;
  }
  if (!w.on && now - w.tDist > 3000)
    w.dist = 0;  // an earlier warning's
  bool same = w.on;
  for (u32 i = 0; i < sizeof t && same; i++) {
    same = t[i] == w.s[i];
    if (!t[i])
      break;
  }
  for (u32 i = 0; i < sizeof t; i++)
    w.s[i] = t[i];
  w.on = true;
  w.tLast = now;
  return !same;
}
inline bool warnAged(Warn &w, u32 now) {  // true when it just counted as ended
  if (!w.on || now - w.tLast < kWarnMaxMs)
    return false;
  w.on = false;
  return true;
}

// The phone's name for NEXTHUD's greeting (who=; CarPlay: the iPhone's). Android Auto does not send it; nbt-aad logs the phone
// it sees over Bluetooth (bluetooth_manager.cpp: "[BluetoothManager] [ t] <from>: phone '<name>' <mac> is <state> over
// Bluetooth"; "no phone connected over Bluetooth"), to /dev/shmem/nbt-aad.log. The last such line decides: its name while it
// says "connected" (or "service connected"), none otherwise. Fed the log in pieces.
struct PhoneScan {
  char name[64];
  char line[256];
  u32 n;
  bool over;  // the line is longer than line: not one of these
};
inline void phoneLine(PhoneScan &p) {
  p.line[p.n] = 0;
  const char *l = p.line;
  if (!findIn(l, "[BluetoothManager]") || !findIn(l, " over Bluetooth"))
    return;
  if (findIn(l, ": no phone connected over Bluetooth")) {
    p.name[0] = 0;
    return;
  }
  const char *a = findIn(l, ": phone '");
  if (!a)
    return;
  a += 9;
  const char *e = 0;
  for (const char *q = a; *q; q++)
    if (q[0] == '\'' && q[1] == ' ')
      e = q;  // the last "' " before the address: a name may hold a quote
  const char *st = e ? findIn(e, " is ") : 0;
  if (!st)
    return;
  bool on = findIn(st, " is connected over") || findIn(st, " is service connected over");
  u32 k = 0;
  for (; on && a < e && k + 1 < sizeof p.name; a++)
    p.name[k++] = *a;
  p.name[k] = 0;
}
inline void phoneFeed(PhoneScan &p, const char *b, u32 n) {
  for (u32 i = 0; i < n; i++) {
    char c = b[i];
    if (c == '\n') {
      if (!p.over)
        phoneLine(p);
      p.n = 0, p.over = false;
    } else if (c != '\r' && c) {
      if (p.n + 1 < sizeof p.line)
        p.line[p.n++] = c;
      else
        p.over = true;
    }
  }
}

// ---- a tiny writer (no snprintf: the same code builds for the head unit and the host)
struct Out {
  char *b;
  u32 cap, n;
  bool full;
};
inline void put(Out &o, const char *s) {
  for (; *s; s++) {
    if (o.n + 1 >= o.cap) {
      o.full = true;
      break;
    }
    o.b[o.n++] = *s;
  }
  o.b[o.n] = 0;
}
inline void putInt(Out &o, int v) {  // 32-bit only: a 64-bit division would call __aeabi_uldivmod, not in the head unit's libc
  char t[12];
  u32 k = 0;
  bool neg = v < 0;
  u32 u = neg ? 0u - (u32)v : (u32)v;
  do {
    t[k++] = (char)('0' + u % 10);
    u /= 10;
  } while (u && k < 11);
  char r[13];
  u32 n = 0;
  if (neg)
    r[n++] = '-';
  while (k)
    r[n++] = t[--k];
  r[n] = 0;
  put(o, r);
}
inline void kv(Out &o, const char *k, int v) {
  put(o, k);
  put(o, "=");
  putInt(o, v);
  put(o, "\n");
}
inline void kvs(Out &o, const char *k, const char *v) {
  put(o, k);
  put(o, "=");
  put(o, v);
  put(o, "\n");
}

// The whole state file for the Guide at the head unit's monotonic time nowMs. Returns its length, 0 when it did not fit.
inline u32 write(const kd::Guide &g, u32 nowMs, char *buf, u32 cap, bool bmw = false,  // bmw: an iDrive route guides (NEXTHUD closes)
                 const Media *md = 0, const Car *car = 0, const Warn *wn = 0, const char *who = 0,
                 u32 gen = 0,  // gen: NEXTHUD takes its place on the KOMBI again when it goes up
                 u32 leftM = 0, u32 leftS = 0,  // to the destination, 0 unknown
                 bool arrive = false) {  // nearly there: NEXTHUD's arrival in the last turn's place
  Out o = { buf, cap, 0, false };
  buf[0] = 0;
  bool idle = g.dir == 0;  // nbt-aad's clock / song line: a graph without a direction (its real maneuvers are 1 and up)
  bool have = g.route && g.dir > 0;
  Maneuver m = maneuverOf(g.dir);
  int units = unitsOf(g.unit);
  int metres = have ? metresOf(g.dist, units < 0 ? 2 : units) : 0;
  alignas(8) char end[16];
  Out e = { end, sizeof end, 0, false };
  end[0] = 0;
  arrive = arrive && have;
  if (arrive) {
    m.type = 12, m.angle = 0, units = 2, metres = (int)leftM;
    putInt(e, metres);
  }
  kv(o, "t", (int)nowMs);
  kv(o, "bmw", bmw ? 1 : 0);
  kv(o, "have", have ? 1 : 0);
  kv(o, "rs", g.route && !idle ? 1 : 0);
  kv(o, "known", have ? 1 : 0);
  kv(o, "type", have ? m.type : 0);
  kv(o, "angle", have ? m.angle : 0);
  kv(o, "side", 0);  // right-hand traffic (Korea); the graph does not say
  kv(o, "dist", metres < 0 ? 0 : metres);
  kv(o, "units", units < 0 ? 2 : units);
  kvs(o, "dist_s", arrive ? end : have ? g.dist : "");
  kvs(o, "road", have ? g.road : "");
  kvs(o, "exit", "");
  kv(o, "rem", have ? (int)leftM : 0);  // rem_s only when arriving (NEXTHUD's arrival, 3 s of it when the route ends): else its texts would show
  kv(o, "rem_t", have ? (int)leftS : 0);
  kv(o, "rem_u", arrive ? 2 : 0);
  kvs(o, "rem_s", end);
  u32 nl = have && !arrive ? g.nl : 0;
  kv(o, "nl", (int)nl);
  for (u32 i = 0; i < nl && i < 8; i++) {
    const kd::Lane &l = g.lanes[i];
    bool take = l.kind == 1;
    int a = arrowAngle(l.arrow);
    char key[8] = { 'l', 'a', 'n', 'e', (char)('0' + i), 0 };
    put(o, key);
    put(o, "=");
    putInt(o, take ? 2 : 0);  // status: 2 the lane to take (NEXTHUD draws it bright), 0 the others
    put(o, " ");
    putInt(o, take ? a : 1000);  // the direction to take from it, 1000 none
    put(o, !l.arrow ? " 0 " : l.more ? " 2 " : " 1 ");  // its arrows (none: a bus lane)
    putInt(o, a);
    put(o, " ");
    putInt(o, l.more ? arrowAngle(l.more) : 0);
    put(o, " 0 0\n");
  }
  bool wo = wn && wn->on;
  kv(o, "warn", wo ? 1 : 0);
  kvs(o, "warn_s", wo ? wn->s : "");
  kv(o, "warn_n", wn ? (int)wn->n : 0);
  kv(o, "warn_d", wo && wn->dist ? wn->dist : -1);
  kv(o, "play", md && md->playing ? 1 : 0);
  kv(o, "gen", (int)gen);
  bool sp = car && car->kmh10 >= 0;  // as rgkombi.cpp: the place and course only with a speed
  kv(o, "speed", sp ? car->kmh10 : -1);
  kv(o, "lat", sp ? car->lat7 / 100 : 0);
  kv(o, "lon", sp ? car->lon7 / 100 : 0);
  kv(o, "course", sp ? car->course : -1);
  kvs(o, "song", md ? md->song : "");
  kvs(o, "artist", md ? md->artist : "");
  kvs(o, "who", who ? who : "");
  kv(o, "lane_live", nl ? 1 : 0);
  kv(o, "lane_own", nl ? 1 : 0);
  put(o, "end\n");
  return o.full ? 0 : o.n;
}

}  // namespace nh
