// Host test: NEXTHUD's section checks (구간단속) with src/nexthudsec.h: every one driven on a computer, at the length the police give (an
// arc from its start camera to its end camera), then 2 km on. It must stay to its own end, tell what is left, and be over after it.
// The average shown is that of the drive, red by it; a camera of 70 km/h and more tells from 1 km on, the others from 500 m.
// shortcut: a start camera passed in the same step as another camera is missed (4 of 454 have one within 30 m).
//   g++ -w -O1 -I NEXTHUD_SOURCE_DIR tests/test_sections.cpp
#define NEXTHUD_SIM 1
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
extern "C" bool sim_present(const unsigned char *) { return true; }
extern "C" void sim_route_start(void) {}
#include "src/kombi.h"
#include "src/rgview.h"
#include "src/hud.h"
#include "src/nexthud.h"
using namespace nexthud;

static State st;
static Info in;
static u32 now = 1000;
static void at(double x, double y, double crs, double lat0, double lon0) {  // m east and north of a place, 90 km/h: half a second is 12.5 m
  st.lat = (int)lround((lat0 + y / 111100) * 1e5);
  st.lon = (int)lround((lon0 + x / 111100 / cos(lat0 * M_PI / 180)) * 1e5);
  st.course = ((int)lround(crs) % 360 + 360) % 360;
  st.speed = 900;
  now += 500;
  ownUpdate(st, in, now);
}
static int avgText() {  // the average in the warning's text, -1 none
  g_now = now;
  warnPick(st, in);
  const char *p = strstr(g_w.text, "\uE002 ");  // its icon
  return p ? atoi(p + 4) : -1;
}
// a camera alone, driven to from 1200 m straight on: where its warning starts; and the drive's average with a slower second half
static int cameras() {
  int bad = 0, far = 0, near = 0, early = 0;
  for (u32 i = 0; i < kCamN; i += 3) {
    bool alone = true;
    for (u32 k = 0; k < kCamN && alone; k++)
      alone = k == i || abs(kCamLat[k] - kCamLat[i]) > 2500 || abs(kCamLon[k] - kCamLon[i]) > 3000;
    if (!alone)
      continue;
    double la = kCamLat[i] / 1e5, lo = kCamLon[i] / 1e5, first = 0;
    g_own = Own();
    g_own.cam = -1;
    for (double d = -1200; d < 0; d += 12.5) {
      at(0, d, 0, la, lo);
      if (!first && g_own.on)
        first = -d;
    }
    double want = kCamLim[i] >= 70 ? 1000 : 500;
    (want > 500 ? far : near)++;
    bad += fabs(first - want) > 30;
    // the same road 60 m beside it: nothing before 500 m
    g_own = Own();
    g_own.cam = -1;
    for (double d = -1200; d < -510; d += 12.5) {
      at(60, d, 0, la, lo);
      early += g_own.on;
    }
  }
  printf("test_sections: %d cameras from 1 km, %d from 500 m: %d wrong, %d told beside the road\n", far, near, bad, early);
  return bad || early || !far || !near;
}
static int average() {
  int bad = 0;
  g_own = Own();
  g_own.section = g_own.on = true;
  g_own.cam = g_own.secEnd = -1;
  g_own.secLen = 9000, g_own.secLim = g_own.lim = 100;
  g_own.tSec = g_own.tStep = now;
  st = State();
  st.course = -1;
  in.speedSrc = 2;
  double m = 0, t = 0;
  for (int k = 0; k < 600; k++) {  // 110 km/h for 100 s, 80 for 200 s: 110 .. 90
    st.speed = k < 200 ? 1100 : 800;
    st.lat = 3600000, st.lon = 12800000;
    now += 500;
    ownUpdate(st, in, now);
    m += st.speed / 36.0 * .5, t += .5;
    int a = avgText();
    if (!g_own.section)
      break;
    if (t < 5 ? a >= 0 : g_own.secLeft > 0 && (abs(a - (int)lround(m / t * 3.6)) > 1 || g_w.red != (a > 100)))
      bad++;
  }
  printf("test_sections: average over %.0f m: %d wrong\n", m, bad);
  return bad || m < 7000;
}
int main() {
  int more = cameras() + average();
  st = State(), in = Info();
  int n = 0, lost = 0, other = 0, late = 0, off = 0, back = 0;
  for (u32 i = 0; i < kSecN; i++) {
    const Sec &s = kSec[i];
    if (s.end < 0 || !s.len)
      continue;
    double la = kCamLat[s.cam] / 1e5, lo = kCamLon[s.cam] / 1e5;
    double X = (kCamLon[s.end] / 1e5 - lo) * 111100 * cos(la * M_PI / 180), Y = (kCamLat[s.end] / 1e5 - la) * 111100, c = hypot(X, Y);
    double len = s.len > c * 1.0005 ? s.len : c * 1.0005, a = 1e-3;  // half the arc's angle: sin(a) / a = c / len
    while (a < 3.1 && sin(a) / a > c / len)
      a += 1e-3;
    double r = len / (2 * a), dir = atan2(X, Y), worst = 0;
    int on = 0, own = 0, all = 0, after = 0;
    g_own = Own();
    g_own.cam = -1;
    for (double d = -600; d < len + 2000; d += 12.5) {
      double t = d < 0 ? 0 : d > len ? 2 * a : d / r, h = dir - a + t;  // the course: on the arc it turns to the right
      double x = r * (cos(dir - a) - cos(h)), y = r * (sin(h) - sin(dir - a)), e = d < 0 ? d : d > len ? d - len : 0;
      at(x + e * sin(h), y + e * cos(h), h * 180 / M_PI, la, lo);
      if (d > 50 && d < len - 50) {
        all++;
        on += g_own.section;
        own += g_own.section && g_own.secEnd == s.end;
        if (g_own.section && g_own.secLeft >= 0 && fabs(g_own.secLeft - (len - d)) > worst)
          worst = fabs(g_own.secLeft - (len - d));
      }
      if (d > len + 300 && g_own.section && g_own.secEnd == s.end)
        after++;
    }
    n++;
    bool bad = on < all * 98 / 100;
    if (bad)
      printf("  %u (%d -> %d, %d m, straight %.0f): on for %d of %d\n", i, s.cam, s.end, s.len, c, on, all);
    lost += bad, other += !bad && own < all * 98 / 100, late += after > 0, off += worst > 400;
    g_own = Own();  // the other carriageway: past this start camera with the end behind
    g_own.cam = -1;
    for (double d = -400; d < 400; d += 12.5)
      at(-d * sin(dir), -d * cos(dir), dir * 180 / M_PI + 180, la, lo);
    back += g_own.section && g_own.secEnd == s.end;
  }
  printf("test_sections: %d sections driven: %d not on to the end, %d with the next one started before it, %d still on 300 m after it, %d with the distance left wrong by over 400 m, %d started from the other side\n", n, lost, other, late, off, back);
  return more || lost > n / 100 || other > n / 30 || late || off > n / 50 || back ? 1 : 0;
}
