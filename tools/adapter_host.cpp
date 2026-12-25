// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// The adapter on a computer (Linux / WSL): the same loop as on the head unit (src/adapter.h), with the host's sockets.
//   out/adapter_host [--port 30602 | --sniff IP:PORT [--if lo] | --relay IP:PORT --port N [--alive FILE]] [--state out/nexthud.state] [--log out/adapter.log]
//                    [--seconds N] [--slog FILE [--slog-settle MS]] [--aa-state FILE]
// --aa-media: nbt-aad's music record (on the head unit /dev/shmem/nbt-aad-media): song=, artist=, state=playing.
// --aa-state: nbt-aad's connection state file (on the head unit /dev/shmem/nbt-aad-state); "connected ..." keeps the state file fresh.
// --port: a stand-in KOMBI on 127.0.0.1 (nbt-aad's client talks to it). --sniff: listening, as on the head unit, to the TCP
// traffic to IP:PORT on an interface (a Linux packet socket; root): each frame is wrapped as a BPF record (18-byte header,
// 4-byte alignment) so the head unit's record, TCP and SOME/IP code reads it. On lo every packet is seen twice (out and in):
// the second is a retransmission to the sniffer.
// --relay: as on the head unit: nbt-aad's client talks to --port, and its frames go on to IP:PORT unless --alive (NEXTHUD's
// /dev/shmem/nexthud.alive) is fresh.
// --slog: the system log is FILE, read as `tail -f` (lines appended by a test); without it there is none (no iDrive-route yield).
// The state file is replaced whole (written to <state>.tmp, then renamed) so a reader never sees half of it.
#include "adapter.h"
#include <errno.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

namespace {

FILE *g_logf = NULL;
volatile sig_atomic_t g_quit = 0;
unsigned g_until = 0;
const char *g_slog = NULL;
const char *g_if = "lo";
unsigned char g_frame[65536];
alignas(8) unsigned char g_rec[1 << 18];

int sniffOpen(unsigned) {
  int fd = socket(AF_PACKET, SOCK_RAW | SOCK_NONBLOCK, htons(ETH_P_ALL));
  if (fd < 0) {
    perror("adapter_host: packet socket (root?)");
    return -1;
  }
  struct sockaddr_ll a;
  memset(&a, 0, sizeof a);
  a.sll_family = AF_PACKET;
  a.sll_protocol = htons(ETH_P_ALL);
  a.sll_ifindex = (int)if_nametoindex(g_if);
  if (!a.sll_ifindex || bind(fd, (struct sockaddr *)&a, sizeof a) < 0) {
    perror("adapter_host: packet socket bind");
    close(fd);
    return -1;
  }
  return fd;
}
// Every frame waiting, as BPF records (what one read() of /dev/bpf gives on the head unit).
long sniffRead(int fd, const unsigned char **records) {
  unsigned n = 0;
  for (;;) {
    long r = recv(fd, g_frame, sizeof g_frame, 0);
    if (r < 0) {
      if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) break;
      return -2;
    }
    unsigned need = (18 + (unsigned)r + 3) & ~3u;
    if (n + need > sizeof g_rec) break;
    unsigned char *h = g_rec + n;
    memset(h, 0, 18);
    unsigned cap = (unsigned)r;
    memcpy(h + 8, &cap, 4);  // little-endian, as the head unit
    memcpy(h + 12, &cap, 4);
    h[16] = 18;
    memcpy(h + 18, g_frame, (size_t)r);
    n += need;
  }
  if (!n) return -1;
  *records = g_rec;
  return (long)n;
}

int listenLocal(unsigned short port) {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  int one = 1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  struct sockaddr_in a;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (bind(fd, (struct sockaddr *)&a, sizeof a) < 0 || listen(fd, 8) < 0) {
    close(fd);
    return -1;
  }
  fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
  return fd;
}
int acceptConn(int lfd) {
  int fd = accept(lfd, NULL, NULL);
  if (fd >= 0) fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) & ~O_NONBLOCK);  // Linux does not pass it on; be explicit
  return fd;
}
long recvNow(int fd, void *b, unsigned long n) {
  long r = recv(fd, b, n, MSG_DONTWAIT);
  if (r < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) return 0;  // a broken connection: as closed
  return r;
}
bool sendAll(int fd, const void *b, unsigned long n) {
  const char *p = (const char *)b;
  while (n) {
    long w = send(fd, p, n, MSG_NOSIGNAL);
    if (w <= 0) return false;
    p += w;
    n -= (unsigned long)w;
  }
  return true;
}
void closeFd(int fd) { close(fd); }
int connectTcp(unsigned ip, unsigned short port, unsigned) {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  struct sockaddr_in a;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(ip);
  if (fd >= 0 && connect(fd, (struct sockaddr *)&a, sizeof a) == 0) return fd;
  if (fd >= 0) close(fd);
  return -1;
}
unsigned nowMs() {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (unsigned)(t.tv_sec * 1000u + t.tv_nsec / 1000000);
}
void sleepMs(unsigned ms) { usleep(ms * 1000); }
bool writeFile(const char *path, const char *data, unsigned n) {
  char tmp[1024];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f) return false;
  bool ok = fwrite(data, 1, n, f) == n;
  ok = fclose(f) == 0 && ok;
  return ok && rename(tmp, path) == 0;
}
void logLine(const char *line) {
  struct timespec t;
  clock_gettime(CLOCK_REALTIME, &t);
  struct tm tm;
  localtime_r(&t.tv_sec, &tm);
  char ts[32];
  snprintf(ts, sizeof ts, "%02d:%02d:%02d.%03ld ", tm.tm_hour, tm.tm_min, tm.tm_sec, t.tv_nsec / 1000000);
  printf("%s%s\n", ts, line);
  fflush(stdout);
  if (g_logf) {
    fprintf(g_logf, "%s%s\n", ts, line);
    fflush(g_logf);
  }
}
int slogStart() { return g_slog ? open(g_slog, O_RDONLY | O_NONBLOCK) : -1; }
long readNow(int fd, void *b, unsigned long n) {
  long r = read(fd, b, n);
  return r > 0 ? r : -1;  // a file's end: more may be appended (as tail -f)
}
int openRead(const char *path) { return open(path, O_RDONLY); }
long readSmall(const char *path, char *b, unsigned cap) {
  FILE *f = fopen(path, "rb");
  if (!f) return -1;
  long r = (long)fread(b, 1, cap, f);
  fclose(f);
  return r;
}
bool stopNow() { return g_quit || (g_until && nowMs() >= g_until); }
void onSignal(int) { g_quit = 1; }

const aa::Os kOs = { listenLocal, acceptConn, recvNow, sendAll, closeFd, nowMs, sleepMs, writeFile, logLine, slogStart, readNow,
                     sniffOpen, sniffRead, readSmall, openRead, connectTcp };
aa::Adapter g_a;

}  // namespace

int main(int argc, char **argv) {
  unsigned short port = 30602;
  const char *state = "out/nexthud.state";
  int slogSettle = -1;
  const char *sniff = NULL, *relay = NULL, *alive = NULL, *aaState = NULL, *aaMedia = NULL;
  for (int i = 1; i + 1 < argc; i += 2) {
    if (!strcmp(argv[i], "--port")) port = (unsigned short)atoi(argv[i + 1]);
    else if (!strcmp(argv[i], "--state")) state = argv[i + 1];
    else if (!strcmp(argv[i], "--sniff")) sniff = argv[i + 1];
    else if (!strcmp(argv[i], "--relay")) sniff = relay = argv[i + 1];
    else if (!strcmp(argv[i], "--alive")) alive = argv[i + 1];
    else if (!strcmp(argv[i], "--if")) g_if = argv[i + 1];
    else if (!strcmp(argv[i], "--aa-state")) aaState = argv[i + 1];
    else if (!strcmp(argv[i], "--aa-media")) aaMedia = argv[i + 1];
    else if (!strcmp(argv[i], "--log")) g_logf = fopen(argv[i + 1], "a");
    else if (!strcmp(argv[i], "--slog")) g_slog = argv[i + 1];
    else if (!strcmp(argv[i], "--slog-settle")) slogSettle = atoi(argv[i + 1]);
    else if (!strcmp(argv[i], "--seconds")) g_until = nowMs() + 1000u * (unsigned)atoi(argv[i + 1]);
    else {
      fprintf(stderr, "usage: %s [--port N | --sniff IP:PORT [--if NAME] | --relay IP:PORT --port N [--alive PATH]] [--state PATH] [--log PATH] [--seconds N] [--slog FILE [--slog-settle MS]]\n", argv[0]);
      return 2;
    }
  }
  signal(SIGINT, onSignal);
  signal(SIGTERM, onSignal);
  signal(SIGPIPE, SIG_IGN);
  if (sniff) {
    char ip[64];
    snprintf(ip, sizeof ip, "%s", sniff);
    char *c = strchr(ip, ':');
    struct in_addr in;
    if (!c || inet_aton((*c = 0, ip), &in) == 0) {
      fprintf(stderr, "--sniff IP:PORT\n");
      return 2;
    }
    if (relay)
      aa::startRelay(g_a, &kOs, port, ntohl(in.s_addr), (unsigned)atoi(c + 1), state);
    else
      aa::startSniff(g_a, &kOs, ntohl(in.s_addr), (unsigned)atoi(c + 1), state);
  } else if (!aa::start(g_a, &kOs, port, state))
    return 1;
  if (slogSettle >= 0) g_a.slogSettleMs = (unsigned)slogSettle;
  g_a.relay.alivePath = alive;
  g_a.aaStatePath = aaState;
  g_a.mediaPath = aaMedia;
  aa::run(g_a, stopNow);
  char b[200];
  snprintf(b, sizeof b, "adapter: stopped (connections %u, requests %u, replies %u, other service %u, dropped %u, state writes %u; "
           "listening: segments %u, messages %u, repeats %u, gaps %u, junk %u, iDrive %u, other client %u)",
           g_a.st.conns, g_a.st.requests, g_a.st.replies, g_a.st.otherService, g_a.st.dropped, g_a.st.writes,
           g_a.sniffer.segments, g_a.sniffer.messages, g_a.sniffer.repeats, g_a.sniffer.gaps, g_a.sniffer.junk, g_a.st.idrive,
           g_a.st.otherClient);
  logLine(b);
  return 0;
}
