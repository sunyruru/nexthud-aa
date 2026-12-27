# nbt-aad (안드로이드 오토)

공식 배포: https://github.com/Sq00ky/Supra-iDrive6-Android-Auto. 우리는 고치지 않고 그대로 쓴다. 소스 구성은 [nbt-aad-code.md](nbt-aad-code.md).

## 폴더

| | 손으로 설치 | NbtApps로 설치 |
|---|---|---|
| 프로그램 | `/opt/aa` | `/var/opt/nbtapp/apps/com.github.sq00ky.android-auto` |
| 설정 | `/var/opt/aa` | `/var/opt/nbtapp/data/com.github.sq00ky.android-auto` |
| `nbt-aad.env` | `/opt/aa` | 설정 폴더 |

두 곳에 다 있으면 nbt-aad의 iDrive 메뉴는 NbtApps 쪽을 쓴다. 우리 설치(`tools/unit.sh`), 상태 보기(`tools/install.ps1`), 시동 때의 점검(`plugin/nbt-env.sh`)도 같은 순서로 찾는다. 2026-12-23에 세 경우(손, NbtApps, 둘 다)의 설치·상태·제거를 가짜 헤드유닛에서 시험했다(`tests/test_install_pc.sh`). 실제 차는 NbtApps 설치로 확인했다.

근거: `milestone-7/src/nbt_paths.hpp`. 손 설치의 iDrive 메뉴는 `/opt/hmi/ID5/data/ro/Plugins/NbtAad`.

## NEXTHUD에 필요한 설정

| iDrive 설정 (Settings > Cluster & HUD) | 파일 | 값 |
|---|---|---|
| Show navigation in HUD/gauge cluster | `kombi-nav` | 있으면 켜짐 |
| Cluster map profile | `/var/opt/aa/kombi-video` | 없거나 `off`여야 함. 다른 값이면 지도가 길안내를 가져가 화살표가 오지 않음 |

`nbt-aad.env`에 `NBT_KOMBI_NAV_HOST`나 `_PORT`가 있으면 길안내가 그 주소로 간다. NEXTHUD-AA는 이것으로 길안내를 받는다(`127.0.0.1:30602`). 이 파일은 nbt-aad가 시작할 때만 읽으므로 바꾼 뒤 재시작이 필요하다.

## 실행 중에 읽는 파일

| 파일 | 내용 |
|---|---|
| `/dev/shmem/nbt-aad-state` | `idle`, `connecting`, `connected`와 pid |
| `/dev/shmem/nbt-aad-media` | `state=`, `song=`, `artist=` 등 |
| `/dev/shmem/nbt-aad.log`, `nbt-aad-app.log` | 본체와 iDrive 메뉴의 기록 |

## 제거

**공식 전체 제거 프로그램은 없다.** `readme.md`의 "Turning things off / uninstalling"에 있는 것:

| 방법 | 결과 |
|---|---|
| Settings > Diagnostics > Uninstall PF Rules, 또는 `nbt-aad --pf-uninstall` | 방화벽 규칙을 `pf.bak`으로 되돌림 |
| `NbtAad` 메뉴 폴더를 지우고 재시작 | iDrive 메뉴가 없어짐 |
| `touch /opt/aa/app.disable` | 메뉴만 숨김 |

- NbtApps로 설치했으면 휴대폰 NbtApps 앱의 패키지 화면에 Uninstall이 있다(NbtApps `CHANGELOG.md`). 손으로 설치한 것도 찾아서 지울 수 있다고 한다(`headunit/INSTALL.md`의 Remove that app).
- 순서: NEXTHUD-AA를 먼저 지운다. nbt-aad만 지우면 NEXTHUD-AA는 받을 길안내가 없어 HUD를 열지 않는다.
- `[5] 제거`에 "안드로이드 오토도 제거"를 넣는 것은 새 기능이라 하지 않았다.

확인: 소스와 문서를 읽었다. **실제 차에서 제거해 보지는 않았다.**
