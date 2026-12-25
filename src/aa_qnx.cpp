// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
// Required Notice: Copyright (c) 2026 G30-ID6 - NEXTHUD (https://github.com/G30-ID6/NEXTHUD)
//
// libnexthud-aa.so: the adapter (src/adapter.h) on the head unit (QNX 6.5, ARMv7), built freestanding as NEXTHUD's libraries are
// (no QNX SDK: no crt for a standalone binary). Run as the LD_PRELOAD of a resident program, as NEXTHUD runs its probe:
//   NEXTHUD_AA=1 LD_PRELOAD=/path/libnexthud-aa.so /bin/cat < /dev/null &
// The constructor runs the adapter and never returns while it works, so /bin/cat's own main never runs. Without NEXTHUD_AA=1
// (any other program that picked the library up by mistake) it does nothing.
// It listens (sniff.h): nbt-aad's route guidance on its way to the KOMBI, read from /dev/bpf as nbt-aad reads iDrive's list
// requests (ric_media.cpp BpfSource): read-only, not promiscuous, a kernel filter for TCP to the KOMBI. And it is the relay between
// nbt-aad and the KOMBI (adapter.h): nbt-aad.env points nbt-aad at 127.0.0.1:30602 (plugin/nbt-env.sh).
//   NEXTHUD_AA_KOMBI       the KOMBI's address (default 160.48.199.96, nbt-aad's G30 guidance profile)
//   NEXTHUD_AA_KOMBI_PORT  default 30502
//   NEXTHUD_AA_IF          the interface (default: the one the route to the KOMBI uses, else vlan73)
//   NEXTHUD_AA_PORT        the relay's port on 127.0.0.1 (default 30602)
//   NEXTHUD_AA_STATE  default /dev/shmem/nexthud.state (NEXTHUD reads it)
//   NEXTHUD_AA_LOG    default /dev/shmem/nexthud-aa.log (restarted at 256 KB)
// With NEXTHUD_AA=2 it is the lane reader instead (readLanes below): the adapter starts it that way, once a route needs lanes.
// Its pid goes to /dev/shmem/nexthud-aa.adapter.pid (the installer's uninstall and status: /bin/cat is not a name to look for).
// Sockets come from libsocket by dlopen (as NEXTHUD's kombi.h): QNX 6.5's io-pkt is BSD (sockaddr_in with sin_len, SOL_SOCKET
// 0xffff), and its O_NONBLOCK and MSG_DONTWAIT are 0x80.
// The iDrive-route watch reads `sloginfo -w` on a pipe, spawned as NEXTHUD's rgkombi.cpp does (every buffer spawn() reads 8-byte
// aligned: an odd address there restarted a G30 head unit, NEXTHUD FULL-slim1).
#include "adapter.h"
#include "lanerow.h"

extern "C" {
char *getenv(const char *);
int open(const char *, int, ...);
long write(int, const void *, unsigned long);
long read(int, void *, unsigned long);
int pipe(int *);
int spawn(const char *, int, const int *, const void *, char *const *, char *const *);
int close(int);
int usleep(unsigned);
int fcntl(int, int, ...);
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
void (*signal(int, void (*)(int)))(int);
void _exit(int);
int *__get_errno_ptr(void);
int getpid(void);
int setenv(const char *, const char *, int);
unsigned alarm(unsigned);
int ioctl(int, int, ...);
long lseek(int, long, int);
struct aa_timespec {
  long sec, nsec;
};
int clock_gettime(int, struct aa_timespec *);
}

extern "C" {  // clang's EABI helpers for aligned block copies; QNX's libc.so.3 does not export them (as NEXTHUD's rgkombi.cpp)
void *memcpy(void *, const void *, __SIZE_TYPE__);
void *memset(void *, int, __SIZE_TYPE__);
__attribute__((visibility("hidden"))) void __aeabi_memcpy8(void *d, const void *s, __SIZE_TYPE__ n) { memcpy(d, s, n); }
__attribute__((visibility("hidden"))) void __aeabi_memcpy4(void *d, const void *s, __SIZE_TYPE__ n) { memcpy(d, s, n); }
__attribute__((visibility("hidden"))) void __aeabi_memcpy(void *d, const void *s, __SIZE_TYPE__ n) { memcpy(d, s, n); }
__attribute__((visibility("hidden"))) void __aeabi_memclr8(void *d, __SIZE_TYPE__ n) { memset(d, 0, n); }
__attribute__((visibility("hidden"))) void __aeabi_memclr4(void *d, __SIZE_TYPE__ n) { memset(d, 0, n); }
__attribute__((visibility("hidden"))) void __aeabi_memclr(void *d, __SIZE_TYPE__ n) { memset(d, 0, n); }
}

namespace {

using aa::u8;
using aa::u16;
using aa::u32;

enum {
  kAfInet = 2,
  kSockStream = 1,
  kSolSocket = 0xffff,
  kSoReuseaddr = 0x0004,
  kMsgDontwait = 0x80,
  kNonblock = 0x80,
  kFGetfl = 3,
  kFSetfl = 4,
  kEintr = 4,
  kEagain = 11,  // = EWOULDBLOCK
  kSigpipe = 13,
  kOWronly = 0x0001,
  kOCreat = 0x0100,
  kOTrunc = 0x0200,
  kOAppend = 0x0008,
  kORdonly = 0,
  kSockDgram = 2,
  kSoError = 0x1007,
  kIpprotoTcp = 6,
  kTcpNodelay = 1,
  kEtimedout = 260,
  kLogCap = 256 * 1024
};

struct Sock {
  bool ok;
  int (*socket_)(int, int, int);
  int (*bind_)(int, const void *, unsigned);
  int (*listen_)(int, int);
  int (*accept_)(int, void *, unsigned *);
  long (*send_)(int, const void *, unsigned long, int);
  long (*recv_)(int, void *, unsigned long, int);
  int (*setsockopt_)(int, int, int, const void *, unsigned);
  int (*connect_)(int, const void *, unsigned);
  int (*getsockopt_)(int, int, int, void *, unsigned *);
  int (*getpeername_)(int, void *, unsigned *);
  bool load() {
    if (ok)
      return true;
    void *h = 0;
    alignas(8) static const char *const kLibs[3] = { "libsocket.so.3", "libsocket.so.2", "libsocket.so" };
    for (u32 i = 0; i < 3 && !h; i++)
      h = dlopen(kLibs[i], 0x0002 /* RTLD_NOW */);
    if (!h)
      return false;
    socket_ = (int (*)(int, int, int))dlsym(h, "socket");
    bind_ = (int (*)(int, const void *, unsigned))dlsym(h, "bind");
    listen_ = (int (*)(int, int))dlsym(h, "listen");
    accept_ = (int (*)(int, void *, unsigned *))dlsym(h, "accept");
    send_ = (long (*)(int, const void *, unsigned long, int))dlsym(h, "send");
    recv_ = (long (*)(int, void *, unsigned long, int))dlsym(h, "recv");
    setsockopt_ = (int (*)(int, int, int, const void *, unsigned))dlsym(h, "setsockopt");
    connect_ = (int (*)(int, const void *, unsigned))dlsym(h, "connect");
    getsockopt_ = (int (*)(int, int, int, void *, unsigned *))dlsym(h, "getsockopt");
    getpeername_ = (int (*)(int, void *, unsigned *))dlsym(h, "getpeername");
    ok = socket_ && bind_ && listen_ && accept_ && send_ && recv_ && setsockopt_ && connect_ && getsockopt_ && getpeername_;
    return ok;
  }
};
alignas(8) Sock g_sock;

// The route to the KOMBI (optional: without them the interface is vlan73 or NEXTHUD_AA_IF)
struct IfAddrs {  // BSD struct ifaddrs, 32-bit
  IfAddrs *next;
  char *name;
  unsigned flags;
  u8 *addr, *netmask, *dstaddr;
  void *data;
};
struct Route {
  bool tried, ok;
  int (*connect_)(int, const void *, unsigned);
  int (*getsockname_)(int, void *, unsigned *);
  int (*getifaddrs_)(IfAddrs **);
  void (*freeifaddrs_)(IfAddrs *);
};
alignas(8) Route g_route;

struct alignas(8) Addr {  // BSD sockaddr_in
  u8 len, family;
  u8 port[2];
  u8 ip[4];
  u8 zero[8];
};

alignas(8) const char *g_logPath = "/dev/shmem/nexthud-aa.log";
alignas(8) u32 g_logBytes = 0;

int listenLocal(u16 port) {
  if (!g_sock.load())
    return -1;
  int fd = g_sock.socket_(kAfInet, kSockStream, 0);
  if (fd < 0)
    return -1;
  alignas(8) int one = 1;
  g_sock.setsockopt_(fd, kSolSocket, kSoReuseaddr, &one, sizeof one);
  alignas(8) Addr a;
  memset(&a, 0, sizeof a);
  a.len = sizeof a;
  a.family = kAfInet;
  a.port[0] = (u8)(port >> 8);
  a.port[1] = (u8)port;
  a.ip[0] = 127;
  a.ip[3] = 1;
  if (g_sock.bind_(fd, &a, sizeof a) < 0 || g_sock.listen_(fd, 8) < 0) {
    close(fd);
    return -1;
  }
  fcntl(fd, kFSetfl, fcntl(fd, kFGetfl, 0) | kNonblock);
  return fd;
}
int acceptConn(int lfd) {
  int fd = g_sock.accept_(lfd, 0, 0);
  if (fd >= 0)
    fcntl(fd, kFSetfl, fcntl(fd, kFGetfl, 0) & ~kNonblock);  // replies are blocking sends; reads use MSG_DONTWAIT
  return fd;
}
long recvNow(int fd, void *b, unsigned long n) {
  long r = g_sock.recv_(fd, b, n, kMsgDontwait);
  if (r < 0) {
    int e = *__get_errno_ptr();
    if (e != kEagain && e != kEintr)
      return 0;  // reset or broken: as closed
  }
  return r;
}
bool sendAll(int fd, const void *b, unsigned long n) {
  const u8 *p = (const u8 *)b;
  while (n) {
    long w = g_sock.send_(fd, p, n, 0);
    if (w <= 0)
      return false;
    p += w;
    n -= (unsigned long)w;
  }
  return true;
}
void closeFd(int fd) { close(fd); }
// NEXTHUD's kombi.h connectFd: a non-blocking connect, then getpeername until it is connected (no poll())
int connectTcp(u32 ip, u16 port, u32 ms) {
  if (!g_sock.load())
    return -1;
  int fd = g_sock.socket_(kAfInet, kSockStream, 0);
  if (fd < 0)
    return -1;
  int fl = fcntl(fd, kFGetfl, 0);
  fcntl(fd, kFSetfl, fl | kNonblock);
  alignas(8) Addr a, p;
  memset(&a, 0, sizeof a);
  a.len = sizeof a;
  a.family = kAfInet;
  a.port[0] = (u8)(port >> 8);
  a.port[1] = (u8)port;
  for (u32 i = 0; i < 4; i++)
    a.ip[i] = (u8)(ip >> (24 - 8 * i));
  g_sock.connect_(fd, &a, sizeof a);
  for (u32 t = 0; t <= ms; t += 20) {
    alignas(8) unsigned pl = sizeof p;
    if (g_sock.getpeername_(fd, &p, &pl) == 0) {
      fcntl(fd, kFSetfl, fl & ~kNonblock);
      alignas(8) int one = 1;
      g_sock.setsockopt_(fd, kIpprotoTcp, kTcpNodelay, &one, sizeof one);
      return fd;
    }
    alignas(8) int err = 0;
    alignas(8) unsigned el = sizeof err;
    if (g_sock.getsockopt_(fd, kSolSocket, kSoError, &err, &el) == 0 && err)
      break;
    usleep(20000);
  }
  close(fd);
  return -1;
}
int slogStart() {
  alignas(8) int p[2];
  if (pipe(p) != 0)
    return -1;
  fcntl(p[0], kFSetfl, fcntl(p[0], kFGetfl, 0) | kNonblock);
  alignas(8) int map[3] = { -1, p[1], -1 };  // the child's stdin and stderr closed, stdout the pipe
  alignas(8) static unsigned long long inherit[64];  // struct inheritance, all zero: defaults
  alignas(8) static char a0[] = "sloginfo";
  alignas(8) static char a1[] = "-w";
  alignas(8) static char *const argv[] = { a0, a1, 0 };
  alignas(8) static char e0[] = "PATH=/bin:/usr/bin:/proc/boot";  // no LD_PRELOAD: sloginfo runs without us
  alignas(8) static char *const envp[] = { e0, 0 };
  alignas(8) static const char kP0[] = "/usr/bin/sloginfo", kP1[] = "/bin/sloginfo", kP2[] = "/proc/boot/sloginfo";
  alignas(8) static const char *const kPaths[] = { kP0, kP1, kP2 };
  int pid = -1;
  for (u32 i = 0; i < 3 && pid == -1; i++)
    pid = spawn(kPaths[i], 3, map, inherit, argv, envp);
  close(p[1]);
  if (pid == -1) {
    close(p[0]);
    return -1;
  }
  return p[0];
}
long readNow(int fd, void *b, unsigned long n) {
  long r = read(fd, b, n);
  if (r < 0) {
    int e = *__get_errno_ptr();
    if (e != kEagain && e != kEintr)
      return 0;  // broken: as ended
  }
  return r;  // 0 = sloginfo ended (the pipe's writer closed)
}
u32 nowMs() {
  alignas(8) aa_timespec t;
  clock_gettime(2 /* CLOCK_MONOTONIC */, &t);
  return (u32)t.sec * 1000u + (u32)t.nsec / 1000000u;
}
void sleepMs(u32 ms) { usleep(ms * 1000); }
// The state file is written in place, as NEXTHUD's own writer does (rgkombi.cpp nhWrite, rghook.c rg_file_write: O_TRUNC): QNX's
// /dev/shmem has no rename() (NEXTHUD cpm.cpp v3.1), and NEXTHUD's reader takes no file without its "end" line (it keeps the last
// one and reads again), so a write caught half-way shows nothing wrong.
bool writeFile(const char *path, const char *data, u32 n) {
  int fd = open(path, kOWronly | kOCreat | kOTrunc, 0666);
  if (fd < 0)
    return false;
  bool ok = write(fd, data, n) == (long)n;
  close(fd);
  return ok;
}
void logLine(const char *line) {
  int flags = kOWronly | kOCreat | (g_logBytes > kLogCap ? kOTrunc : kOAppend);
  if (g_logBytes > kLogCap)
    g_logBytes = 0;
  int fd = open(g_logPath, flags, 0666);
  if (fd < 0)
    return;
  alignas(8) char b[300];
  u32 t = nowMs(), n = 0;
  nh::Out o = { b, sizeof b - 2, 0, false };
  nh::putInt(o, (int)(t / 1000u));
  n = o.n;
  b[n++] = ' ';
  for (u32 i = 0; line[i] && n < sizeof b - 2; i++)
    b[n++] = line[i];
  b[n++] = '\n';
  write(fd, b, n);
  close(fd);
  g_logBytes += n;
}
// ---- listening: /dev/bpf (NetBSD's BPF in io-pkt; ioctl numbers as NetBSD's _IOC: in 0x80000000, out 0x40000000, size << 16,
// 'B' << 8, number). Two of them depend on a structure size this build cannot see (no QNX headers): both candidates are
// tried; a number the device does not know is refused, and nothing else happens.
const unsigned kBiocGblen = 0x40044266u, kBiocSblen = 0xC0044266u, kBiocSetf = 0x80084267u, kBiocGdlt = 0x4004426Au,
               kBiocImmediate = 0x80044270u, kBiocSseesent = 0x80044279u;
alignas(8) const unsigned kBiocSetif[2] = { 0x8090426Cu, 0x8020426Cu };      // struct ifreq of 144 (sockaddr_storage) or 32 bytes
alignas(8) const unsigned kBiocSrtimeout[2] = { 0x8008427Au, 0x8008426Du };  // NetBSD 5 number, NetBSD 4 number
const u32 kBpfMax = 131072;
alignas(8) u8 g_bpf[kBpfMax];
alignas(8) u32 g_blen = 0;
alignas(8) char g_ifname[24];
alignas(8) bool g_slowNoted = false;

void logErr(const char *what, int e, const char *part = "adapter: capture: ") {
  alignas(8) char b[160];
  nh::Out o = { b, sizeof b, 0, false };
  nh::put(o, part);
  nh::put(o, what);
  if (e) {
    nh::put(o, " (errno ");
    nh::putInt(o, e);
    nh::put(o, ")");
  }
  b[o.n < sizeof b ? o.n : sizeof b - 1] = 0;
  logLine(b);
}

void copyName(const char *s) {
  u32 i = 0;
  for (; s[i] && i + 1 < sizeof g_ifname; i++)
    g_ifname[i] = s[i];
  g_ifname[i] = 0;
}

// The interface of the local address the route to the KOMBI takes, as nbt-aad's kombiInterface(): a connected UDP socket
// (nothing sent) and getifaddrs.
bool routeIf(u32 ip, u32 port) {
  if (!g_route.tried) {
    g_route.tried = true;
    void *h = 0;
    alignas(8) static const char *const kLibs[3] = { "libsocket.so.3", "libsocket.so.2", "libsocket.so" };
    for (u32 i = 0; i < 3 && !h; i++)
      h = dlopen(kLibs[i], 0x0002);
    if (h) {
      g_route.connect_ = (int (*)(int, const void *, unsigned))dlsym(h, "connect");
      g_route.getsockname_ = (int (*)(int, void *, unsigned *))dlsym(h, "getsockname");
      g_route.getifaddrs_ = (int (*)(IfAddrs **))dlsym(h, "getifaddrs");
      g_route.freeifaddrs_ = (void (*)(IfAddrs *))dlsym(h, "freeifaddrs");
      g_route.ok = g_route.connect_ && g_route.getsockname_ && g_route.getifaddrs_ && g_route.freeifaddrs_;
    }
  }
  if (!g_route.ok || !g_sock.load())
    return false;
  int fd = g_sock.socket_(kAfInet, kSockDgram, 0);
  if (fd < 0)
    return false;
  alignas(8) Addr peer, local;
  memset(&peer, 0, sizeof peer);
  memset(&local, 0, sizeof local);
  peer.len = sizeof peer;
  peer.family = kAfInet;
  peer.port[0] = (u8)(port >> 8);
  peer.port[1] = (u8)port;
  for (u32 i = 0; i < 4; i++)
    peer.ip[i] = (u8)(ip >> (24 - 8 * i));
  alignas(8) unsigned len = sizeof local;
  bool routed = g_route.connect_(fd, &peer, sizeof peer) == 0 && g_route.getsockname_(fd, &local, &len) == 0;
  close(fd);
  alignas(8) IfAddrs *list = 0;
  if (!routed || g_route.getifaddrs_(&list) != 0)
    return false;
  u32 me = kd::be32(local.ip);
  bool found = false;
  for (IfAddrs *q = list; q && !found; q = q->next) {
    if (!q->addr || !q->netmask || !q->name || q->addr[1] != kAfInet || !(q->flags & 1) || (q->flags & 8))
      continue;  // not IPv4, down, or loopback
    u32 a = kd::be32(q->addr + 4), m = kd::be32(q->netmask + 4);
    if (a == me && m && ((ip ^ a) & m) == 0) {
      copyName(q->name);
      found = true;
    }
  }
  g_route.freeifaddrs_(list);
  return found;
}

alignas(8) u32 g_kombiPort = 30502;

int sniffOpen(u32 kombiIp) {
  const char *how = "NEXTHUD_AA_IF";
  const char *env = getenv("NEXTHUD_AA_IF");
  if (env && *env)
    copyName(env);
  else if (routeIf(kombiIp, g_kombiPort))
    how = "the route to the KOMBI";
  else {
    copyName("vlan73");
    how = "no route found: nbt-aad's default";
  }
  int fd = open("/dev/bpf", kORdonly | kNonblock);
  alignas(8) char path[16] = "/dev/bpf0";
  for (u32 i = 0; fd < 0 && i < 8; i++) {
    path[8] = (char)('0' + i);
    fd = open(path, kORdonly | kNonblock);
  }
  if (fd < 0) {
    logErr("no /dev/bpf", *__get_errno_ptr());
    return -1;
  }
  alignas(8) unsigned v = 65536;
  ioctl(fd, (int)kBiocSblen, &v);  // a refusal keeps the device's default size
  alignas(8) char ifr[160];
  memset(ifr, 0, sizeof ifr);
  for (u32 i = 0; g_ifname[i] && i < 15; i++)
    ifr[i] = g_ifname[i];
  int set = -1, e = 0;
  for (u32 i = 0; i < 2 && set < 0; i++) {
    set = ioctl(fd, (int)kBiocSetif[i], ifr);
    if (set < 0)
      e = *__get_errno_ptr();
  }
  if (set < 0) {
    logErr("the interface cannot be attached (BIOCSETIF)", e);
    close(fd);
    return -1;
  }
  v = 0;
  if (ioctl(fd, (int)kBiocGdlt, &v) < 0 || v != 1) {
    logErr(v ? "not an Ethernet interface" : "BIOCGDLT refused", v ? 0 : *__get_errno_ptr());
    close(fd);
    return -1;
  }
  v = 1;
  if (ioctl(fd, (int)kBiocSseesent, &v) < 0)
    logErr("outgoing packets may not be seen (BIOCSSEESENT refused)", *__get_errno_ptr());
  v = 1;
  if (ioctl(fd, (int)kBiocImmediate, &v) < 0) {
    logErr("BIOCIMMEDIATE refused", *__get_errno_ptr());
    close(fd);
    return -1;
  }
  alignas(8) long tv[2] = { 0, 100000 };  // a read waits at most 100 ms, should the non-blocking open be ignored
  for (u32 i = 0; i < 2 && ioctl(fd, (int)kBiocSrtimeout[i], tv) < 0; i++) {
  }
  alignas(8) sn::Insn insns[sn::kFilterLen];
  sn::kombiFilter(kombiIp, insns);
  alignas(8) struct {
    unsigned len;
    sn::Insn *insns;
  } prog = { sn::kFilterLen, insns };
  if (ioctl(fd, (int)kBiocSetf, &prog) < 0) {
    logErr("the packet filter was refused (BIOCSETF)", *__get_errno_ptr());
    close(fd);
    return -1;
  }
  v = 0;
  if (ioctl(fd, (int)kBiocGblen, &v) < 0 || v < 256 || v > kBpfMax) {
    logErr("BIOCGBLEN: no usable buffer size", *__get_errno_ptr());
    close(fd);
    return -1;
  }
  g_blen = v;
  fcntl(fd, kFSetfl, fcntl(fd, kFGetfl, 0) | kNonblock);
  alignas(8) char b[160];
  nh::Out o = { b, sizeof b, 0, false };
  nh::put(o, "adapter: capture on ");
  nh::put(o, g_ifname);
  nh::put(o, " (");
  nh::put(o, how);
  nh::put(o, "), buffer ");
  nh::putInt(o, (int)v);
  b[o.n < sizeof b ? o.n : sizeof b - 1] = 0;
  logLine(b);
  return fd;
}

long sniffRead(int fd, const u8 **records) {
  u32 t0 = nowMs();
  long r = read(fd, g_bpf, g_blen);  // BPF reads take exactly the buffer size
  int e = r < 0 ? *__get_errno_ptr() : 0;
  if (!g_slowNoted && nowMs() - t0 > 2000) {
    g_slowNoted = true;
    logErr("a read waited over 2 s (no non-blocking read on this device)", 0);
  }
  if (r > 0) {
    *records = g_bpf;
    return r;
  }
  if (r == 0 || e == kEagain || e == kEintr || e == kEtimedout)
    return -1;
  logErr("read failed", e);
  return -2;
}

int openRead(const char *path) { return open(path, kORdonly); }
long readSmall(const char *path, char *b, u32 cap) {
  int fd = open(path, kORdonly);
  if (fd < 0)
    return -1;
  long r = read(fd, b, cap);
  close(fd);
  return r;
}

long readMem(int pid, u32 at, void *b, u32 n) {  // read only; the program goes on meanwhile
  alignas(8) char p[32] = "/proc/";
  alignas(8) char d[12];
  u32 k = 6, m = 0;
  for (u32 v = (u32)pid; v && m < sizeof d; v /= 10)
    d[m++] = (char)('0' + v % 10);
  while (m)
    p[k++] = d[--m];
  p[k++] = '/', p[k++] = 'a', p[k++] = 's', p[k] = 0;
  if (at > 0x7fffffffu)
    return -1;
  int fd = open(p, kORdonly);
  if (fd < 0)
    return -1;
  long r = lseek(fd, (long)at, 0) == (long)at ? read(fd, b, n) : -1;
  close(fd);
  return r;
}

// ---- the lanes off the iDrive screen (lanecard.h). The reader is this library in a /bin/cat of its own: a byte on its stdin = look
// once, the answer (lb::Report) on its stdout; stdin closed = the adapter is gone, or wants no more.
alignas(8) int g_laneTo = -1, g_laneFrom = -1;

int lanes(int ask, lb::Report *r) {
  if (!ask && !r) {
    if (g_laneTo >= 0)
      close(g_laneTo), close(g_laneFrom);
    g_laneTo = g_laneFrom = -1;
    return 0;
  }
  if (!ask) {
    long n = readNow(g_laneFrom, r, sizeof *r);
    return n < 0 ? 0 : n == (long)sizeof *r && r->row.n <= kd::kMaxLanes ? 1 : -1;
  }
  if (g_laneTo < 0) {
    alignas(8) int in[2], out[2];
    if (pipe(in) != 0)
      return -1;
    if (pipe(out) != 0) {
      close(in[0]), close(in[1]);
      return -1;
    }
    alignas(8) int map[3] = { in[0], out[1], -1 };
    alignas(8) static unsigned long long inherit[64];
    alignas(8) static char a0[] = "cat";
    alignas(8) static char *const argv[] = { a0, 0 };
    int pid = -1;
    if (setenv("NEXTHUD_AA", "2", 1) == 0) {  // no environment given: the child takes ours, LD_PRELOAD with it
      pid = spawn("/bin/cat", 3, map, inherit, argv, 0);
      setenv("NEXTHUD_AA", "1", 1);
    }
    close(in[0]), close(out[1]);
    if (pid == -1) {
      close(in[1]), close(out[0]);
      return -1;
    }
    fcntl(out[0], kFSetfl, fcntl(out[0], kFGetfl, 0) | kNonblock);
    g_laneTo = in[1], g_laneFrom = out[0];
  }
  return write(g_laneTo, ask == 2 ? "!" : "?", 1) == 1 ? 0 : -1;  // ! = the guidance is a new one
}

// The screen as nbt-aad --screenshot reads it (src/screenshot.cpp; the numbers are its include/screen_video.h, proven on the car)
enum {
  kScDisplayManager = 1 << 3, kScFormat = 14, kScPointer = 34, kScRenderBuffers = 37, kScSize = 40, kScBufferPixels = 5, kScStride = 44,
  kScUsage = 48, kScDisplayCount = 59, kScDisplays = 60, kScRgba8888 = 8, kScRead = 1 << 1 | 1 << 3,
  kMaxW = 1920, kMaxH = 720  // the iDrive screens: 1280 x 480, 1440 x 540 (10.25 inch), 1920 x 720
};
struct Screen {
  int (*create_context)(void **, int);
  int (*context_iv)(void *, int, int *);
  int (*context_pv)(void *, int, void **);
  int (*display_iv)(void *, int, int *);
  int (*create_pixmap)(void **, void *);
  int (*set_pixmap_iv)(void *, int, const int *);
  int (*create_pixmap_buffer)(void *);
  int (*pixmap_pv)(void *, int, void **);
  int (*buffer_iv)(void *, int, int *);
  int (*buffer_pv)(void *, int, void **);
  int (*read_display)(void *, void *, int, const int *, int);
  void *ctx, *pix, *buf, *disp[8], *ptr;
  int stride, w, h;
};
alignas(8) Screen g_scr;
alignas(8) u8 g_lanePic[kMaxW * kMaxH * 4];
alignas(8) char g_scrText[48];  // "screen 1440 x 540"

const char *openScreen(Screen &s) {  // 0 = ready, else what failed
  void *h = dlopen("libscreen.so.1", 2);
  if (!h)
    h = dlopen("libscreen.so", 2);
  if (!h)
    return "no libscreen";
  alignas(8) static const char *const kNames[11] = { "screen_create_context", "screen_get_context_property_iv", "screen_get_context_property_pv",
    "screen_get_display_property_iv", "screen_create_pixmap", "screen_set_pixmap_property_iv", "screen_create_pixmap_buffer",
    "screen_get_pixmap_property_pv", "screen_get_buffer_property_iv", "screen_get_buffer_property_pv", "screen_read_display" };
  void **to = (void **)&s;
  for (u32 i = 0; i < 11; i++)
    if (!(to[i] = dlsym(h, kNames[i])))
      return kNames[i];
  alignas(8) int n = 0, size[2] = { 0, 0 }, format = kScRgba8888, usage = kScRead, got[2] = { 0, 0 };
  if (s.create_context(&s.ctx, kScDisplayManager) != 0)
    return "context";
  if (s.context_iv(s.ctx, kScDisplayCount, &n) != 0 || n < 1 || n > 8 || s.context_pv(s.ctx, kScDisplays, s.disp) != 0)
    return "displays";
  if (s.display_iv(s.disp[0], kScSize, size) != 0)
    return "display 0's size";
  s.w = size[0], s.h = size[1];
  nh::Out o = { g_scrText, sizeof g_scrText, 0, false };
  nh::put(o, "screen ");
  nh::putInt(o, s.w);
  nh::put(o, " x ");
  nh::putInt(o, s.h);
  g_scrText[o.n < sizeof g_scrText ? o.n : sizeof g_scrText - 1] = 0;
  if (s.w < 640 || s.w > kMaxW || s.h < 240 || s.h > kMaxH)
    return g_scrText;
  if (s.create_pixmap(&s.pix, s.ctx) != 0 || s.set_pixmap_iv(s.pix, kScFormat, &format) != 0 || s.set_pixmap_iv(s.pix, kScUsage, &usage) != 0 ||
      s.set_pixmap_iv(s.pix, kScBufferPixels, size) != 0 || s.create_pixmap_buffer(s.pix) != 0 ||
      s.pixmap_pv(s.pix, kScRenderBuffers, &s.buf) != 0)
    return "pixmap";
  if (s.buffer_pv(s.buf, kScPointer, &s.ptr) != 0 || !s.ptr || s.buffer_iv(s.buf, kScStride, &s.stride) != 0 || s.stride < s.w * 4 ||
      s.buffer_iv(s.buf, kScBufferPixels, got) != 0 || got[0] != s.w || got[1] != s.h)
    return "buffer";
  return 0;
}

// For the USB log only (its switch on): a small piece of the screen, in memory, where boot.sh takes it to the stick; tools/lanepics.py shows them.
// No map, no road name, no place. Each kind once for a guidance (readLanes), 100 in all.
alignas(8) u32 g_shotN = 0;
alignas(8) bool g_rowKept = false;
bool usbLog() {
  int on = open("/var/opt/hmi/data/rw/carplaymenu/nexthud_usblog", kORdonly);
  if (on >= 0)
    close(on);
  return on >= 0;
}
void keepPic(const lb::Pic &p, const lb::Box &r, const char *what, u32 now) {
  if (g_shotN == 100)
    return;
  if (!usbLog())
    return;
  int fd = open("/dev/shmem/nexthud-aa-lanes.bin", kOWronly | kOCreat | kOAppend, 0666);
  if (fd < 0)
    return;
  g_shotN++;
  alignas(8) char b[80];
  nh::Out o = { b, sizeof b, 0, false };
  nh::put(o, "LANES ");
  nh::put(o, what);
  nh::put(o, " ");
  nh::putInt(o, (int)(now / 1000));
  nh::put(o, " ");
  nh::putInt(o, (int)(r.x1 - r.x0));
  nh::put(o, " ");
  nh::putInt(o, (int)(r.y1 - r.y0));
  nh::put(o, " ");
  nh::putInt(o, (int)r.x0);
  nh::put(o, " ");
  nh::putInt(o, (int)r.y0);
  nh::put(o, "\n");
  write(fd, b, o.n);
  alignas(8) static u8 line[kMaxW];
  for (u32 y = r.y0; y < r.y1; y++) {
    for (u32 x = r.x0; x < r.x1; x++) {
      const u8 *q = p.at(x, y);
      line[x - r.x0] = (u8)((q[2] & 0xE0) | (q[1] >> 5 << 2) | q[0] >> 6);
    }
    write(fd, line, r.x1 - r.x0);
  }
  close(fd);
}

// No card: a picture of 16 x 16 screen points a dot, to see why (another screen, other colours, another place). No letter can be read in it.
void keepBlur(const lb::Pic &p, u32 now) {
  alignas(8) static u8 px[(kMaxW / 32) * (kMaxH * 3 / 128 + 1) * 4];
  lb::Pic s = { px, p.w >> 4, p.h >> 4, 0, 0, 0 };
  for (u32 i = 0; i < s.w * s.h * 4; i++) {
    u32 sum = 0, c = i & 3, y = lb::udiv(i >> 2, s.w), x = (i >> 2) - y * s.w;
    for (u32 k = 0; k < 256; k++)
      sum += p.at(x * 16 + (k & 15), y * 16 + (k >> 4))[c];
    px[i] = (u8)(sum >> 8);
  }
  lb::Box all = { 0, 0, s.w, s.h };
  keepPic(s, all, "blur", now);
}

// Lanes in another place than the card's top row: where, for the USB log. For now they are only collected, not shown.
void keepArrows(u32 now) {
  alignas(8) static bool noted = false;
  u32 w = (u32)g_scr.w, h = (u32)g_scr.h, t = nowMs();
  for (u32 y = 0; y < h; y++)
    memcpy(g_lanePic + y * w * 4, (const u8 *)g_scr.ptr + y * (u32)g_scr.stride, w * 4);
  lb::Pic all = { g_lanePic, w, h, w, h, 0 };
  alignas(8) lb::Box b = { 0, 0, 0, 0 };
  u32 n = lb::findArrows(all, b);
  if (n)
    keepPic(all, b, "row", now);
  if (!noted) {
    alignas(8) char s[64];
    nh::Out o = { s, sizeof s - 1, 0, false };
    nh::put(o, "looked all over, ms ");
    nh::putInt(o, (int)(nowMs() - t));
    s[o.n] = 0;
    logErr(s, 0, "adapter: lanes from the screen: ");
    noted = true;
  }
  if (n)
    g_rowKept = true;
}

void readLanes() {
  alignas(8) u8 ask[8];
  alignas(8) lb::Report r;
  bool ready = false;
  u32 saw = 99, sawMs = 0, kept = 0, looks = 0;
  while (read(0, ask, 1) == 1) {
    alarm(10);  // stuck in libscreen: SIGALRM ends this process, and the adapter shows no lanes
    u32 t = nowMs();
    const char *bad = ready ? 0 : openScreen(g_scr);
    if (!bad && g_scr.read_display(g_scr.disp[0], g_scr.buf, 0, 0, 0) != 0)
      bad = "screen_read_display";
    if (bad) {
      logErr(bad, *__get_errno_ptr(), "adapter: lanes from the screen: failed: ");
      return;
    }
    if (!ready)
      logErr(g_scrText, 0, "adapter: lanes from the screen: ");
    ready = true;
    lb::Pic pic = { g_lanePic, (u32)g_scr.w >> 1, (u32)g_scr.h >> 2, (u32)g_scr.w, (u32)g_scr.h, 0 };  // where the card's top row is
    lb::Pic card = { g_lanePic, pic.w, (u32)g_scr.h * 3 >> 3, pic.sw, pic.sh, 0 };                      // the whole card
    for (u32 y = 0; y < card.h; y++)
      memcpy(g_lanePic + y * pic.w * 4, (const u8 *)g_scr.ptr + y * (u32)g_scr.stride, pic.w * 4);
    alignas(8) lb::Box row = { 0, 0, 0, 0 }, next;
    r.row.n = 0;
    r.saw = lb::findRow(pic, row);
    card.tone = pic.tone;
    if (r.saw == lb::kUnsure)
      r.saw = lb::readRow(pic, row, r.row);
    if (ask[0] == '!')
      kept = 0, g_rowKept = false;  // a new guidance: its pictures from the next look on, a second later, when the screen shows it too
    else {
      if (!(kept & 1u << r.saw)) {
        if (r.saw == lb::kNoCard)
          keepBlur(card, t);
        else if (r.saw >= lb::kUnsure)
          keepPic(pic, row, r.saw == lb::kRead ? "known" : "unknown", t);
        kept |= 1u << r.saw;
      }
      if (!(kept & 16) && row.y0 && lb::findNext(card, row, next)) {
        keepPic(card, next, "next", t);
        kept |= 16;
      }
    }
    if (r.saw != saw && (saw == 99 || t - sawMs >= 30000)) {  // what it meets, for the log
      alignas(8) static const char *const kSaw[4] = { "no card", "a card without lanes", "lanes it does not know", "lanes read" };
      logErr(kSaw[r.saw], 0, "adapter: lanes from the screen: ");
      saw = r.saw, sawMs = t;
    }
    r.ms = nowMs() - t;
    alarm(0);
    if (write(1, &r, sizeof r) != (long)sizeof r)
      return;
    if (ask[0] != '!' && r.saw != lb::kRead && !g_rowKept && (++looks & 3) == 0 && usbLog())  // after the answer: the HUD does not wait for it
      keepArrows(t);
  }
}

u32 envIp(const char *name, u32 dflt) {
  const char *s = getenv(name);
  if (!s || !*s)
    return dflt;
  u32 ip = 0, part = 0, dots = 0;
  for (; *s; s++) {
    if (*s == '.') {
      if (part > 255)
        return dflt;
      ip = (ip << 8) | part;
      part = 0;
      dots++;
    } else if (*s >= '0' && *s <= '9')
      part = part * 10 + (u32)(*s - '0');
    else
      return dflt;
  }
  return dots == 3 && part <= 255 ? (ip << 8) | part : dflt;
}

u16 envPort(const char *name, u16 dflt) {
  const char *s = getenv(name);
  if (!s || !*s)
    return dflt;
  u32 v = 0;
  for (; *s >= '0' && *s <= '9'; s++)
    v = v * 10 + (u32)(*s - '0');
  return v && v < 65536 ? (u16)v : dflt;
}

alignas(8) const aa::Os kOs = { listenLocal, acceptConn, recvNow, sendAll, closeFd, nowMs, sleepMs, writeFile, logLine,
                                 slogStart, readNow, sniffOpen, sniffRead, readSmall, openRead, connectTcp, lanes, readMem };
alignas(8) aa::Adapter g_a;

}  // namespace

__attribute__((constructor)) static void nexthud_aa_main(void) {
  const char *on = getenv("NEXTHUD_AA");
  if (!on || (on[0] != '1' && on[0] != '2'))
    return;
  const char *lp = getenv("NEXTHUD_AA_LOG");
  if (lp && *lp)
    g_logPath = lp;
  if (on[0] == '2') {
    readLanes();
    _exit(0);
  }
  const char *sp = getenv("NEXTHUD_AA_STATE");
  signal(kSigpipe, (void (*)(int))1 /* SIG_IGN */);  // a reply to a connection nbt-aad just closed, or sloginfo's pipe
  const char *state = sp && *sp ? sp : "/dev/shmem/nexthud.state";
  g_kombiPort = envPort("NEXTHUD_AA_KOMBI_PORT", 30502);
  aa::startRelay(g_a, &kOs, envPort("NEXTHUD_AA_PORT", 30602), envIp("NEXTHUD_AA_KOMBI", 0xA030C760u /* 160.48.199.96 */), g_kombiPort,
                 state);
  g_a.relay.alivePath = "/dev/shmem/nexthud.alive";
  g_a.relay.releasePath = "/dev/shmem/nexthud.release";
  g_a.aaStatePath = "/dev/shmem/nbt-aad-state";
  g_a.mediaPath = "/dev/shmem/nbt-aad-media";
  g_a.laneOnPath = "/var/opt/hmi/data/rw/carplaymenu/nexthud_aa_lanes";  // NEXTHUD settings > NEXTHUD > Beta features
  g_a.carPath = "/dev/shmem/nexthud.car";  // NEXTHUD's CarPlayMenu writes it (patches/nexthud-02-v0.1.0-car-gps.patch adds the GPS)
  g_a.car.kmh10 = g_a.car.course = -1;
  g_a.nbtLogPath = "/dev/shmem/nbt-aad.log";  // nbt-aad's output (its plugin appends it there): the phone's name
  alignas(8) char pb[16];
  nh::Out po = { pb, sizeof pb, 0, false };
  nh::putInt(po, getpid());
  nh::put(po, "\n");
  writeFile("/dev/shmem/nexthud-aa.adapter.pid", pb, po.n);
  aa::run(g_a, 0);
  _exit(0);
}
