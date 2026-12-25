// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The head unit's lane reader (src/aa_qnx.cpp lanes(), readLanes()) run on Linux as it runs there: a /bin/cat with this library as
// its LD_PRELOAD starts a second one, which reads a made-up screen (SCREEN_RAW: from test_lanecard; SCREEN_W: its width, 1280; SCREEN_BAD: fail | hang).
// Built and run by tools/host.sh. QNX's calls are the q_ functions below.
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
extern "C" char **environ;

static int g_child = -1;
extern "C" {  // as src/aa_qnx.cpp declares them
int q_open(const char *p, int f, ...) {
  if (strstr(p, "nexthud_usblog")) p = "/dev/null";  // the USB log is on
  if (strstr(p, "nexthud-aa-lanes.bin")) p = "out/lanereader.bin";
  return open(p, (f & 1 ? O_WRONLY : O_RDONLY) | (f & 0x100 ? O_CREAT : 0) | (f & 0x200 ? O_TRUNC : 0) | (f & 8 ? O_APPEND : 0), 0666);
}
int q_fcntl(int fd, int c, ...) {  // only "non-blocking" is ever set
  if (c == 3) return 0;
  return fcntl(fd, F_SETFL, O_NONBLOCK);
}
int *q_errno(void) { static int e; e = errno; return &e; }
struct aa_timespec;
int q_clock(int, struct aa_timespec *t) { return clock_gettime(CLOCK_MONOTONIC, (struct timespec *)t); }
int q_spawn(const char *path, int n, const int *map, const void *, char *const *argv, char *const *envp) {
  posix_spawn_file_actions_t a;
  posix_spawn_file_actions_init(&a);
  for (int i = 0; i < n; i++) if (map[i] >= 0) posix_spawn_file_actions_adddup2(&a, map[i], i);
  for (int i = 3; i < 64; i++) posix_spawn_file_actions_addclose(&a, i);
  int r = posix_spawn(&g_child, path, &a, 0, argv, envp ? envp : environ);
  posix_spawn_file_actions_destroy(&a);
  return r ? -1 : g_child;
}
}

static unsigned char g_px[2560 * 960 * 4];
static int sw() { const char *s = getenv("SCREEN_W"); return s ? atoi(s) : 1280; }
static bool bad(const char *w) { const char *s = getenv("SCREEN_BAD"); return s && !strcmp(s, w); }
static int ok() { return 0; }
static int make(void **p) { *p = g_px; return 0; }
static int iv(void *, int prop, int *v) {
  if (prop == 59) *v = 1;
  else if (prop == 44) *v = sw() * 4;
  else v[0] = sw(), v[1] = sw() * 3 / 8;
  return 0;
}
static int pv(void *, int, void **v) { *v = g_px; return 0; }
static int readDisplay(void *, void *, int, const int *, int) {
  if (bad("fail")) return -1;
  if (bad("hang")) sleep(100);
  memset(g_px, 225, sizeof g_px);
  FILE *f = fopen(getenv("SCREEN_RAW"), "rb");
  size_t n = (size_t)sw() * (sw() * 3 / 8) * 4;
  if (!f || fread(g_px, 1, n, f) != n) return -1;
  fclose(f);
  return 0;
}
extern "C" void *q_dlopen(const char *n, int) { return strstr(n, "libscreen") ? g_px : 0; }
extern "C" void *q_dlsym(void *, const char *n) {
  if (!strcmp(n, "screen_create_context") || !strcmp(n, "screen_create_pixmap")) return (void *)make;
  if (!strcmp(n, "screen_read_display")) return (void *)readDisplay;
  if (strstr(n, "get") && strstr(n, "_iv")) return (void *)iv;
  if (strstr(n, "_pv")) return (void *)pv;
  return (void *)ok;
}

#define open q_open
#define fcntl q_fcntl
#define spawn q_spawn
#define dlopen q_dlopen
#define dlsym q_dlsym
#define clock_gettime q_clock
#define __get_errno_ptr q_errno
#include "aa_qnx.cpp"
#undef open

static int answer(lb::Report &r, int tenths) {  // as the adapter asks: again and again, never waiting
  for (int i = 0; i < tenths; i++) {
    int g = lanes(0, &r);
    if (g) return g;
    usleep(100000);
  }
  return 0;
}
__attribute__((constructor)) static void test() {
  const char *me = getenv("NEXTHUD_AA"), *want = getenv("WANT");
  if (!me || *me != '3') return;
  lb::Report r;
  int fails = 0, st;
  signal(SIGPIPE, (void (*)(int))1);
#define T(c) do { if (!(c)) { printf("test_lanereader: FAILED: %s\n", #c); fails++; } } while (0)
  if (bad("fail") || bad("size")) {
    T(lanes(1, 0) == 0 && answer(r, 30) == -1);
    lanes(0, 0);
    T(waitpid(g_child, &st, 0) == g_child);
  } else if (bad("hang")) {
    T(lanes(1, 0) == 0 && answer(r, 50) == 0);  // the adapter stops waiting here
    lanes(0, 0);
    T(waitpid(g_child, &st, 0) == g_child && WIFSIGNALED(st) && WTERMSIG(st) == SIGALRM);  // and nothing is left behind
  } else {
    for (int i = 0; i < 3; i++) {
      T(lanes(1, 0) == 0 && answer(r, 30) == 1);
      T((int)r.row.n == atoi(want));
    }
    printf("lane reader: %d lanes, %d ms\n", (int)r.row.n, (int)r.ms);
    T(!strcmp(getenv("NEXTHUD_AA"), "1"));
    if (atoi(getenv("SCREEN_W")) == 1280) {  // a new guidance: its pictures once more, from the look after it on
      T(lanes(2, 0) == 0 && answer(r, 30) == 1);
      for (int i = 0; i < 2; i++) T(lanes(1, 0) == 0 && answer(r, 30) == 1);
    } else unlink("out/lanereader.bin");
    int first = g_child;
    lanes(0, 0);  // stopped: it goes by itself
    T(waitpid(first, &st, 0) == first && WIFEXITED(st));
  }
  if (!fails) printf("test_lanereader %s OK\n", getenv("SCREEN_BAD") ? getenv("SCREEN_BAD") : "read");
  fflush(stdout);
  _exit(fails ? 1 : 0);
}
