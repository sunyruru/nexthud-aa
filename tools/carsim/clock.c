/* carsim: 네 프로그램이 함께 쓰는 시계와 파일 열기 (링크할 때 --wrap 으로 끼운다).
 * 시계: CARSIM_T0(실제 초, 단조 시계) 이후를 CARSIM_SPEED 배로 흐르게 하고 CARSIM_UP 초부터 시작한다. 차는 한 대의 시계를 함께 쓴다.
 * CARSIM_QNX=1 인 프로그램은 QNX 숫자로 open 을 부른다(O_CREAT 0x100, O_TRUNC 0x200, O_APPEND 8) -> 리눅스 숫자로 바꾼다.
 * CARSIM_TORN_MS: /dev/shmem 의 파일을 비운(O_TRUNC) 뒤 쓰기까지 벌어지는 틈(가상 ms). QNX 에서 두 호출 사이에 다른 프로그램이 끼는 것. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <dlfcn.h>
extern int __real_clock_gettime(clockid_t, struct timespec *);
extern int __real_usleep(useconds_t);
extern int __real_open(const char *, int, ...);
extern time_t __real_time(time_t *);
extern void *__real_dlsym(void *, const char *);
extern void *__real_dlopen(const char *, int);
static double g_t0, g_speed, g_up, g_wall;
static int g_qnx, g_torn, g_unset;
static void init(void) {
  const char *e;
  if (g_speed && !g_unset) return;
  g_unset = 0;
  g_t0 = (e = getenv("CARSIM_T0")) ? atof(e) : 0;
  g_up = (e = getenv("CARSIM_UP")) ? atof(e) : 100;
  g_wall = (e = getenv("CARSIM_WALL")) ? atof(e) : 1766620800.0; /* 2025-12-25 00:00 UTC */
  g_qnx = (e = getenv("CARSIM_QNX")) ? atoi(e) : 0;
  g_torn = (e = getenv("CARSIM_TORN_MS")) ? atoi(e) : 0;
  g_speed = (e = getenv("CARSIM_SPEED")) ? atof(e) : 1;
  if (!getenv("CARSIM_T0")) g_unset = 1; /* 메모리 검사 도구는 환경값이 생기기 전에도 부른다: 그때 값은 붙들지 않는다 */
}
double carsim_now(void) { /* 가상 초 (켜진 뒤) */
  struct timespec t;
  init();
  __real_clock_gettime(CLOCK_MONOTONIC, &t);
  return g_up + (t.tv_sec + t.tv_nsec / 1e9 - g_t0) * g_speed;
}
int __wrap_clock_gettime(clockid_t id, struct timespec *t) {
  double v = carsim_now();
  int mono = g_qnx ? id == 2 : id != CLOCK_REALTIME; /* QNX: 0 실제 시각, 2 단조 */
  if (!mono) v += g_wall;
  t->tv_sec = (time_t)v;
  t->tv_nsec = (long)((v - (double)t->tv_sec) * 1e9);
  return 0;
}
time_t __wrap_time(time_t *p) {
  time_t v = (time_t)(carsim_now() + g_wall);
  if (p) *p = v;
  return v;
}
int __wrap_usleep(useconds_t us) {
  init();
  return __real_usleep((useconds_t)(us / g_speed));
}
int __wrap_open(const char *p, int fl, ...) {
  int l = fl, mode = 0666, fd;
  init();
  if (g_qnx) l = (fl & 3) | (fl & 0x100 ? O_CREAT : 0) | (fl & 0x200 ? O_TRUNC : 0) | (fl & 8 ? O_APPEND : 0);
  else { va_list a; va_start(a, fl); if (fl & O_CREAT) mode = va_arg(a, int); va_end(a); }
  fd = __real_open(p, l, mode);
  if (g_torn && fd >= 0 && (l & O_TRUNC) && !strncmp(p, "/dev/shmem/", 11)) __wrap_usleep((useconds_t)g_torn * 1000u);
  return fd;
}
void *__wrap_dlopen(const char *n, int f) { init(); return g_qnx ? __real_dlopen(0, RTLD_NOW) : __real_dlopen(n, f); }
void *__wrap_dlsym(void *h, const char *n) {
  init();
  if (!g_qnx) return __real_dlsym(h, n);
  if (!strcmp(n, "clock_gettime")) return (void *)__wrap_clock_gettime;
  if (!strcmp(n, "usleep")) return (void *)__wrap_usleep;
  if (!strcmp(n, "spawn") || !strncmp(n, "pthread_", 8)) return 0;
  return __real_dlsym(RTLD_DEFAULT, n);
}
