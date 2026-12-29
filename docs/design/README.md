# 설계·분석 문서

조사하고 판단한 것을 나중에 찾아볼 수 있게 모은 곳입니다. 지금 모습과 그 까닭만 적습니다. 사용자용 글은 [설치 안내](../install-ko.md)와 [기능 설명서](../features-ko.md)입니다.

| 궁금한 것 | 문서 |
|---|---|
| **지금 디자인**: 화면마다 지금 모습, 아직 시안인 것 (디자인을 볼 때 여기부터) | [current.md](current.md) |
| 어느 차까지 되나: 다른 G바디, F바디 6WB·6WA, iDrive 7. G30과 무엇이 다른가 | [compatibility.md](compatibility.md) |
| 카플레이용 NEXTHUD와 함께 쓸 수 있나, 무엇이 겹치나, 파일만 손으로 복사하면 | [coexist.md](coexist.md) |
| 0.7.0에서 메뉴와 폴더를 NextHUD-카플레이에서 떼어낸 방법, 옛 버전에서 올라가기, HUD를 서로 비키는 규칙 | [menu-split.md](menu-split.md) |
| 안드로이드 오토 길안내가 어떻게 HUD까지 가나, 왜 이 방식인가 | [architecture.md](architecture.md) |
| CarPlay에서는 되는데 안드로이드 오토에서 안 되는 것과 이유 | [architecture.md](architecture.md) "받지 못하는 값", [기능명세서](../NEXTHUD-기능명세서.xlsx) |
| 코딩이 왜 필요한가, 직접 할 수 있나, 코딩됐는지 어떻게 아나 | [coding.md](coding.md) |
| 설치 프로그램이 하는 일, 점검이 왜 이만큼인가, 되돌리기 | [installer.md](installer.md) |
| 헤드유닛 주소, SSH, 읽기 전용 디스크, 차에서 겪은 오류 | [head-unit.md](head-unit.md) |
| 고른 테마에 맞는 메뉴만 보이게 할 수 있나, 테마 순서 (0.3.1) | [theme-menu.md](theme-menu.md) |
| 플로팅 길안내의 앞서가는 차와 세 줄무늬, 차로가 있을 때, 회전 뒤 직진으로 이어지기 | [turn-arrows.md](turn-arrows.md) |
| 로그가 어디에 쌓이고 저장 공간을 채울 수 있나, "USB에 로그 저장" 체크 (0.4.0) | [logging.md](logging.md) |
| iDrive 메뉴의 USB 업데이트: 되는 것, USB의 폴더 모양, 중간에 끊기면, HUD 안내 | [usb-update.md](usb-update.md) |
| nbt-aad의 폴더, 설정 파일, 업데이트, 제거 방법 | [nbt-aad.md](nbt-aad.md) |
| nbt-aad 소스의 구성과 빌드 | [nbt-aad-code.md](nbt-aad-code.md) |
| NEXTHUD에서 바꾼 것과 보관한 것 | [patches/README.md](../../patches/README.md) |
| 주행 중 재기동 위험, 재기동 뒤 복구, 주행 뒤 로그 모으기 | [restart-risk.md](restart-risk.md) |
| HUD에서 그릴 수 있는 영역, 차에서 글자가 흐려지는 자리(사진으로 잼), 순정 속도·제한속도·크루즈 숫자의 폰트를 바꿀 수 있나 | [hud-area.md](hud-area.md) |
| 우리 그림이 계기판의 RPM 자리로 옮겨 갈 때 RPM 숨기기 | [on-cluster.md](on-cluster.md) |
| 차로 안내: TMAP 차로를 화면에서 읽기(베타 기능, 처음에는 꺼짐), 다음 차로 함께 보여 주기, 화면이나 휴대폰에서 차로를 따 오는 방법, Cluster+ 참고 그림 | [lane-guidance.md](lane-guidance.md) |
| **하늘지도 (GTA)**: 위에서 본 실제 도로 지도. 배치, 확대, 분기점 점, 길을 놓쳤을 때, 그리는 부담 | [sky-map.md](sky-map.md) |
| **안심주행 사용(0.7.2)**: 목적지 없이 달릴 때의 차선, 단속과 구간 표시, 핸들 값. AR 화면에서 참고할 것. 안심주행 음악 표시(Beta), 길 움직임의 부담 | [free-drive.md](free-drive.md) |
| **안심주행 실제 도로(0.7.2 시험)**: 차를 길에 얹는 방법, 전국 도로를 3.5 MB로 줄인 방법, 업데이트 때의 주의, 터널 표시 연구, 복잡한 길이 읽기 쉬운지 | [road-map.md](road-map.md) |
| **길안내 화면의 실제 도로와 추천 차로**: 끝 차로를 고르는 규칙, 전국의 특이한 갈림 수, 틀릴 수 있는 곳 | [route-real-road.md](route-real-road.md) |
| **중앙버스전용차로**에서 좌회전 추천 차로, 버스 차로 자료, 빠진 곳 | [bus-lane.md](bus-lane.md) |
| 카카오내비와 네이버 지도: 안드로이드 오토 화면에서 차로가 나오는 자리와 색, 네이버 지도부터 하는 까닭 | [navi-apps.md](navi-apps.md) |
| 티맵 EDC SDK: 차로와 다음 안내를 휴대폰의 티맵에서 값으로 받는 공식 길, 요금과 조건 | [tmap-edc.md](tmap-edc.md) |
| 기본 테마의 앞모습 차를 빛으로 꾸미기(형광등 아래로 등장, 켜짐, 터널, 도시, 깜빡이와 후미등), 주행모드별 색과 리듬, 맑은 낮, 그리는 부담, 버린 새 윤곽선, 같은 빛의 클로즈업 테마 | [front-car.md](front-car.md) |
| 단위 글씨(작게, 숫자 색의 90% 톤), 오른쪽 위 위치 맞추기와 예외, 화면 정보와 경고 메뉴 합치기, '남은 거리 · 주행거리', 숫자 폰트 "Saira 얇게"와 좁힌 폭 | [units-and-info.md](units-and-info.md) |
| **옆 차 표시(측후방 경고)(0.7.2 시험)**: 사이드미러 경고등을 읽는 방법, 그림과 움직임, 차량 정보가 오지 않으면 다시 요청 | [side-car.md](side-car.md) |
| 차에 가까운 통합 시뮬레이션(`tools/carsim/run.sh`)과 그 허점 | [sim-gaps.md](sim-gaps.md) |
| 설정을 바꾸다가 길안내가 사라짐: 원인과 고친 것 | [parked-route.md](parked-route.md) |
| 도착: 신호 없이 남은 거리로 아는 방법, 모든 화면을 차와 핀으로 통일 | [arrival.md](arrival.md) |
| iDrive 정보 화면: 버전과 만든 사람 | [about-page.md](about-page.md) |
| 회전한 뒤 0m로 몇 초 머무는 까닭과 고친 방법 | [zero-hold.md](zero-hold.md) |
| 왼쪽 남은 거리 막대와 RPM 게이지, 기어 하나만 표시: 가로와 세로(0.2.7) | [gauges.md](gauges.md) |
| 카드형 길안내: 선 하나로 나눈 화면, 자리마다 나오는 것, 색 | [cards.md](cards.md) |
| M TrackView의 토크 줄, 커지는 RPM 숫자, 테마를 바꿀 때 안내 글. SPORT 글자는 그림인가. 현재 토크, 마력, 차의 단위 설정. 스포츠 화면, 최근 1분의 기록 | [trackview.md](trackview.md) |
| 시험 방법과 아직 확인하지 못한 것 | [testing.md](testing.md) |
| 사이버펑크 하위 테마(A 네온 기본, B 야간 도시, C 번개, D 홀로그램), 네온 차의 램프와 바닥 조명, 메뉴와 설정 값, 색마다 낮에 보이는 정도, 그리는 부담, 새 불꽃과 홀로그램 | [cyberpunk.md](cyberpunk.md) |
| 유턴·회전교차로 화살표가 조각나 보이던 원인과 고친 방법, 작은 기호의 삐죽한 점 | [arrow-seams.md](arrow-seams.md) |
| 커브를 돌 때 카메라 경고 숫자가 빠르게 바뀌는 원인과 고친 방법 | [camera-turn.md](camera-turn.md) |
| 구간단속 평균속도의 계산과 색, 1 km 앞 카메라 알림의 조건 (0.5.1) | [section-average.md](section-average.md) |
| 기본 테마의 길 색 메뉴(Sky와 여섯 가지 색), 색 값과 바꾸는 방법 | [road-color.md](road-color.md) |
| 차종별 차 그림(5, 7, 6GT, X3, X4): 그리는 방법, 코드, 새 차를 넣는 법 | [car-models.md](car-models.md) |
| '거리의싸움꾼' 도트 테마: 화면, 10초마다 부서지는 순서, 만든 방법 | [dot-theme.md](dot-theme.md) |
| 다국어: 지금 되는 것과 안 되는 것, 언어팩(`lang/`)으로 나누는 제안, 언어 고르기 | [languages.md](languages.md) |
| 더 가져올 수 있는 길안내 정보: 안드로이드 오토에서 안 쓰는 값, 순정 내비의 차로와 교차로. **활용 방법과 추천 차례**, 두 내비를 함께 켤 때, 휴대폰 배터리 | [nav-info.md](nav-info.md) |
| 차 음소거와 휴대폰 배터리 표시: 들을 신호, 기록하는 방법, 차에서 해 볼 것 | [mute-battery.md](mute-battery.md) |
| 교차로 모양 그리기: 공개 도로 자료 비교, 안내하는 교차로를 찾는 방법과 차례 | [junction-shape.md](junction-shape.md) |
| 다음 안내(두 번째 회전)가 안 나오는 까닭과 받는 방법 | [next-guidance.md](next-guidance.md) |
| HUD 그림이 옆으로 밀리는 증상: 사진에서 잰 것, 껐다 켜면 풀리는 까닭 | [picture-shift.md](picture-shift.md) |
| 신호등의 색과 남은 시간을 HUD에 보여 줄 수 있나: 화면에서 읽기, 자료 모으기 | [traffic-light.md](traffic-light.md) |
| **안내는 살아 있는데 HUD만 꺼질 때**: 순정 내비가 자리를 가져가는 세 경우와 되찾는 법, 회전 앞에서 HUD 프로그램이 끝나던 것 | [hud-lost.md](hud-lost.md) |
| 아직 보여 주지 않는 차 정보: 타이어, 문, 진단이나 휴대폰이 있어야 하는 것. **0.5.0에 넣은 온도, 연료, 고도, G 미터.** 측후방 경고가 되는가. 받는 횟수와 부담 | [car-info.md](car-info.md) |

## 규칙

- 설계나 분석을 하면 **그 작업을 끝내기 전에** 여기에 적는다. "안 된다", "없다"는 결론도 적는다.
- 새로 조사하기 전에 여기부터 찾는다. 같은 주제는 새 파일을 만들지 않고 그 문서를 고친다. 새 문서는 위 표에 넣는다.
- 화면을 바꾸면 [current.md](current.md)를 고치고 `tools/sim.sh`와 `tools/samples.py`를 돌려 그림을 새로 뽑는다. 다른 문서의 시안 그림은 그때의 기록이라 지금과 다를 수 있다.
- 적을 것: **결론 / 근거(파일, 버전이나 커밋) / 확인한 방법 / 확인하지 못한 것**. 추측은 추측이라고 적는다.
- 적지 않을 것: 헤드유닛 비밀번호, 차대번호, 휴대폰·블루투스 주소, BMW 펌웨어 내용.

기준 버전(따로 적지 않은 경우): NEXTHUD `dc5f680`(v1.3. 0.2.1부터 패키지는 v1.4 `5902ece` + v1.5의 버그 수정. 지금 패키지는 0.7.1. 0.5.3과 0.6.0은 따로 배포하지 않고 0.6.1에 함께 넣었다), nbt-aad v1.9.133, 2026-12-23.
