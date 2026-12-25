# 우리 그림이 계기판에 나올 때

2026-12-23. iDrive의 HUD 설정이 "안정적 설정"이면 우리가 HUD에 그리는 그림이 계기판의 RPM 자리로 옮겨 간다. 거기서는 RPM 게이지가 뜻이 없다.

## 결론

- **알아낼 수 있다.** 계기판은 그림 칸을 내줄 때 어느 칸인지 알려 준다: selection 0은 HUD(277x160), 1은 계기판(620x313). NEXTHUD가 이미 이 알림을 읽고 답한다.
- 계기판 칸이면 저장된 설정은 두고 **RPM이 나오는 것을 모두 숨긴다**: 기어 표시(기어, RPM 막대, 거리 막대), 스포츠 모드의 토크·RPM 화면, M TrackView 게이지. 트랙뷰는 그동안 기본 테마로 보인다. 길안내, 노래, 시계, 과속 경고는 그대로다.
- HUD로 돌아오면 2초 안에 다시 나온다.

![위 두 줄은 HUD, 아래 두 줄은 계기판](img/on-cluster.png)

## 근거

- `pip.h`의 `DisplaySink`(서비스 `0xB009`, 알림 `0x8001`), nbt-aad `src/cluster/video/README.md`의 "HUD selection and automatic recovery"(G30에서 HUD 지도를 켜고 끌 때 selection이 바뀜).
- `nexthud.h`의 `drain()`이 열려 있는 동안 바뀐 selection을 `g_ss.sink`에 적고 그림은 계속 보낸다. 설정을 읽을 때(2초마다) 이 값을 본다.

## 확인하지 못한 것

- "안정적 설정"일 때 이 차가 selection 1을 보내는지. 받은 진단 기록에는 바뀐 예가 없다. 차에서 바꿔 보고 `[6] 진단 저장`을 하면 `newDisplaySink again: instrument display`와 `shown in the cluster: gauges as if off`가 남는다.
- **시동을 걸 때부터 계기판 칸이면 NEXTHUD는 열지 않고 10초마다 다시 시도한다**(원본의 규칙, `openAll`). 이때는 우리 그림이 계기판에도 나오지 않을 것이다. 바꾸지 않았다.

그림 엔진으로 확인: 열 가지 화면에서 RPM만 사라지고 나머지는 남음. 시뮬레이터의 "그림이 계기판에 나옴"으로 다시 볼 수 있다.
