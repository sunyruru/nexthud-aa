# nexthud-aa

**갤럭시 같은 안드로이드 폰의 길안내를 BMW G30 앞 유리 HUD에 그림으로 띄웁니다.** 티맵, 카카오내비, 네이버 지도 같은 앱으로 길안내를 켜면 회전 화살표, 회전까지의 거리, 길 이름이 HUD에 나옵니다. 아이폰은 없어도 됩니다.

**이 프로그램은 nbt-aad의 HUD 확장팩, NextHUD-안드로이드오토입니다.** 줄여서 NEXTHUD-AA라고 쓰고, 설치 화면에도 그렇게 나옵니다. nbt-aad와는 다른 프로그램이고, nbt-aad를 설치한 차에 추가로 설치합니다.

| | nbt-aad (본체) | NextHUD-안드로이드오토 (NEXTHUD-AA, 확장팩, 이 프로그램) |
|---|---|---|
| 하는 일 | 차에서 안드로이드 오토를 켜 줌 | 안드로이드 오토의 길안내를 HUD에 그림으로 그려 줌 |
| 바뀌는 곳 | iDrive 화면 | 앞 유리 HUD |
| 혼자서 되나요? | 됩니다. HUD에는 기본 화살표가 나옵니다 | 안 됩니다. nbt-aad가 있어야 합니다 |

nbt-aad가 아직 없으면 설치할 때 함께 설치합니다. 이미 있으면 지우지 말고 그대로 두세요. 확장팩만 제거하면 nbt-aad는 그대로 남습니다.

**무료입니다. 판매와 유료 설치는 금지합니다** ([자세히](#라이선스)).

**원본 주소: <https://github.com/sunyruru/nexthud-aa>** 이 주소와 제가 올린 커뮤니티(Naver Cafe, [BMW 코딩 배움터](https://cafe.naver.com/codingbmw)) 글에서만 배포합니다. 다른 곳에서 받은 파일은 제가 만든 것인지 알 수 없습니다.

![기어 표시별 화면](docs/img/guide-gauges.png)

PC에서 그린 예시 그림입니다. 그림 속 차로는 베타 기능을 켜야 나오고, 지금은 티맵만 됩니다.

## 내 차에 맞나요?

아래가 **모두 맞으면** 됩니다.

- **BMW 5시리즈 G30** (대략 2017년부터 2019년 6월까지 만든 차)
- 앞 유리에 **순정 HUD**가 나온다
- **계기판이 디지털**이다 (바늘까지 화면으로 나옴)
- **iDrive 6**이다 (화면이 타일 모양이면 iDrive 7이라 안 됩니다)
- iDrive에 **카플레이 메뉴**가 있다 (안드로이드 오토가 카플레이용 Wi-Fi를 빌려 씁니다)
- 무선 안드로이드 오토가 되는 **안드로이드 폰**이 있다

**F바디는 iDrive 6이라도 안 됩니다.** 아이폰을 쓰는 G30은 [NextHUD-카플레이(충남||불나방 님)](https://github.com/G30-ID6/NEXTHUD)를 쓰세요.

<details>
<summary><b>다른 차는 되나요? (눌러서 펼치기)</b></summary>

| 내 차 | 이 프로그램 |
|---|:---:|
| G30, iDrive 6, 디지털 계기판, 순정 HUD | **O** |
| G12, G01(X3), G02(X4) (iDrive 6, 순정 HUD) | **O** |
| G31, G32, G11 (iDrive 6, 순정 HUD)<br>아날로그 계기판 G30 | **△** |
| F바디 6WA | **X** |
| F바디 6WB | **X** |
| iDrive 7 이상 | **X** |
| iDrive 5 이하, Entry EVO, MINI, 순정 HUD가 없는 차 | **X** |

O 됩니다. △ 될 수도 있지만 아직 확인한 차가 없습니다. X 안 됩니다. F바디와 iDrive 7은 HUD에 그림을 보내는 길이나 차 안의 컴퓨터가 달라서, 설치해도 나오지 않습니다.

</details>

<details>
<summary><b>내 차는 F바디인가요, G바디인가요? (눌러서 펼치기)</b></summary>

계기판 모양으로는 가리기 어려우니 모델과 만든 때로 보세요. 연도는 대략입니다.

| 모델 | F바디 (안 됨) | G바디, iDrive 6 (대상) | iDrive 7 (안 됨) |
|---|---|---|---|
| 5시리즈 | F10: 2016년까지 | **G30, G31: 2017~2019년 6월** | 2019년 7월부터 |
| 6시리즈 GT | 없음 | G32: 2017년부터 | 늦게 나온 차 |
| 7시리즈 | F01, F02: 2015년까지 | G11, G12: 2019년 초까지 | 2019년 3월부터 |
| X3 | F25: 2017년까지 | G01: 2017년 말부터 | 늦게 나온 차 |
| X4 | F26: 2018년까지 | G02: 2018년부터 | 늦게 나온 차 |
| 3시리즈 | F30, F31, F34: 2019년 초까지 | 없음 | G20: 2019년부터 |
| X5, X6 | F15, F16: 2018~2019년까지 | 없음 | G05, G06 |
| 1, 2, 4시리즈, X1, X2 | 대부분 F바디 | 없음 | 그 뒤에 나온 차 |

6시리즈 GT, X3, X4는 iDrive 7로 바뀐 때를 확인하지 못했습니다. 화면이 타일 모양이면 iDrive 7입니다.

</details>

## 어떤 프로그램을 설치해야 하나요?

내 차와 휴대폰을 따라가서 나온 **번호**를 그림 아래 표에서 찾으세요. 파란색이 이 프로그램(**NextHUD-안드로이드오토**, 줄여서 NextHUD-AA)이고, 주황색은 설치 전에 아래 주의를 읽어야 하는 경우입니다.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 22, "rankSpacing": 30}}}%%
flowchart LR
  CAR{"내 차는?"}
  CAR -->|"G30 등 G바디<br/>iDrive 6, 순정 HUD"| GP{"길안내<br/>휴대폰은?"}
  CAR -->|"F바디<br/>(NBT EVO)"| FP{"휴대폰과<br/>계기판은?"}
  CAR -->|"iDrive 7 이상"| MGU["⑩ <b>MGU Store App</b> 설치"]

  GP -->|"안드로이드"| A1["① <b>NextHUD-<br/>안드로이드오토</b> 설치<br/>(nbt-aad도 함께)"]
  GP -->|"안드로이드인데<br/>NextHUD-카플레이가<br/>깔려 있음"| A2["② <b>NextHUD-<br/>안드로이드오토</b> 0.7 이상<br/>설치 (카플레이용은 그대로)"]
  GP -->|"아이폰"| I1["③ <b>NextHUD-카플레이</b><br/>설치"]
  GP -->|"아이폰인데<br/>NextHUD-<br/>안드로이드오토가<br/>깔려 있음"| I2["④ NextHUD-AA를 0.7<br/>이상으로 올린 뒤<br/><b>NextHUD-카플레이</b> 설치"]
  GP -->|"둘 다 씀"| ONE["⑤ <b>둘 다 설치</b><br/>연결한 휴대폰의<br/>길안내가 나옴"]

  FP -->|"안드로이드<br/>6WA"| F1["⑥ <b>nbt-aad</b>만 설치<br/>HUD에 기본 화살표"]
  FP -->|"안드로이드<br/>F10, 6WB"| F4["⑦ <b>F10 NBT NEXT</b><br/>카페에 공개"]
  FP -->|"안드로이드<br/>그 밖의 6WB"| F2["⑧ <b>nbt-aad</b>만 설치<br/>HUD 안내는 안 됨"]
  FP -->|"아이폰<br/>6WA, 6WB"| F3["⑨ <b>CarPlay Advanced 6WB</b><br/>6WA의 HUD 그림은 시험판"]

  classDef ours fill:#0b5cad,stroke:#7db8f0,color:#ffffff
  classDef other fill:#3d4450,stroke:#9aa4b2,color:#ffffff
  classDef warn fill:#8a4b00,stroke:#f0b26b,color:#ffffff
  class A1 ours
  class I1,F1,F2,F3,F4,MGU other
  class A2,I2,ONE warn
```

### 번호별로 가는 곳

| 번호 | 내 상황 | 가는 곳 | 알아 둘 것 |
|:---:|---|---|---|
| **①** | G30, 안드로이드 | **NextHUD-AA 설치 안내** (링크 1) | nbt-aad가 없으면 함께 설치합니다. 이미 있으면 그대로 둡니다 |
| **②** | G30, 안드로이드. NextHUD-카플레이가 깔려 있음 | 먼저 아래 "둘 다 설치하면 어떻게 되나요?"를 읽고 **NextHUD-AA 설치 안내** (링크 1) | 0.7부터 NextHUD-카플레이는 건드리지 않습니다 |
| **③** | G30, 아이폰 | **NextHUD-카플레이 (충남\|\|불나방 님)** (링크 2). 윈도우 노트북으로 설치하는 프로그램은 링크 10 | 링크 10은 1.4를 설치합니다. 그 뒤 새 버전은 링크 2에서 받아 USB로 올리세요. nbt-aad도 있으면 자동 실행("Start automatically")을 끄세요 |
| **④** | G30, 아이폰. NextHUD-AA가 깔려 있음 | NextHUD-AA가 0.6.4 이하면 먼저 0.7 이상으로 업데이트 (링크 1). 그다음 **NextHUD-카플레이 (충남\|\|불나방 님)** (링크 2) | 0.6.4 이하는 NextHUD-카플레이에 덮어써집니다. 안드로이드를 더 쓰지 않으면 `[5] 제거`를 먼저 하세요 |
| **⑤** | G30, 안드로이드와 아이폰을 둘 다 씀 | **①**과 **③**을 둘 다. 순서는 상관없습니다 | 한 번에 한 대만 연결해 쓰세요. 실제 차에서는 아직 확인하지 않았습니다 |
| **⑥** | F바디 6WA, 안드로이드 | **nbt-aad** (링크 3) | HUD에는 기본 화살표가 나옵니다. nbt-aad 설정의 "HUD profiles"에서 6WA를 고르세요 |
| **⑦** | F10 6WB, 안드로이드 | **F10 NBT NEXT · 6WB 계기판 + HUD (경기ll미미콘사 님)** (링크 4) | 2026-12-26에 카페에 공개되었습니다. 되는 차와 설치 방법은 카페 글에서 확인하고, 안 되면 ⑧로 가세요. F07에서도 되고 카플레이에서도 된다는 후기가 있습니다 |
| **⑧** | F10이 아닌 F바디 6WB, 안드로이드 | **nbt-aad** (링크 3) | **nbt-aad 1.9.133에서는 HUD에 안내가 나오지 않습니다.** iDrive 화면에서만 됩니다 |
| **⑨** | F바디 6WA나 6WB, 아이폰 | **CarPlay Advanced 6WB (대전ll리페어맨 님)** (링크 5). 설치를 돕는 프로그램은 링크 7, 8 | 6WA는 메뉴에서 "BMW 6WA cluster"를 고르세요. 6WA의 HUD 그림은 시험판입니다 |
| **⑩** | iDrive 7 이상 | **MGU Store App** (링크 6) | 차 화면에서 앱을 골라 설치하는 앱 저장소입니다. iDrive 7과 8용이고, 헤드유닛에 SSH로 들어갈 수 있어야 합니다. NextHUD-AA는 설치할 수 없습니다 |

**링크**

- 링크 1. NextHUD-AA 설치 안내
  - GitHub: https://github.com/sunyruru/nexthud-aa/blob/main/docs/install-ko.md
- 링크 2. NextHUD-카플레이 (충남||불나방 님)
  - 카페: https://naver.me/xWIfmw4Y
  - GitHub: https://github.com/G30-ID6/NEXTHUD
- 링크 3. nbt-aad
  - GitHub: https://github.com/Sq00ky/Supra-iDrive6-Android-Auto
- 링크 4. F10 NBT NEXT · 6WB 계기판 + HUD (경기ll미미콘사 님)
  - 카페: https://naver.me/5kPRs07A
- 링크 5. CarPlay Advanced 6WB (대전ll리페어맨 님)
  - GitHub: https://github.com/PirouetteFlip/bmw-evo-id6-carplay-advanced-6wb
- 링크 6. MGU Store App (iDrive 7, 8)
  - GitHub: https://github.com/robertnisipeanu/mgu-store
- 링크 7. CarPlay Advanced 6WB(CPA OWN) 버전 업 인스톨러 (서울||뭐햅 님)
  - 카페: https://cafe.naver.com/codingbmw/181633
- 링크 8. CPA OWN 2.0 설치 도우미 (서울||뭐햅 님)
  - 카페: https://cafe.naver.com/codingbmw/181379
- 링크 9. 카플레이용 안심주행 보이스, 자동 업데이트 (서울||뭐햅 님)
  - 카페: https://cafe.naver.com/codingbmw/181028
- 링크 10. NextHUD-카플레이 1.4 윈도우용 설치 프로그램 (서울||530아이 님)
  - 카페: https://cafe.naver.com/codingbmw/181645

**알아 둘 것**

- **6WA**는 바늘 계기판 가운데에 화면이 있는 것, **6WB**는 바늘까지 화면으로 나오는 디지털 계기판입니다.
- G바디 가운데 제가 확인한 차는 G30(디지털 계기판)입니다. G12, G01, G02는 0.7을 설치한 분들이 된다고 알려 주셨습니다. G01과 G02는 HUD와 계기판 설정을 해야 나온다고 합니다. G31, G32, G11은 될 수도 있지만 아직 확인한 차가 없습니다.
- F바디는 제가 시험해 본 차가 아니라, 각 프로그램의 설명을 읽고 정리했습니다. 설치 전에 그쪽 설명을 확인하세요.
- F바디라도 iDrive에 카플레이 메뉴가 없으면 헤드유닛이 다른 차일 수 있습니다. MINI는 여기에 넣지 않았습니다.

### 둘 다 설치하면 어떻게 되나요?

**0.7부터는 함께 설치할 수 있습니다.** 폴더, 설정, iDrive 메뉴가 따로라 서로 덮어쓰지 않습니다. 어느 것을 먼저 설치해도 됩니다.

- 안드로이드 오토를 연결하면 NextHUD-안드로이드오토가, 카플레이를 연결하면 NextHUD-카플레이가 HUD에 길안내를 그립니다. 카플레이 쪽이 HUD를 쓰는 동안 NextHUD-안드로이드오토는 비켜 있습니다.
- 계기판에 화살표만 보내는 카플레이 프로그램(CPA_own, CarPlay Advanced)이 안내할 때도 비켜 있다가, 안내가 끝나면 10초쯤 뒤 돌아옵니다. 이 프로그램들과 NextHUD-카플레이는 서로 같은 자리를 써서, 카플레이용은 하나만 설치할 수 있습니다.
- CPA_own 3.x(대전ll마시따 님)는 아이폰이 없어도 HUD에 화면을 띄웁니다. 함께 쓰려면 그 프로그램의 설정에서 "카플레이 없이도 우리 화면 표시"를 끄세요. 함께 돌려 보지는 않았습니다.
- 휴대폰 두 대를 동시에 연결해 쓰는 기능은 아닙니다. 바꿔 탈 때는 앞의 휴대폰 연결을 끊고 다른 휴대폰을 연결하세요.
- 두 휴대폰을 번갈아 쓰면 nbt-aad의 Settings에서 "CarPlay compatibility"를 켜세요. 처음에는 꺼져 있고, nbt-aad를 다시 시작하면 적용됩니다. 끈 채로 안드로이드 오토를 쓰면 헤드유닛을 재시작할 때까지 카플레이 화면이 안 나올 수 있습니다.
- 아이폰을 연결할 때 안드로이드 오토가 끼어들면 nbt-aad의 "Start automatically"를 끄세요.

> [!WARNING]
> **0.6.4 이하는 함께 쓸 수 없습니다. 나중에 설치한 것이 먼저 있던 것을 덮어씁니다.** 먼저 0.7 이상으로 업데이트하세요. 0.7을 설치한 뒤에 0.6.4 이하의 설치 파일을 다시 실행하지 마세요.

| 지금 상태 | 할 일 | 결과 |
|---|---|---|
| NextHUD-카플레이만 있음 | NextHUD-안드로이드오토 0.7 이상을 설치 | 둘 다 남습니다 |
| NextHUD-안드로이드오토 0.6.4 이하가 있음 | 노트북으로 0.7 이상을 설치. 먼저 제거하지 않아도 됩니다 | 옛 버전은 알아서 정리하고 설정을 옮깁니다. 예전에 덮어쓴 NextHUD-카플레이가 있으면 제자리로 돌려놓습니다 |
| NextHUD-안드로이드오토 0.7 이상이 있음 | NextHUD-카플레이를 설치 | 둘 다 남습니다 |
| Android Auto HUD 설정 메뉴가 사라짐 | `02_Install.cmd` > `[1]`을 한 번 더 하고 재시작 | 다시 나옵니다 |

프로그램의 코드를 읽고 PC에서 두 프로그램을 함께 돌려 확인한 내용입니다. **실제 차에서는 아직 해 보지 않았습니다.** NextHUD-카플레이의 새 버전에서 설치 방식이 바뀌면 달라질 수 있습니다.

## 설치하기

### 👉 [설치 안내를 열어 처음부터 차례대로 따라 하세요](docs/install-ko.md)

집에서 준비할 것, 차에서 SSH를 켜는 방법, 설치 뒤 확인까지 모두 거기에 있습니다.

화면과 메뉴 설명은 [기능 설명서](docs/features-ko.md)에 있습니다.

## 끄기, 업데이트, 되돌리기

| 하고 싶은 것 | 방법 | 노트북 |
|---|---|---|
| 잠깐 끄기 | iDrive > Android Auto HUD 설정 > NEXTHUD > "NEXTHUD 켜기" 체크 해제 | 필요 없음 |
| 업데이트 | USB로: iDrive > Android Auto HUD 설정 > 업데이트 · 관리 ([만드는 법](docs/install-ko.md#8-업데이트)) | 필요 없음 |
| | 노트북으로: 새 설치 파일의 `02_Install.cmd` > `[1]`. **0.6.4 이하에서 0.7로 올릴 때는 이 방법만 됩니다** | 필요 |
| 바로 전 버전으로 | iDrive > Android Auto HUD 설정 > 업데이트 · 관리 > 이전 버전으로 되돌리기 | 필요 없음 |
| 설치하기 전으로 | `02_Install.cmd` > `[5] 제거` (안드로이드 오토는 남습니다) | 필요 |

## 문제가 생겼을 때: 로그 보내기

**접수 페이지: [문제 접수하기](https://script.google.com/macros/s/AKfycbySp3YYIS0TXUPksQkrcKMa8stK2YHRItmzUPcY_CaDsHQajGQryMyR8JcZKIaBIweVzw/exec)**

무엇이 안 됐는지 적고, 아래 파일을 함께 올려 주세요. 로그인은 필요 없습니다.

| 이럴 때 | 보낼 파일 | 준비물 |
|---|---|---|
| 설치가 안 됨, 방금 HUD가 이상했음 | 진단 파일 (방법 1) | 노트북, ENET 케이블 |
| 주행 중에 가끔 이상함, 헤드유닛이 저절로 재기동함 | USB 기록 (방법 2) | USB 메모리 |

**방법 1. 진단 파일**

1. 문제가 생긴 뒤 헤드유닛을 **끄거나 재시작하지 않은 채** 노트북을 연결하고 SSH를 켭니다. 재시작하면 기록이 지워집니다.
2. `02_Install.cmd`를 열고 `[6] 진단 저장`을 누릅니다. 바탕화면에 생긴 파일을 보냅니다.

**방법 2. USB 기록**

1. PC에서 USB 메모리(FAT32나 exFAT, 8GB 이상)를 준비합니다. **중요한 파일이 없는 것**을 쓰세요. 폴더는 차가 만듭니다.
2. 출발하기 전에 차의 USB 단자에 꽂고, iDrive의 **Android Auto HUD 설정 > 업데이트 · 관리**에서 **USB에 로그 저장**을 체크합니다. 그대로 운전하면 1분마다 저장됩니다.
3. 이상한 일이 생기면 시각과 그때 화면을 기억해 둡니다. 헤드유닛이 재기동해도 USB는 그대로 두세요.
4. 도착하면 같은 체크를 **끕니다.** HUD에 **"USB 빼도 됩니다"**가 나오면 USB를 뺍니다. 안내가 안 보이면 1분 기다렸다가 뺍니다.
5. PC에서 `NEXTHUD_LOG` 안의 **날짜 이름 폴더**(예: `20261224_183000`)를 zip으로 압축해 보냅니다. 폴더가 여러 개면 문제가 생긴 시각의 것을 고릅니다.

**USB에 로그 저장**은 처음에 꺼져 있습니다. 문제를 찾을 때만 켜고, 끝나면 끄세요. 로그는 USB에만 쌓이고 헤드유닛의 저장 공간은 쓰지 않습니다.

접수 페이지는 파일 하나에 20MB까지 받습니다. zip이 더 크면 날짜 폴더에서 이름이 `.pcap`으로 끝나는 파일을 빼고 다시 압축하세요.

USB 기록에는 차 위치와 Wi-Fi 비밀번호가 들어 있을 수 있습니다. 접수 페이지로만 보내고, 카페 글이나 댓글에는 올리지 마세요.

## 아직 안 되는 것

- 카카오내비, 네이버 지도의 차로 안내 (티맵은 베타 기능으로 됩니다)
- 그다음 회전 미리 보기, 고속도로 출구 번호
- 내비 앱의 단속 카메라와 방지턱 알림
- 켜 둔 동안에는 계기판에 안드로이드 오토의 화살표, 노래 제목, 시계가 나오지 않습니다. 끄면 다시 나옵니다.

<details>
<summary><b>안 되는 까닭 (눌러서 펼치기)</b></summary>

| 안 되는 것 | 이유 |
|---|---|
| 차로 안내 | 내비 앱이 보낸 차로 정보를 안드로이드 오토가 자동차 쪽으로 넘기지 않는 것으로 알려져 있습니다. 대신 헤드유닛 화면의 차로를 읽는 베타 기능이 있습니다(베타 기능 > 내비 추천 차로). 지금은 티맵만 읽고, 카카오내비와 네이버 지도는 화면을 모으는 단계입니다. |
| 그다음 회전 미리 보기 | 화면 자리는 만들어 두었지만 값이 오지 않아 비어 있습니다. 이번 회전만 나옵니다. |
| 고속도로 출구 번호 | 안드로이드 오토의 길안내 정보에 출구 번호가 없습니다. |
| 내비 앱의 단속, 방지턱 경고 | HUD로 넘어오지 않습니다. 대신 순정 내비 경고와 경찰청 카메라 자료로 알려 주는데, 빠지는 카메라가 있으니 참고로만 쓰세요. |

</details>

## 어떻게 동작하나요?

<img src="docs/img/how-it-works.png" width="520" alt="휴대폰의 길안내 신호를 nbt-aad가 받고, NEXTHUD-AA가 차의 값과 모아 그림으로 그려 순정 HUD에 보냅니다">

조금 더 자세히 보면 이렇습니다. 파란색이 이 프로그램이 설치하는 부분입니다.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 25, "rankSpacing": 40}}}%%
flowchart TB
  PHONE["안드로이드 폰<br/>티맵, 카카오내비, 네이버 지도 등"] -->|"무선 안드로이드 오토"| AAD
  subgraph HU["헤드유닛 (iDrive 6)"]
    AAD["nbt-aad<br/>안드로이드 오토"] -->|"회전 방향, 거리, 길 이름"| REL["연결 프로그램<br/>길안내를 중간에서 받음"]
    CARV["차의 값: 속도, RPM, 기어<br/>순정 내비 경고, 단속카메라"] --> NH
    REL -->|"NEXTHUD가 켜져 있을 때"| NH["NEXTHUD<br/>HUD 그림을 그림"]
    MENU["iDrive 메뉴<br/>Android Auto HUD 설정"] -->|"테마, 표시할 정보"| NH
  end
  AAD -->|"iDrive 화면"| SCR["가운데 화면"]
  NH -->|"그림 277×160"| HUD["앞 유리 HUD"]
  REL -->|"NEXTHUD가 꺼져 있을 때"| KOMBI["계기판이 그리는<br/>기본 화살표"] --> HUD

  classDef ours fill:#0b5cad,stroke:#7db8f0,color:#ffffff
  classDef other fill:#3d4450,stroke:#9aa4b2,color:#ffffff
  class REL,NH,MENU ours
  class PHONE,AAD,CARV,SCR,KOMBI,HUD other
```

- **nbt-aad는 고치지 않습니다.** 설정 파일에 두 줄을 넣어 길안내가 연결 프로그램을 거치게 하고, 제거하면 그 두 줄을 뺍니다.
- 순정 내비로 길안내를 시작하면 NEXTHUD가 비켜서 순정 화살표가 나옵니다.
- HUD의 속도와 제한속도는 차가 직접 그리는 자리라 건드리지 않습니다.

## 지금 버전

**0.9.5 (시험 배포).** 0.3.0과 0.5대 버전은 실제 차(G30, iDrive 6)로 주행했고, 0.6.1은 주차한 차에서 돌려 보았습니다. 0.7은 시험판이 실제 차에 설치되는 것까지 확인했습니다. 0.8.0은 중간 시험판을 실제 차에서 써 보았고, 그 뒤에 바뀐 도로 그림, 측후방 경고, 뮤직 플레이어와 0.8.1, 0.9.0, 0.9.1, 0.9.2, 0.9.3, 0.9.4, 0.9.5에서 바뀐 것은 PC에서만 시험했습니다.

## 라이선스

> **⚠️ 판매 금지 · 유료 설치 금지**
>
> 이 프로그램은 무료입니다. 개인이 비상업 목적으로 쓰고, 고치고, 나누는 것은 자유입니다.
>
> **다음 행위는 금지합니다.**
> - 프로그램을 파는 것
> - 설치비, 출장비, 수고비 등 어떤 이름으로든 돈을 받고 설치해 주는 것
> - 코딩 서비스, 중고차, 다른 상품에 끼워 파는 것
> - 출처를 지우거나 자기가 만든 것처럼 내세우는 것
>
> **위반하면 저작권 침해로 민형사상 책임을 질 수 있습니다.**
> - 7년 이하의 징역 또는 1억원 이하의 벌금 (저작권법 제136조)
> - 영리 목적이면 고소가 없어도 기소될 수 있음 (제140조)
> - 고의로 침해하면 손해액의 최대 5배까지 배상 (제125조)
>
> 판매 글과 거래 내역은 증거로 보관하고, 원저작자에게 알리며, 선처 없이 법적 조치하겠습니다.

라이선스는 [PolyForm Noncommercial 1.0.0](LICENSE)입니다. 나눌 때는 [LICENSE](LICENSE)와 [NOTICE](NOTICE)를 함께 주세요. 글꼴과 Mapbox 그림은 각자의 라이선스를 따릅니다.

## 감사

HUD 그림은 모두 **NEXTHUD**(G30-ID6/NEXTHUD)의 것입니다. NEXTHUD를 만든 **충남||불나방** 님께 깊이 감사드립니다. 차 그림, M TrackView, 경로·차로 그림, 메뉴까지 NEXTHUD가 만든 것을 그대로 쓰고, 이 저장소는 그 그림에 안드로이드 오토의 길안내를 연결하고 화면 몇 가지를 더했을 뿐입니다. NEXTHUD가 바탕으로 삼은 nbtevo-carplay-advanced 기여자들과, 안드로이드 오토를 BMW에 가져온 **nbt-aad**(nanaisu)에도 감사드립니다.

NEXTHUD 원 제작자가 감사 인사를 전한 분들께도 같은 마음으로 감사드립니다.

- **대구||오사방** 님: G 시리즈 지원을 G30에서 직접 만들고 여러 번 시험해 주셨습니다.
- **서울||뮈헴** 님: MINI판의 실차 수정을 쓰도록 허락해 주셨습니다.
- **울산||푸른산** 님: HUD 차선 칸에 그리는 방법을 알려 주셔서, 순정 자리에 차선을 띄울 수 있었습니다.
- 로그와 사진을 보내 주신 카페 분들(**4딸라** 님, **G30·G32 차주분들**): 덕분에 구간단속 문제, 지나간 차선 문제, G 바디 문제를 찾았습니다.

## NEXTHUD-AA가 더한 것 (예상 화면)

아래 그림은 모두 PC 뷰어에서 NEXTHUD의 차량용 그리기 코드로 그린 것입니다. 실제 차의 앞 유리에서는 밝기, 색, 위치가 다를 수 있습니다. 무엇을 왜 바꿨는지는 [patches/README.md](patches/README.md)에 있습니다.

### 1. 안드로이드 오토 길안내와 곡 제목

![길안내와 곡 제목](docs/img/route-and-song.png)

- 왼쪽: 경로 안내 중. 회전 거리, 도로명, 차로가 NEXTHUD 그림으로 나옵니다. HUD와 계기판이 같은 길안내 자리를 쓰므로, NEXTHUD를 켠 동안 nbt-aad의 계기판 화살표·곡 제목·시계는 나오지 않고 끄면 돌아옵니다.
- 오른쪽: 경로가 없을 때. 안드로이드 오토가 연결되어 있는 동안 NEXTHUD의 평소 화면(차 그림 등)이 나옵니다. 연결이 끊기면 15초 뒤 순정 HUD로 돌아갑니다.
- 곡 제목과 가수: nbt-aad가 적어 두는 재생 정보(`/dev/shmem/nbt-aad-media`)를 읽어 NEXTHUD에 넘깁니다(CarPlay 때와 같은 자리).

### 2. 차 속도와 위치: NextHUD-카플레이 기능 살리기

<details>
<summary><b>펼치기</b></summary>

CarPlay에서는 차가 아이폰으로 보내는 GPS 문장에서 NEXTHUD가 속도, 위치, 진행 방향을 읽습니다. 안드로이드 오토에서는 이 문장이 없어서 아래 원본 기능이 꺼져 있었습니다. 이제 어댑터가 같은 값을 차에서 받아 NEXTHUD에 넘깁니다(CarPlay 때와 같은 자리: 상태 파일의 `speed`, `lat`, `lon`, `course`).

- **속도:** 차 자체 속도(`driving.speedActual`). NEXTHUD의 메뉴 플러그인이 이미 읽어 `/dev/shmem/nhaa.car`에 적고 있던 값입니다.
- **위치:** 차의 GPS(`navigation.GPSPosition`, 위도·경도). 메뉴 플러그인이 이 값도 읽어 같은 파일 끝에 적도록 했습니다(`patches/nexthud-02-v0.1.0-car-gps.patch`).
- **진행 방향:** 1초마다 그동안 움직인 방향을 계산합니다(GPS 문장의 진행 방향과 같은 뜻, 차 GPS도 1초에 한 번 갱신). 10 km/h 미만이나 서 있는 동안에는 마지막 방향을 유지합니다.
- 이것으로 다시 동작할 원본 기능: 경찰청 과속 카메라와 구간단속 안내, 지역 이름, 주행 거리, 앞 장애물 거리 화면, 회전 직후 지난 안내를 잠시 붙잡는 동작(진행 방향으로 회전을 마쳤는지 판단).
- **순정 경고:** 순정 내비가 계기판에 보내는 경고 글("80 km/h구간")을 원본과 같은 규칙으로 읽어 NEXTHUD에 넘깁니다(`warn`). 순정 경고를 꺼 두면 아무 일도 하지 않습니다. 0.2.3부터 "과속 경고"의 기본값은 "둘 다 (순정 우선)"이라 경찰청 데이터의 경고도 나옵니다(`patches/nexthud-04-v0.2.3-speed-default.patch`).
- **인사 문구의 이름:** 안드로이드 오토가 연결될 때 nbt-aad 로그에서 블루투스로 연결된 휴대폰 이름을 읽어 넘깁니다(`who`).
- **목적지까지 남은 거리와 도착 시각:** 공식 nbt-aad가 메모리에 갖고 있는 휴대폰의 메시지를 1초에 한 번 읽어 넘깁니다(`rem`, `rem_t`, `src/navpeek.h`). 0.7.1까지는 nbt-aad 1.9.133에서만, 0.8.0부터는 1.9.134에서도 읽습니다. 60m 안으로 들어오면 도착 안내로 바꿔 넘깁니다. 회전교차로 출구 번호는 아직 넘기지 않습니다.
- 0.2.2 주행에서 지역 이름과 "30km/h 보호구역" 경고가 HUD에 나왔습니다. 경고가 나오지 않은 과속 카메라도 있었고 이유는 아직 모릅니다.

</details>

### 3. 화면: 기어 표시, 방향 화살표, M TrackView, 스포츠 화면 (0.2.7부터)

![기어 표시별 화면](docs/img/guide-gauges.png)

- **NEXTHUD > 기어 표시:** 세로로 보기(0.5.3부터 기본), 가로, 끄기. 지금 기어, RPM 막대, 다음 회전까지의 거리 막대(안내마다 새로 차오름)를 함께 켜고 끕니다. 끄기를 고르면 스포츠 모드에서 토크·rpm 화면이 나옵니다.
- **스포츠 화면(0.2.9부터 바뀜):** 숫자를 링 안에 넣고 단위를 줄였습니다. 고른 숫자 폰트로 그리고, 색은 하늘색에서 흰색, 노랑, 주황, 빨강으로 올라갑니다. 6000 rpm부터 빨강으로 깜빡입니다. 그림은 아래 4번의 "스포츠, 기어 표시 끄기". 코드: `src/nexthudsport.h`.
- **거리:** 왼쪽에 이번 회전의 방향 화살표가 붙고, 숫자는 원본의 80%로 늘 같은 크기입니다.
- **그다음 회전:** 자리는 있지만 안드로이드 오토가 값을 보내 주지 않아 비어 있습니다. 0.5.2부터 메뉴에서 뺐습니다.
- **차로:** 8칸까지 그립니다.
- **M TrackView 테마(0.2.8부터):** RPM 숫자가 가까워지면 커지고 6500부터 빨강으로 깜빡입니다. 토크 줄에 지금 토크와 최근 1분의 최대 토크, 최대 마력이 나옵니다(0.2.9). 테마를 바꾸면 5초 동안 그 테마의 길안내 방식을 알려 줍니다. 까닭과 시안: `docs/design/trackview.md`. 코드: `patches/nexthud-07-v0.2.8-viewtrack.patch`, `src/nexthudtrack.h`.

  ![M TrackView 화면](docs/img/guide-trackview.png)

- **G 미터 (Beta, 0.5.0부터):** 차가 받는 힘을 원 안의 점으로 보여 줍니다. M TrackView의 하위 테마나 "스포츠 모드에서 G 미터"로 켭니다. 코드: `src/nexthudg.h`.
- **화면 정보의 새 항목(0.5.0부터):** 지역 · 고도 · 주행 가능 거리, 온도(바깥 · 오일 · 냉각수). 차가 보내지 않는 값은 나오지 않습니다. `docs/design/car-info.md`.

  ![G 미터 화면](docs/img/guide-g.png)

- **그림이 계기판에 나올 때(0.2.9부터):** HUD 설정에 따라 우리 그림이 계기판의 RPM 자리로 옮겨 가면 기어 표시, 스포츠 화면, M TrackView 게이지를 그동안만 숨깁니다. 설정은 바뀌지 않습니다. `docs/design/on-cluster.md`.
- 바꾼 까닭과 시안: `docs/design/gauges.md`. 코드: `patches/nexthud-06-v0.2.7-view.patch`, `src/nexthudgauge.h`.

### 4. 주행 모드와 숫자 폰트

![주행 모드별 화면](docs/img/guide-modes.png)

![숫자 폰트별 화면](docs/img/guide-fonts.png)

테마와 길안내 화면, 메뉴 설명은 [기능 설명서](docs/features-ko.md)에 있습니다.

차 그림은 NextHUD-카플레이 그대로입니다. 0.7부터는 "차종과 엔진"에서 7시리즈, 6시리즈 GT, X3, X4의 차 그림으로 바꿀 수 있습니다. 주행 모드에 따라 차 전체의 색이 바뀝니다(컴포트 흰색, 에코 프로 파랑, 스포츠 빨강).

- **HUD 테마:** 고른 테마에 맞는 하위 테마 메뉴만 보입니다(0.3.1부터). 순서는 기본, 클로즈업, 사이버펑크, 거리의싸움꾼, M TrackView입니다.
- **HUD 테마 > 사이버펑크:** NextHUD-카플레이의 네온 테마입니다. 하위 테마 네 가지(A 네온 기본, B 야간 도시, C 번개, D 홀로그램)를 고를 수 있습니다.
- **HUD 테마 > 거리의싸움꾼 (도트):** 90년대 오락실 느낌의 도트 화면입니다(0.2.11부터). 평상시에는 10초마다 차가 한 단계씩 부서지고, 길안내는 도트로 된 도로입니다.
- **HUD 테마 > 하위 테마: 길 색:** 기본과 클로즈업 테마(클로즈업은 0.3.1부터)의 길과 방향 화살표 색을 고릅니다(0.2.11부터): Sky(기본, 원본), Ice White, BMW Blue, M Color, Hot Pink, ALPINA Green, Sunset.
- **길안내 방식 > 플로팅:** 흰 쿠페가 앞서 달리고, 그 뒤로 세 줄무늬(핫핑크, 파랑, 하늘색)가 이어집니다. 차로가 나오면 가야 할 차로 위로 옮겨 갑니다. 회전 300 m 앞부터 앞차가 도는 쪽으로 틀며 깜빡이를 켭니다. 사이버펑크와 거리의싸움꾼은 각자의 화살표를 씁니다.
- **HUD 테마 > 숫자 폰트:** 고른 폰트로 모든 숫자와 영어를 그립니다(0.2.5부터). 거리, rpm, 토크, 기어 P R N D, 날짜·시간, 영어 노래 제목까지입니다(거리와 속도의 단위 m, km, km/h는 늘 Pretendard). Pretendard(기본, 원본과 같음), Saira 얇게, Saira, Goldman, R One, Michroma, Michroma 굵게, Chakra Petch 8가지이고 모두 SIL OFL 1.1 무료 폰트입니다(`fonts/`).
- R One은 Russo One을 옆으로 넓힌 것입니다. 원본 폰트의 이름 규칙 때문에 다른 이름을 씁니다. Michroma 굵게는 Michroma의 획을 굵게 만든 것입니다(`tools/fontbold.py`).
- 바뀌지 않는 것: 한글(늘 Pretendard), 모드가 바뀔 때 지나가는 큰 글자(그림), 왼쪽의 순정 속도 숫자.
- 기본값에서는 원본과 같은 글꼴입니다. `patches/nexthud-03-v0.1.0-number-font.patch`, `src/nexthudfonts.h`(`tools/fonts.py`로 만듦).

### 5. 설치 도구

<details>
<summary><b>펼치기</b></summary>

- `02_Install.cmd`(Windows): 더블클릭 한 번. 먼저 차에 연결해서 지금 상태(설치 안 됨 / 설치된 버전 / 설치할 수 없는 이유)를 보여 주고, 처음 설치·업데이트, 상태 보기(한글 요약), HUD 켜고 끄기, 제거, 헤드유닛 재시작을 합니다. 바꾸기 전에는 무엇이 바뀌는지 보여 주고 묻습니다. 차 주소와 헤드유닛 비밀번호(원본 NEXTHUD 설치 프로그램과 같은 공장 기본값)는 자동입니다.
- iDrive 메뉴 "업데이트 · 관리"(USB로 업데이트, 이전 버전으로 되돌리기, `patches/nexthud-05-v0.1.0-usb-update.patch`): 진행 단계와 결과가 HUD에 나옵니다. 문제를 찾을 때 켜는 "USB에 로그 저장"도 있습니다(0.4.0부터, `patches/nexthud-14-v0.4.0-log.patch`). 처음 설치하는 분은 [docs/install-ko.md](docs/install-ko.md)를 처음부터 따라 하세요.
- `tools/install.sh`(macOS·Linux·WSL): 같은 일을 하는 명령줄 도구. 헤드유닛의 폰트 파일 보기(`fonts`, 읽기 전용)도 있습니다.
- `status`는 nbt-aad 설정 중 NEXTHUD에 필요한 것(회전 안내 켜기, Cluster map profile Off)이 맞는지도 보여 줍니다.
- NbtApps로 설치한 nbt-aad와 손으로 설치한 nbt-aad 모두 찾습니다.

</details>

## 참고한 GitHub

**이 패키지에 들어 있는 것**

- [G30-ID6/NEXTHUD](https://github.com/G30-ID6/NEXTHUD): 이 프로젝트의 바탕입니다. HUD 그림, iDrive 메뉴, USB 업데이트가 모두 NEXTHUD의 것입니다(PolyForm Noncommercial 1.0.0).
- [st1ng/nbtevo-carplay-advanced](https://github.com/st1ng/nbtevo-carplay-advanced): NEXTHUD의 바탕입니다(PolyForm Noncommercial 1.0.0).
- [Sq00ky/Supra-iDrive6-Android-Auto](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto) (NBT-AAD): 안드로이드 오토 본체입니다. 고치지 않고 공식 배포판을 그대로 쓰며, 계기판(KOMBI) 길안내 형식을 이 소스에서 읽었습니다(PolyForm Noncommercial 1.0.0).
- [mapbox/mapbox-navigation-ios](https://github.com/mapbox/mapbox-navigation-ios), [southkorea/southkorea-maps](https://github.com/southkorea/southkorea-maps): NEXTHUD에 들어 있는 회전·차로 그림과 지역 경계 자료입니다.
- [orioncactus/pretendard](https://github.com/orioncactus/pretendard), [m4rc1e/Chakra-Petch](https://github.com/m4rc1e/Chakra-Petch), [Omnibus-Type/Saira](https://github.com/Omnibus-Type/Saira), [magictype/goldman](https://github.com/magictype/goldman), [Michroma](https://github.com/googlefonts/Michroma-font), Russo One(Jovanny Lemonad), [sevmeyer/oxanium](https://github.com/sevmeyer/oxanium)(0.2.4까지): 글꼴입니다(SIL OFL 1.1).

**참고만 한 것** (코드는 넣지 않음)

- [kraiskil/onnx2c](https://github.com/kraiskil/onnx2c): 학습한 인식 모델을 C 코드로 바꾸는 데 썼습니다.
- [tom-pryor/nbtapps](https://github.com/tom-pryor/nbtapps): NbtApps로 설치한 NBT-AAD의 위치와 제거 방법을 확인했습니다.
- [PirouetteFlip/bmw-evo-id6-carplay-advanced-6wb](https://github.com/PirouetteFlip/bmw-evo-id6-carplay-advanced-6wb) (대전ll리페어맨): 설치 방식과 기능을 비교했습니다.

NEXTHUD가 참고한 저장소는 [NEXTHUD의 README](https://github.com/G30-ID6/NEXTHUD#readme)에 있습니다. 자세한 라이선스는 [LICENSE](LICENSE)와 [NOTICE](NOTICE)를 봐 주세요. BMW, iDrive, CarPlay, Android Auto는 각 소유자의 상표이며, 이 프로젝트는 BMW·Apple·Google과 관계가 없습니다.
