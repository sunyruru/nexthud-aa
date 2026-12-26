# 시험

차에는 아무것도 보내지 않고 PC에서 모두 돌린다. 전체: WSL에서 `bash tools/check.sh`.

| 시험 | 확인하는 것 |
|---|---|
| `tools/host.sh test`, `it` | nbt-aad의 실제 전송 코드 → 해석 → 상태 파일 |
| `tests/test_relay.cpp` (`host.sh test`에 포함) | HUD 자리 양보: 넘기기, 막기, 돌려주기, 계기판이 답하지 않는 경우 |
| `tests/test_lanecard.cpp`, `test_lanereader.cpp` (`host.sh test`에 포함. 베타 스위치는 `test_relay.cpp`) | 화면에서 TMAP 차로 읽기: 녹색 카드의 차로 줄 찾기, 모르는 모양 거르기, USB용 저장 한 번, 읽기 프로그램의 실패와 멈춤 |
| `tests/test_sections.cpp` (`package.sh`에 포함) | 구간단속 300곳을 처음부터 끝까지 달려, 제 끝까지 유지되고 끝나면 꺼지는지. 평균속도와 색, 카메라 경고가 시작되는 거리(1 km, 500 m) |
| `tests/test_defaults.py` (`package.sh`에 포함) | 설정의 처음 값이 메뉴와 HUD에서 같은지, 고르는 메뉴의 맨 위가 처음 값인지. 화면에 어떻게 나오는지는 보지 않는다 |
| `tests/test_env.sh` | `nbt-aad.env`에 두 줄 넣고 빼기, 사용자 줄 보존, 읽기 전용 디스크 |
| `tests/test_boot.sh` | `boot.sh`가 어댑터를 켜고, 재시동과 강제 종료 뒤 다시 켜지고, NEXTHUD 원본 시험도 통과 |
| `tests/test_install.sh` | 설치, 상태(코딩 판단 포함), 실패 시 되돌리기, 제거 |
| `tests/test_harsh.sh` | 읽기 전용 디스크, 공간 없음, 연결 끊김, 강제 종료, nbt-aad 함께 설치, CarPlay용 교체 |
| `tests/test_update.sh` | iDrive 메뉴의 USB 업데이트와 되돌리기 |
| `tests/test_install_pc.sh`, `test_install_win.ps1`, `test_nbt_win.ps1` | 노트북 쪽 설치 프로그램, nbt-aad 받기 |
| `tests/test_lang.py`, `test_install_lang.ps1` | 언어팩이 프로그램을 바꾸지 못하는지, 영문 설치 프로그램에 한글이 남지 않는지 ([languages.md](languages.md)) |

안내서와 README의 화면 그림(`docs/img/guide-*.png`: 주행 모드, 테마와 길안내, 숫자 폰트, 기어 표시, M TrackView): `tools/sim.sh` 뒤에 `python tools/samples.py`. 화면이 바뀌는 버전마다 다시 찍는다. 그림마다 이름 아래에 테마, 주행 모드, 처음 값과 다른 설정이 저절로 적힌다. 사용자가 같은 화면을 만들어 볼 수 있게, 손으로 찍은 그림과 릴리즈 노트에도 똑같이 적는다.

## 드물게 실패하던 것

| 문제 | 재현 | 고친 뒤 |
|---|---|---|
| 쓰기 가능으로 바꾼 직후 끊기면 디스크가 쓰기 가능으로 남음 | 98번 중 33번 | 98번 중 0번 |
| 잠금을 만든 직후 끊기면 잠금이 남음 | 82번 중 14번 | 198번 중 0번 |

`tests/test_update.sh`의 "v2 again"이 한 번 실패했다(2026-12-23, 0.2.7). 제품이 아니라 시험 PC 탓이다. WSL이 막 켜졌을 때 시계가 약 5분 앞서 있다가 시험 도중 뒤로 맞춰져, 날짜로 이름을 붙이는 백업의 순서가 바뀌었다(`journalctl -b -u systemd-timesyncd`). 따로 세 번, 전체로 한 번 더 돌려 모두 통과. 같은 일은 헤드유닛의 시계가 뒤로 갈 때도 생길 수 있다. 그때 "이전 버전으로 되돌리기"가 더 오래된 백업을 고를 수 있다(이 메뉴는 0.2.3부터 숨김).

## 실제 차에서 확인하지 못한 것

2026-12-23에 설치, 코딩 판단, 길안내 해석, HUD 열기는 됐다. 남은 것:

- NEXTHUD를 끄면 nbt-aad 화살표가 돌아오는지(HUD가 NEXTHUD로 유지되는 것은 0.2.2 주행에서 됐다)
- NEXTHUD가 켜진 동안 계기판에 무엇이 보이는지
- 대기 상태에서 깨어난 뒤의 동작, 오래 주행할 때의 안정성([restart-risk.md](restart-risk.md))
- 1.9.133보다 낮은 nbt-aad와의 동작
- 실제 CarPlay용 NEXTHUD를 바꾸고 되돌리기
- 다른 `169.254.x.x` 주소 찾기
- 0.2.7: 막대와 작은 숫자가 유리에서 보이는지, 그리는 속도([gauges.md](gauges.md)), 10.25인치 화면에서 차로가 읽히는지(0.2.9부터는 베타 기능에서 켜야 함. [lane-guidance.md](lane-guidance.md))
- 0.2.8: 달릴 때 토크 값의 크기(시동만 건 상태에서는 토크와 RPM이 들어오는 것을 진단 기록으로 확인), 6500 rpm의 깜빡임과 토크 줄의 작은 글씨가 유리에서 보이는지([trackview.md](trackview.md))
- 0.2.9: "베타 기능" 메뉴와 스위치, 이 차의 `vehicle.units` 번호([trackview.md](trackview.md)), HUD 설정을 바꿨을 때 계기판 칸으로 바뀌며 RPM이 숨는지([on-cluster.md](on-cluster.md)), 스포츠 화면의 색과 작은 단위가 유리에서 보이는지
- 0.2.10: 유턴, 로터리, 플로팅 화살표가 잘리지 않고 온전한지([gauges.md](gauges.md))
- 0.2.11: 새 메뉴 세 가지(사이버펑크 하위 테마, 길 색, 거리의싸움꾼)의 이름과 선택, 낮에 잘 보이는지, 헤드유닛의 부담([cyberpunk.md](cyberpunk.md), [road-color.md](road-color.md), [dot-theme.md](dot-theme.md)), 유턴과 회전교차로 화살표의 이음새([arrow-seams.md](arrow-seams.md)), 순정 선이 RPM 숫자 7이나 기어 글자와 겹치는지([hud-area.md](hud-area.md)), 교차로를 돌 때 곁길 카메라 경고가 뜨지 않는지([camera-turn.md](camera-turn.md))
- 0.2.12: 새 설치 화면(멈춰 있는 단계, 첫 그림)이 차에서 쓰는 노트북에서 제대로 나오는지, 헤드유닛 재시작(설치 뒤의 질문, 메뉴 `[7]`)이 실제로 되는지. HUD 그림은 0.2.11과 같음
- 0.3.0: iDrive의 "업데이트 · 관리"가 보이고 안내 두 줄이 잘리지 않는지, 차가 USB를 찾는지, 단계 안내가 HUD에 나오는지, 스스로 재시작하는지, 켜진 뒤 "업데이트 완료"가 나오는지([usb-update.md](usb-update.md)). 0.3.0을 노트북으로 설치한 뒤 같은 0.3.0을 USB로 한 번 더 설치해 보면 모두 확인된다
- 0.3.1: "HUD 테마"의 순서, 고른 테마의 하위 테마 줄만 보이는지, 화면을 연 채로 테마를 바꾸면 바로 바뀌는지 아니면 나갔다 들어와야 하는지, 클로즈업의 길 색([theme-menu.md](theme-menu.md))
- 0.4.0: 앞서가는 차가 유리에서 보이는지(특히 낮), 실제 앞차와 겹칠 때 헷갈리지 않는지, 차가 도는 만큼 늦지 않게 따라 도는지([turn-arrows.md](turn-arrows.md)). "USB에 로그 저장"을 켜면 USB에 `NEXTHUD_LOG`가 생기는지, 끄면 "USB 빼도 됩니다"가 나오는지([logging.md](logging.md))
- 0.5.0(아이콘): 높이 15픽셀 아이콘이 유리에서 읽히는지, 고속도로 출구에서 "출구" 아이콘이 나오는지, 구간단속이 끝까지 남고 남은 거리가 맞는지
- 0.5.0(네온 차): 어두운 파란 차가 낮에 유리에서 보이는지, 뒷모습의 주황 깜빡이 띠가 눈에 띄는지, 평소의 후미등과 브레이크를 밟은 후미등이 구별되는지, 헤드유닛의 부담([cyberpunk.md](cyberpunk.md))
- 0.5.0(새 정보): 고도가 이 차에서 오는지(온도와 주행 가능 거리는 나옴). 1분에 받는 횟수가 줄었는지(`carplaymenu.log`).
- 0.6.1: 좁아진 단위가 유리에서 읽히는지, 과속 카메라 글이 움직이지 않는지, 세 줄무늬와 흰색 정보 글자가 낮에 보이는지, `nexthud-aa.log`에 `the phone's messages`가 적히는지(적히면 회전이 몇 개인지).
- 0.6.4: 윈도우 사용자 이름이 한글인 노트북에서 비밀번호를 묻지 않고 연결되는지(PC 시험은 `tests/test_login_win.ps1`).
- 0.6.3: 목적지에 가까워질수록 남은 거리가 맞게 줄어드는지, 60 m 안에서 도착 그림이, 안내가 끝난 뒤 인사말이 나오는지(`arriving, m left`, `left when the route ended, m`). USB 로그와 베타 "티맵 차로 표시"를 켜고 달린 뒤 `nexthud-aa-lanes.bin`에 그림이 있는지, `looked all over, ms`가 얼마인지.
- 0.6.2: 단위가 유리에서 읽히는지, 정차 중에 지나가는 빛이 거슬리지 않는지, 기록에 `nexthud-aa 0.6.2`가 적히는지, 연속 회전이 있는 길에서 `the phone's messages: turns`가 2가 되는지.
- 0.5.2: G 미터의 점이 평소 주행에서 잘 움직이는지. 기어 표시를 바꾼 뒤 막대가 바닥에 머무는 증상이 다시 나오는지(나오면 USB 기록).
- 0.5.1(M TrackView의 G 미터): 회전 300 m 앞에서 원 옆에 방향, 거리, 도로 이름이 나오고, 지나면 "좌우, 앞뒤"로 돌아오는지. 작아진 기어와 G 숫자가 읽히는지.
- 0.5.0(G 미터): 가속할 때 점이 아래로, 왼쪽으로 돌 때 점이 어느 쪽으로 가는지. 보라가 낮에 보이는지.
- 0.5.0(측후방): USB 기록의 `most.txt`에 C19가 있고, 거울 불이 켜질 때 바뀌는지.

## 차에 가까운 통합 시뮬레이션 (2026-12-24)

`tools/carsim/run.sh -v work`(WSL, root)는 휴대폰 신호, nbt-aad, 어댑터, 메뉴, NEXTHUD의 진짜 코드를 따로 도는 프로그램으로 이어서 돌리고, 길안내나 후진 화면이 있어야 할 때 있는지 본다. 약 1분. `-v`를 빼면 0.3.0으로 돈다. 쓰는 법, 찾은 것, 차와 다른 점은 [sim-gaps.md](sim-gaps.md).
