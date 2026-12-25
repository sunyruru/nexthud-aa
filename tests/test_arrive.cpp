// Host test: the words after the arrival (docs/design/arrival.md): those of the hour or of a long drive, each of them met, none wider than
// the HUD's line.
//   g++ -w -O1 -I NEXTHUD_SOURCE_DIR tests/test_arrive.cpp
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

int main() {
  const char *seen[16];
  int of[16], n = 0, bad = 0, count[5] = { 0, 0, 0, 0, 0 };
  for (u32 min = 0; min < 240; min += 119)  // 0, 119: by the hour; 238: a long drive
    for (u32 h = 0; h < 24; h++)
      for (u32 r = 0; r < 70000; r += 7) {
        const char *w = arriveWord(r, h, min);
        int g = min >= 120 ? 4 : h >= 22 || h < 5 ? 3 : h >= 18 ? 2 : h < 10 ? 1 : 0, i = 0;
        while (i < n && strcmp(seen[i], w))
          i++;
        if (i == n) {
          if (n == 16)
            return printf("test_arrive: FAILED: too many words\n"), 1;
          seen[n] = w, of[n++] = g, count[g]++;
          if (textWidth(kSmall, w) > 256)
            bad++, printf("too wide: %s\n", w);
        } else if (of[i] != g) {
          bad++, printf("at the wrong time (%u h, %u min): %s\n", h, min, w);
        }
      }
  const int want[5] = { 4, 2, 2, 3, 2 };
  for (int i = 0; i < 5; i++)
    if (count[i] != want[i])
      bad++, printf("group %d: %d words\n", i, count[i]);
  if (textWidth(kSmall, "목적지에 도착했습니다") > 256)
    bad++, printf("too wide: the first line\n");
  printf(bad ? "test_arrive: FAILED\n" : "test_arrive: OK (13 words)\n");
  return bad != 0;
}
