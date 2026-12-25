// Host test: NEXTHUD's section checks (구간단속) with src/nexthudsec.h: every one driven on a computer, at the length the police give (an
// arc from its start camera to its end camera), then 2 km on. It must stay to its own end, tell what is left, and be over after it.
// shortcut: a start camera passed in the same step as another camera is missed (4 of 454 have one within 30 m).
//   g++ -w -O1 -I NEXTHUD_SOURCE_DIR tests/test_sections.cpp
#define NEXTHUD_SIM 1
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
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
int main() {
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
  return lost > n / 100 || other > n / 30 || late || off > n / 50 || back ? 1 : 0;
}
