// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// The made-up drive (drive_steps.h) through nbt-aad's own J29Display AND its own KombiClient (TCP, one request at a time,
// waiting for each E_OK, the cancel on fresh connections): exactly what nbt-aad would send to a KOMBI at --port.
//   out/drive [--port 30602] [--step-ms 4000] [--label viewer/live/step.txt] [--check out/nexthud.state] [--loop]
// --check: after each step, the adapter's state file must show it (have, type, distance text, road, lanes); exit 1 if not.
// --bmw-slog FILE (the adapter reads FILE as its system log): the iDrive-route step writes its lines there (with --check: bmw=1
// and no route; the next Android Auto route: bmw=0 again).
#include "cluster/j29_client.hpp"
#include "cluster/j29_display.hpp"
#include "nhstate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <string>
#include <vector>
#define DRIVE_STEPS_NAVVIEW
#include "drive_steps.h"

using namespace nbt::kombinav;

namespace {

Graph g_graph(0xC8, 255);
KombiClient *g_client = NULL;
int g_failed = 0;

KombiClient::Result sendFn(void *, const std::vector<Frame> &f, std::string *detail) { return g_client->send(f, detail); }
bool cancelFn(void *, std::string *detail) { return g_client->cancel(g_graph, 0.0, 5.0, NULL, NULL, detail); }
void logFn(const char *line, void *) { printf("  nbt-aad: %s\n", line); }

std::string readFile(const char *path) {
  std::string s;
  FILE *f = fopen(path, "rb");
  if (!f) return s;
  char b[4096];
  size_t n;
  while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
  fclose(f);
  return s;
}
void writeLabel(const char *path, unsigned i, const Step &st) {
  if (!path) return;
  std::string tmp = std::string(path) + ".tmp";
  FILE *f = fopen(tmp.c_str(), "wb");
  if (!f) return;
  fprintf(f, "%u/%u %s\n", i + 1, kDriveSteps, st.label);
  fclose(f);
  rename(tmp.c_str(), path);
}
std::string value(const std::string &state, const char *key) {
  std::string k = std::string("\n") + key + "=", s = "\n" + state;
  size_t p = s.find(k);
  if (p == std::string::npos) return "<none>";
  p += k.size();
  return s.substr(p, s.find('\n', p) - p);
}
void expect(unsigned i, const std::string &state, const char *key, const std::string &want) {
  std::string got = value(state, key);
  if (got == want) return;
  printf("  CHECK FAILED step %u: %s=%s, expected %s\n", i + 1, key, got.c_str(), want.c_str());
  g_failed++;
}
std::string num(int v) {
  char b[16];
  snprintf(b, sizeof b, "%d", v);
  return b;
}
void appendLine(const char *path, const char *line) {
  FILE *f = fopen(path, "ab");
  if (!f) return;
  fprintf(f, "%s\n", line);
  fclose(f);
}
void check(unsigned i, const Step &st, const char *path) {
  std::string s = readFile(path);
  if (s.find("\nend\n") == std::string::npos) {
    printf("  CHECK FAILED step %u: no complete state file at %s\n", i + 1, path);
    g_failed++;
    return;
  }
  if (st.aa_type == -2) {
    expect(i, s, "bmw", "1");
    expect(i, s, "have", "0");
    return;
  }
  expect(i, s, "bmw", "0");
  if (st.aa_type < 0) {
    expect(i, s, "have", "0");
    expect(i, s, "nl", "0");
    return;
  }
  unsigned lanes = 0;
  for (const char *p = st.lanes; *p; p++)
    if (*p != ' ' && (p == st.lanes || p[-1] == ' ')) lanes++;
  expect(i, s, "have", "1");
  expect(i, s, "type", num(nh::maneuverOf(kombiDirection(st.aa_type)).type));
  expect(i, s, "dist_s", st.dist);
  expect(i, s, "road", st.road);
  expect(i, s, "nl", num((int)lanes));
}

}  // namespace

int main(int argc, char **argv) {
  int port = 30602, stepMs = 4000;
  const char *label = NULL, *checkPath = NULL, *bmwSlog = NULL;
  bool loop = false;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--step-ms") && i + 1 < argc) stepMs = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--label") && i + 1 < argc) label = argv[++i];
    else if (!strcmp(argv[i], "--check") && i + 1 < argc) checkPath = argv[++i];
    else if (!strcmp(argv[i], "--loop")) loop = true;
    else if (!strcmp(argv[i], "--bmw-slog") && i + 1 < argc) bmwSlog = argv[++i];
    else {
      fprintf(stderr, "usage: %s [--port N] [--step-ms MS] [--label PATH] [--check STATE [--bmw-slog FILE]] [--loop]\n", argv[0]);
      return 2;
    }
  }
  KombiClient client("127.0.0.1", (uint16_t)port, 3000);
  g_client = &client;
  Link link;
  link.send = sendFn;
  link.cancel = cancelFn;
  link.user = NULL;
  J29Display d(g_graph, link);
  Settings s;
  s.bar_m = 300;
  d.setSettings(s);
  d.setLog(logFn, NULL);
  std::string lastKey;
  bool first = true;
  double now = 0;
  do {
    for (unsigned i = 0; i < kDriveSteps; ++i) {
      const Step &st = kDrive[i];
      printf("step %u/%u: %s\n", i + 1, kDriveSteps, st.label);
      fflush(stdout);
      writeLabel(label, i, st);
      now += stepMs / 1000.0 > 3.5 ? stepMs / 1000.0 : 3.5;  // nbt-aad's own pacing (lane resend 3 s) is in its clock
      if (st.aa_type == -2 && bmwSlog)
        for (unsigned k = 0; k < sizeof kIdriveRouteLines / sizeof kIdriveRouteLines[0]; k++) appendLine(bmwSlog, kIdriveRouteLines[k]);
      driveStep(d, st, now, lastKey, first);
      int wait = stepMs;
      if (checkPath) {
        int settle = 400;  // the adapter writes within 200 ms of a change
        usleep(settle * 1000);
        check(i, st, checkPath);
        wait -= settle;
      }
      if (wait > 0) usleep(wait * 1000);
    }
  } while (loop);
  client.close();
  if (checkPath) printf(g_failed ? "drive: %d check(s) FAILED\n" : "drive: every step shown in the state file\n", g_failed);
  return g_failed ? 1 : 0;
}
