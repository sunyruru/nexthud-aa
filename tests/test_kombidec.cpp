// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// Host test: frames made by nbt-aad's own graph code (milestone-7/src/cluster/j29_graph.hpp) read back by kombidec.h, and
// the NEXTHUD state file nhstate.h writes from them. Build: tools/host.sh (WSL). Every road name here is invented.
#include "cluster/j29_graph.hpp"
#include "kombidec.h"
#include "nhstate.h"
#include "routewatch.h"
#include "sniff.h"
#include "adapter.h"
#include <stdio.h>
#include <string.h>
#include <map>
#include <string>
#include <vector>

using namespace nbt::kombinav;

static int g_fail = 0;
#define CHECK(c)                                                         \
  do {                                                                   \
    if (!(c)) {                                                          \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);                \
      g_fail++;                                                          \
    }                                                                    \
  } while (0)

static void feed(kd::Guide &g, const std::vector<Frame> &fr) {
  for (size_t i = 0; i < fr.size(); ++i)
    kd::frame(g, fr[i].method, fr[i].body.empty() ? 0 : &fr[i].body[0], (kd::u32)fr[i].body.size());
}

static KombiLanes lanes(const char *spec) {  // "1 1 1 7*": arrows, * = take
  KombiLanes l;
  for (const char *p = spec; *p;) {
    while (*p == ' ') p++;
    if (!*p) break;
    int a = 0;
    while (*p >= '0' && *p <= '9') a = a * 10 + (*p++ - '0');
    bool take = *p == '*';
    if (take) p++;
    l.push_back(KombiLane(take ? kLaneTake : kLaneOther, (uint8_t)a));
  }
  return l;
}

static bool hasLine(const char *state, const char *line) {
  std::string s = std::string("\n") + state, l = std::string("\n") + line + "\n";
  return s.find(l) != std::string::npos;
}

// ---- listening (sniff.h): a made-up Ethernet/IPv4/TCP frame and a SOME/IP request
static std::vector<unsigned char> someip(unsigned service, unsigned method, unsigned client, unsigned bodyLen, unsigned char fill) {
  std::vector<unsigned char> m(16 + bodyLen, fill);
  unsigned len = 8 + bodyLen;
  m[0] = service >> 8; m[1] = service; m[2] = method >> 8; m[3] = method;
  m[4] = len >> 24; m[5] = len >> 16; m[6] = len >> 8; m[7] = len;
  m[8] = client >> 8; m[9] = client; m[10] = 0; m[11] = 1; m[12] = 1; m[13] = 1; m[14] = 0; m[15] = 0;
  return m;
}
static std::vector<unsigned char> tcpFrame(unsigned sport, unsigned seq, const unsigned char *d, unsigned n, bool vlan,
                                           unsigned char flags = 0x18) {
  std::vector<unsigned char> f(12, 0);
  if (vlan) { f.push_back(0x81); f.push_back(0x00); f.push_back(0x00); f.push_back(73); }
  f.push_back(0x08); f.push_back(0x00);
  unsigned tot = 20 + 20 + n;
  unsigned char ip[20] = { 0x45, 0, (unsigned char)(tot >> 8), (unsigned char)tot, 0, 0, 0x40, 0, 64, 6, 0, 0,
                           160, 48, 199, 16, 160, 48, 199, 96 };
  f.insert(f.end(), ip, ip + 20);
  unsigned char t[20] = { (unsigned char)(sport >> 8), (unsigned char)sport, 0x77, 0x26,  // 30502
                          (unsigned char)(seq >> 24), (unsigned char)(seq >> 16), (unsigned char)(seq >> 8), (unsigned char)seq,
                          0, 0, 0, 0, 0x50, flags, 0, 0, 0, 0, 0, 0 };
  f.insert(f.end(), t, t + 20);
  f.insert(f.end(), d, d + n);
  return f;
}
struct Got {
  std::vector<std::vector<unsigned char> > m;
  void operator()(const unsigned char *p, unsigned n, unsigned) { m.push_back(std::vector<unsigned char>(p, p + n)); }
};
static void seg(sn::Sniffer &z, Got &got, unsigned sport, unsigned seq, const unsigned char *d, unsigned n, bool vlan = false,
                unsigned char flags = 0x18) {
  std::vector<unsigned char> f = tcpFrame(sport, seq, d, n, vlan, flags);
  sn::Seg s;
  if (!sn::parseTcp(&f[0], (unsigned)f.size(), s)) { printf("FAILED: parseTcp\n"); g_fail++; return; }
  sn::feed(z, s, [&](const unsigned char *p, unsigned len, unsigned sp) { got(p, len, sp); });
}

int main() {
  Graph graph(0xC8, 255);
  std::vector<Frame> fr;

  // a route start with lanes: everything maneuver 0 shows comes back
  {
    kd::Guide g;
    kd::reset(g);
    KombiLanes l = lanes("1 1 1 7*");
    CHECK(graph.start(7, "\xED\x85\x8C\xED\x97\xA4\xEB\x9E\x80\xEB\xA1\x9C", "300", 3, fr, &l));  // 테헤란로
    feed(g, fr);
    CHECK(g.route);
    CHECK(g.state == 2);
    CHECK(g.dir == 7);
    CHECK(strcmp(g.road, "\xED\x85\x8C\xED\x97\xA4\xEB\x9E\x80\xEB\xA1\x9C") == 0);
    CHECK(strcmp(g.dist, "300") == 0);
    CHECK(g.unit == 3);
    CHECK(g.bar == 255);
    CHECK(g.nl == 4);
    CHECK(g.lanes[0].kind == 2 && g.lanes[0].arrow == 1);
    CHECK(g.lanes[3].kind == 1 && g.lanes[3].arrow == 7);

    char st[2048];
    CHECK(nh::write(g, 12345, st, sizeof st) > 0);
    CHECK(hasLine(st, "t=12345"));
    CHECK(hasLine(st, "have=1"));
    CHECK(hasLine(st, "known=1"));
    CHECK(hasLine(st, "type=2"));
    CHECK(hasLine(st, "angle=90"));
    CHECK(hasLine(st, "dist=300"));
    CHECK(hasLine(st, "units=2"));
    CHECK(hasLine(st, "dist_s=300"));
    CHECK(hasLine(st, "road=\xED\x85\x8C\xED\x97\xA4\xEB\x9E\x80\xEB\xA1\x9C"));
    CHECK(hasLine(st, "nl=4"));
    CHECK(hasLine(st, "lane0=0 1000 1 0 0 0 0"));
    CHECK(hasLine(st, "lane3=2 90 1 90 0 0 0"));
    CHECK(hasLine(st, "end"));

    // a distance update in place: text, unit and bar
    std::vector<Frame> d;
    GraphExtras x;
    x.bar = 40;
    CHECK(graph.distance("1.2", 0, d, &x));
    CHECK(kd::frame(g, d[0].method, &d[0].body[0], (kd::u32)d[0].body.size()) == 1);
    CHECK(strcmp(g.dist, "1.2") == 0 && g.unit == 0 && g.bar == 40);
    nh::write(g, 1, st, sizeof st);
    CHECK(hasLine(st, "dist=1200"));
    CHECK(hasLine(st, "units=0"));

    // the next maneuver in place, without lanes: the row goes
    CHECK(graph.maneuver(6, "Second test road", "800", 3, fr));
    feed(g, fr);
    CHECK(g.dir == 6 && strcmp(g.road, "Second test road") == 0 && strcmp(g.dist, "800") == 0);
    printf("in-place without lanes: nl=%u\n", g.nl);

    // the factory cancel: nothing of the route stays
    graph.cancel(fr);
    feed(g, fr);
    CHECK(!g.route && g.dir == -1 && g.nl == 0 && g.road[0] == 0);
    nh::write(g, 2, st, sizeof st);
    CHECK(hasLine(st, "have=0"));
    CHECK(hasLine(st, "nl=0"));
    CHECK(hasLine(st, "road="));
  }

  // every direction nbt-aad sends comes back, and maps to a maneuver NEXTHUD draws
  {
    const int dirs[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 14, 15, 25, 26, 28, 29, 32, 33, 37, 38 };
    for (size_t i = 0; i < sizeof dirs / sizeof dirs[0]; ++i) {
      kd::Guide g;
      kd::reset(g);
      CHECK(graph.start(dirs[i], "R", "100", 3, fr));
      feed(g, fr);
      CHECK(g.dir == dirs[i]);
      CHECK(nh::maneuverOf(dirs[i]).type >= 0);
    }
  }

  // the factory template's start without lanes: which row maneuver 0 lists (the KOMBI would show the same)
  {
    kd::Guide g;
    kd::reset(g);
    CHECK(graph.start(1, "R", "100", 3, fr));
    feed(g, fr);
    printf("template start without lanes: nl=%u\n", g.nl);
  }

  // maneuver 1 (nbt-aad's NBT_KOMBI_NAV_NEXT)
  {
    kd::Guide g;
    kd::reset(g);
    GraphExtras x;
    x.has_next = true;
    x.next_direction = 6;
    x.next_road = "Next test road";
    CHECK(graph.start(7, "R", "200", 3, fr, NULL, &x));
    feed(g, fr);
    CHECK(g.nextDir == 6 && strcmp(g.nextRoad, "Next test road") == 0);
  }

  // text: a character beyond U+FFFF (a surrogate pair) and a line break never reach the state file as-is
  {
    kd::Guide g;
    kd::reset(g);
    CHECK(graph.start(7, "A\xF0\x9F\x9A\x97" "B\nC", "50", 3, fr));
    feed(g, fr);
    CHECK(strcmp(g.road, "A\xF0\x9F\x9A\x97" "B C") == 0);
  }

  // metres from the text
  CHECK(nh::metresOf("1.2", 0) == 1200);
  CHECK(nh::metresOf("0.3", 0) == 300);
  CHECK(nh::metresOf("450", 2) == 450);
  CHECK(nh::metresOf("", 2) == -1);

  // the iDrive route watch (routewatch.h): backlog skipped, start, the old preview's disable ignored, its own disable ends it
  {
    rw::RouteWatch w;
    w.reset(3000);
    CHECK(!w.line("NavNBTEvoController: RouteGuidanceStarted", 100));  // backlog (first 3 s)
    CHECK(!w.active);
    CHECK(w.line("NavNBTEvoController: RouteGuidanceStarted", 3200) && w.active);
    CHECK(!w.line("MapViewer: NaviRouteVisibleInMap sourceHandle = 12", 3300));
    CHECK(!w.line("MapViewer: disable route: routeId 11", 4300) && w.active);
    CHECK(!w.line("MapViewer: disable route: routeId 123", 4400) && w.active);  // 12 is not 123
    CHECK(w.line("MapViewer: disable route: routeId 12", 9000) && !w.active);
    CHECK(!w.line("MapViewer: disable route: routeId 12", 9100));
    // lines split across reads
    rw::LineReader lr;
    lr.reset();
    int got = 0;
    const char a[] = "abc RouteGuid", b[] = "anceStarted x\nnext\n";
    auto each = [&](const char *l) { got += rw::findStr(l, "RouteGuidanceStarted") ? 10 : 1; };
    lr.feed(a, sizeof a - 1, each);
    lr.feed(b, sizeof b - 1, each);
    CHECK(got == 11);
    // bmw=1 in the state file
    kd::Guide g;
    kd::reset(g);
    char st[2048];
    nh::write(g, 5, st, sizeof st, true);
    CHECK(strstr(st, "\nbmw=1\n") != NULL);
  }

  {  // listening: frames, TCP streams, SOME/IP messages, BPF records
    std::vector<unsigned char> a = someip(0xB006, 0x000A, 0x7E01, 100, 0xAA), b = someip(0xB006, 0x0009, 0x7E01, 40, 0xBB);
    std::vector<unsigned char> f = tcpFrame(40000, 1000, &a[0], (unsigned)a.size(), true);
    sn::Seg s;
    CHECK(sn::parseTcp(&f[0], (unsigned)f.size(), s));
    CHECK(s.dst == 0xA030C760u && s.dport == 30502 && s.sport == 40000 && s.seq == 1000 && s.len == a.size());
    std::vector<unsigned char> udp = f;
    udp[18 + 9] = 17;
    CHECK(!sn::parseTcp(&udp[0], (unsigned)udp.size(), s));
    sn::Sniffer z;
    sn::reset(z);
    Got got;
    seg(z, got, 40000, 999, 0, 0, false, 0x02);                         // SYN
    seg(z, got, 40000, 1000, &a[0], 60);                                // a message in two segments
    CHECK(got.m.empty());
    seg(z, got, 40000, 1060, &a[60], (unsigned)a.size() - 60);
    CHECK(got.m.size() == 1 && got.m[0] == a);
    seg(z, got, 40000, 1000, &a[0], (unsigned)a.size());                // a retransmission: nothing new
    CHECK(got.m.size() == 1 && z.repeats == 1);
    std::vector<unsigned char> ab(a.begin() + 100, a.end());            // overlapping retransmission + the next message
    ab.insert(ab.end(), b.begin(), b.end());
    seg(z, got, 40000, 1100, &ab[0], (unsigned)ab.size());
    CHECK(got.m.size() == 2 && got.m[1] == b);
    unsigned next = 1000 + (unsigned)(a.size() + b.size());
    seg(z, got, 40000, next + 30, &b[0], (unsigned)b.size());           // a segment missed: the next starts a message
    CHECK(got.m.size() == 3 && got.m[2] == b && z.gaps == 1);
    seg(z, got, 40001, 5, &b[0], 20);                                   // a second connection, no SYN seen
    seg(z, got, 40000, next + 30 + (unsigned)b.size(), &a[0], (unsigned)a.size(), true);  // VLAN-tagged, first stream
    CHECK(got.m.size() == 4 && got.m[3] == a);
    seg(z, got, 40001, 25, &b[20], (unsigned)b.size() - 20);
    CHECK(got.m.size() == 5 && got.m[4] == b);
    unsigned char junk[40] = { 1, 2, 3 };
    seg(z, got, 40002, 1, junk, sizeof junk);                           // not SOME/IP
    CHECK(got.m.size() == 5 && z.junk == 1);
    // BPF records: 18-byte headers, 4-byte alignment
    std::vector<unsigned char> rec;
    for (int i = 0; i < 2; i++) {
      std::vector<unsigned char> fr = tcpFrame(41000, 1 + 200 * i, &b[0], (unsigned)b.size() - i, false);
      unsigned char h[18] = { 0 };
      unsigned cap = (unsigned)fr.size();
      h[8] = cap; h[9] = cap >> 8; h[12] = cap; h[13] = cap >> 8; h[16] = 18;
      rec.insert(rec.end(), h, h + 18);
      rec.insert(rec.end(), fr.begin(), fr.end());
      while (rec.size() % 4) rec.push_back(0);
    }
    unsigned frames = 0, lens = 0;
    CHECK(sn::bpfRecords(&rec[0], (unsigned)rec.size(), 4, [&](const unsigned char *, unsigned n) { frames++; lens += n; }) == 2);
    CHECK(frames == 2 && lens == 2 * (14 + 40 + b.size()) - 1);
    // the kernel filter: 15 instructions ending in accept / drop
    sn::Insn ins[sn::kFilterLen];
    sn::kombiFilter(0xA030C760u, ins);
    CHECK(ins[5].k == 0xA030C760u && ins[13].code == 0x06 && ins[13].k == 0xFFFF && ins[14].k == 0);
    // only nbt-aad's guidance requests count: iDrive's own (client 0x0001) and the track list (service 0xB00E) do not
    static aa::Adapter ad;
    static const aa::Os noOs = {};
    aa::init(ad, &noOs, "unused");
    std::vector<unsigned char> idr = someip(0xB006, 0x000A, 0x0001, 30, 0), list = someip(0xB00E, 0x000A, 0x7E01, 30, 0),
                               ours = someip(0xB006, 0x000A, 0x7E01, 30, 0);
    aa::sniffMessage(ad, &idr[0], (unsigned)idr.size(), 40000, 1);
    aa::sniffMessage(ad, &list[0], (unsigned)list.size(), 40000, 1);
    CHECK(ad.st.requests == 0 && ad.st.idrive == 1 && ad.st.otherService == 1);
    aa::sniffMessage(ad, &ours[0], (unsigned)ours.size(), 40000, 1);
    CHECK(ad.st.requests == 1 && ad.st.conns == 1 && ad.anyFrame);
  }
  {  // Android Auto connected keeps the state file fresh without a route (NEXTHUD's own screen), as CarPlay does for NEXTHUD
    struct F {
      static long read(const char *p, char *b, unsigned cap) {
        const char *t = p[0] == 'c' ? "connected       1234 0 0" : "idle            1234 0 0";
        unsigned n = 0;
        for (; t[n] && n < cap; n++) b[n] = t[n];
        return (long)n;
      }
    };
    static aa::Adapter ad;
    static aa::Os os = {};
    os.readSmall = F::read;
    aa::init(ad, &os, "unused");
    ad.aaStatePath = "connected";
    aa::pollAaState(ad, 1);
    CHECK(ad.aaOn && aa::active(ad, 100000));
    ad.aaStatePath = "idle";
    aa::pollAaState(ad, 1);  // not again within a second
    CHECK(ad.aaOn);
    aa::pollAaState(ad, 1001);
    CHECK(!ad.aaOn && !aa::active(ad, 100000));
  }
  {  // the phone's messages in nbt-aad's memory (navpeek.h): counted, no name in the log; nothing from a program not known
    struct M {
      static std::vector<unsigned char> &at(unsigned a) { static std::map<unsigned, std::vector<unsigned char> > m; return m[a]; }
      static std::string &log() { static std::string s; return s; }
      static long read(int pid, unsigned a, void *b, unsigned n) {
        std::vector<unsigned char> &v = at(a);
        if (pid != 1234 || v.size() < n) return -1;
        memcpy(b, &v[0], n);
        return (long)n;
      }
      static long state(const char *, char *b, unsigned cap) {
        const char t[] = "connected       1234 0 0";
        unsigned n = 0;
        for (; t[n] && n < cap; n++) b[n] = t[n];
        return (long)n;
      }
      static void line(const char *s) { log() += s, log() += '\n'; }
    };
    const unsigned char nav[] = { 0x0A, 0x0F, 0x0A, 0x02, 0x08, 0x08, 0x12, 0x09, 0x0A, 0x07, 'S', 'e', 'c', 'r', 'e', 't', '1',  // a turn (8) with a road
                                  0x0A, 0x04, 0x0A, 0x02, 0x08, 0x07, 0x12, 0x02, 0x0A, 0x00 };                                  // a turn (7); a place
    const unsigned char pos[] = { 0x0A, 0x06, 0x0A, 0x02, 0x08, 0x64, 0x10, 0x05, 0x12, 0x09, 0x0A, 0x03, 0x08, 0xE8, 0x07, 0x18, 0x90, 0x03, 0x20 };
    np::Facts f = {};
    np::readState(f, nav, sizeof nav);
    CHECK(f.steps == 2 && f.kind[0] == 8 && f.kind[1] == 7 && f.stepRoads == 1 && f.places == 1);
    f = np::Facts();
    np::Left l = {};
    np::readPosition(f, l, pos, sizeof pos - 1);  // its last length says one byte more than there is: that destination is not read
    CHECK(f.left == 0);
    f = np::Facts();
    std::vector<unsigned char> whole(pos, pos + sizeof pos - 1);
    whole[9] = 8;
    np::readPosition(f, l, &whole[0], (unsigned)whole.size());
    CHECK(f.left == 1 && f.leftM && f.leftS && !f.eta && l.m == 1000 && l.s == 400);
    {
      kd::Guide g;
      kd::reset(g);
      char st[2048];
      g.route = true, g.dir = 3;
      nh::write(g, 5, st, sizeof st, false, 0, 0, 0, 0, 0, l.m, l.s);
      CHECK(strstr(st, "\nrem=1000\nrem_t=400\n") && strstr(st, "\nrem_s=\n"));
      g.route = false;  // no route: nothing left
      nh::write(g, 6, st, sizeof st, false, 0, 0, 0, 0, 0, l.m, l.s);
      CHECK(strstr(st, "\nrem=0\nrem_t=0\n"));
    }
    for (unsigned cut = 0; cut < sizeof nav; cut++) {  // any piece of a message: no reading past it
      std::vector<unsigned char> part(nav, nav + cut);
      part.push_back(0xFF);
      np::Facts g = {};
      np::readState(g, &part[0], (unsigned)part.size());
      np::Left gl = {};
      np::readPosition(g, gl, &part[0], (unsigned)part.size());
      CHECK(g.steps <= 2);
    }
    static aa::Adapter ad;
    static aa::Os os = {};
    os.readSmall = M::state, os.readMem = M::read, os.logLine = M::line;
    aa::init(ad, &os, "unused");
    ad.aaStatePath = "state";
    M::at(np::kCode).assign(np::kCodeN, 1);
    aa::pollAaState(ad, 1);
    aa::pollAaState(ad, 1001);
    CHECK(ad.navOff && M::log().find("not looked at") != std::string::npos && M::log().find("not looked at") == M::log().rfind("not looked at"));
  }
  {  // the phone's music from nbt-aad's record into NEXTHUD's song=, artist=, play=
    nh::Media m = {};
    const char rec[] = "state=playing\nsource=app\nsong=\xEB\xB4\x84\xEB\x82\xA0 Song\nartist=Someone\nalbum=A\nhave=3\n";
    CHECK(nh::readMedia(m, rec, sizeof rec - 1));
    CHECK(m.playing && strcmp(m.song, "\xEB\xB4\x84\xEB\x82\xA0 Song") == 0 && strcmp(m.artist, "Someone") == 0);
    CHECK(!nh::readMedia(m, rec, sizeof rec - 1));  // the same again: no change
    kd::Guide g;
    kd::reset(g);
    char st[2048];
    nh::write(g, 5, st, sizeof st, false, &m);
    CHECK(strstr(st, "\nplay=1\n") && strstr(st, "\nsong=\xEB\xB4\x84\xEB\x82\xA0 Song\n") && strstr(st, "\nartist=Someone\n"));
    const char paused[] = "state=paused\nsong=X\nartist=Y\n";
    CHECK(nh::readMedia(m, paused, sizeof paused - 1) && !m.playing);
    CHECK(nh::readMedia(m, "", 0) && !m.song[0]);  // nbt-aad gone: no song
  }

  {  // the car's speed and place from NEXTHUD's car file into speed=, lat=, lon=, course= (as CarPlay's GPS sentences)
    CHECK(nh::bearingOf(1, 0) == 0 && nh::bearingOf(0, 1) == 90 && nh::bearingOf(-1, 0) == 180 && nh::bearingOf(0, -1) == 270);
    CHECK(nh::bearingOf(5, 5) == 45 && nh::bearingOf(-5, 5) == 135 && nh::bearingOf(-5, -5) == 225 && nh::bearingOf(5, -5) == 315);
    CHECK(nh::bearingOf(1000, 577) == 30 && nh::bearingOf(-577, -1000) == 240 && nh::bearingOf(0, 0) == -1);
    CHECK(nh::cosLat4096(0) == 4096 && nh::cosLat4096(600000000) == 2048 && nh::cosLat4096(-375665000) > 3230 &&
          nh::cosLat4096(-375665000) < 3260);  // cos 37.57 x 4096 = 3248 (the table: 3238)
    nh::Car c = {};
    c.kmh10 = c.course = -1;
    char rec[1300];
    snprintf(rec, sizeof rec, "nexthud-car 1\ngear 3 9\ncspeed 32 140\ncgps {\"GPSPosition\":{\"latitude\":37.5665,\"longitude\":126.978}}\nend\n");
    CHECK(nh::readCar(c, rec, sizeof rec, 1000));
    CHECK(c.kmh10 == 320 && c.lat7 == 375665000 && c.lon7 == 1269780000 && c.course == -1);  // one fix: no course yet
    snprintf(rec, sizeof rec, "nexthud-car 1\ncspeed 33 141\ncgps {\"GPSPosition\":{\"latitude\":37.5665898,\"longitude\":126.9781133}}\nend\n");
    CHECK(nh::readCar(c, rec, sizeof rec, 2000) && c.course == 45);  // a second on: 10 m north and 10 m east
    kd::Guide g;
    kd::reset(g);
    char st[2048];
    nh::write(g, 5, st, sizeof st, false, 0, &c);
    CHECK(strstr(st, "\nspeed=330\n") && strstr(st, "\nlat=3756658\n") && strstr(st, "\nlon=12697811\n") && strstr(st, "\ncourse=45\n"));
    snprintf(rec, sizeof rec, "nexthud-car 1\ncspeed 33 142\ncgps {\"GPSPosition\":{\"latitude\":37.5665898,\"longitude\":126.9780000}}\nend\n");
    CHECK(nh::readCar(c, rec, sizeof rec, 2500) && c.course == 45);  // half a second on: not measured yet
    snprintf(rec, sizeof rec, "nexthud-car 1\ncspeed 8 143\ncgps {\"GPSPosition\":{\"latitude\":37.5665000,\"longitude\":126.9780000}}\nend\n");
    CHECK(nh::readCar(c, rec, sizeof rec, 3500) && c.course == 45);  // under 10 km/h: kept
    snprintf(rec, sizeof rec, "nexthud-car 1\ncspeed 0 143\ncgps {\"GPSPosition\":{\"latitude\":37.5664,\"longitude\":126.9781133}}\nend\n");
    CHECK(nh::readCar(c, rec, sizeof rec, 4500) && c.kmh10 == 0 && c.course == 45);  // standing (GPS drift): kept, not measured
    snprintf(rec, sizeof rec, "nexthud-car 1\ncspeed 20 144\ncgps {\"GPSPosition\":{\"latitude\":37.5663102,\"longitude\":126.9781133}}\nend\n");
    CHECK(nh::readCar(c, rec, sizeof rec, 5480) && c.course == 180);  // 10 m south from where it stood
    snprintf(rec, sizeof rec, "nexthud-car 1\ncspeed 20 145\ncgps -\nend\n");
    CHECK(nh::readCar(c, rec, sizeof rec, 6500) && c.lat7 == 0 && c.course == -1);  // no GPS position: no place, no course
    nh::write(g, 6, st, sizeof st, false, 0, &c);
    CHECK(strstr(st, "\nspeed=200\n") && strstr(st, "\nlat=0\n") && strstr(st, "\ncourse=-1\n"));
    snprintf(rec, sizeof rec, "nexthud-car 1\ncspeed -1 0\nend\n");  // an older CarPlayMenu, or the CDS never sent it
    CHECK(nh::readCar(c, rec, sizeof rec, 7500) && c.kmh10 == -1);
    nh::write(g, 7, st, sizeof st, false, 0, &c);
    CHECK(strstr(st, "\nspeed=-1\n") && strstr(st, "\nlat=0\n"));
    CHECK(nh::readCar(c, "", 0, 8500) == false && c.kmh10 == -1);  // no car file
  }

  {  // the car's own warning: the BMW navigation's 0x0D text (UTF-16 after its length and byte-order mark) -> warn=, warn_s=, warn_n=
    auto body = [](const char16_t *t) {
      std::vector<unsigned char> b = { 0x25, 0x00, 0x00, 0x07 };  // its warning model first, as in the KOMBI record
      std::vector<unsigned char> u = { 0xfe, 0xff };
      for (; *t; t++)
        u.push_back((unsigned char)(*t >> 8)), u.push_back((unsigned char)*t);
      u.push_back(0), u.push_back(0);
      unsigned n = (unsigned)u.size();
      b.push_back((unsigned char)(n >> 24)), b.push_back((unsigned char)(n >> 16)), b.push_back((unsigned char)(n >> 8)), b.push_back((unsigned char)n);
      b.insert(b.end(), u.begin(), u.end());
      return b;
    };
    nh::Warn w = {};
    std::vector<unsigned char> on = body(u"80 km/h\uad6c\uac04");  // 80 km/h구간
    CHECK(nh::bmwMessage(w, 0x0D, &on[0], (unsigned)on.size(), 1000) && w.on && strcmp(w.s, "80 km/h\xEA\xB5\xAC\xEA\xB0\x84") == 0);
    CHECK(!nh::bmwMessage(w, 0x0D, &on[0], (unsigned)on.size(), 2000));  // the same again: no change
    CHECK(nh::bmwMessage(w, 0x0A, &on[0], 4, 3000) && w.n == 1);       // its description while it shows: counted
    kd::Guide g;
    kd::reset(g);
    char st[2048];
    nh::write(g, 5, st, sizeof st, false, 0, 0, &w, "Galaxy TestPhone");
    CHECK(strstr(st, "\nwarn=1\n") && strstr(st, "\nwarn_s=80 km/h\xEA\xB5\xAC\xEA\xB0\x84\n") && strstr(st, "\nwarn_n=1\n") &&
          strstr(st, "\nwho=Galaxy TestPhone\n"));
    std::vector<unsigned char> off = body(u"  ");
    CHECK(nh::bmwMessage(w, 0x0D, &off[0], (unsigned)off.size(), 4000) && !w.on);  // an empty text: ended
    CHECK(!nh::bmwMessage(w, 0x0A, &on[0], 4, 4500) && w.n == 1);               // not counted while none shows
    nh::write(g, 6, st, sizeof st, false, 0, 0, &w);
    CHECK(strstr(st, "\nwarn=0\n") && strstr(st, "\nwarn_s=\n") && strstr(st, "\nwho=\n"));
    CHECK(nh::bmwMessage(w, 0x0D, &on[0], (unsigned)on.size(), 10000) && w.on);
    CHECK(!nh::warnAged(w, 10000 + 299999) && nh::warnAged(w, 10000 + 300000) && !w.on);  // 5 minutes without news
    {  // its distance: "450" m just before its text, "0.9" km none, an old one not taken for the next warning
      auto dist = [](const char16_t *t, unsigned char unit) {
        std::vector<unsigned char> b(16);
        b[4] = 0x1d, b[7] = 6, b.push_back(0xfe), b.push_back(0xff);
        for (; *t; t++)
          b.push_back(0), b.push_back((unsigned char)*t);
        b.push_back(0), b.push_back(0), b.push_back(unit), b.resize(40);
        return b;
      };
      auto has = [&](const char *want) { nh::write(g, 7, st, sizeof st, false, 0, 0, &w); return strstr(st, want) != 0; };
      std::vector<unsigned char> m = dist(u"450", 3), km = dist(u"0.9", 4);
      nh::bmwMessage(w, 0x0A, &m[0], (unsigned)m.size(), 11000);
      CHECK(has("\nwarn_d=-1\n"));
      nh::bmwMessage(w, 0x0D, &on[0], (unsigned)on.size(), 11100);
      CHECK(has("\nwarn_d=450\n"));
      nh::bmwMessage(w, 0x0A, &km[0], (unsigned)km.size(), 12000);
      CHECK(has("\nwarn_d=-1\n"));
      nh::bmwMessage(w, 0x0D, &off[0], (unsigned)off.size(), 13000);
      nh::bmwMessage(w, 0x0A, &m[0], (unsigned)m.size(), 13100);
      nh::bmwMessage(w, 0x0D, &on[0], (unsigned)on.size(), 17000);
      CHECK(has("\nwarn_d=-1\n"));
      nh::bmwMessage(w, 0x0D, &off[0], (unsigned)off.size(), 18000);
    }
    CHECK(!nh::bmwMessage(w, 0x0D, &on[0], 8, 20000));  // no text in it
    {  // a saved place the BMW navigation tells the same way (the car's log of 2026-12-24): no warning, and it ends the one before it
      nh::Warn h = {};
      std::vector<unsigned char> home = body(u"\uc6b0\ub9ac\uc9d1");  // 우리집
      CHECK(!nh::bmwMessage(h, 0x0D, &home[0], (unsigned)home.size(), 1000) && !h.on && !h.s[0]);
      for (const char16_t *t : { u"\uacfc\uc18d\uc8fc\uc758", u"\ubcf4\ud638\uad6c\uc5ed", u"\ub2e8\uc18d", u"Speed camera", u"30 km/h" }) {  // 과속주의, 보호구역, 단속
        std::vector<unsigned char> real = body(t);
        CHECK(nh::bmwMessage(h, 0x0D, &real[0], (unsigned)real.size(), 2000) && h.on);
        CHECK(nh::bmwMessage(h, 0x0D, &home[0], (unsigned)home.size(), 3000) && !h.on);
      }
    }
  }

  {  // the phone's name from nbt-aad's log, fed in pieces: the last Bluetooth line decides
    nh::PhoneScan p = {};
    const char lg[] = "[Main] start\n[BluetoothManager] [   3.100] poll: phone 'Old Phone' ab:**:**:**:**:01 is connected over Bluetooth\n"
                      "[BluetoothManager] [  20.250] event: phone 'Galaxy TestPhone' cd:**:**:**:**:02 is service connected over Bluetooth\n"
                      "[AASession] other\n";
    for (unsigned i = 0; i < sizeof lg - 1; i += 7)
      nh::phoneFeed(p, lg + i, sizeof lg - 1 - i < 7 ? sizeof lg - 1 - i : 7);
    CHECK(strcmp(p.name, "Galaxy TestPhone") == 0);
    const char gone[] = "[BluetoothManager] [  90.000] event: phone 'Galaxy TestPhone' cd:**:**:**:**:02 is in range over Bluetooth\n";
    nh::phoneFeed(p, gone, sizeof gone - 1);
    CHECK(p.name[0] == 0);  // in range, not connected: no name
    nh::phoneFeed(p, lg, sizeof lg - 1);
    const char none[] = "[BluetoothManager] [ 120.000] event: no phone connected over Bluetooth (2 paired)\n";
    nh::phoneFeed(p, none, sizeof none - 1);
    CHECK(p.name[0] == 0);
    const char q[] = "[BluetoothManager] [ 130.000] event: phone 'Kim's S22' ef:**:**:**:**:03 is connected over Bluetooth\n";
    nh::phoneFeed(p, q, sizeof q - 1);
    CHECK(strcmp(p.name, "Kim's S22") == 0);  // a quote in the name
  }

  if (g_fail) {
    printf("test_kombidec: %d failed\n", g_fail);
    return 1;
  }
  printf("test_kombidec OK\n");
  return 0;
}
