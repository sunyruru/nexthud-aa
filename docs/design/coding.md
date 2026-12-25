# 코딩

## 결론

- iDrive에 Android Auto와 NEXTHUD 메뉴가 뜨려면 헤드유닛 `3000 HMI`에서 `A4A`, `A4A_REMOTE_APPS`(문서에 따라 `A4A_REMOTE_APS`), `REMOTE_HMI`, `TOUCH_COMMAND` 중 **하나 이상**이 aktiv여야 한다. 넷 다 필요한 것은 아니다.
- nbt-aad, NEXTHUD, NbtApps 어디에도 **코딩을 써 주는 코드는 없다.**
- 코딩을 쓰는 기능은 만들지 않는다. 대신 `[2] 상태`가 코딩 여부를 **읽기만 해서** 알려 준다.

## 왜 필요한가

iDrive 화면 프로그램(HmiMain3D)은 시동 때 `Plugins/<이름>/<이름>.manifest`를 모두 불러오는데, 그 앞의 유일한 관문이 `CSpecialAppsHelper`, 곧 위의 네 항목이다.
근거: nbt-aad `milestone-7/rhmiapp/nbt_aad_app.cpp` 4~6행, `readme.md`의 Requirements와 "Menu entry missing", NEXTHUD `src/cpm.cpp`의 `CPM_HUD_ONLY` 설명("without that the HMI never starts it").

| 증상 | 항목 (nbt-aad `coding-requirements.md`) |
|---|---|
| 메뉴가 없음 | 3000 HMI: 위의 네 항목 중 하나. 문서가 권하는 것은 `REMOTE_HMI`, `A4A`, `A4A_REMOTE_APS` |
| 차가 휴대폰을 계속 거부(ServiceRequestError) | 먼저 iDrive 휴대폰 설정에서 Audio 켜기, Apps 끄기. 그래도 안 되면 3002 `A4A_ANDROID`, 3003 `A4A_WIRELESS_ANDROID` |
| WiFi Direct를 쓸 때만 | 3000 HMI: `ENT_MIRACAST`, `WLAN_WIFI_DIRECT` 등 |

## 코딩 여부를 아는 방법 (`tools/unit.sh` status)

iDrive가 플러그인을 불러왔다는 흔적이 있으면 관문을 통과한 것이다. `/dev/shmem`은 메모리라 재시작하면 지워지므로, 흔적은 이번 시동의 것이다.

| 흔적 | 누가 언제 남기나 |
|---|---|
| `/dev/shmem/carplaymenu.log`의 `CarPlayMenu: start` | `libCarPlayMenu.so`가 불릴 때 `applyAtStart()`. 같은 파일에 `boot.sh`도 쓰지만 그 줄은 `CarPlayMenu: boot.sh:`로 시작 |
| `/dev/shmem/nexthud.car` | 같은 플러그인이 차 정보를 받기 시작할 때 |
| `/dev/shmem/nbt-aad-app.log` | nbt-aad의 메뉴 `libNbtAad.so`의 첫 기록. USB 로그를 켜면 USB에 쓰고, 로그를 끄면 없음 |

| 판단 | 조건 |
|---|---|
| 되어 있음 (`there`) | 셋 중 하나라도 있음 |
| 필요 (`missing`) | 셋 다 없는데 어댑터는 실행 중. 어댑터는 iDrive와 상관없이 `boot.sh`가 켜므로, 재시작은 했는데 iDrive만 불러오지 않은 것 |
| 모름 (`not known yet`) | 그 밖. 설치하고 재시작하지 않았거나 아무것도 설치되지 않음 |

한계: 재시작 직후에는 iDrive가 아직 켜지는 중이라 "필요"로 보일 수 있다(화면에서 2분 뒤 다시 보라고 안내). 네 항목 중 무엇이 켜져 있는지는 알 수 없다. 메뉴 파일이 깨져 불리지 않은 경우도 "필요"로 보인다. 실제 차(코딩이 된 차)에서 "되어 있음"은 맞게 나왔다. "필요"가 맞게 나오는지는 가짜 헤드유닛에서만 시험했다.

## 직접 코딩하는 기능을 만들지 않는 이유

- **찾아본 곳:** nbt-aad·NEXTHUD·NbtApps의 소스 전체, 배포된 nbt-aad·NEXTHUD 실행 파일의 문자열, 공개 검색. NBT EVO 코딩을 쓰는 공개 소스는 찾지 못했다(없다는 증명은 아님).
- **있는 것:** NEXTHUD `src/reboot.c`에 헤드유닛 재시작용 진단 통신(HSFZ, TCP 6801, ECU 0x63)이 있다. nbt-aad는 코딩 문제로 보이면 안내만 하고(`src/bluetooth_manager.cpp`, `src/status_hint.hpp`), NbtApps는 `/var/opt/conn/pss_config.cfg`의 `#Coded is:` 줄을 읽어 진단에 남긴다.
- **없는 것:** 네 항목이 코딩 데이터의 몇 번째 바이트인지. 이 배치는 헤드유닛 소프트웨어 버전마다 다를 수 있다. 쓰기에 필요한 인증 절차도 확인하지 못했다.
- **위험:** 틀린 자리에 쓰면 다른 기능이 바뀌고, 차마다 되돌릴 원본 값이 다르다.

CarPlay 활성화(유료 기능 코드)를 우회하는 것은 하지 않는다.

앱이 없는 사람의 방법(안내서 1장): BimmerCode 전문가 모드, E-Sys(ENET 케이블), 코딩 업체.
