// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// The adapter: nbt-aad's route guidance into NEXTHUD's state file. Three ways in:
//  - listening (startSniff): nbt-aad's own requests on their way to the KOMBI (160.48.199.96:30502),
//    read off the wire by sniff.h. Only service 0xB006 from nbt-aad's client id 0x7E01 counts (iDrive's own is 0x0001; the
//    track list is service 0xB00E). Nothing is answered or changed: the KOMBI replies, the cluster keeps everything.
//  - the relay (startRelay: listening and this, the head unit's way since the first car run): the KOMBI
//    has one route guidance, and nbt-aad's writes took NEXTHUD's picture away. nbt-aad.env points nbt-aad at the port below; while
//    NEXTHUD has the HUD (/dev/shmem/nexthud.alive, as NEXTHUD's own KOMBI worker steps aside, rgkombi.cpp nhAlive) its requests are
//    answered here and kept (relay.h); otherwise they go on to the KOMBI unchanged, and what was kept is sent again.
//  - a stand-in KOMBI (start, tests and the PC viewer): a TCP port that nbt-aad's client talks to as to the KOMBI
//    (nbt-aad.env NBT_KOMBI_NAV_HOST/PORT). nbt-aad's KombiClient (milestone-7/src/cluster/j29_client.cpp) connects over TCP, sends one
// SOME/IP request at a time and waits for its matching E_OK reply; the cancel comes on fresh connections. Every request
// to service 0xB006 is answered E_OK and read by kombidec.h; nhstate.h writes NEXTHUD's state file from it.
//
// As NEXTHUD's own KOMBI worker writes it at least once a second while CarPlay runs (nexthud.h: "live"), the state file is written
// while Android Auto is connected (nbt-aad's /dev/shmem/nbt-aad-state says "connected"), with or without a route: NEXTHUD keeps
// the HUD and shows its own screen between routes. Also while nbt-aad is with us (a connection open, or a frame within kActiveMs), at most every
// kMinWriteMs when something changed and every kRefreshMs anyway (NEXTHUD takes a file older than 5 s as gone). A route
// with no frame for kRouteStaleMs is dropped (nbt-aad sends distance updates while it guides; a silent nbt-aad left an
// arrow behind).
//
// The BMW navigation's own route (routewatch.h, from `sloginfo -w`): while it guides, bmw=1 (NEXTHUD closes and the car's own
// arrows show) and the Android Auto route is dropped, as nbt-aad stops sending without a cancel; a new Android Auto route start
// releases it.
//
// Lanes: TMAP gives Android Auto none, so while it guides without them they are read off the iDrive screen, where TMAP draws them
// (lanecard.h), once a second, by a process of its own (Os::lanes): slow, stuck or gone, only the lanes end.
//
// Freestanding: the system calls come through Os (adapter_host.cpp on Linux, aa_qnx.cpp on the head unit); no poll():
// non-blocking sockets and a short sleep, as NEXTHUD's kombi.h does. Everything handed to the system is 8-byte aligned.
#pragma once
#include "kombidec.h"
#include "lanecard.h"
#include "navpeek.h"
#include "nhstate.h"
#include "relay.h"
#include "routewatch.h"
#include "sniff.h"

namespace aa {

using kd::u8;
using kd::u16;
using kd::u32;

struct Os {
  int (*listenLocal)(u16 port);                       // a non-blocking TCP listener on 127.0.0.1; -1 = failed
  int (*acceptConn)(int lfd);                         // -1 = none waiting
  long (*recvNow)(int fd, void *buf, unsigned long n);  // > 0 bytes, 0 = closed by the peer, < 0 = nothing now
  bool (*sendAll)(int fd, const void *buf, unsigned long n);
  void (*closeFd)(int fd);
  u32 (*nowMs)(void);                                 // monotonic, the clock NEXTHUD compares t= with
  void (*sleepMs)(u32 ms);
  bool (*writeFile)(const char *path, const char *data, u32 n);  // replace the whole file
  void (*logLine)(const char *line);
  int (*slogStart)(void);                             // the system log as a non-blocking stream (`sloginfo -w`); -1 = none
  long (*readNow)(int fd, void *buf, unsigned long n);  // as recvNow, for that stream
  int (*sniffOpen)(u32 kombiIp);                      // a capture of the traffic to the KOMBI (BPF records); -1 = failed
  long (*sniffRead)(int fd, const u8 **records);     // > 0 bytes of records (the Os's buffer), -1 = nothing now, -2 = broken
  long (*readSmall)(const char *path, char *buf, u32 cap);  // a small file's start; < 0 = none
  int (*openRead)(const char *path);                  // a file to read through with readNow (its end: <= 0); -1 = none
  int (*connectTcp)(u32 ip, u16 port, u32 ms);        // a TCP connection within ms; -1 = failed
  int (*lanes)(int ask, lb::Report *r);               // the screen's lanes: ask 1 = look once, 2 = and the guidance is a new one. 1 = r is filled, 0 = not yet, -1 = cannot; r 0 = stop
  np::ReadMem readMem;                                // bytes of another program's memory (navpeek.h); 0 = not looked at
};

const u32 kConns = 4;
const u32 kBuf = 8192;             // a request body is at most a few hundred bytes; nbt-aad's replies are capped at 4096
const u32 kActiveMs = 30000;
const u32 kMinWriteMs = 200;
const u32 kRefreshMs = 1000;
const u32 kRouteStaleMs = 120000;
const u32 kParkHideMs = 10000;  // pollHide: P this long, the turn shown within kNearM (arrived)
const int kNearM = 100;
const u32 kArriveM = 60;         // pollArrive: this much of the route left (NEXTHUD's own figure)
const u32 kPastMm = 50000;      // ... or this far past the turn shown
const u32 kTickMs = 50;      // the loop's sleep while nbt-aad is quiet
const u32 kBusyTickMs = 1;   // ... and within kBusyMs of a request: nbt-aad sends the next one only after our reply, so a
const u32 kBusyMs = 300;     //     97-frame route start would take 97 sleeps
const u32 kSettleMs = 100;   // a change is written once the requests have paused this long: a maneuver update is a burst
                             // (road, distance, description, state) and half of one is a picture that never was
const u32 kSettleMaxMs = 3000;  // ... unless nbt-aad keeps sending this long (the refresh goes out anyway)
const u32 kSlogSettleMs = 3000;  // the system log's backlog at its start (routewatch.h)
const u32 kSlogRetryMs = 10000;  // sloginfo ended: started again after this
const u32 kSlogNoneMs = 60000;   // ... or not there: tried again after this
const u32 kSniffRetryMs = 10000;  // the capture could not be opened, or broke: tried again after this
const u32 kSniffTickMs = 20;      // the loop's sleep while listening (the kernel buffers what arrives meanwhile)
const u32 kAaStateMs = 1000;      // nbt-aad's connection state, read this often
const u32 kNavLines = 60;         // the phone's guidance messages: so many lines in the log each start (navpeek.h)
const int kNewTurnM = 30;         // the way to the turn grew by this: another turn, for the USB log's pictures
const u32 kLaneMs = 1000;         // the screen is looked at this often
const u32 kLaneWaitMs = 5000;     // ... no answer this long, or
const u32 kLaneSlowMs = 200;      // ... kLaneSlowN looks in a row slower than this: not again until the adapter's next start
const u32 kLaneSlowN = 3;
const u32 kNbtClient = 0x7E01;    // nbt-aad's SOME/IP client id (j29_client.hpp kClientId)
const u32 kIdriveClient = 0x0001;

const u32 kUpConnectMs = 1000;    // the relay's connection to the KOMBI, and each reply: together under nbt-aad's own 3 s
const u32 kUpReplyMs = 1500;
const u32 kUpRetryMs = 10000;     // ... failed: tried again after this
const u32 kUpTries = 5;           // ... so often, then not before the next route start
const u32 kHudReadMs = 100;       // NEXTHUD's alive file, read this often (it is written 700 ms before NEXTHUD opens the HUD)
const u32 kHudAliveMs = 10000;    // rgkombi.cpp nhAlive
const u32 kOwnFramesMs = 5000;    // the capture sees what the relay sent this long after nbt-aad closed its connection

struct Conn {
  int fd;  // -1 = free
  u32 n;
  alignas(8) u8 buf[kBuf];
};

struct Stats {
  u32 conns, requests, replies, cookies, otherService, dropped, writes, idrive, otherClient;
};

struct Relay {
  bool on;
  u16 port;
  u32 nextListen;
  bool listenNoted;
  int up;                  // the connection to the KOMBI, -1 = none
  u32 upN, retryAt, fails, last;  // last: when nbt-aad's last request came
  u16 session;
  bool behind;             // the KOMBI does not have what nbt-aad shows: kept.* is sent again
  bool hud, hudGone, drew; // NEXTHUD has the HUD; its file was gone meanwhile; the KOMBI got frames meanwhile
  u32 hudMs, hudRead, gen;
  const char *alivePath, *releasePath;
  rl::Kept kept;
  alignas(8) u8 upBuf[4200];
};

struct Adapter {
  const Os *os;
  const char *statePath;
  int lfd;
  Conn conns[kConns];
  kd::Guide guide;
  Relay relay;
  Stats st;
  u32 lastFrame, lastWrite, writtenChanges;
  bool anyFrame, wasActive, wroteOnce;
  int slogFd;           // -1 = not running
  bool slogNoted;
  u32 slogNextTry, slogSettleMs;
  rw::RouteWatch bmw;
  rw::LineReader slogLines;
  bool sniff;           // listening, not a stand-in KOMBI
  u32 kombiIp, kombiPort;
  int sniffFd;          // -1 = not open
  u32 sniffNextTry, lastSport;
  bool sniffNoted, idriveNoted;
  sn::Sniffer sniffer;
  const char *aaStatePath;  // nbt-aad's "<idle|connecting|connected> <pid> ..." (0 = not read)
  bool aaOn;
  u32 aaNextRead;
  const char *mediaPath;  // nbt-aad's music record (0 = not read)
  nh::Media media;
  alignas(8) char mediaBuf[1024];
  const char *carPath;  // NEXTHUD's car file: the car's speed and place (0 = not read)
  nh::Car car;
  alignas(8) char carBuf[1364];
  bool inP, drove, hide, guided;  // the lever in P; driven since the route came; the route not shown (pollHide); a turn, not nbt-aad's clock line
  u32 pSince, carMs, goneMm, hideFrame;  // goneMm: driven since the last request (hideFrame: when it came)
  bool onWay, arrive;        // pollArrive: this route was farther from its end than kNearM; nearly there
  u32 endM, stillMs;         // what was left when last told; since when the car stands
  nh::Warn warn;             // the car's own warning, from the BMW navigation's KOMBI messages
  const char *nbtLogPath;    // nbt-aad's log: the phone's name for the greeting (0 = not read)
  nh::PhoneScan phone;
  alignas(8) char logBuf[4096];
  const char *laneOnPath;    // the menu's switch: the file is there = on (off unless chosen: a beta feature; 0 = off)
  bool laneOn, laneAsked, laneOff, laneNoted;
  int turnDir, turnM;        // the guidance at the last look: its direction, metres to it
  u32 laneMs, laneSlow;      // when the screen was last looked at; slow looks in a row
  lb::Row laneLast, laneRow; // the last look; what is shown (two looks alike)
  int navPid;                // nbt-aad's pid as last looked at, and that it is not the version known
  bool navOff;
  u32 navLines;
  np::Facts nav;
  np::Left left;             // to the destination, as the phone last said
  alignas(8) char state[2048];
  alignas(8) char line[256];
};

inline u32 be16(const u8 *p) { return ((u32)p[0] << 8) | p[1]; }

// ---- log lines (no snprintf: a small builder)
struct Line {
  char *b;
  u32 n, cap;
};
inline void lput(Line &l, const char *s) {
  for (; *s && l.n + 1 < l.cap; s++)
    l.b[l.n++] = *s;
  l.b[l.n] = 0;
}
inline void lnum(Line &l, int v) {
  char t[13];
  nh::Out o = { t, sizeof t, 0, false };
  nh::putInt(o, v);
  lput(l, t);
}
inline Line lstart(Adapter &a, const char *s) {
  Line l = { a.line, 0, sizeof a.line };
  a.line[0] = 0;
  lput(l, s);
  return l;
}
inline void lend(Adapter &a, Line &) {
  if (a.os->logLine)
    a.os->logLine(a.line);
}
inline void logText(Adapter &a, const char *s) {
  Line l = lstart(a, s);
  lend(a, l);
}

inline void logGuide(Adapter &a, const char *what) {
  const kd::Guide &g = a.guide;
  Line l = lstart(a, what);
  lput(l, ": route ");
  lput(l, g.route ? "on" : "off");
  if (g.route && g.dir >= 0) {
    lput(l, ", direction ");
    lnum(l, g.dir);
    lput(l, ", '");
    lput(l, g.dist);
    lput(l, "' unit ");
    lnum(l, g.unit);
    lput(l, ", bar ");
    lnum(l, g.bar);
    lput(l, ", road '");
    lput(l, g.road);
    lput(l, "', lanes ");
    lnum(l, (int)g.nl);
  }
  lend(a, l);
}

inline void init(Adapter &a, const Os *os, const char *statePath) {
  u8 *p = (u8 *)&a;
  for (u32 i = 0; i < sizeof a; i++)
    p[i] = 0;
  a.os = os;
  a.statePath = statePath;
  a.lfd = -1;
  a.sniffFd = -1;
  for (u32 i = 0; i < kConns; i++)
    a.conns[i].fd = -1;
  kd::reset(a.guide);
  a.slogFd = -1;
  a.slogSettleMs = kSlogSettleMs;
  a.bmw.reset(a.slogSettleMs);
  a.slogLines.reset();
  sn::reset(a.sniffer);
  a.relay.up = -1;
  rl::clear(a.relay.kept);
}

inline void lip(Line &l, u32 ip) {
  for (int i = 3; i >= 0; i--) {
    lnum(l, (int)((ip >> (8 * i)) & 255));
    if (i)
      lput(l, ".");
  }
}

// Listening: nothing to fail at the start (the capture is opened, and again after kSniffRetryMs, by the loop).
inline void startSniff(Adapter &a, const Os *os, u32 kombiIp, u32 kombiPort, const char *statePath) {
  init(a, os, statePath);
  a.sniff = true;
  a.kombiIp = kombiIp;
  a.kombiPort = kombiPort;
  Line l = lstart(a, "adapter: listening to nbt-aad's route guidance to the KOMBI ");
  lip(l, kombiIp);
  lput(l, ":");
  lnum(l, (int)kombiPort);
  lput(l, " (nothing sent, nothing changed)");
  lend(a, l);
}

// Listening and the relay on 127.0.0.1:port (opened by the loop, again after kSniffRetryMs).
inline void startRelay(Adapter &a, const Os *os, u16 port, u32 kombiIp, u32 kombiPort, const char *statePath) {
  startSniff(a, os, kombiIp, kombiPort, statePath);
  a.relay.on = true;
  a.relay.port = port;
}

// A stand-in KOMBI on 127.0.0.1:port.
inline bool start(Adapter &a, const Os *os, u16 port, const char *statePath) {
  init(a, os, statePath);
  a.lfd = os->listenLocal(port);
  Line l = lstart(a, a.lfd < 0 ? "adapter: cannot listen on 127.0.0.1:" : "adapter: listening on 127.0.0.1:");
  lnum(l, port);
  lend(a, l);
  return a.lfd >= 0;
}

inline void dropConn(Adapter &a, Conn &c, const char *why) {
  a.os->closeFd(c.fd);
  c.fd = -1;
  c.n = 0;
  Line l = lstart(a, "adapter: connection closed (");
  lput(l, why);
  lput(l, ")");
  lend(a, l);
}

// One SOME/IP message: header 16 bytes (service, method, length = 8 + body, client, session, protocol, interface, type,
// return code) and its body. Requests get a reply with the same ids, type 0x80 and E_OK (service 0xB006) or
// E_UNKNOWN_SERVICE (0x02, anything else). Magic cookies (FFFF 8000) are skipped.
// One route-guidance request of nbt-aad's (service 0xB006): into the decoder.
inline void request(Adapter &a, const u8 *m, u32 total, u32 now) {
  a.st.requests++;
  a.lastFrame = now;
  a.anyFrame = true;
  bool was = a.guide.route;
  if (kd::frame(a.guide, be16(m + 2), m + 16, total - 16) && was != a.guide.route) {
    logGuide(a, a.guide.route ? "adapter: route start" : "adapter: route end");
    if (!a.guide.route && a.endM) {  // does the figure come down to the destination? (docs/design/arrival.md)
      Line l = lstart(a, "adapter: left when the route ended, m ");
      lnum(l, (int)a.endM);
      lend(a, l);
    }
    a.endM = 0;
    if (a.guide.route && a.bmw.active) {  // nbt-aad sends again only for a new Android Auto route (as its own release)
      a.bmw.release();
      a.guide.changes++;
      logText(a, "adapter: iDrive-route yield released: new Android Auto route");
    }
  }
}

// ---- the relay to the KOMBI
inline bool connOpen(const Adapter &a) {
  for (u32 i = 0; i < kConns; i++)
    if (a.conns[i].fd >= 0)
      return true;
  return false;
}

// Has NEXTHUD the HUD? As rgkombi.cpp nhAlive: its monotonic time in the file, fresh for 10 s; the file gone with the release mark
// there: given away, at once.
inline bool hudOurs(Adapter &a) {
  Relay &r = a.relay;
  u32 now = a.os->nowMs();
  if (!r.alivePath || (r.hudRead && now - r.hudRead < kHudReadMs))
    return r.hud;
  r.hudRead = now ? now : 1;
  alignas(8) char b[16];
  long n = a.os->readSmall(r.alivePath, b, 12);
  if (n > 0) {
    u32 v = 0;
    for (long i = 0; i < n && b[i] >= '0' && b[i] <= '9'; i++)
      v = v * 10 + (u32)(b[i] - '0');
    if (v)
      r.hudMs = v;
  } else {
    r.hudGone = true;
    if (r.releasePath && a.os->readSmall(r.releasePath, b, 1) >= 0)
      r.hudMs = 0;
  }
  bool on = r.hudMs && (int)(now - r.hudMs) < (int)kHudAliveMs;
  if (on != r.hud) {
    r.hud = on;
    if (on) {
      if (r.drew && !r.hudGone) {  // NEXTHUD stood still over 10 s and goes on without opening anew: it takes its place again (gen)
        r.gen++;
        a.guide.changes++;
      }
      r.hudGone = r.drew = false;
    } else {
      r.behind = true;
      r.fails = 0;
      r.retryAt = now;
    }
    logText(a, on ? "adapter: relay: NEXTHUD has the HUD: nbt-aad's guidance kept here"
                  : "adapter: relay: NEXTHUD gave the HUD back: nbt-aad's guidance goes to the KOMBI again");
  }
  return on;
}

inline void closeUp(Adapter &a) {
  if (a.relay.up >= 0)
    a.os->closeFd(a.relay.up);
  a.relay.up = -1;
  a.relay.upN = 0;
}

// What the KOMBI sent: 1 the reply to m (E_OK), 2 its refusal, 0 nothing (yet), -1 the connection is gone. m = 0: read away.
inline int upRead(Adapter &a, const u8 *m) {
  Relay &r = a.relay;
  for (;;) {
    long n = a.os->recvNow(r.up, r.upBuf + r.upN, sizeof r.upBuf - r.upN);
    if (n == 0)
      return -1;
    if (n < 0)
      return 0;
    r.upN += (u32)n;
    u32 at = 0;
    int res = 0;
    while (r.upN - at >= 16 && !res) {
      const u8 *q = r.upBuf + at;
      u32 len = kd::be32(q + 4);
      if (len < 8 || len > sizeof r.upBuf - 8)
        return -1;
      if (r.upN - at < 8 + len)
        break;
      if (m && kd::be32(q) == kd::be32(m) && kd::be32(q + 8) == kd::be32(m + 8))  // service, method; client, session
        res = q[14] == 0x80 && q[15] == 0 ? 1 : 2;
      at += 8 + len;
    }
    for (u32 i = at; i < r.upN; i++)
      r.upBuf[i - at] = r.upBuf[i];
    r.upN -= at;
    if (res)
      return res;
    if (r.upN >= sizeof r.upBuf)
      return -1;
  }
}

// One request to the KOMBI and its reply; a connection the KOMBI had closed meanwhile is made anew once.
inline bool upCall(Adapter &a, u8 *m, u32 total) {
  Relay &r = a.relay;
  const char *why = "the KOMBI does not answer";
  for (int t = 0; t < 2; t++) {
    bool fresh = r.up < 0;
    if (fresh)
      r.up = a.os->connectTcp(a.kombiIp, (u16)a.kombiPort, kUpConnectMs);
    if (r.up < 0) {
      why = "no connection to the KOMBI";
      break;
    }
    r.session = r.session >= 0xFFFE ? 1 : (u16)(r.session + 1);
    m[10] = (u8)(r.session >> 8), m[11] = (u8)r.session;
    int got = -1;
    if (upRead(a, 0) == 0 && a.os->sendAll(r.up, m, total)) {
      u32 t0 = a.os->nowMs();
      while ((got = upRead(a, m)) == 0 && a.os->nowMs() - t0 < kUpReplyMs)
        a.os->sleepMs(1);
    }
    if (got == 1) {
      r.drew = true;
      return true;
    }
    if (got == 2) {
      why = "the KOMBI refused a frame";
      break;
    }
    closeUp(a);
    if (got == 0 || fresh)
      break;
  }
  r.behind = true;
  r.fails++;
  r.retryAt = a.os->nowMs() + kUpRetryMs;
  Line l = lstart(a, "adapter: relay: ");
  lput(l, why);
  lput(l, r.fails < kUpTries ? ": again in 10 s" : ": not again before the next route start");
  lend(a, l);
  return false;
}

inline bool upPart(Adapter &a, rl::Part &p) {
  for (u32 at = 0; at + 2 < p.n;) {
    u32 total = be16(p.b + at);
    if (hudOurs(a) || !upCall(a, p.b + at + 2, total))
      return false;
    at += 2 + total;
  }
  return true;
}

// One request of nbt-aad's, answered already: kept, and on to the KOMBI unless NEXTHUD has the HUD.
inline void relayOne(Adapter &a, u8 *m, u32 total) {
  Relay &r = a.relay;
  r.last = a.os->nowMs();
  rl::What w = rl::keep(r.kept, m, total, r.last);
  if (hudOurs(a))
    r.behind = true;
  else if (w == rl::kStart && r.behind) {
    r.fails = 0;
    r.behind = !upPart(a, r.kept.start);  // the frames before state 1 with it
  } else if (!r.behind || w == rl::kEnd) {
    r.behind = false;
    upCall(a, m, total);
  }
  r.kept.last = a.os->nowMs();
}

inline void pollRelay(Adapter &a, u32 now) {
  Relay &r = a.relay;
  if (!r.on)
    return;
  if (a.lfd < 0 && (!r.listenNoted || (int)(now - r.nextListen) >= 0)) {
    a.lfd = a.os->listenLocal(r.port);
    if (a.lfd >= 0 || !r.listenNoted) {
      Line l = lstart(a, a.lfd < 0 ? "adapter: relay: cannot listen (tried again every 10 s) on 127.0.0.1:"
                                   : "adapter: relay: waiting for nbt-aad on 127.0.0.1:");
      lnum(l, r.port);
      lend(a, l);
    }
    r.listenNoted = true;
    r.nextListen = now + kSniffRetryMs;
  }
  if (a.bmw.active)  // the BMW navigation has the guidance: nbt-aad steps aside too, and starts anew afterwards
    rl::clear(r.kept);
  if (!connOpen(a)) {
    closeUp(a);
    return;
  }
  if (hudOurs(a) || !r.behind || !r.kept.up || r.kept.over || r.fails >= kUpTries || (int)(now - r.retryAt) < 0 ||
      a.os->nowMs() - r.kept.last < rl::kGapMs)
    return;
  r.behind = !(upPart(a, r.kept.start) && upPart(a, r.kept.man) && upPart(a, r.kept.dist) && upPart(a, r.kept.pos));
  if (!r.behind) {
    r.fails = 0;
    logText(a, "adapter: relay: nbt-aad's guidance is on the KOMBI again");
  }
}

inline bool message(Adapter &a, Conn &c, u8 *m, u32 total, u32 now) {
  u32 service = be16(m), method = be16(m + 2), type = m[14];
  if (service == 0xFFFF && method == 0x8000) {
    a.st.cookies++;
    return true;
  }
  bool ours = service == 0xB006;
  if (ours)
    request(a, m, total, now);
  else
    a.st.otherService++;
  if (type != 0x00)  // REQUEST_NO_RETURN and the rest: no reply
    return true;
  alignas(8) u8 r[16];
  for (u32 i = 0; i < 4; i++)
    r[i] = m[i];
  r[4] = r[5] = r[6] = 0;
  r[7] = 8;
  for (u32 i = 8; i < 14; i++)
    r[i] = m[i];
  r[14] = 0x80;
  r[15] = ours ? 0x00 : 0x02;
  if (!a.os->sendAll(c.fd, r, 16))
    return false;
  a.st.replies++;
  if (ours && a.relay.on)
    relayOne(a, m, total);
  return true;
}

inline void readConn(Adapter &a, Conn &c, u32 now) {
  for (int rounds = 0; rounds < 16 && c.fd >= 0; rounds++) {
    if (c.n >= kBuf) {
      dropConn(a, c, "message too long");
      a.st.dropped++;
      return;
    }
    long got = a.os->recvNow(c.fd, c.buf + c.n, kBuf - c.n);
    if (got == 0) {
      dropConn(a, c, "by nbt-aad");
      return;
    }
    if (got < 0)
      return;
    c.n += (u32)got;
    u32 at = 0;
    while (c.n - at >= 16) {
      u32 len = kd::be32(c.buf + at + 4);
      if (len < 8 || len > kBuf - 8) {
        dropConn(a, c, "bad SOME/IP length");
        a.st.dropped++;
        return;
      }
      u32 total = 8 + len;
      if (c.n - at < total)
        break;
      if (!message(a, c, c.buf + at, total, now)) {
        dropConn(a, c, "reply not sent");
        return;
      }
      at += total;
    }
    for (u32 i = at; i < c.n; i++)
      c.buf[i - at] = c.buf[i];
    c.n -= at;
  }
}

// The system log: lines into the route watch. sloginfo that ends is started again after kSlogRetryMs.
inline void pollSlog(Adapter &a, u32 now) {
  if (!a.os->slogStart)
    return;
  if (a.slogFd < 0) {
    if ((int)(now - a.slogNextTry) < 0)
      return;
    a.slogFd = a.os->slogStart();
    if (a.slogFd < 0) {
      a.slogNextTry = now + kSlogNoneMs;
      if (!a.slogNoted)
        logText(a, "adapter: no system log (sloginfo): no iDrive-route yield; do not start an iDrive route while Android Auto guides");
      a.slogNoted = true;
      return;
    }
    a.bmw.reset(a.slogSettleMs);
    a.slogLines.reset();
    logText(a, "adapter: iDrive-route watch: sloginfo -w");
  }
  for (int rounds = 0; rounds < 64; rounds++) {
    alignas(8) char t[256];
    long r = a.os->readNow(a.slogFd, t, sizeof t);
    if (r == 0) {
      a.os->closeFd(a.slogFd);
      a.slogFd = -1;
      a.slogNextTry = now + kSlogRetryMs;
      logText(a, "adapter: sloginfo ended: the iDrive-route watch restarts in 10 s");
      return;
    }
    if (r < 0)
      return;
    a.slogLines.feed(t, r, [&](const char *line) {
      if (!a.bmw.line(line, now))
        return;
      a.guide.changes++;
      if (a.bmw.active) {
        logText(a, "adapter: YIELD: an iDrive route guides: bmw=1, the Android Auto route dropped");
        if (a.guide.route)
          kd::dropRoute(a.guide);
      } else
        logText(a, "adapter: the iDrive route ended");
    });
  }
}

// Listening: the capture's records -> frames -> TCP to the KOMBI -> SOME/IP -> nbt-aad's guidance requests.
inline void sniffMessage(Adapter &a, const u8 *m, u32 total, u32 sport, u32 now) {
  u32 service = be16(m), client = be16(m + 8), type = m[14];
  if (service != 0xB006 || type != 0x00) {  // the track list (0xB00E), cookies, anything else
    a.st.otherService++;
    return;
  }
  if (client == kIdriveClient) {  // the BMW navigation's own guidance (the yield comes from the system log); its warning is read
    a.st.idrive++;
    if (!a.idriveNoted)
      logText(a, "adapter: iDrive's own route guidance to the KOMBI seen (client 0x0001; only its warning is read)");
    a.idriveNoted = true;
    bool was = a.warn.on;
    if (total >= 16 && nh::bmwMessage(a.warn, be16(m + 2), m + 16, total - 16, now)) {
      a.guide.changes++;
      if (a.warn.on != was) {
        Line l = lstart(a, a.warn.on ? "adapter: car warning on: " : "adapter: car warning ended");
        if (a.warn.on)
          lput(l, a.warn.s);
        lend(a, l);
      }
    }
    return;
  }
  if (client != kNbtClient) {
    a.st.otherClient++;
    return;
  }
  if (a.relay.on && (connOpen(a) || (a.relay.last && now - a.relay.last < kOwnFramesMs)))
    return;  // our own, sent on to the KOMBI: read already
  if (sport != a.lastSport) {
    a.st.conns++;
    a.lastSport = sport;
    Line l = lstart(a, "adapter: nbt-aad's KOMBI connection (local port ");
    lnum(l, (int)sport);
    lput(l, ", #");
    lnum(l, (int)a.st.conns);
    lput(l, ")");
    lend(a, l);
  }
  request(a, m, total, now);
}

inline void pollSniff(Adapter &a, u32 now) {
  if (!a.sniff || !a.os->sniffOpen)
    return;
  if (a.sniffFd < 0) {
    if (a.sniffNoted && (int)(now - a.sniffNextTry) < 0)
      return;
    a.sniffFd = a.os->sniffOpen(a.kombiIp);
    if (a.sniffFd < 0) {
      a.sniffNextTry = now + kSniffRetryMs;
      if (!a.sniffNoted)
        logText(a, "adapter: the capture did not open (the line above says why); tried again every 10 s");
      a.sniffNoted = true;
      return;
    }
    a.sniffNoted = true;
    sn::reset(a.sniffer);
    a.lastSport = 0;
    logText(a, "adapter: capture open");
  }
  for (int rounds = 0; rounds < 32; rounds++) {
    const u8 *rec = 0;
    long n = a.os->sniffRead(a.sniffFd, &rec);
    if (n == -2) {
      a.os->closeFd(a.sniffFd);
      a.sniffFd = -1;
      a.sniffNextTry = now + kSniffRetryMs;
      logText(a, "adapter: the capture broke: opened again in 10 s");
      return;
    }
    if (n <= 0)
      return;
    sn::bpfRecords(rec, (u32)n, 4, [&](const u8 *f, u32 len) {
      sn::Seg seg;
      if (!sn::parseTcp(f, len, seg) || seg.dst != a.kombiIp || seg.dport != a.kombiPort)
        return;
      sn::feed(a.sniffer, seg, [&](const u8 *m, u32 total, u32 sport) { sniffMessage(a, m, total, sport, now); });
    });
  }
}

// The phone's name from nbt-aad's log, read through once as Android Auto connects (the name is not logged).
inline void readPhone(Adapter &a) {
  if (!a.nbtLogPath || !a.os->openRead)
    return;
  int fd = a.os->openRead(a.nbtLogPath);
  if (fd < 0)
    return;
  a.phone.n = 0, a.phone.over = false, a.phone.name[0] = 0;
  for (u32 got = 0; got < (64u << 20);) {  // a log of 64 MB at most
    long n = a.os->readNow(fd, a.logBuf, sizeof a.logBuf);
    if (n <= 0)
      break;
    nh::phoneFeed(a.phone, a.logBuf, (u32)n);
    got += (u32)n;
  }
  a.os->closeFd(fd);
  a.guide.changes++;
  logText(a, a.phone.name[0] ? "adapter: the phone's name for NEXTHUD's greeting found in nbt-aad's log"
                             : "adapter: no connected phone in nbt-aad's log: the greeting without a name");
}

inline void endLanes(Adapter &a) {
  a.laneAsked = false;
  a.os->lanes(0, 0);
  a.guide.changes += a.laneRow.n ? 1 : 0;
  a.laneRow.n = a.laneLast.n = 0;
}

inline void stopLanes(Adapter &a, const char *why) {
  a.laneOff = true;
  endLanes(a);
  Line l = lstart(a, "adapter: lanes from the screen: off until the next start: ");
  lput(l, why);
  lend(a, l);
}

inline void switchLanes(Adapter &a, bool on) {  // the menu's switch; a reader given up is tried again
  a.laneOn = on;
  a.laneOff = false;
  a.laneSlow = 0;
  if (!on && a.os->lanes)
    endLanes(a);
  logText(a, on ? "adapter: lanes from the screen: switched on in the menu" : "adapter: lanes from the screen: switched off in the menu");
}

// How many turns the phone sends, and whether what is left of the route comes: a line in the log when that changes (navpeek.h).
inline void peekNav(Adapter &a, const char *state, long n) {
  int pid = 0;
  for (long i = 9; i < n && (state[i] == ' ' || (state[i] >= '0' && state[i] <= '9')); i++) {
    if (state[i] != ' ')
      pid = pid * 10 + (state[i] - '0');
    else if (pid)
      break;
  }
  if (!a.os->readMem || pid <= 1 || (pid == a.navPid && a.navOff))
    return;
  np::Facts f;
  np::Left left = {};
  int r = np::peek(a.os->readMem, pid, f, left);
  if (r)
    a.left = left;
  if (r < 0 && !(pid == a.navPid && a.navOff))
    logText(a, "adapter: the phone's messages not looked at: not nbt-aad 1.9.133, or its memory not readable");
  a.navPid = pid;
  a.navOff = r < 0;
  bool same = true;
  for (u32 i = 0; i < sizeof f; i++)
    same = same && ((const u8 *)&f)[i] == ((const u8 *)&a.nav)[i];
  if (r <= 0 || same || a.navLines >= kNavLines)
    return;
  a.nav = f;
  a.navLines++;
  Line l = lstart(a, "adapter: the phone's messages: turns ");
  lnum(l, f.steps);
  lput(l, " kinds");
  for (u32 i = 0; i < 3 && i < f.steps; i++)
    lput(l, " "), lnum(l, f.kind[i]);
  lput(l, ", roads "), lnum(l, f.stepRoads);
  lput(l, ", places "), lnum(l, f.places);
  lput(l, "; to the end "), lnum(l, f.left);
  lput(l, f.leftM ? " metres" : " no metres");
  lput(l, f.leftS ? " seconds" : " no seconds");
  lput(l, f.eta ? " clock" : " no clock");
  lput(l, f.old ? "; the older form too" : "");
  lend(a, l);
}

// Android Auto connected, as nbt-aad tells its own iDrive app (no file: nbt-aad not running).
inline void pollAaState(Adapter &a, u32 now) {
  if (!a.aaStatePath || !a.os->readSmall || (int)(now - a.aaNextRead) < 0)
    return;
  a.aaNextRead = now + kAaStateMs;
  alignas(8) char b[32];
  long n = a.os->readSmall(a.aaStatePath, b, sizeof b);
  const char *c = "connected";
  bool on = n >= 9;
  for (u32 i = 0; on && i < 9; i++)
    on = b[i] == c[i];
  if (on != a.aaOn)
    logText(a, on ? "adapter: Android Auto connected: the state file kept fresh (NEXTHUD's screen, with or without a route)"
                  : "adapter: Android Auto not connected");
  if (on && !a.aaOn)
    readPhone(a);
  a.aaOn = on;
  if (on)
    peekNav(a, b, n);
  bool lanesOn = a.laneOnPath && a.os->readSmall(a.laneOnPath, b, sizeof b) >= 0;
  if (lanesOn != a.laneOn)
    switchLanes(a, lanesOn);
  if (a.mediaPath) {  // the phone's music, read with the connection state (once a second)
    long m = a.os->readSmall(a.mediaPath, a.mediaBuf, sizeof a.mediaBuf);
    if (nh::readMedia(a.media, a.mediaBuf, m > 0 ? (u32)m : 0))
      a.guide.changes++;
  }
  if (a.carPath) {  // the car's speed and place, as CarPlay's GPS sentences give them NEXTHUD
    long m = a.os->readSmall(a.carPath, a.carBuf, sizeof a.carBuf);
    if (nh::readCar(a.car, a.carBuf, m > 0 ? (u32)m : 0, now))
      a.guide.changes++;
    const char *g = nh::carLine(a.carBuf, m > 0 ? (u32)m : 0, "gear");  // "<1 N, 2 R, 3 P, 4 D ...> <count>", as nexthud.h reads it
    bool p = g && g[0] == '3' && g[1] == ' ' && g[2] >= '1' && g[2] <= '9';
    if (p && !a.inP)
      a.pSince = now;
    a.inP = p;
    u32 dt = now - a.carMs;
    a.carMs = now;
    if (a.car.kmh10 > 0) {
      a.drove = true;
      a.goneMm += (u32)a.car.kmh10 * (dt < 2000 ? dt : 2000) / 36;
    }
  }
}

// TMAP tells no arrival, only the metres left (navpeek.h): within kArriveM of the end the arrival takes the last turn's place. Only
// on a route seen farther away: nbt-aad keeps the last route's figure until the next one's comes.
inline void pollArrive(Adapter &a, u32 now) {
  bool was = a.arrive;
  if (a.car.kmh10)  // moving, or not known
    a.stillMs = now;
  if (a.left.m)
    a.endM = a.left.m;
  if (!a.guide.route || a.guide.dir <= 0 || a.bmw.active)
    a.onWay = a.arrive = false;
  else if (a.left.m > (u32)kNearM)
    a.onWay = true, a.arrive = false;
  else if (a.left.m && a.left.m <= kArriveM)
    a.arrive = a.onWay;
  if (a.arrive == was)
    return;
  a.stillMs = now;  // a red light before it does not count
  a.guide.changes++;
  Line l = lstart(a, a.arrive ? "adapter: arriving, m left " : "adapter: arriving no more, m left ");
  lnum(l, (int)a.endM);
  lend(a, l);
}

// An app that says no end at the destination (TMAP) leaves nbt-aad's last arrow up for minutes. Not shown any more once parked,
// standing 10 s at the destination (pollArrive), 50 m past the turn shown without news, or two minutes without news and 50 m driven in them: nbt-aad sends nothing while the distance stays the
// same, so a standing car's silence says nothing (docs/design/parked-route.md). Hidden, not dropped: nbt-aad's next request outside P shows it.
inline void pollHide(Adapter &a, u32 now) {
  bool was = a.hide, news = a.lastFrame != a.hideFrame;
  if (news)
    a.hideFrame = a.lastFrame, a.goneMm = 0;
  bool guided = a.guide.route && a.guide.dir > 0;
  if (!a.guide.route || (guided && !a.guided))  // the clock line is a route to nbt-aad: a route chosen in P after it is a new one
    a.hide = a.drove = false;
  else {
    int units = nh::unitsOf(a.guide.unit), m = nh::metresOf(a.guide.dist, units < 0 ? 2 : units);
    bool parked = a.inP && a.drove && m <= kNearM && now - a.pSince >= kParkHideMs;  // drove: a route chosen while parked is shown
    bool there = a.arrive && now - a.stillMs >= kParkHideMs;
    if (parked || there || (now - a.lastFrame >= kRouteStaleMs && (a.car.kmh10 < 0 || a.goneMm > kPastMm)) || (m >= 0 && a.goneMm > (u32)m * 1000 + kPastMm))
      a.hide = true;
    else if (news && !a.inP)
      a.hide = false;
  }
  a.guided = guided;
  if (a.hide != was) {
    a.guide.changes++;
    if (!a.hide)
      logText(a, "adapter: route shown again, or ended");
    else {  // which of the three: the P lever, metres driven since the last news, seconds since it
      Line l = lstart(a, a.inP ? "adapter: route not shown: P, driven m " : "adapter: route not shown: not in P, driven m ");
      lnum(l, (int)(a.goneMm / 1000));
      lput(l, ", no news s ");
      lnum(l, (int)((now - a.lastFrame) / 1000));
      lend(a, l);
    }
  }
}

inline void showLanes(Adapter &a, u32 ms) {
  if (lb::same(a.laneLast, a.laneRow))
    return;
  a.laneRow = a.laneLast;
  a.guide.changes++;
  Line l = lstart(a, "adapter: lanes from the screen:");
  for (u32 i = 0; i < a.laneRow.n; i++) {  // direction [+ the other], * = to take
    lput(l, " ");
    lnum(l, a.laneRow.lanes[i].arrow);
    if (a.laneRow.lanes[i].more) {
      lput(l, "+");
      lnum(l, a.laneRow.lanes[i].more);
    }
    if (a.laneRow.lanes[i].kind == 1)
      lput(l, "*");
  }
  lput(l, a.laneRow.n ? " (" : " none (");
  lnum(l, (int)ms);
  lput(l, " ms)");
  lend(a, l);
}

inline void pollLanes(Adapter &a, u32 now) {
  if (!a.os->lanes || !a.laneOn || a.laneOff)
    return;
  if (a.laneAsked) {
    alignas(8) lb::Report r;
    int got = a.os->lanes(0, &r);
    if (got < 0)
      return stopLanes(a, "the screen cannot be read");
    if (!got) {
      if (now - a.laneMs >= kLaneWaitMs)
        stopLanes(a, "no answer for 5 s");
      return;
    }
    a.laneAsked = false;
    a.laneSlow = r.ms > kLaneSlowMs ? a.laneSlow + 1 : 0;
    if (!a.laneNoted) {
      Line l = lstart(a, "adapter: lanes from the screen: the first look took ms: ");
      lnum(l, (int)r.ms);
      lend(a, l);
    }
    a.laneNoted = true;
    if (a.laneSlow >= kLaneSlowN)
      return stopLanes(a, "too slow on this head unit");
    bool twice = lb::same(r.row, a.laneLast);
    a.laneLast = r.row;
    if (twice)
      showLanes(a, r.ms);
  }
  if (!a.aaOn || !a.guide.route || a.hide || a.guide.dir <= 0 || a.guide.nl || a.bmw.active) {
    a.laneLast.n = 0;
    a.turnDir = 0;
    showLanes(a, 0);
  } else if (!a.laneMs || now - a.laneMs >= kLaneMs) {
    a.laneMs = now ? now : 1;
    int units = nh::unitsOf(a.guide.unit), m = nh::metresOf(a.guide.dist, units < 0 ? 2 : units);
    bool turn = a.guide.dir != a.turnDir || m > a.turnM + kNewTurnM;
    a.turnDir = a.guide.dir, a.turnM = m;
    a.laneAsked = a.os->lanes(turn ? 2 : 1, 0) >= 0;
    if (!a.laneAsked)
      stopLanes(a, "the reader did not start");
  }
}

inline bool active(const Adapter &a, u32 now) {
  if (a.aaOn)
    return true;
  if (!a.aaStatePath && connOpen(a))  // nbt-aad keeps its connection when the phone goes
    return true;
  return a.anyFrame && now - a.lastFrame < kActiveMs;
}

inline void writeState(Adapter &a, u32 now) {
  bool route = a.guide.route;
  u32 nl = a.guide.nl;
  a.guide.route = route && !a.hide;
  for (u32 i = 0; !nl && i < a.laneRow.n; i++)
    a.guide.lanes[a.guide.nl++] = a.laneRow.lanes[i];
  u32 n = nh::write(a.guide, now, a.state, sizeof a.state, a.bmw.active, &a.media, a.carPath ? &a.car : 0, &a.warn,
                     a.phone.name, a.relay.gen, a.arrive ? a.endM : a.left.m, a.left.s, a.arrive);
  a.guide.route = route;
  a.guide.nl = nl;
  if (n && a.os->writeFile(a.statePath, a.state, n)) {
    a.st.writes++;
    a.lastWrite = now;
    a.writtenChanges = a.guide.changes;
    a.wroteOnce = true;
  }
}

// One round: accept, read, answer, keep the state file.
inline void tick(Adapter &a) {
  u32 now = a.os->nowMs();
  pollRelay(a, now);
  for (; a.lfd >= 0;) {
    int fd = a.os->acceptConn(a.lfd);
    if (fd < 0)
      break;
    u32 slot = kConns;
    for (u32 i = 0; i < kConns && slot == kConns; i++)
      if (a.conns[i].fd < 0)
        slot = i;
    if (slot == kConns) {  // more than nbt-aad ever opens at once: the oldest goes
      dropConn(a, a.conns[0], "too many connections");
      slot = 0;
    }
    a.conns[slot].fd = fd;
    a.conns[slot].n = 0;
    a.st.conns++;
    Line l = lstart(a, "adapter: nbt-aad connected (#");
    lnum(l, (int)a.st.conns);
    lput(l, ")");
    lend(a, l);
  }
  for (u32 i = 0; i < kConns; i++)
    if (a.conns[i].fd >= 0)
      readConn(a, a.conns[i], now);
  pollSniff(a, now);
  pollAaState(a, now);
  pollArrive(a, now);
  pollHide(a, now);
  pollSlog(a, now);
  pollLanes(a, now);
  if (nh::warnAged(a.warn, now)) {
    a.guide.changes++;
    logText(a, "adapter: car warning taken as ended (no news of it for 5 minutes)");
  }
  if (a.guide.route && now - a.lastFrame >= kRouteStaleMs && !(a.relay.on && a.aaOn && connOpen(a))) {  // the relay: a long red light
    kd::dropRoute(a.guide);
    a.guide.changes++;
    logText(a, "adapter: route dropped: no frame from nbt-aad for 120 s");
  }
  bool on = active(a, now);
  if (on != a.wasActive) {
    logText(a, on ? "adapter: nbt-aad active: writing the state file" : "adapter: nbt-aad quiet for 30 s: state file left to go stale");
    a.wasActive = on;
  }
  if (!on)
    return;
  bool changed = a.guide.changes != a.writtenChanges;
  bool settled = !a.anyFrame || now - a.lastFrame >= kSettleMs || now - a.lastWrite >= kSettleMaxMs;
  if (!settled)
    return;
  if (!a.wroteOnce || (changed && now - a.lastWrite >= kMinWriteMs) || now - a.lastWrite >= kRefreshMs) {
    if (changed && a.guide.route && !a.hide)
      logGuide(a, "adapter: shown");
    writeState(a, now);
  }
}

// The loop (never returns unless stop() says so).
inline void run(Adapter &a, bool (*stop)(void)) {
  while (!(stop && stop())) {
    tick(a);
    if (a.sniff && !connOpen(a))
      a.os->sleepMs(kSniffTickMs);
    else
      a.os->sleepMs(a.anyFrame && a.os->nowMs() - a.lastFrame < kBusyMs ? kBusyTickMs : a.sniff ? kSniffTickMs : kTickMs);
  }
}

}  // namespace aa
