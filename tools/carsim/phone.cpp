// carsim: nbt-aad 데몬의 길안내 부분(진짜 KombiNav: 작업 스레드, Core, J29Display, KombiClient, sloginfo 보기)과 폰 흉내.
// 표준 입력 한 줄에 명령 하나. 폰이 보내는 것은 프로토버프 그대로 navStatusCallback 에 넣는다(aa_session.cpp 가 부르는 곳).
//   status N                     0x8003 (1 안내 중, 2 끝남, 3 다시 찾는 중)
//   step TYPE ROAD [TYPE ROAD]   0x8006 (밑줄은 빈칸, 길 이름은 가짜)
//   pos METERS SECONDS [DEST]    0x8007 (METERS -1 거리 없음, SECONDS -1 초 없음)
//   media song|state=playing     음악 기록 / ui connected|idle   연결 상태 / end  Android Auto 끊김 / quit
#include "cluster/nav_core.hpp"
#include "kombi_nav_test_util.hpp"
#include <fcntl.h>
#include <iostream>
#include <sstream>
#include <unistd.h>
using namespace nbt::kombinav;
using namespace kntest;
extern "C" double carsim_now(void);
static KombiNav g_nav;
static std::string g_ui = "connected", g_media;
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static void rec(const char *path, const std::string &s) {  // main.cpp writeUiRecord / writeMediaRecordLocked: 덮어쓰고 줄이기
  int fd = open(path, O_WRONLY | O_CREAT, 0666);
  if (fd < 0) return;
  if (write(fd, s.data(), s.size()) == (ssize_t)s.size()) { int r = ftruncate(fd, (off_t)s.size()); (void)r; }
  close(fd);
}
static void *ticker(void *) {  // main.cpp 의 상태 기록 (1초마다)
  for (;;) {
    pthread_mutex_lock(&g_mu);
    char b[96];
    snprintf(b, sizeof b, "%-11.11s %10d %d %d %u %u\n", g_ui.c_str(), (int)getpid(), 1, 0, 0u, 0u);
    rec("/dev/shmem/nbt-aad-state", b);
    pthread_mutex_unlock(&g_mu);
    usleep(1000000);
  }
  return 0;
}
static void send(int id, const Bytes &b) { KombiNav::navStatusCallback((uint16_t)id, &b[0], b.size(), &g_nav); }
static std::string sp(std::string s) { for (size_t i = 0; i < s.size(); ++i) if (s[i] == '_') s[i] = ' '; return s; }
int main() {
  setvbuf(stdout, NULL, _IOLBF, 0);
  pthread_t t;
  pthread_create(&t, NULL, ticker, NULL);
  g_nav.start();
  std::string l;
  while (std::getline(std::cin, l)) {
    std::istringstream in(l);
    std::string c;
    in >> c;
    printf("%.2f 폰> %s\n", carsim_now(), l.c_str());
    if (c == "status") { int n = 1; in >> n; send(0x8003, status(n)); }
    else if (c == "step") {
      std::vector<std::pair<int, std::string> > nx;
      int ty; std::string road;
      while (in >> ty >> road) nx.push_back(std::make_pair(ty, road == "-" ? std::string() : sp(road)));
      if (nx.empty()) continue;
      std::pair<int, std::string> f = nx[0];
      nx.erase(nx.begin());
      send(0x8006, navState(f.first, f.second, -1, nx));
    } else if (c == "pos") {
      long m = -1; int s = -1; long dest = 5000;
      in >> m >> s >> dest;
      Bytes d, sd, o, dd, x;
      if (m >= 0) {  // TMAP: 1 km 부터 "1.2" km (단위 2), 그 아래는 m (단위 1)
        char t2[24];
        fInt(d, 1, (uint64_t)m);
        if (m >= 1000) snprintf(t2, sizeof t2, "%ld.%ld", m / 1000, m % 1000 / 100); else snprintf(t2, sizeof t2, "%ld", m);
        fStr(d, 2, t2), fInt(d, 3, m >= 1000 ? 2 : 1);
      }
      fBytes(sd, 1, d);
      if (s >= 0) fInt(sd, 2, s);
      fBytes(o, 1, sd);
      char t3[24];
      snprintf(t3, sizeof t3, "%ld.%ld", dest / 1000, dest % 1000 / 100);
      fInt(x, 1, (uint64_t)dest), fStr(x, 2, t3), fInt(x, 3, 2);
      fBytes(dd, 1, x), fStr(dd, 2, "12:17"), fInt(dd, 3, 400);
      fBytes(o, 2, dd);
      send(0x8007, o);
    } else if (c == "media") {
      std::string s; std::getline(in, s);
      for (size_t i = 0; i < s.size(); ++i) if (s[i] == '|') s[i] = '\n';
      rec("/dev/shmem/nbt-aad-media", s.size() > 1 ? s.substr(1) + "\n" : std::string());
      g_nav.setNowPlaying(s.size() > 1 ? "Song" : "");
    } else if (c == "ui") { std::string s; in >> s; pthread_mutex_lock(&g_mu); g_ui = s; pthread_mutex_unlock(&g_mu); }
    else if (c == "end") g_nav.onSessionEnded();
    else if (c == "quit") break;
  }
  g_nav.stop();
  return 0;
}
