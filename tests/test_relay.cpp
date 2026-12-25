// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// The relay (src/adapter.h, src/relay.h) with nbt-aad's own graphs (j29_graph.hpp), a made-up KOMBI and a made-up clock:
// what the KOMBI holds after NEXTHUD gave the HUD back is what it would hold had nbt-aad always talked to it.
#include "adapter.h"
#include "cluster/j29_graph.hpp"
#include <stdio.h>
#include <string.h>
#include <map>
#include <string>
#include <vector>

using namespace nbt::kombinav;
typedef std::vector<unsigned char> Bytes_;
typedef std::map<std::string, Bytes_> Models;  // method and model id -> the last body

static int g_fail = 0;
#define CHECK(x) do { if (!(x)) { printf("%s:%d: FAILED: %s\n", __FILE__, __LINE__, #x); g_fail++; } } while (0)

enum { kLfd = 10, kNbt = 11, kUp = 20 };
static struct World {
  unsigned now;
  bool nbtWaiting, nbtOpen;   // nbt-aad's connection
  Bytes_ toAdapter;           // ... and what it sent
  unsigned replies;
  bool kombiUp, kombiClosed;  // the KOMBI answers connections; it closed ours meanwhile
  int refuse;                 // refuse the n-th request from now (0 = none)
  bool mute;
  unsigned connects, requests;
  Bytes_ fromKombi;
  Models models;
  kd::Guide guide;
  std::string alive, state, car, aa, lanesOn;
  bool release;
  std::string log;
  lb::Row bar;                // the lane bar on the iDrive screen
  unsigned lookMs, looks, stops, turns;
  bool looking, stuck;
} W;

static void store(Models &m, kd::Guide &g, unsigned method, const unsigned char *b, unsigned n) {
  char k[32];
  snprintf(k, sizeof k, "%x/%x", method, n >= 8 ? kd::be32(b + 4) : 0);
  m[k] = Bytes_(b, b + n);
  kd::frame(g, method, b, n);
}
static int listenLocal(unsigned short) { return kLfd; }
static int acceptConn(int) { if (!W.nbtWaiting) return -1; W.nbtWaiting = false; W.nbtOpen = true; return kNbt; }
static long recvNow(int fd, void *b, unsigned long n) {
  Bytes_ &q = fd == kNbt ? W.toAdapter : W.fromKombi;
  if (q.empty()) return (fd == kNbt ? !W.nbtOpen : W.kombiClosed) ? 0 : -1;
  if (n > q.size()) n = q.size();
  memcpy(b, &q[0], n);
  q.erase(q.begin(), q.begin() + (long)n);
  return (long)n;
}
static bool sendAll(int fd, const void *p, unsigned long n) {
  if (fd == kNbt) { W.replies++; return true; }
  if (W.kombiClosed) return false;
  const unsigned char *m = (const unsigned char *)p;
  W.requests++;
  CHECK(kd::be32(m + 4) + 8 == n && m[8] == 0x7E && m[9] == 0x01);
  if (W.mute) return true;
  static const unsigned char cookie[16] = { 0xFF, 0xFF, 0x80, 0, 0, 0, 0, 8, 0xDE, 0xAD, 0xBE, 0xEF, 1, 1, 2, 0 };
  W.fromKombi.insert(W.fromKombi.end(), cookie, cookie + 16);
  Bytes_ r(m, m + 16);
  r[4] = r[5] = r[6] = 0, r[7] = 8, r[14] = 0x80, r[15] = 0;
  if (W.refuse && --W.refuse == 0) r[15] = 1;
  else store(W.models, W.guide, m[2] << 8 | m[3], m + 16, (unsigned)n - 16);
  W.fromKombi.insert(W.fromKombi.end(), r.begin(), r.end());
  return true;
}
static void closeFd(int fd) { if (fd == kUp) W.fromKombi.clear(), W.kombiClosed = false; }
static unsigned nowMs() { return W.now; }
static void sleepMs(unsigned ms) { W.now += ms; }
static bool writeFile(const char *, const char *d, unsigned n) { W.state.assign(d, n); return true; }
static void logLine(const char *l) { W.log += l; W.log += "\n"; }
static long readSmall(const char *p, char *b, unsigned cap) {
  std::string s = !strcmp(p, "alive") ? W.alive : !strcmp(p, "release") ? (W.release ? "1" : "") : !strcmp(p, "car") ? W.car : !strcmp(p, "aa") ? W.aa : !strcmp(p, "lanes") ? W.lanesOn : "";
  if (s.empty()) return -1;
  if (cap > s.size()) cap = (unsigned)s.size();
  memcpy(b, s.data(), cap);
  return cap;
}
static int connectTcp(unsigned, unsigned short, unsigned) { W.connects++; W.kombiClosed = false; return W.kombiUp ? kUp : -1; }

static int lanes(int ask, lb::Report *r) {
  if (ask) { W.looks++, W.turns += ask == 2; W.looking = true; return 0; }
  if (!r) { W.stops++; return 0; }
  if (!W.looking || W.stuck) return 0;
  W.looking = false;
  r->ms = W.lookMs;
  r->row = W.bar;
  return 1;
}
static void bar(const char *s) {  // "S+ R.": straight on, to take; right, not
  memset(&W.bar, 0, sizeof W.bar);
  for (; *s; s++) {
    kd::Lane &l = W.bar.lanes[W.bar.n];
    unsigned char a = *s == 'S' ? 1 : *s == 'L' ? 6 : *s == 'R' ? 7 : *s == 'U' ? 8 : 0;
    if (a) (l.arrow ? l.more : l.arrow) = a;
    else if (*s == '+' || *s == '.') l.kind = *s == '+' ? 1 : 2, W.bar.n++;
  }
}

static aa::Adapter A;
static Models g_ref;       // had nbt-aad always talked to the KOMBI
static kd::Guide g_refGuide;
static Graph G(0xC8, 255);
static unsigned g_sess;

static void run(unsigned ms) {
  for (unsigned end = W.now + ms; (int)(end - W.now) > 0; W.now += 20) aa::tick(A);
}
static void send(const std::vector<Frame> &f) {  // nbt-aad: one request, its reply, the next
  if (!W.nbtOpen) W.nbtWaiting = true;
  for (unsigned i = 0; i < f.size(); i++) {
    unsigned n = (unsigned)f[i].body.size() + 8;
    g_sess++;
    unsigned char h[16] = { 0xB0, 0x06, (unsigned char)(f[i].method >> 8), (unsigned char)f[i].method, 0, 0, (unsigned char)(n >> 8),
                            (unsigned char)n, 0x7E, 0x01, (unsigned char)(g_sess >> 8), (unsigned char)g_sess, 1, 1, 0, 0 };
    W.toAdapter.insert(W.toAdapter.end(), h, h + 16);
    W.toAdapter.insert(W.toAdapter.end(), f[i].body.begin(), f[i].body.end());
    unsigned had = W.replies, t0 = W.now;
    aa::tick(A);
    CHECK(W.replies == had + 1);
    CHECK(W.now - t0 < 3000);  // nbt-aad's own patience
    W.now += 2;
    store(g_ref, g_refGuide, f[i].method, &f[i].body[0], (unsigned)f[i].body.size());
  }
}
static void nexthud(unsigned ms) {  // NEXTHUD has the HUD: its file 4 times a second
  for (unsigned end = W.now + ms; (int)(end - W.now) > 0;) {
    char b[16];
    snprintf(b, sizeof b, "%-11u\n", W.now);
    W.alive = b;
    run(240);
  }
}
static void start(int dir, const char *road, const char *dist, const KombiLanes *l = NULL) {
  std::vector<Frame> f;
  CHECK(G.start(dir, road, dist, 3, f, l));
  send(f);
}
static void maneuver(int dir, const char *road, const char *dist, const KombiLanes *l = NULL) {
  std::vector<Frame> f;
  CHECK(G.maneuver(dir, road, dist, 3, f, l));
  send(f);
}
static void distance(const char *dist) {
  std::vector<Frame> f;
  CHECK(G.distance(dist, 3, f));
  send(f);
  CHECK(G.position(4000 + g_sess % 100, f));
  send(f);
}
static void cancel() { std::vector<Frame> f; G.cancel(f); send(f); W.nbtOpen = false; run(40); }
static bool same() {
  for (Models::iterator i = g_ref.begin(); i != g_ref.end(); ++i)
    if (W.models[i->first] != i->second) printf("  %s differs on the KOMBI\n", i->first.c_str());
  return W.models == g_ref;
}
static bool shows(const char *kv) { return W.state.find(std::string("\n") + kv + "\n") != std::string::npos; }
static void drive(int gear, int kmh, unsigned ms) {  // NEXTHUD's car file while it has the HUD
  char b[64];
  snprintf(b, sizeof b, "nexthud-car 1\ngear %d 1\ncspeed %d 1\nend\n", gear, kmh);
  W.car = b;
  nexthud(ms);
}
static void begin() {
  W = World();
  W.now = 5000;
  W.kombiUp = true;
  kd::reset(W.guide);
  kd::reset(g_refGuide);
  g_ref.clear();
  static const aa::Os os = { listenLocal, acceptConn, recvNow, sendAll, closeFd, nowMs, sleepMs, writeFile, logLine, 0, 0, 0, 0, readSmall,
                             0, connectTcp, lanes };
  aa::startRelay(A, &os, 30602, 0xA030C760u, 30502, "state");
  A.relay.alivePath = "alive";
  A.relay.releasePath = "release";
  A.aaStatePath = A.carPath = 0;
  A.laneOnPath = "lanes";
}

int main() {
  {  // NEXTHUD off: everything goes through, as nbt-aad without us
    begin();
    start(6, "테헤란로", "800");
    run(1000);
    distance("700");
    run(1000);
    maneuver(7, "강남대로", "300");
    CHECK(same() && W.guide.route && W.connects == 1);
    unsigned all = W.requests;
    run(20000);
    CHECK(W.requests == all);  // and nothing twice
    W.kombiClosed = true;      // the KOMBI closed the connection: made anew, nothing lost
    distance("200");
    CHECK(same() && W.connects == 2);
    cancel();
    CHECK(same() && !W.guide.route && !A.guide.route);
  }
  {  // NEXTHUD has the HUD: not one frame reaches the KOMBI; given back: the same picture as without us
    begin();
    nexthud(500);
    KombiLanes l;
    KombiLane one; one.kind = 1; one.arrow = 7;
    l.push_back(one);
    one.kind = 2; one.arrow = 1;
    l.push_back(one);
    start(6, "테헤란로", "800");
    for (int i = 0; i < 5; i++) nexthud(1000), distance(i % 2 ? "650" : "600");
    maneuver(7, "강남대로", "300", &l);
    for (int i = 0; i < 100; i++) nexthud(1000), distance(i % 2 ? "250" : "200");
    nexthud(1000);
    CHECK(W.requests == 0 && shows("have=1") && shows("road=강남대로") && shows("dist_s=250") && shows("nl=2"));
    W.alive = "";   // switched off in the menu: 10 s, as NEXTHUD's own worker waits
    run(8000);
    CHECK(W.requests == 0);
    run(4000);
    CHECK(same() && W.guide.route && W.guide.dir == 7 && !strcmp(W.guide.dist, "250") && W.guide.nl == 2);
    distance("150");
    CHECK(same() && shows("gen=0"));
    nexthud(3000);    // on again
    unsigned n = W.requests;
    distance("100");
    CHECK(W.requests == n && shows("gen=0"));  // it opened anew (its file had gone): no second route start asked for
    W.alive = "", W.release = true;            // given away on purpose: at once
    run(1000);
    CHECK(same());
    W.release = false;
  }
  {  // a new route while NEXTHUD has the HUD, without a cancel before it; then the cancel, then off: nothing comes back
    begin();
    nexthud(500);
    start(6, "A", "800");
    nexthud(2000);
    start(2, "B", "900");
    nexthud(2000);
    W.alive = "";
    run(12000);
    CHECK(same() && W.guide.dir == 2 && !strcmp(W.guide.road, "B"));
    nexthud(2000);
    unsigned n = W.requests;
    cancel();
    W.alive = "";
    run(30000);
    CHECK(W.requests == n && shows("have=0"));
    g_ref.clear(), W.models.clear();
    start(3, "C", "500");  // the next one goes through whole
    CHECK(same() && W.guide.dir == 3);
  }
  {  // NEXTHUD stood still over 10 s (its file stays), then goes on: gen goes up once, it takes its place again
    begin();
    nexthud(500);
    start(6, "A", "800");
    nexthud(2000);
    run(12000);
    CHECK(same());
    nexthud(2000);
    distance("700");
    nexthud(2000);
    CHECK(shows("gen=1"));
  }
  {  // the KOMBI not there, silent, refusing: nbt-aad always has its answer in time, and the picture comes when the KOMBI is back
    begin();
    W.kombiUp = false;
    start(6, "A", "800");
    CHECK(W.requests == 0);
    W.kombiUp = true;
    run(11000);
    CHECK(same());
    W.mute = true;
    distance("700");
    W.mute = false;
    run(11000);
    CHECK(same());
    W.refuse = 1;
    distance("650");
    run(11000);
    CHECK(same());
    W.kombiUp = false, W.kombiClosed = true;
    distance("600");
    run(200000);
    unsigned c = W.connects;
    run(100000);
    CHECK(W.connects == c);  // not for ever
  }
  {  // the adapter was started again in the middle of a route: nothing kept, nbt-aad's updates still go on
    begin();
    start(6, "A", "800");
    Models was = W.models;
    begin();
    W.models = g_ref = was;
    maneuver(7, "B", "300");
    CHECK(same());
  }
  {  // nbt-aad's clock / song line is no route for NEXTHUD
    begin();
    nexthud(500);
    start(0, "12:34", "");
    nexthud(1000);
    CHECK(shows("have=0") && shows("rs=0") && shows("road="));
    maneuver(6, "A", "300");
    nexthud(1000);
    CHECK(shows("have=1") && shows("rs=1") && shows("road=A"));
  }
  {  // the app says no end at the destination (TMAP, the 0.2.2 drive): the arrow goes, and comes back with the next news of a route
    enum { R = 2, P = 3, D = 4 };
    begin();
    A.aaStatePath = "aa", W.aa = "connected 1";
    A.carPath = "car";
    drive(P, 0, 30000);
    start(6, "A", "800");      // chosen while parked: shown, however long P stays
    drive(P, 0, 30000);
    CHECK(shows("have=1"));
    drive(D, 40, 5000);
    distance("700");
    drive(D, 0, 80000);        // a red light
    CHECK(shows("have=1"));
    drive(D, 72, 30000);       // 600 m of the 700 m: an app that counts in big steps
    CHECK(shows("have=1"));
    distance("30");
    drive(D, 36, 5000);        // 50 m on: the turn is 20 m behind
    CHECK(shows("have=1"));
    drive(D, 36, 5000);
    CHECK(shows("have=0") && shows("rs=0"));
    drive(R, 5, 5000);
    CHECK(shows("have=0"));
    CHECK(W.requests == 0 && A.guide.route);  // hidden only: nbt-aad's route is still kept
    distance("300");           // guided after all
    drive(D, 10, 1000);
    CHECK(shows("have=1") && shows("dist_s=300"));
    drive(P, 0, 5000);         // P for a moment
    CHECK(shows("have=1"));
    for (int i = 0; i < 8; i++) drive(P, 0, 1000), distance(i % 2 ? "90" : "91");
    CHECK(shows("have=0"));    // parked: gone though news still comes
    drive(D, 0, 3000);
    CHECK(shows("have=0"));    // not back by the lever alone
    distance("280");
    drive(D, 10, 1000);
    CHECK(shows("have=1"));
    drive(D, 0, 600000);       // standing in D (the menu used): nbt-aad sends nothing while the distance stays; still there
    CHECK(shows("have=1"));
    distance("80");
    drive(D, 0, 600000);       // ... close to the turn too
    CHECK(shows("have=1"));
    drive(D, 10, 2000);        // going on, the news a little late
    CHECK(shows("have=1"));
    distance("3000");
    drive(D, 72, 115000);      // no news for two minutes while driving
    CHECK(shows("have=1"));
    drive(D, 72, 8000);
    CHECK(shows("have=0"));
    maneuver(7, "B", "500");
    drive(D, 10, 1000);
    CHECK(shows("have=1") && shows("road=B"));
    cancel();
    drive(P, 0, 2000);
    start(6, "C", "400");      // the next route, chosen while parked
    drive(P, 0, 20000);
    CHECK(shows("have=1") && shows("road=C"));
    drive(D, 40, 5000);
    distance("300");
    drive(P, 0, 600000);       // stopped on the way, the HUD themes tried: still there
    CHECK(shows("have=1"));
    cancel();
    drive(P, 0, 2000);         // the USB log of 2026-12-24: the navigation started again in P, its first turn at 0 m, then no news: gone after 120 s
    start(0, "Thu 6:33 PM", "");
    drive(P, 0, 10000);
    maneuver(7, "E", "0");
    drive(P, 0, 466000);
    CHECK(shows("have=1") && shows("road=E"));
    cancel();
    start(0, "12:34", "");     // nbt-aad's clock line, driven, then a route chosen while parked
    drive(D, 40, 5000);
    drive(P, 0, 20000);
    maneuver(6, "D", "90");
    drive(P, 0, 30000);
    CHECK(shows("have=1") && shows("road=D"));
    A.carPath = 0;             // no car file: only the two minutes count
  }
  {  // the arrival by the metres left (TMAP tells none): docs/design/arrival.md
    enum { P = 3, D = 4 };
    begin();
    A.aaStatePath = "aa", W.aa = "connected 1";
    A.carPath = "car";
    A.left.m = 40;             // still the last route's figure
    start(6, "A", "300");
    drive(D, 40, 3000);
    CHECK(shows("type=1") && shows("rem_s=") && shows("dist_s=300"));
    A.left.m = 900;
    drive(D, 40, 2000);
    distance("30");
    A.left.m = 61;
    drive(D, 40, 2000);
    CHECK(shows("type=1") && shows("rem_s="));
    A.left.m = 55;
    drive(D, 20, 1000);
    CHECK(shows("have=1") && shows("type=12") && shows("dist=55") && shows("dist_s=55") && shows("units=2") && shows("rem=55") && shows("rem_s=55") && shows("rem_u=2"));
    A.left.m = 62;             // the figure wavers: no flicker
    drive(D, 20, 1000);
    CHECK(shows("type=12"));
    A.left.m = 0;              // nothing told: the last one stays
    drive(D, 0, 8000);
    CHECK(shows("type=12") && shows("dist=62"));
    drive(D, 0, 4000);         // 10 s standing, in D: gone
    CHECK(shows("have=0") && shows("rem_s="));
    drive(D, 10, 2000);
    CHECK(shows("have=0"));    // not back without news
    A.left.m = 30;             // it was a red light: back with the next figure
    distance("20");
    drive(D, 10, 1000);
    CHECK(shows("type=12") && shows("dist=30"));
    A.left.m = 400;            // past it, a new way: the turns again
    maneuver(7, "B", "150");
    drive(D, 30, 2000);
    CHECK(shows("have=1") && shows("type=2") && shows("dist_s=150") && shows("rem_s="));
    drive(D, 0, 60000);        // a red light elsewhere
    CHECK(shows("have=1"));
    A.left.m = 20;
    drive(D, 30, 1000);
    CHECK(shows("type=12"));
    cancel();
    drive(D, 0, 1000);
    CHECK(shows("have=0") && W.log.find("adapter: left when the route ended, m 20") != std::string::npos);
    start(6, "C", "50");       // a route chosen 50 m from its end: its turn, no arrival
    A.left.m = 50;
    drive(P, 0, 30000);
    CHECK(shows("have=1") && shows("type=1"));
    A.carPath = 0, A.left.m = 0;
  }
  {  // the lanes off the screen: TMAP's route has none
    begin();
    A.aaStatePath = "aa";
    W.aa = "connected 1 0 0 0 0";
    bar("U. S+ SR+ -.");
    nexthud(5000);
    start(6, "A", "800");
    nexthud(3500);
    CHECK(W.looks == 0 && shows("nl=0") && shows("have=1"));  // off unless switched on in the menu
    cancel();
    W.lanesOn = "1";
    nexthud(5000);
    CHECK(W.looks == 0);       // no route: the screen is not read
    start(6, "A", "800");
    nexthud(3500);
    CHECK(shows("nl=4") && shows("lane_live=1") && shows("lane0=0 1000 1 -180 0 0 0") && shows("lane1=2 0 1 0 0 0 0"));
    CHECK(shows("lane2=2 0 2 0 90 0 0") && shows("lane3=0 1000 0 0 0 0 0"));
    unsigned n = W.looks;
    nexthud(10000);
    CHECK(W.looks - n >= 9 && W.looks - n <= 11);  // once a second
    CHECK(W.requests == 0 && W.log.find("lanes from the screen: 8 1* 1+7* 0") != std::string::npos);
    bar("");                   // gone for one look: still there; for two: not
    n = W.looks;
    while (W.looks == n) nexthud(240);
    CHECK(W.looks == n + 1);
    bar("U. S+ SR+ -.");
    nexthud(1000);
    CHECK(shows("nl=4"));
    bar("");
    nexthud(3500);
    CHECK(shows("nl=0") && shows("have=1") && shows("lane_live=0"));
    bar("L+ S.");
    nexthud(3500);
    CHECK(shows("nl=2") && shows("lane0=2 -90 1 -90 0 0 0"));
    KombiLanes own;            // the app gives lanes itself: those, and the screen is left alone
    own.push_back(KombiLane(kLaneTake, 7));
    maneuver(7, "B", "500", &own);
    nexthud(2500);
    n = W.looks;
    nexthud(3000);
    CHECK(shows("nl=1") && shows("lane0=2 90 1 90 0 0 0") && W.looks == n);
    maneuver(6, "C", "400");
    nexthud(3500);
    CHECK(shows("nl=2"));
    unsigned t = W.turns;      // the USB log's pictures: once for a guidance
    distance("300");
    nexthud(2500);
    distance("320");           // a phone's place wanders
    nexthud(2500);
    CHECK(W.turns == t);
    maneuver(6, "C", "900");   // the same direction and road again, farther: another turn
    nexthud(2500);
    CHECK(W.turns == t + 1);
    maneuver(7, "C", "800");
    nexthud(2500);
    CHECK(W.turns == t + 2);
    maneuver(6, "C", "400");
    nexthud(3500);
    W.aa = "idle";
    nexthud(2500);
    n = W.looks;
    nexthud(3000);
    CHECK(W.looks == n && !A.laneRow.n);
    W.aa = "connected 1 0 0 0 0";
    nexthud(4500);
    CHECK(shows("nl=2"));
    W.lookMs = 400;            // slow three times: off for good, the route stays
    nexthud(5000);
    CHECK(shows("nl=0") && shows("have=1") && A.laneOff && W.stops == 1);
    n = W.looks;
    nexthud(5000);
    CHECK(W.looks == n);
    W.lanesOn = "";            // off and on in the menu: tried again
    nexthud(1500);
    W.lanesOn = "1", W.lookMs = 5;
    nexthud(4500);
    CHECK(shows("nl=2") && !A.laneOff);
    W.lanesOn = "";            // off: gone within a second, the route stays, the screen is left alone
    nexthud(1500);
    n = W.looks;
    CHECK(shows("nl=0") && shows("have=1") && W.stops == 3);
    nexthud(3000);
    CHECK(W.looks == n);
  }
  {  // the reader hangs: the lanes end, the rest goes on
    begin();
    A.aaStatePath = "aa";
    W.aa = "connected 1 0 0 0 0";
    W.lanesOn = "1";
    bar("S+ R.");
    start(6, "A", "800");
    nexthud(4000);
    CHECK(shows("nl=2"));
    W.stuck = true;
    nexthud(8000);
    CHECK(shows("nl=0") && shows("have=1") && W.stops == 1 && W.looks < 10);
    distance("600");
    nexthud(500);
    CHECK(shows("dist_s=600"));
  }
  if (g_fail) { printf("test_relay: %d failed\n", g_fail); return 1; }
  printf("test_relay OK\n");
  return 0;
}
