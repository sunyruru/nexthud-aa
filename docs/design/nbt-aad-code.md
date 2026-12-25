# nbt-aad 1단계 분석 (2026-12-21)

대상: https://github.com/Sq00ky/Supra-iDrive6-Android-Auto (clone: `repos/nbt-aad`, 커밋 e9da216 = v1.9.133 / rhmiapp-108, 2026-12-15)
프로젝트를 시작할 때의 분석이다. 그 뒤에 정한 방식은 [architecture.md](architecture.md)에 있다. 패키지는 지금도 공식 nbt-aad를 고치지 않고 쓴다.

## 개요
- NBT EVO(iDrive 6) 헤드유닛 안에서 도는 무선 Android Auto 데몬(`/opt/aa/nbt-aad`) + iDrive 앱(`NbtAad`, RHMI).
- 설치하려면 헤드유닛 SSH 접근, ENET 케이블, 코딩 변경(REMOTE_HMI, A4A 등)이 필요하다. 헤드유닛에 파일을 쓴다.
- 라이선스: PolyForm Noncommercial 1.0.0. 비상업 개인 연구·수정·fork는 허용, 판매 금지. 배포 시 `Required Notice:` 줄과 라이선스 유지 필요.

## 언어
- C++ (gnu++0x = C++11, GCC 4.4.2/qcc): .cpp 256, .hpp 231, .h 10 → 약 13.2만 줄
- Python 30개(약 5천 줄): 테스트 일부, RHMI DB 생성(`rhmiapp/make_db.py`), 패키징(`tools/nbtpkg`)
- protobuf 정의 4개(`proto/`), RHMI XML, 셸 스크립트
- `milestone-7/lib/`에 미리 빌드된 .so 6개(liba2i_client, libscreen, libssl, libcrypto 등) 포함

## 빌드
- 타깃: QNX Neutrino 6.5, ARMv7LE(Cortex-A15). 컴파일러 `qcc -Vgcc_ntoarmv7le_cpp`.
- 정식 빌드 = `milestone-7/Makefile` (CMakeLists.txt는 소스 목록 동기화용, QNX 빌드는 Makefile).
  - `make all` → `nbt-aad`, `rhmiapp/libNbtAad.so`, `plugin/libhmiaad.so`, `build/cluster/unified/kombi-player` 등
  - Windows용 QNX SDP 호스트(cmd.exe)도 Makefile이 지원(mkdir 분기).
- `build.sh`: Docker 이미지 `qnx650-sdk` + `QNX_LICENSE_DIR`(QNX 라이선스 파일) 필요. 이미지는 직접 마련해야 한다.
- README는 QNX Momentics를 archive.org에서 받으라고 하지만 비공식 출처다. 우리 원칙(타인 펌웨어·도구 입수처를 싣지 않음)에 걸리므로 따르지 않는다.
- 호스트 테스트: `make check` (Linux g++ + OpenSSL + pthread, `-DNBT_HOST_TEST`). 테스트 파일 약 170개.
  HUD 관련: `make check-cluster-video`(=`check-g30`), `make -C tests hud-preview`(HUD 그림 미리보기).
  Windows에서는 WSL 같은 Linux 환경이 필요할 것으로 보인다(아직 실행 안 함).
- CI(`.github/workflows/nbtpkg.yml`)는 빌드하지 않고 릴리스 패키징만 한다.

## HUD/KOMBI 관련 코드 (milestone-7)
| 위치 | 내용 |
|---|---|
| `src/cluster/README.md` | 클러스터 출력 구조 개요 |
| `src/cluster/profiles/g30.hpp` | **G30 검증 프로필**(NBT EVO 007.039.008): 800×480 백킹, 클러스터 620×313, HUD 277×160(DisplaySink selection 0), 클러스터 IP 160.48.199.96, Guidance 포트 30502, DisplaySink 30503, vlan73 |
| `src/cluster/profiles/guidance.hpp` | BMW.IC.Guidance 엔드포인트(J29/G30 공통, handle 0xC8) |
| `src/cluster/j29_client/display/graph*` | SOME/IP 턴 안내(화살표) 클라이언트, J29에서 캡처한 그래프 템플릿 |
| `src/cluster/nav_core.*`, `nav_msg.hpp` | 내비 메시지·상태 머신 |
| `src/cluster/video/` | AA 클러스터용 2번째 H.264 스트림 → 하드웨어 디코드 → PiP 표시(`kombi-player`). `bridge.cpp`(데몬 쪽), `player.cpp`(디코더 쪽), `picture_priority.hpp`, `media_card.hpp`, `temps_card.hpp` |
| `src/cluster/hud_terminal.*`, `hud6wa_*`, `hudterm*`, `hud_*` | F 시리즈용 MOST HUDTerminal(FB 82/00) 전송·6WA 레이아웃·아이콘 |
| `src/cluster/ric_*` | J29 클러스터 목록(곡 목록) |
| `src/most/` | MOST 클라이언트·메시지·라우터 |
| `src/car/engine_temps*.hpp` | MOST에서 냉각수·오일(05/00 fkt CB8, raw-48), 외기온(71/00 fkt 256, raw*0.5-40) 읽기 |
| `rhmiapp/cds_parse.hpp` | iDrive 앱이 구독하는 CDS 속성 텍스트 파서 |
| `docs/cluster-picture.md`, `docs/hud-*.md` | 클러스터 그림 우선순위 5단계, HUD 그림 문서 |
| `src/nbt_env.hpp` | `NBT_CLUSTER`(기본 j29), `NBT_KOMBI_*`, `NBT_HUD_*` 환경 설정 |

## 우리 차(G30 2018, 6WB, HUD)에 해당하는 경로
- G 시리즈 클러스터는 이더넷(SOME/IP)이라 "BMW G30" Cluster map profile 경로가 해당된다. F 시리즈 "6WB HUD" 프로필(MOST)은 해당되지 않는다.
- G30 프로필은 클러스터 620×313과 HUD 277×160을 둘 다 정의한다. README상 G30 클러스터는 실차 캡처 기반이고, G30 HUD는 캡처 트레이스 근거가 있다. 우리 차 펌웨어 버전과 같은지는 확인 전이다.
- 지원 차종 표에 G30 2017(NBTevo_Y23236I), G31 2017·2018이 있다.

## 설계 문서 원칙과 충돌하는 점
- 설치는 헤드유닛 쓰기(SSH, 파일 복사, 코딩)다. 설계 문서의 "3단계는 읽기만" 원칙과 맞지 않는다.
- 저장소에 헤드유닛 유래로 보이는 .so가 들어 있다. 우리 매뉴얼에는 링크만 두고 복사하지 않는다.
