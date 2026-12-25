// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// The made-up drive shared by tools/scenario.cpp (viewer/scenario.js) and tools/drive.cpp (over TCP to the adapter).
// Every road name here is invented.
#pragma once

struct Step {
  int ms;              // when, from the start (scenario.cpp)
  const char *label;   // what happens (Korean, for the viewer)
  int aa_type;         // Android Auto Maneuver.Type; -1 = the route ends (nbt-aad clears); -2 = an iDrive route starts in the
                       // system log (nbt-aad stops sending, no cancel)
  const char *road;
  const char *dist;    // the phone's text
  int aa_unit;         // 1 m, 2 km
  int metres;
  const char *lanes;   // AA lane shapes left to right, "*" = the lane to take, "+" joins two directions; "" none
};

// AA Maneuver.Type: 5 slight left, 7/8 left/right, 11 U-turn left, 14 on-ramp slight right, 22 off-ramp slight right,
// 25 fork left, 39 destination. Lane shapes: 1 straight, 4/5 left/right, 8 U-turn left.
const Step kDrive[] = {
  { 0, "경로 시작: 800 m 앞 우회전", 8, "테헤란로", "800", 1, 800, "" },
  { 3000, "거리 갱신 500 m", 8, "테헤란로", "500", 1, 500, "" },
  { 6000, "300 m: 차로 안내가 들어옴 (맨 오른쪽 차로)", 8, "테헤란로", "300", 1, 300, "1 1 1 5*" },
  { 9000, "100 m", 8, "테헤란로", "100", 1, 100, "1 1 1 5*" },
  { 12000, "다음 안내: 1.2 km 앞 좌회전", 7, "강남대로", "1.2", 2, 1200, "" },
  { 15000, "200 m: 좌회전 차로 두 개", 7, "강남대로", "200", 1, 200, "4* 4* 1 1" },
  { 18000, "2.5 km 앞 고속도로 진입 (오른쪽)", 14, "경부고속도로", "2.5", 2, 2500, "" },
  { 21000, "700 m 앞 왼쪽 갈림길", 25, "서울외곽순환", "700", 1, 700, "4* 1 1+5" },
  { 24000, "1.5 km 앞 출구 (오른쪽)", 22, "판교 IC", "1.5", 2, 1500, "" },
  { 27000, "300 m 앞 약간 왼쪽", 5, "판교역로", "300", 1, 300, "" },
  { 30000, "150 m 앞 유턴", 11, "판교역로", "150", 1, 150, "8* 1 1" },
  { 33000, "50 m 앞 목적지", 39, "", "50", 1, 50, "" },
  { 36000, "경로 끝: nbt-aad가 취소를 보냄", -1, "", "", 0, 0, "" },
  { 39000, "BMW 순정 내비가 경로 안내 시작 (iDrive): HUD를 순정에 양보", -2, "", "", 0, 0, "" },
  { 42000, "새 안드로이드 오토 경로: 다시 NEXTHUD", 8, "테헤란로", "800", 1, 800, "" },
};
// what the system log shows when an iDrive route starts (NBT-AAD's and NEXTHUD's watch, routewatch.h)
const char *const kIdriveRouteLines[] = { "Jan 01 00:00:00.000 NavNBTEvoController: RouteGuidanceStarted",
                                          "Jan 01 00:00:00.100 MapViewer: NaviRouteVisibleInMap sourceHandle = 12",
                                          "Jan 01 00:00:01.100 MapViewer: disable route: routeId 11" };  // the old preview: not the end
const unsigned kDriveSteps = sizeof kDrive / sizeof kDrive[0];

#ifdef DRIVE_STEPS_NAVVIEW
// a step as nbt-aad's NavView (cluster/nav_msg.hpp)
inline std::vector<nbt::kombinav::AaLane> driveLanes(const char *spec) {
  std::vector<nbt::kombinav::AaLane> v;
  for (const char *p = spec; *p;) {
    while (*p == ' ') p++;
    if (!*p) break;
    nbt::kombinav::AaLane l;
    while (*p && *p != ' ') {
      int s = *p++ - '0';
      bool h = *p == '*';
      if (h) p++;
      l.push_back(nbt::kombinav::LaneDirection(s, h));
      if (*p == '+') p++;
    }
    v.push_back(l);
  }
  return v;
}
inline nbt::kombinav::NavView driveView(const Step &st) {
  nbt::kombinav::NavView v;
  v.aa_type = st.aa_type;
  v.road = st.road;
  v.dist_text = st.dist;
  v.aa_unit = st.aa_unit;
  v.has_step_m = true;
  v.step_m = st.metres;
  v.lanes = driveLanes(st.lanes);
  return v;
}
// as nbt-aad's nav_core.cpp: a new maneuver, or J29Display::sameManeuver() = "draw it again", gets the maneuver block;
// anything else a distance update
inline void driveStep(nbt::kombinav::J29Display &d, const Step &st, double now, std::string &lastKey, bool &first) {
  if (st.aa_type == -2)  // nbt-aad yields: stops writing, no cancel (nav_core.cpp yieldToFactory); its next route starts afresh
    return;
  if (st.aa_type < 0) {
    std::string detail;
    d.clear(&detail);
    lastKey.clear();
    first = true;
    return;
  }
  nbt::kombinav::NavView v = driveView(st);
  std::string key = std::string(st.road) + "|" + (char)('0' + st.aa_type);
  bool isNew = key != lastKey;
  bool redraw = !isNew && d.sameManeuver(v, now);
  if (isNew || redraw)
    d.showManeuver(v, now, isNew, first);
  else
    d.updateDistance(v, now);
  d.keepUp(v, now);
  first = false;
  lastKey = key;
}
#endif
