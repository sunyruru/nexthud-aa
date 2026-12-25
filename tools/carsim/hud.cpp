// carsim: 차의 NEXTHUD 프로그램(nexthud::run, 그 버전의 소스 그대로). 계기판으로 보내는 마지막 한 단계만 바꿨다(NEXTHUD_SIM):
// 그림이 나갈 때마다 그 순간의 안쪽 값을 한 줄로 남기고, 그림은 CARSIM_DUMP_MS 마다 파일로 남긴다.
#define NEXTHUD_SIM 1
typedef __SIZE_TYPE__ size_t_;
extern "C" {
bool sim_present(const unsigned char *pic);
void sim_route_start(void);
char *getenv(const char *);
int open(const char *, int, ...);
long read(int, void *, unsigned long);
long write(int, const void *, unsigned long);
int close(int);
int unlink(const char *);
void _exit(int);
int snprintf(char *, unsigned long, const char *, ...);
int atoi(const char *);
void sync(void);
int usleep(unsigned);
double carsim_now(void);
}
static unsigned carsim_scene;  // build.sh 가 그리기 함수마다 한 줄 넣는다
#include "kombi.h"
#include "rgview.h"
#include "hud.h"
#include "nexthud.h"
static int g_trace = -1, g_dumpMs = 0, g_frameMs = 60, g_pics = -1;
static double g_lastDump = -1e9;
static void out(const char *b, int n) { if (g_trace >= 0) { long w = write(g_trace, b, (unsigned long)n); (void)w; } }
void sim_route_start(void) { char b[64]; int n = snprintf(b, sizeof b, "%.3f blank\n", carsim_now()); out(b, n); }
bool sim_present(const unsigned char *pic) {
  using namespace nexthud;
  const State &s = g_st;
  double t = carsim_now();
  unsigned lit = 0;  // 보이는 점의 수
  for (int i = 0; i < 277 * 160 * 4; i += 4) lit += pic[i] > 40 || pic[i + 1] > 40 || pic[i + 2] > 40;
  static const char *const kScene[] = { "idle", "route", "reverse", "warning", "note", "test", "notice", "arrive", "gauges", "intro", "mtvintro" };
  char b[600], sc[96];
  int q = 0;
  for (int i = 0; i < 11; i++) if (carsim_scene >> i & 1) q += snprintf(sc + q, sizeof sc - q, "%s%s", q ? "+" : "", kScene[i]);
  sc[q] = 0;
  carsim_scene = 0;
  int d = g_dumpMs && (t - g_lastDump) * 1000 >= g_dumpMs;
  int n = snprintf(b, sizeof b, "%.3f pic scene=%s have=%d known=%d type=%d dist=%s road=%d theme=%d mtv=%d arrow=%d gauge=%d gdist=%d grpm=%d rpm=%d gear=%c turn=%d speed=%d cspeed=%d warn=%d lit=%u dump=%d\n",
                   t, sc, (int)s.have, (int)s.known, (int)s.type, s.distS[0] ? s.distS : "-", s.road[0] ? 1 : 0, (int)g_theme, (int)g_mtv, (int)g_routeArrow,
                   (int)g_gauge, g_gDist, g_gRpm, g_rpm, g_gear, g_turnNow, (int)s.speed, g_carSpeed, (int)s.warn, lit, d);
  out(b, n);
  if (d && g_pics >= 0) { g_lastDump = t; long w = write(g_pics, pic, 277 * 160 * 4); (void)w; }
  usleep((unsigned)g_frameMs * 1000u);  // 차에서 그리고 올리는 시간 (12 .. 16 장/초)
  return true;
}
extern "C" int main() {
  const char *e;
  if ((e = getenv("CARSIM_DUMP_MS"))) g_dumpMs = atoi(e);
  if ((e = getenv("CARSIM_FRAME_MS"))) g_frameMs = atoi(e);
  g_trace = open("/dev/shmem/hud.trace", 0x109, 0666);
  g_pics = open("/dev/shmem/hud.pics", 0x109, 0666);
  nexthud::run();
}
