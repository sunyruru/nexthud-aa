# 구조: 안드로이드 오토 길안내가 HUD까지 가는 길

## 결론

```
휴대폰 ─ 안드로이드 오토 ─> nbt-aad ─ 127.0.0.1:30602 ─> libnexthud-aa.so (어댑터, 중계)
                                                          │            │
                                        상태 파일(항상)   │            │ NEXTHUD가 꺼져 있을 때만
                                 /dev/shmem/nhaa.state v            v
                                          NEXTHUD ─> HUD 277×160    계기판(KOMBI) ─> nbt-aad의 원래 화살표
```

사용자용 그림: [how-it-works.png](../img/how-it-works.png) (`tools/howto_pic.py`로 그림), README "어떻게 동작하나요?"의 흐름도(mermaid).

nbt-aad 프로그램은 고치지 않는다. `nbt-aad.env`의 두 줄로 길안내가 어댑터를 거치게 하고, 어댑터가 NEXTHUD의 상태 파일로 바꾼다. NEXTHUD는 CarPlay 때와 똑같이 그린다.

계기판의 길안내 자리는 하나라 nbt-aad와 NEXTHUD가 함께 쓸 수 없다. 그래서 원본이 CarPlay에서 하던 대로 **NEXTHUD가 켜진 동안에는 넘기지 않고, 꺼지면 넘긴다.**

| NEXTHUD | HUD | 계기판의 nbt-aad 화살표·곡 제목·시계 |
|---|---|---|
| 켜짐 | NEXTHUD 그림 | 나오지 않음 |
| 꺼짐(메뉴, `[4]`, 프로그램이 멈춤) | nbt-aad의 원래 화살표 | 나옴(끈 뒤 길어야 10초쯤) |

## 각 부분

| 부분 | 내용 | 소스 |
|---|---|---|
| 중계 | `127.0.0.1:30602`에서 nbt-aad의 연결을 받아 바로 E_OK로 답함. NEXTHUD가 살아 있으면(`/dev/shmem/nhaa.alive`가 10초 안에 갱신) 계기판에 넘기지 않음. 마지막 경로 시작·회전·거리를 기억했다가 NEXTHUD가 비키면 그것부터 보냄. 계기판이 답하지 않으면 10초 간격으로 다시 연결 | `src/relay.h`, `src/adapter.h` |
| 설정 두 줄 | `NBT_KOMBI_NAV_HOST=127.0.0.1`, `NBT_KOMBI_NAV_PORT=30602`. 설치할 때와 시동 때마다 확인해 넣고, 제거·비상 복구·안전 모드·0.1로 되돌릴 때 뺌. 사용자가 쓰던 같은 이름의 줄은 보관했다가 돌려줌 | `plugin/nbt-env.sh` |
| 듣기(순정 내비) | `160.48.199.96:30502`로 가는 TCP 중 서비스 `0xB006`. 클라이언트 `0x7E01`이 nbt-aad, `0x0001`이 순정 내비. 인터페이스는 계기판으로 가는 길의 것, 모르면 `vlan73` | `src/sniff.h`, `src/aa_qnx.cpp` |
| 해석 | 방향, 거리, 막대, 도로명, 차로(최대 8개), 경로 상태 | `src/kombidec.h` |
| 화면의 차로 | 앱이 차로를 주지 않으면 1초에 한 번 iDrive 화면에서 읽음(TMAP). 0.2.9부터 베타라 메뉴에서 켜야 함(`nexthud_aa_lanes`). 따로 도는 프로그램이라 멈춰도 나머지는 그대로. [lane-guidance.md](lane-guidance.md) | `src/lanecard.h`, `src/lanenet.c`, `src/adapter.h`, `src/aa_qnx.cpp` |
| 쓰기 | `key=value` 줄의 상태 파일. 방향 번호를 NEXTHUD의 회전 번호로 바꿈(`maneuverOf`). 방향 0(시계·곡 제목 줄)은 경로가 아님. `gen`은 NEXTHUD가 멈췄다 돌아왔을 때 올려 경로 시작을 다시 보내게 함 | `src/nhstate.h` |
| 순정 내비 양보 | `sloginfo -w`에서 순정 경로 시작·끝을 보고 `bmw=1`. NEXTHUD가 닫히고 순정 화살표가 나옴 | `src/routewatch.h` |
| 실행 | `NEXTHUD_AA=1 LD_PRELOAD=libnexthud-aa.so /bin/cat`. `boot.sh`가 켜고, 끝나면 3초 뒤 다시(횟수 제한 없음, 10번 뒤부터 30초) | `tools/package.sh` |

## 시간

| 값 | 뜻 |
|---|---|
| 1초 | 상태 파일을 다시 쓰는 간격. nbt-aad 연결 상태(`/dev/shmem/nbt-aad-state`)와 곡 정보를 읽는 간격 |
| 0.1초 | 묶음으로 오는 변경이 멈춘 뒤 쓰기까지(반쪽 그림 방지) |
| 120초 | 소식 없는 경로를 버림(안드로이드 오토가 연결되어 있으면 버리지 않고 숨김) |
| P 10초, 또는 표시된 회전을 50 m 지나도록 소식 없음 | 화살표를 숨김(`pollHide`, 0.2.3). 경로는 그대로 갖고 있고, P가 아닐 때 새 신호가 오면 다시 보임 |
| 10초 | NEXTHUD가 멈춘 것으로 보고 nbt-aad에 HUD를 돌려주는 시간. 정상으로 끄면 바로 |
| 15초 | 상태 파일이 갱신되지 않으면 NEXTHUD가 HUD를 닫음(순정으로) |
| 1초, 10 km/h | 진행 방향 계산 간격과 최소 속도. 그 아래에서는 마지막 방향 유지 |

## CarPlay에서 오던 값을 어디서 받나

| 값 | CarPlay | 지금 |
|---|---|---|
| 속도 | 아이폰으로 가는 GPS 문장 | 차 속도(`nexthud.car`의 `cspeed`) |
| 위치 | 같음 | 차 GPS(CDS `navigation.GPSPosition`, `patches/nexthud-02-v0.1.0-car-gps.patch`) |
| 진행 방향 | 같음 | 1초 동안 움직인 방향으로 계산 |
| 토크·마력 단위 | 쓰지 않음 | 차의 설정(CDS `vehicle.units`, 0.2.9). [trackview.md](trackview.md) |
| 곡·가수 | 아이폰 | `/dev/shmem/nbt-aad-media` |
| 인사 문구 이름 | 아이폰 이름 | nbt-aad 로그의 블루투스 연결 줄 |
| 순정 경고 글 | 계기판 신호 | 같음(순정 내비의 `0x0D`) |

### 받지 못하는 값

**도착, 회전교차로 출구 번호.** 계기판으로 가는 신호에 없다. 목적지까지 거리와 시간은 0.6.3부터 nbt-aad의 메모리에서 읽는다([units-and-info.md](units-and-info.md)). 출구 번호는 nbt-aad 안에는 있다(`src/cluster/nav_msg.hpp`의 `exit_number`). 꺼내려면 nbt-aad를 고쳐 다시 빌드해야 하는데, ARMv7용 QNX SDP 6.5와 라이선스가 없어 보류했다.

기능별 비교는 [기능명세서](../NEXTHUD-기능명세서.xlsx)의 "기능 리뷰", "입력 데이터" 시트에 있다.

## 버린 방법

| 방법 | 버린 이유 |
|---|---|
| `nbt-aad.env`로 전부 돌리고 넘기지 않기 (0.1.0) | HUD를 꺼도 계기판의 화살표·곡 제목·시계가 없음 |
| 듣기만 하기 (0.1.1~0.1.32) | nbt-aad가 HUD 자리를 도로 가져감. 첫 차량 시험에서 확인 |
| nbt-aad를 고쳐 직접 내보내기 | 위의 QNX SDP 문제 |

알려진 부작용: nbt-aad의 "Native Functionality Media Controls Restore"를 쓰는 차에서는 계기판의 곡 목록이 나오지 않을 수 있다. 그 기능(`ric_media.cpp`)도 같은 주소 설정(`NBT_KOMBI_NAV_HOST`)을 본다. 처음에는 꺼져 있고, "Use Native Audio instead of Bluetooth"를 켜면 늘 함께 켜진다(`nbt_aad_app.cpp`의 `onLciMediaToggle`). 차에서 확인하지는 않았다. 사용자용 설명은 [설치 안내의 FAQ](../install-ko.md#자주-묻는-질문)에 있다.

확인한 방법: `tests/test_relay.cpp`(가짜 계기판과 시계: 끔, 켬, 돌려주기, 계기판 없음·무응답·거절·끊김, 안내 중 재시작), `tools/host.sh it`(nbt-aad의 실제 전송 코드로 TCP 왕복). 실제 차에서는 0.2.2 주행에서 HUD가 NEXTHUD로 유지됐다. NEXTHUD를 껐을 때 nbt-aad 화살표가 돌아오는지는 아직 보지 못했다.
