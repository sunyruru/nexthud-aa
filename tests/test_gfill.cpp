// The distance gauge's fill (src/nexthudgfill.h): each guidance from 1/5 to full, 3 km .. 1 km under it.
#include <stdio.h>
typedef unsigned int u32;
namespace hud { inline u32 udiv(u32 a, u32 b) { return a / b; } }
#include "nexthudgfill.h"
static int bad = 0;
#define CHECK(x) do { if (!(x)) printf("tests/test_gfill.cpp:%d: FAILED: %s\n", __LINE__, #x), bad++; } while (0)
int main() {
  const int L = 1, R = 2, F = 819;
  GLeg g = { -1, 0, 0 };
  CHECK(legFill(g, L, 200) == F);  // the driver's example: left in 200 m, then right in 30 m
  CHECK(legFill(g, L, 100) == F + (4095 - F) / 2);
  CHECK(legFill(g, L, 0) == 4095);
  CHECK(legFill(g, R, 30) == F && legFill(g, R, 15) > 2400 && legFill(g, R, 0) == 4095);
  CHECK(legFill(g, R, 12) == F && legFill(g, R, 0) == 4095);  // the same turn again, close
  CHECK(legFill(g, L, 5000) == 0 && legFill(g, L, 3000) == 0);
  CHECK(legFill(g, L, 2000) == 409 && legFill(g, L, 1001) >= F - 1);
  CHECK(legFill(g, L, 1000) == F && legFill(g, L, 500) == F + (4095 - F) / 2 && legFill(g, L, 0) == 4095);
  CHECK(legFill(g, L, 300) == F);
  int a = legFill(g, L, 150), b = legFill(g, L, 160);  // the distance waving a little: not a new one
  CHECK(b < a && b > F + 1000);
  CHECK(legFill(g, L, 700) == F);  // a new way there
  int last = 0;
  for (int m = 3500; m >= 0; m--) {  // never falls on the way
    int f = legFill(g, R, m);
    CHECK(f >= last && f <= 4095);
    last = f;
  }
  CHECK(last == 4095);
  puts(bad ? "test_gfill FAILED" : "test_gfill OK");
  return bad != 0;
}
