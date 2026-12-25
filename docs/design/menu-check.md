# iDrive 설정 메뉴의 이름, 순서, 저장 값 점검

2026-12-25. **결론: 누른 줄과 다른 값이 저장되거나 체크가 안 바뀌는 곳은 더 없다. 설정이 HUD에서 잘못 움직이는 버그는 두 가지를 찾았고([12번](https://github.com/sunyruru/nexthud-aa/issues/12), [13번](https://github.com/sunyruru/nexthud-aa/issues/13)), 이름이나 설명서와 맞지 않는 곳도 몇 군데 있다. 아래 표가 지금 메뉴 전체다.**

대상: 0.5.3에 넣을 작업 폴더. 처음에는 패치 28까지로 보았고, 처음 값과 순서를 바꾼 패치 29(같은 날)로 메뉴 누르기를 다시 했다. 아래 표는 패치 29의 것이다.

## 찾은 것

| 무엇 | 어떤 때 | 상태 |
|---|---|---|
| 노래를 윗줄에 두면 곡이 바뀐 뒤 5초 동안 사라진다. "노래는 바뀔 때만 5초"까지 켜면 한 번도 안 나온다 | 기어 표시가 가로 | 이슈 12. 패치 29에서 고침 |
| 거리 경고의 "끄기"가 "R 기어에서만"과 똑같다 | 늘 | 이슈 13 |
| "아랫줄 (기어 가로면 안 나옴)"과 "가로 (아랫줄 정보 안 나옴)"이 맞지 않는다. 아랫줄이 나온다 | M TrackView | 이름만의 문제 |
| "기어 표시"를 바꿔도 평소 화면이 그대로다 | M TrackView. 길안내 방식을 기본이나 플로팅으로 바꾸면 안내 중에는 바뀐다 | 원래 그런 화면 |
| "스포츠 모드에서 G 미터"가 보이지만 효과가 없다 | 사이버펑크, 거리의싸움꾼 | 원래 그런 것, 기능 설명서에 있음 |
| "깜빡이 때 뒷모습으로"가 보이지만 효과가 없다 | 거리의싸움꾼, M TrackView | 원래 그런 것 |
| "인트로 보여주기"를 꺼도 인사 문구는 5초 동안 나온다. 기능 설명서에는 둘 다 안 나온다고 적혀 있다 | M TrackView가 아닌 테마 | 설명서나 동작 중 하나를 맞춰야 함 |
| "인트로 보여주기"를 켜도 시작 그림이 없다 | 거리의싸움꾼 | 코드에 일부러 빼 두었다. 설명서에는 없음 |
| 인사 문구가 나오지 않아 "시작 인사"의 네 줄이 효과가 없다 | M TrackView | 일부러인지 모름 |
| 테마에 켜진 줄이 없고 HUD는 기본 테마로 나온다 | 원본에서 없어진 테마(값 2~5)를 골라 둔 차 | 하나를 고르면 끝 |

## 순서

- 줄 순서와 저장하는 값은 모두 맞다. 값이 순서대로가 아닌 곳(테마, 사이버펑크, 숫자 폰트, 기어 표시)도 HUD가 읽는 값과 같다.
- "평상시"와 "길안내 중"의 순서가 같다. "길안내 중"에만 맨 앞에 도로 이름이 있다.
- 고르는 메뉴는 처음 값이 모두 맨 위다(패치 29. 그 전에는 "과속 경고"만 셋째 줄이었다). `tests/test_defaults.py`가 패키지를 만들 때마다 본다.

## 확인한 방법

- `CarPlayMenu.xml`, `texts.py`에 패키지를 만들 때의 이름 바꾸기까지 더해 표를 뽑았다. 같은 때 만든 패키지의 메뉴 파일과 같은 것을 확인했다.
- 메뉴 프로그램의 소스(`cpm.cpp`) 전체를 PC에서 돌렸다. 라디오는 한 번씩, 체크는 네 번씩 누르고, 모든 줄을 섞어 5,000번 더 눌렀다(모두 5,176번). 누를 때마다 켜진 표시를 보고, 다시 시작한 뒤의 표시와도 견주었다(섞어 누를 때는 50번마다). 틀린 곳은 없었다.
- HUD 그림은 18:31에 만든 시뮬레이터로 설정 값마다 12가지 상황을 그려 견주었다. 테마 다섯 가지마다 설정 열 가지도 효과가 있는지 보았다.

## 이 시험이 놓칠 수 있는 것

- 실제 iDrive 화면은 보지 않았다. 긴 이름이 잘리는지, 줄이 바로 숨는지는 모른다.
- "순정 경고 위치 기록"과 "티맵 차로 표시"는 저장만 보았다. HUD에서 달라지는 것은 이 시험에서 만들지 못했다.
- 과속 경고의 "경찰청 데이터"와 "둘 다"는 순정 경고와 카메라가 함께 있는 상황을 만들지 않아 차이를 보지 못했다.
- "없음"으로 적은 것은 만들어 본 상황에서 그림이 같았다는 뜻이다. 다른 상황에서 달라질 수 있다.
- 중국어 메뉴는 보지 않았다.

## 메뉴 전체

"처음"은 설정 파일이 하나도 없을 때다. 설치 프로그램은 처음에 "NEXTHUD 켜기"를 꺼 둔다. "정보" 화면은 [about-page.md](about-page.md)에 있다. 하위 테마 세 줄은 고른 테마의 것만 보인다. 저장 값 1은 윗줄, 2는 아랫줄이다(`nexthud_line_*`, `nexthud_rline_*`).

### NEXTHUD 설정 | NEXTHUD Settings

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | › NEXTHUD | › NEXTHUD | 이동 | NEXTHUD |  |
| 2 | › 업데이트 · 관리 | › Update and tools | 이동 | 업데이트 · 관리 |  |
| 3 | › 정보 | › Info | 이동 | 정보 |  |

### NEXTHUD | NEXTHUD

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | › HUD 테마 | › HUD theme | 이동 | HUD 테마 |  |
| 2 | › 길안내 방식 | › Route guidance | 이동 | 길안내 방식 |  |
| 3 | › 화면 정보 | › Screen info | 이동 | 화면 정보 |  |
| 4 | › 시작 인사 | › Greeting | 이동 | 시작 인사 |  |
| 5 | › 기어 표시 | › Gear row | 이동 | 기어 표시 |  |
| 6 | › 경고 | › Warnings | 이동 | 경고 |  |
| 7 | NEXTHUD 켜기 | NEXTHUD on | 체크 | `nexthud_off` 파일 지움 | 켬 |
| 8 | › 베타 기능 | › Beta features | 이동 | 베타 기능 |  |

### 업데이트 · 관리 | Update and tools

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | [버전] USB 업데이트 | [버전] Update from USB | 이동 | [버전] USB 업데이트 |  |
| 2 | 이전 버전으로 되돌리기 | Go back to the previous version | 이동 | 이전 버전으로 되돌리기 |  |
| 3 | 문제를 찾을 때만 켜세요 | Only to look for a problem | 글 | 이 화면 (설명 글) |  |
| 4 | USB에 로그 저장 | Save logs to USB | 체크 | `nexthud_usblog` 파일 생김 | 끔 |

### HUD 테마 | HUD theme

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 기본 | Basic | 하나 고르기 | `nexthud_theme`=0 | **처음 값** |
| 2 | 클로즈업 (기본) | Close-up (basic) | 하나 고르기 | `nexthud_theme`=7 |  |
| 3 | 사이버펑크 | Cyberpunk | 하나 고르기 | `nexthud_theme`=1 |  |
| 4 | 거리의싸움꾼 (도트) | Street Brawler (dots) | 하나 고르기 | `nexthud_theme`=9 |  |
| 5 | M TrackView | M TrackView | 하나 고르기 | `nexthud_theme`=8 |  |
| 6 | › 하위 테마: 길 색 (기본) | › Sub-theme: road colour (basic) | 이동 | 길 색 (기본, 클로즈업) |  |
| 7 | › 하위 테마: 사이버펑크 (A~E) | › Sub-theme: Cyberpunk | 이동 | 사이버펑크 하위 테마 |  |
| 8 | › 하위 테마: M TrackView 게이지 | › Sub-theme: M TrackView gauge | 이동 | M TrackView 게이지 위치 |  |
| 9 | 스포츠 모드에서 G 미터 (Beta) | G meter in sport mode (Beta) | 체크 | `nexthud_sport_g` 파일 생김 | 끔 |
| 10 | › 숫자 폰트 | › Number font | 이동 | 숫자 폰트 |  |
| 11 | 깜빡이 때 뒷모습으로 | Turn signal: turn to the rear | 체크 | `nexthud_no_turn_rear` 파일 지움 | 켬 |

### 길안내 방식 | Route guidance

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 기본 | Basic | 하나 고르기 | `nexthud_route_style`=5 | **처음 값** |
| 2 | 플로팅 | Floating | 하나 고르기 | `nexthud_route_style`=6 |  |
| 3 | 카드형 | Cards | 하나 고르기 | `nexthud_route_style`=7 |  |
| 4 | KOMBI | KOMBI | 하나 고르기 | `nexthud_route_style`=1 |  |
| 5 | 표시 안 함 (평소 화면) | Off (the usual screen) | 하나 고르기 | `nexthud_route_style`=9 |  |

### 화면 정보 | Screen info

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | › 평상시 | › Usual | 이동 | 평상시 |  |
| 2 | › 길안내 중 | › During a route | 이동 | 길안내 중 |  |
| 3 | 여러 개: 번갈아 보기 | Several: in turn | 하나 고르기 | `nexthud_top_mode`=0 | **처음 값** |
| 4 | 여러 개: 이어서 흐르기 | Several: joined, scrolling | 하나 고르기 | `nexthud_top_mode`=1 |  |
| 5 | 노래는 바뀔 때만 5초 | Song only 5 s when it changes | 체크 | `nexthud_no_song_once` 파일 지움 | 켬 |

### 시작 인사 | Greeting

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 인트로 보여주기 | Show the intro | 체크 | `nexthud_no_intro` 파일 지움 | 켬 |
| 2 | 랜덤 | Random | 하나 고르기 | `nexthud_greet`=0 | **처음 값** |
| 3 | 행복한 하루 | Happy day | 하나 고르기 | `nexthud_greet`=1 |  |
| 4 | 풀악셀, 안전하게 | Full throttle, safe | 하나 고르기 | `nexthud_greet`=5 |  |
| 5 | GOOD VIBES | GOOD VIBES | 하나 고르기 | `nexthud_greet`=7 |  |

### 기어 표시 | Gear row

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 세로로 보기 | Upright | 하나 고르기 | `nexthud_gear_line`=3 | **처음 값** |
| 2 | 가로 (아랫줄 정보 안 나옴) | Across (no bottom info line) | 하나 고르기 | `nexthud_gear_line`=2 |  |
| 3 | 끄기 | Off | 하나 고르기 | `nexthud_gear_line`=0 |  |

### 경고 | Warnings

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | › 과속 경고 | › Speed warning | 이동 | 과속 경고 |  |
| 2 | › 거리 경고 | › Distance screen | 이동 | 거리 경고 |  |

### 베타 기능 | Beta features

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 티맵 차로 표시 (화면 읽기) | TMAP lanes (read off the screen) | 체크 | `nexthud_aa_lanes` 파일 생김 | 끔 |

### [버전] USB 업데이트 | [버전] Update from USB

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 차를 세우고, USB를 빼지 마세요 | Stop the car, leave the USB stick in | 이동 | 앞 화면 (설명 글) |  |
| 2 | 화면이 1분쯤 꺼졌다 켜집니다 | The screen goes off for a minute | 이동 | 앞 화면 (설명 글) |  |
| 3 | USB에서 설치 후 재시작 | Install from USB and restart | 실행 | 재시작하며 설치 |  |

### 이전 버전으로 되돌리기 | Go back to the previous version

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 화면이 1분쯤 꺼졌다 켜집니다 | The screen goes off for a minute | 이동 | 앞 화면 (설명 글) |  |
| 2 | 되돌린 뒤 재시작 | Go back and restart | 실행 | 재시작하며 되돌림 |  |

### 길 색 (기본, 클로즈업) | Road colour (basic, close-up)

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | Sky (기본) | Sky (default) | 하나 고르기 | `nexthud_road_color`=0 | **처음 값** |
| 2 | Ice White | Ice White | 하나 고르기 | `nexthud_road_color`=1 |  |
| 3 | BMW Blue | BMW Blue | 하나 고르기 | `nexthud_road_color`=2 |  |
| 4 | M Color | M Color | 하나 고르기 | `nexthud_road_color`=3 |  |
| 5 | Hot Pink | Hot Pink | 하나 고르기 | `nexthud_road_color`=4 |  |
| 6 | ALPINA Green | ALPINA Green | 하나 고르기 | `nexthud_road_color`=5 |  |
| 7 | Sunset | Sunset | 하나 고르기 | `nexthud_road_color`=6 |  |

### 사이버펑크 하위 테마 | Cyberpunk look

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | A 네온 (기본) | A Neon (default) | 하나 고르기 | `nexthud_neon_style`=4 | **처음 값** |
| 2 | B 야간 도시 | B City at night | 하나 고르기 | `nexthud_neon_style`=3 |  |
| 3 | C 번개 | C Lightning | 하나 고르기 | `nexthud_neon_style`=0 |  |
| 4 | D 불꽃 | D Flames | 하나 고르기 | `nexthud_neon_style`=2 |  |
| 5 | E 홀로그램 | E Hologram | 하나 고르기 | `nexthud_neon_style`=1 |  |

### M TrackView 게이지 위치 | M TrackView gauge

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 위 (정보는 아래) | Top (info below) | 하나 고르기 | `nexthud_mtv_gauge`=0 | **처음 값** |
| 2 | 아래 (정보는 위) | Bottom (info above) | 하나 고르기 | `nexthud_mtv_gauge`=1 |  |
| 3 | G 미터 (Beta) | G meter (Beta) | 하나 고르기 | `nexthud_mtv_gauge`=2 |  |

### 숫자 폰트 | Number font

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | Pretendard (기본) | Pretendard (NEXTHUD) | 하나 고르기 | `nexthud_font`=0 | **처음 값** |
| 2 | Saira 얇게 | Saira light | 하나 고르기 | `nexthud_font`=8 |  |
| 3 | Saira | Saira | 하나 고르기 | `nexthud_font`=3 |  |
| 4 | Goldman | Goldman | 하나 고르기 | `nexthud_font`=4 |  |
| 5 | R One | R One | 하나 고르기 | `nexthud_font`=5 |  |
| 6 | Michroma | Michroma | 하나 고르기 | `nexthud_font`=6 |  |
| 7 | Michroma 굵게 | Michroma bold | 하나 고르기 | `nexthud_font`=7 |  |
| 8 | Chakra Petch | Chakra Petch | 하나 고르기 | `nexthud_font`=2 |  |

### 평상시 | Usual

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 윗줄 | Top line | 글 | 이 화면 (설명 글) |  |
| 2 | 날짜 · 시간 | Date and time | 체크 | `nexthud_line_date`=1 | 끔 |
| 3 | 노래 · 가수 | Song and artist | 체크 | `nexthud_line_song`=1 | 끔 |
| 4 | 주행시간 · 주행거리 | Drive time and distance | 체크 | `nexthud_line_drive`=1 | 끔 |
| 5 | 지역 · 고도 · 주행 가능 거리 | Place, altitude, range | 체크 | `nexthud_line_range`=1 | 켬 |
| 6 | 온도 (바깥 · 오일 · 냉각수) | Outside, oil, coolant temp. | 체크 | `nexthud_line_temp`=1 | 끔 |
| 7 | 아랫줄 (기어 가로면 안 나옴) | Bottom line (not with gauges across) | 글 | 이 화면 (설명 글) |  |
| 8 | 날짜 · 시간 | Date and time | 체크 | `nexthud_line_date`=2 | 끔 |
| 9 | 노래 · 가수 | Song and artist | 체크 | `nexthud_line_song`=2 | 켬 |
| 10 | 주행시간 · 주행거리 | Drive time and distance | 체크 | `nexthud_line_drive`=2 | 켬 |
| 11 | 지역 · 고도 · 주행 가능 거리 | Place, altitude, range | 체크 | `nexthud_line_range`=2 | 끔 |
| 12 | 온도 (바깥 · 오일 · 냉각수) | Outside, oil, coolant temp. | 체크 | `nexthud_line_temp`=2 | 켬 |

### 길안내 중 | During a route

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 윗줄 | Top line | 글 | 이 화면 (설명 글) |  |
| 2 | 도로 이름 | Street | 체크 | `nexthud_rline_street`=1 | 켬 |
| 3 | 날짜 · 시간 | Date and time | 체크 | `nexthud_rline_date`=1 | 끔 |
| 4 | 노래 · 가수 | Song and artist | 체크 | `nexthud_rline_song`=1 | 켬 |
| 5 | 주행시간 · 주행거리 | Drive time and distance | 체크 | `nexthud_rline_drive`=1 | 끔 |
| 6 | 지역 · 고도 · 주행 가능 거리 | Place, altitude, range | 체크 | `nexthud_rline_range`=1 | 끔 |
| 7 | 온도 (바깥 · 오일 · 냉각수) | Outside, oil, coolant temp. | 체크 | `nexthud_rline_temp`=1 | 끔 |
| 8 | 아랫줄 (기어 가로면 안 나옴) | Bottom line (not with gauges across) | 글 | 이 화면 (설명 글) |  |
| 9 | 도로 이름 | Street | 체크 | `nexthud_rline_street`=2 | 끔 |
| 10 | 날짜 · 시간 | Date and time | 체크 | `nexthud_rline_date`=2 | 끔 |
| 11 | 노래 · 가수 | Song and artist | 체크 | `nexthud_rline_song`=2 | 끔 |
| 12 | 주행시간 · 주행거리 | Drive time and distance | 체크 | `nexthud_rline_drive`=2 | 켬 |
| 13 | 지역 · 고도 · 주행 가능 거리 | Place, altitude, range | 체크 | `nexthud_rline_range`=2 | 켬 |
| 14 | 온도 (바깥 · 오일 · 냉각수) | Outside, oil, coolant temp. | 체크 | `nexthud_rline_temp`=2 | 켬 |

### 과속 경고 | Speed warning

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 둘 다 (순정 우선) | Both (the car's first) | 하나 고르기 | `nexthud_speed_src`=2 | **처음 값** |
| 2 | 순정 경고 | The car's warning | 하나 고르기 | `nexthud_speed_src`=0 |  |
| 3 | 경찰청 데이터 | Police camera data | 하나 고르기 | `nexthud_speed_src`=1 |  |
| 4 | 순정 경고 위치 기록 | Keep where the car's warnings come | 체크 | `nexthud_no_learn` 파일 지움 | 켬 |

### 거리 경고 | Distance screen

| 줄 | 한글 | 영어 | 종류 | 누르면 | 처음 |
|---|---|---|---|---|---|
| 1 | 자동 | Automatic | 하나 고르기 | `nexthud_near`=0 | **처음 값** |
| 2 | R 기어에서만 | In R only | 하나 고르기 | `nexthud_near`=1 |  |
| 3 | 끄기 | Off | 하나 고르기 | `nexthud_near`=2 |  |
