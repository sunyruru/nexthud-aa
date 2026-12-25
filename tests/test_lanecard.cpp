// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Host test: lanecard.h on made-up iDrive screens: TMAP's green card as photographed in the car (2026-12-24), with TMAP's own arrows as measured on
// its phone screen (tests/data/tmap-arrows.txt; the net never learnt from them). Writes out/lanecard-W.raw for test_lanereader.
// test_lanecard FILE.raw WIDTH: what a picture (4 bytes a pixel) gives, and the lines of the turn after this one.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "lanerow.h"

typedef std::vector<unsigned char> Bytes;
struct Img { int w, h; Bytes v; };
struct Arrow { int a, b; std::vector<std::string> row; };
static std::vector<Arrow> g_arrows;
static int g_fail = 0;
static unsigned g_seed = 1;
static int rnd(int n) { g_seed = g_seed * 1103515245u + 12345u; return (int)((g_seed >> 16) % (unsigned)n); }

static void dot(Img &m, int x, int y, int r, int g, int b) {
  if (x < 0 || y < 0 || x >= m.w || y >= m.h) return;
  unsigned char *p = &m.v[(y * m.w + x) * 4];
  int n = rnd(9) - 4;
  int c[3] = { b + n, g + n, r + n };
  for (int i = 0; i < 3; i++) p[i] = c[i] < 0 ? 0 : c[i] > 255 ? 255 : c[i];
}
static void box(Img &m, int x0, int y0, int x1, int y1, int r, int g, int b) {
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) dot(m, x, y, r, g, b);
}
static int put(Img &m, const std::vector<std::string> &row, bool mirror, int x0, int y1, int size, int r, int g, int b) {  // on its foot; its width
  int n = (int)row.size(), wide = (int)row[0].size(), a = wide, z = 0, t = n, e = 0;
  for (int y = 0; y < n; y++) for (int x = 0; x < wide; x++) if (row[y][mirror ? wide - 1 - x : x] == '#') a = x < a ? x : a, z = x + 1 > z ? x + 1 : z, t = y < t ? y : t, e = y + 1;
  int h = size, w = (z - a) * size / (e - t);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    int sx = a + x * (z - a) / w;
    if (row[t + y * (e - t) / h][mirror ? wide - 1 - sx : sx] == '#') dot(m, x0 + x, y1 - h + y, r, g, b);
  }
  return w;
}
static std::vector<std::string> digit(char c) {
  static const char *const k[4][7] = { { ".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.." }, { "#####", "#....", "####.", "....#", "....#", "#...#", ".###." },
                                       { "..#..", ".##..", "..#..", "..#..", "..#..", "..#..", "..#.." }, { ".....", ".....", "##.#.", "#.#.#", "#.#.#", "#.#.#", "#.#.#" } };
  const char *const *d = k[c == '9' ? 0 : c == '5' ? 1 : c == '1' ? 2 : 3];
  return std::vector<std::string>(d, d + 7);
}
// lanes: "S* S" (S on, L R left right, U V U-turn left right, two letters both; * = to take); "" = a card without the row
static const int kGreen[6] = { 17, 73, 50, 13, 47, 33 };  // the card, its foot
static Img screen(int W, const std::string &lanes, bool swap, bool card = true, const int *c = kGreen, bool night = false, int song = -1) {
  Img m = { W, W * 3 / 8, Bytes(W * (W * 3 / 8) * 4, 255) };
  auto s = [&](int v) { return v * W / 1440; };
  if (night) box(m, 0, 0, m.w, m.h, 32, 36, 44); else box(m, 0, 0, m.w, m.h, 226, 232, 228);
  for (int i = 0; i < 60 && night; i++) { int x = rnd(m.w), y = rnd(m.h), g = rnd(2); box(m, x, y, x + rnd(120), y + rnd(50), g ? 24 : 60, g ? 52 : 66, g ? 38 : 78); }  // parks, roads
  for (int i = 0; i < 60 && !night; i++) { int x = rnd(m.w), y = rnd(m.h), g = rnd(2); box(m, x, y, x + rnd(120), y + rnd(50), g ? 198 : 245, g ? 224 : 240, g ? 184 : 220); }
  if (song >= 0) {  // the song's card, as green as its cover: the cover, the title, the buttons
    box(m, s(song), s(8), s(song + 440), s(530), 24, 80, 52);
    box(m, s(song + 100), s(30), s(song + 340), s(270), 230, 140, 50);
    box(m, s(song + 160), s(290), s(song + 280), s(312), 250, 250, 250);
  }
  if (!card) return m;
  box(m, s(90), s(9), s(377), s(lanes.empty() ? 160 : 194), c[0], c[1], c[2]);
  box(m, s(90), s(lanes.empty() ? 125 : 150), s(377), s(lanes.empty() ? 160 : 194), c[3], c[4], c[5]);
  int main = lanes.empty() ? 60 : 114;
  put(m, g_arrows[2].row, false, s(107), s(main), s(38), 250, 250, 250);  // the turn's own arrow and distance
  put(m, digit('9'), false, s(158), s(main - 6), s(24), 250, 250, 250);
  int x = s(300 - 27 * ((int)lanes.size() + 1) / 2);
  x = x > s(195) ? s(195) : x < s(100) ? s(100) : x;
  size_t i = 0;
  for (; i < lanes.size(); i++) {
    std::string t;
    bool take = false;
    for (; i < lanes.size() && lanes[i] != ' '; i++) if (lanes[i] == '*') take = true; else t += lanes[i];
    const Arrow *a = 0;
    bool mirror = false;
    if (t == "S") a = &g_arrows[0]; else if (t == "R") a = &g_arrows[1]; else if (t == "L") a = &g_arrows[2]; else if (t == "SR") a = &g_arrows[3];
    else if (t == "SL") a = &g_arrows[3], mirror = true; else if (t == "U") a = &g_arrows[4]; else if (t == "UL") a = &g_arrows[5]; else if (t == "V") a = &g_arrows[4], mirror = true;
    if (a) x += put(m, a->row, mirror, x, s(54), s(33), take ? 255 : 250, take ? 130 : 250, take ? 60 : 250);
    else { box(m, x, s(22), x + s(18), s(54), take ? 255 : 250, take ? 130 : 250, take ? 60 : 250); x += s(18); }  // "?": a block
    x += s(11);
  }
  if (!lanes.empty()) { x += s(16); for (const char *d = "95m"; *d; d++) x += put(m, digit(*d), false, x, s(46), s(17), 250, 250, 250) + s(3); box(m, s(215), s(60), s(222), s(67), 250, 250, 250); }
  if (swap) for (size_t p = 0; p < m.v.size(); p += 4) std::swap(m.v[p], m.v[p + 2]);
  return m;
}
static std::string read(const Img &m) {
  static const char *const kSaw[4] = { "no card", "no row", "unsure", "" };
  Bytes part;
  int w = m.w / 2, h = m.h / 4;
  for (int y = 0; y < h; y++) part.insert(part.end(), m.v.begin() + y * m.w * 4, m.v.begin() + (y * m.w + w) * 4);
  lb::Pic p = { &part[0], (unsigned)w, (unsigned)h, (unsigned)m.w, (unsigned)m.h, 0 };
  lb::Box b;
  lb::Row r;
  r.n = 0;
  unsigned saw = lb::findRow(p, b);
  if (saw == lb::kUnsure) saw = lb::readRow(p, b, r);
  std::string o = kSaw[saw];
  if (saw != lb::kRead && r.n) o += " but lanes";
  for (unsigned i = 0; i < r.n; i++) {
    if (i) o += " ";
    for (int k = 0; k < 2; k++) { int a = k ? r.lanes[i].more : r.lanes[i].arrow; if (a) o += a == 1 ? "S" : a == 6 ? "L" : a == 7 ? "R" : a == 8 ? "U" : a == 9 ? "V" : a == 2 ? "l" : a == 3 ? "r" : "?"; }
    if (r.lanes[i].kind == 1) o += "*";
  }
  return o;
}
static std::string foot(const Img &m) {  // findNext on the whole card
  lb::Pic p = { &m.v[0], (unsigned)m.w, (unsigned)m.h / 4, (unsigned)m.w, (unsigned)m.h, 0 }, all = p;
  lb::Box b = { 0, 0, 0, 0 }, n;
  unsigned saw = lb::findRow(p, b);
  all.h = (unsigned)m.h * 3 / 8, all.tone = p.tone;
  if (saw == lb::kNoCard || !lb::findNext(all, b, n)) return "none";
  return std::to_string(n.y0) + "-" + std::to_string(n.y1);
}
static void want(const Img &m, const char *w, const char *what) {
  std::string g = read(m);
  if (g != w) printf("test_lanecard: FAILED: %s at %d: \"%s\", not \"%s\"\n", what, m.w, g.c_str(), w), g_fail++;
}

// findArrows: the same card's top row anywhere on the screen, light on dark or dark on light; nothing where there is no row
static Img moved(const Img &m, int dx, int dy, bool dark) {
  Img o = m;
  for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) for (int c = 0; c < 4; c++) {
    unsigned char v = m.v[(((y - dy + m.h) % m.h) * m.w + (x - dx + m.w) % m.w) * 4 + c];
    o.v[(y * m.w + x) * 4 + c] = dark ? 255 - v : v;
  }
  return o;
}
static void row(const Img &m, unsigned most, int dx, int dy, const char *what) {
  lb::Pic p = { &m.v[0], (unsigned)m.w, (unsigned)m.h, (unsigned)m.w, (unsigned)m.h, 0 };
  lb::Box b = { 0, 0, 0, 0 };
  unsigned n = lb::findArrows(p, b);
  int s = m.w, y0 = dy + 21 * s / 1440, y1 = dy + 54 * s / 1440;
  bool ok = most ? n >= 2 && n <= most && abs((int)b.y0 - y0) < 6 && abs((int)b.y1 - y1) < 6 && (int)b.x0 >= dx + 70 * s / 1440 && (int)b.x1 <= dx + 397 * s / 1440 : n == 0;
  if (!ok) printf("test_lanecard: FAILED: arrows anywhere, %s at %d, moved %d %d: %u in %u,%u-%u,%u\n", what, m.w, dx, dy, n, b.x0, b.y0, b.x1, b.y1), g_fail++;
}

int main(int argc, char **argv) {
  if (argc == 3) {
    int W = atoi(argv[2]);
    Img m = { W, W * 3 / 8, Bytes(W * (W * 3 / 8) * 4) };
    FILE *f = fopen(argv[1], "rb");
    if (!f || fread(&m.v[0], 1, m.v.size(), f) != m.v.size()) return 1;
    lb::Pic p = { &m.v[0], (unsigned)m.w, (unsigned)m.h, (unsigned)m.w, (unsigned)m.h, 0 };
    lb::Box b = { 0, 0, 0, 0 };
    unsigned n = lb::findArrows(p, b);
    printf("%s, %s, %u arrows in %u,%u-%u,%u\n", read(m).c_str(), foot(m).c_str(), n, b.x0, b.y0, b.x1, b.y1);
    return 0;
  }
  FILE *f = fopen("tests/data/tmap-arrows.txt", "r");
  char l[200];
  while (f && fgets(l, sizeof l, f)) {
    int a, b;
    if (sscanf(l, "%d %d", &a, &b) == 2 && l[0] != 'T') g_arrows.push_back(Arrow{ a, b, {} });
    else if ((l[0] == '.' || l[0] == '#') && !g_arrows.empty()) g_arrows.back().row.push_back(std::string(l, 28));
  }
  if (g_arrows.size() != 6) { puts("tests/data/tmap-arrows.txt?"); return 1; }
  int n = 0;
  for (int W = 1280; W <= 1920; W = W == 1280 ? 1440 : W == 1440 ? 1920 : 9999) {
    for (int swap = 0; swap < 2; swap++) {
      static const char *const kRows[] = { "S* S", "S S*", "L* S S", "L L* S S SR", "U L S* S* SR", "UL* S S R", "S S S* R*", "SL* S S SR", "R*", "L*", "S S S S S S* S* R", "V* R" };
      for (const char *r : kRows) want(screen(W, r, swap != 0), r, r), n++;
      want(screen(W, "", swap != 0), "no row", "a card without lanes");
      want(screen(W, "S* S", swap != 0, false), "no card", "no card");
      Img speck = screen(W, "S* S", swap != 0);  // light on the card's edge above that line: the road name stays out
      box(speck, 90 * W / 1440, 100 * W / 1440, 98 * W / 1440, 102 * W / 1440, 250, 250, 250);
      box(speck, 90 * W / 1440, 118 * W / 1440, 98 * W / 1440, 122 * W / 1440, 13, 47, 33);  // and dark specks, as around the letters in the car's photo
      std::string a = foot(speck), b = foot(screen(W, "", swap != 0)), c = foot(screen(W, "", swap != 0, false));  // the next turn's line
      std::string x = std::to_string(150 * W / 1440) + "-" + std::to_string(194 * W / 1440), y = std::to_string(125 * W / 1440) + "-" + std::to_string(160 * W / 1440);
      if (a != x || b != y || c != "none") printf("test_lanecard: FAILED: the next turn's line at %d: %s, %s, %s\n", W, a.c_str(), b.c_str(), c.c_str()), g_fail++;
      static const int kOther[3][6] = { { 17, 73, 50, 13, 47, 33 }, { 10, 44, 28, 7, 28, 18 }, { 12, 118, 74, 9, 78, 50 } };  // as measured, darker, lighter
      for (int k = 0; k < 6; k++) {
        const int *c = kOther[k % 3];
        std::string t = "green " + std::to_string(k % 3) + (k > 2 ? " by night" : " by day");
        want(screen(W, "S* S SR", swap != 0, true, c, k > 2), "S* S SR", t.c_str());
        want(screen(W, "L S* R", swap != 0, true, c, k > 2, 985), "L S* R", (t + ", a green song on the right").c_str());
        want(screen(W, "", swap != 0, false, c, k > 2, 90), "no row", (t + ", a green song on the left").c_str());
        std::string map = read(screen(W, "S* S", swap != 0, false, c, k > 2));  // a dark park may pass for a card, never for lanes
        if (map != "no card" && (k < 3 || map != "no row")) printf("test_lanecard: FAILED: %s, a map alone at %d: %s\n", t.c_str(), W, map.c_str()), g_fail++;
        std::string o = foot(screen(W, "", swap != 0, true, c, k > 2));
        if (o != y && (k < 3 || o != "none")) printf("test_lanecard: FAILED: the next turn's line, %s, at %d: %s\n", t.c_str(), W, o.c_str()), g_fail++;
        n += 5;
      }
      want(screen(W, "S S", swap != 0), "no row", "nothing to take");
      want(screen(W, "S* ? S", swap != 0), "unsure", "a lane it does not know");
      want(screen(W, "S* S ?", swap != 0), "unsure", "the last lane not known");
      want(screen(W, "?* S", swap != 0), "unsure", "the lane to take not known");
      n += 6;
    }
    static const struct { const char *r; unsigned n; } kRow[] = { { "S* S", 2 }, { "L* S S SR", 4 }, { "S S S S S S* S* R", 8 }, { "V* R", 2 }, { "UL* S S R", 4 }, { "", 0 } };
    static const int kAt[3][2] = { { 0, 0 }, { 430, 300 }, { 1000, 120 } };  // the card's place, the bar's under the car, on the right
    for (auto &k : kRow) for (int i = 0; i < 12; i++) {
      int dx = kAt[i % 3][0] * W / 1440, dy = kAt[i % 3][1] * W / 1440;
      std::string r = k.r;
      while (i % 6 > 2 && r.find('*') != r.npos) r.erase(r.find('*'), 1);  // dark on light: orange turned round would be as light as the ground
      row(moved(screen(W, r, false, true, kGreen, i >= 6), dx, dy, i % 6 > 2), k.n, dx, dy, r.c_str()), n++;
    }
    for (int i = 0; i < 10; i++) row(moved(screen(W, "", false, false, kGreen, i & 1, i & 2 ? 90 : -1), 0, 0, i & 4), 0, 0, 0, "no card"), n++;
    Img m = screen(W, "L S* SR", false);
    char p[64];
    snprintf(p, sizeof p, "out/lanecard-%d.raw", W);
    FILE *o = fopen(p, "wb");
    if (!o || fwrite(&m.v[0], 1, m.v.size(), o) != m.v.size()) return 1;
    fclose(o);
  }
  Img away = moved(screen(1280, "L S* SR", false), 400, 260, false);  // the lanes under the car
  FILE *q = fopen("out/lanecard-away.raw", "wb");
  if (!q || fwrite(&away.v[0], 1, away.v.size(), q) != away.v.size()) return 1;
  fclose(q);
  Img none = screen(1280, "", false, false);
  FILE *o = fopen("out/lanecard-none.raw", "wb");
  if (!o || fwrite(&none.v[0], 1, none.v.size(), o) != none.v.size()) return 1;
  fclose(o);
  printf("lanecard: %d screens, %d failed\n", n, g_fail);
  return g_fail != 0;
}
