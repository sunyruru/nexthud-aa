// nexthud-aa (nexthudgauge.h includes it; tests/test_gfill.cpp): how full the distance gauge is, 0 .. 4095. A guidance starts at 1/5, at the distance it
// comes with (1 km at most), and is full at its turn: in town 200 m is far enough to see it rise. Under the 1/5 the way from 3 km to 1 km.
struct GLeg {
  int way, last, from;  // the guidance on show (its kind of turn), its last distance, the distance it started at; way -1: none yet
};
int legFill(GLeg &g, int way, int m) {
  const int kFifth = 819;
  m = m < 0 ? 0 : m;
  if (way != g.way || m > g.last + 20 || (g.last <= 20 && m > g.last + 5))  // another turn, or farther than before: the next one, or a new way there
    g.from = m;
  g.way = way;
  g.last = m;
  if (m >= 3000)
    return 0;
  if (m > 1000) {
    g.from = 1000;
    return (3000 - m) * kFifth / 2000;
  }
  int from = g.from > 1000 ? 1000 : g.from;
  return m >= from && m ? kFifth : from ? kFifth + (int)hud::udiv((u32)((from - m) * (4095 - kFifth)), (u32)from) : 4095;
}
