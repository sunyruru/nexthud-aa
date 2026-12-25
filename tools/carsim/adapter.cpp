// carsim: 우리 어댑터 (그 버전의 src/adapter.h 그대로). 소켓은 tools/adapter_host.cpp 의 것, 나머지는 차(src/aa_qnx.cpp)와 같게:
// 파일은 제자리에서 비우고 쓰고(QNX /dev/shmem 에는 rename 이 없다), 경로와 포트도 차의 것.
#define main host_main
#include "adapter_host.cpp"
#undef main
static bool writeInPlace(const char *path, const char *data, unsigned n) {
  int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd < 0) return false;
  bool ok = write(fd, data, n) == (long)n;
  close(fd);
  return ok;
}
int main(int argc, char **argv) {
  signal(SIGPIPE, SIG_IGN);
  if (argc > 1 && !strcmp(argv[1], "kombi")) {  // 계기판 대신: 받은 것을 해석해 자기 상태 파일에 쓴다
    if (!aa::start(g_a, &kOs, 30502, "/dev/shmem/kombi.state")) return 1;
  } else {
    static aa::Os os = kOs;
    os.writeFile = writeInPlace;
    g_slog = "/dev/shmem/sim.slog";
    aa::startRelay(g_a, &os, 30602, 0x7f000001u, 30502, "/dev/shmem/nexthud.state");
    g_a.relay.alivePath = "/dev/shmem/nexthud.alive";
    g_a.relay.releasePath = "/dev/shmem/nexthud.release";
    g_a.aaStatePath = "/dev/shmem/nbt-aad-state";
    g_a.mediaPath = "/dev/shmem/nbt-aad-media";
    g_a.laneOnPath = "/var/opt/hmi/data/rw/carplaymenu/nexthud_aa_lanes";
    g_a.carPath = "/dev/shmem/nexthud.car";
    g_a.car.kmh10 = g_a.car.course = -1;
    g_a.nbtLogPath = "/dev/shmem/nbt-aad.log";
  }
  signal(SIGTERM, onSignal);
  aa::run(g_a, stopNow);
  return 0;
}
