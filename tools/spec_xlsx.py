"""NEXTHUD (G30-ID6/NEXTHUD dc5f680, v1.3 beta) feature spec as a workbook: docs/NEXTHUD-기능명세서.xlsx.
Read from its source (src/nexthud.h, src/cpm.cpp, plugin/CarPlayMenu.xml, src/texts.py, CHANGELOG.md) and our adapter
(src/nhstate.h). python tools/spec_xlsx.py"""
import os
from openpyxl import Workbook
from openpyxl.styles import Alignment, Border, Font, PatternFill, Side
from openpyxl.utils import get_column_letter
from openpyxl.worksheet.datavalidation import DataValidation

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'docs', 'NEXTHUD-기능명세서.xlsx')
F = 'Arial'
HEAD = PatternFill('solid', fgColor='1F2A37')
STATE = {'동작': 'D9F2E3', '부분 동작': 'FFF1CC', '동작 안 함': 'F9D6D5', '해당 없음': 'E7E9EC', '확인 필요': 'DCE9FB'}
thin = Side(style='thin', color='C9CED6')
BOX = Border(left=thin, right=thin, top=thin, bottom=thin)

# ---- 1. menu: (경로, 항목, 종류, 선택지 = 값, 기본값, 설정 파일, 동작, 필요한 데이터, AA 지금, AA 메모, 근거)
MENU = [
    ('NEXTHUD 설정', 'NEXTHUD 켜기', '체크', '켬 / 끔', '켬', 'nexthud_off (있으면 끔)', 'NEXTHUD가 HUD를 맡을지. 끄면 HUD를 닫고 순정(또는 KOMBI 화살표)으로 돌아감', '-', '동작', '', 'cpm.cpp kFlips 2187, nexthud.h 5615'),
    ('NEXTHUD 설정', 'HUD에 CarPlay 길안내', '체크', '켬 / 끔', '설치 후 켬', '(원본 HUD 길안내 스위치)', 'CarPlay 길안내를 HUD·계기판으로 보내는 원본 기능 전체의 스위치', 'CarPlay', '해당 없음', '우리 메뉴에서는 뺌(안드로이드 오토에 필요 없음)', 'README 3-나'),
    ('NEXTHUD 설정', 'CarPlay 전체 화면', '체크', '켬 / 끔', '-', '-', 'CarPlay 화면을 중앙 화면 전체로', 'CarPlay', '해당 없음', '', 'AGENTS.md Full-screen CarPlay'),
    ('NEXTHUD 설정', '경고창 아래 차로 표시 (시험)', '체크', '켬 / 끔', '끔', 'kombi_* (KOMBI 쪽)', '순정 과속 경고창이 떠 있는 동안에도 KOMBI 차로 줄을 다시 보냄 (CarPlay KOMBI 화살표용)', 'CarPlay', '해당 없음', '', 'texts 90, AGENTS KOMBI'),
    ('NEXTHUD 설정', '› 차로 표시 시작 거리', '라디오', '300 m / 500 m / 800 m(추천) / 거리 상관없이 / 항상, 모든 교차로', '800 m', 'kombi_lanes_within', 'KOMBI 차로 줄을 회전 몇 m 전부터 보일지 (CarPlay KOMBI 화살표용)', 'CarPlay', '해당 없음', '메뉴 버튼은 있으나 v1.1부터 페이지(175)는 빌드에서 빠짐', 'cpm.cpp kTunes, build.sh keep_states'),
    ('NEXTHUD 설정', '재시작해서 적용', '버튼', '-', '-', '-', '헤드유닛 HMI 재시작', '-', '해당 없음', '0.2.0부터 메뉴에서 뺌. 설정은 2초 안에 적용됨', 'texts 6'),
    ('NEXTHUD › HUD 테마', 'HUD 테마', '라디오', '기본=0 / 클로즈업 (기본)=7 / 사이버펑크(원본의 네온)=1 / 거리의싸움꾼(도트)=9 / M TrackView=8', '기본', 'nexthud_theme', '평상시 화면의 모양과, 길안내 방식이 "테마 따라감"일 때의 길안내 모양을 정함. 바꾸면 (인트로 켜짐일 때) 새 테마의 인트로를 다시 보여 줌. 0.2.8부터 그 전에 5초 동안 테마 이름과 길안내 방식을 알림', '-', '동작', 'M TrackView를 고르면 길안내 방식이 "표시 안 함"이 됨(0.2.8). 고른 테마의 하위 테마 줄만 보임(0.3.1, 차에서는 아직 확인하지 않음)', 'nexthud.h 5636-5650'),
    ('NEXTHUD › HUD 테마', '거리의싸움꾼 (도트)', '라디오', 'nexthud_theme=9', '-', 'nexthud_theme', '평상시: 싸움꾼이 10초마다 차를 때려 다섯 단계로 부서지고 주인이 욺(50초 반복). 길안내: 기본 테마의 길을 도트로', '-', '동작', '이 저장소에서 추가(0.2.11). 차에서는 아직 확인하지 않음', 'patches/nexthud-10-v0.2.11-dot.patch'),
    ('NEXTHUD › HUD 테마', '› 하위 테마: 길 색 (기본)', '라디오', 'Sky=0 / Ice White=1 / BMW Blue=2 / M Color=3 / Hot Pink=4 / ALPINA Green=5 / Sunset=6', 'Sky', 'nexthud_road_color', '기본과 클로즈업(0.3.1부터) 테마의 길, 방향 화살표, 가야 할 차로, 도착 표시의 색. 과속의 빨강과 카드형은 그대로', '-', '동작', '이 저장소에서 추가(0.2.11). 차에서는 아직 확인하지 않음', 'patches/nexthud-11-v0.2.11-road.patch'),
    ('NEXTHUD › HUD 테마', '› 하위 테마: 사이버펑크 (A~E)', '라디오', 'A 네온=4 / B 야간 도시=3 / C 번개=0 / D 불꽃=2 / E 홀로그램=1', 'A 네온', 'nexthud_neon_style', '사이버펑크 테마일 때 차와 화살표, 길의 모습. 화살표는 길안내 방식이 플로팅일 때. 다른 테마에는 영향 없음', '-', '동작', '이 저장소에서 추가(0.2.11). 차에서는 아직 확인하지 않음', 'patches/nexthud-09-v0.2.11-cyber.patch'),
    ('NEXTHUD › HUD 테마', '› 하위 테마: M TrackView 게이지', '라디오', '위 (정보는 아래)=0 / 아래 (정보는 위)=1 / G 미터 (Beta)=2', '위', 'nexthud_mtv_gauge', 'M TrackView 회전계 막대를 위 또는 아래에. 아래면 정보 줄이 위, 기어는 막대 오른쪽 끝 아래 작게, 깜빡이는 위 모서리', 'CDS rpm, 기어', '동작', '', 'CHANGELOG v1.3'),
    ('NEXTHUD › HUD 테마', '깜빡이 때 뒷모습으로', '체크', '켬 / 끔', '켬', 'nexthud_no_turn_rear (있으면 끔)', '평상시 화면에서 깜빡이를 4초 넘게 켜 두면 앞모습 차가 돌아 뒷모습이 되고 그 쪽 램프가 깜빡임. 끄고 0.3초 뒤 앞으로', 'CDS 깜빡이', '동작', '실차 미확인', 'nexthud.h turn view (v3.68, v3.69)'),
    ('NEXTHUD › HUD 테마', '스포츠 모드에서 G 미터 (Beta)', '체크', '켬 / 끔', '끔', 'nexthud_sport_g (있으면 켬)', '스포츠, 스포츠 플러스에서 길안내가 없을 때 차 그림이나 정보 자리에 G 미터. 사이버펑크와 거리의싸움꾼에서는 안 함', '확인 필요', '확인 필요', '0.5.0', 'patches/nexthud-25-v0.5.0-car.patch'),
    ('NEXTHUD › 길안내 방식', '길안내 방식', '라디오', '기본=5 (카펫) / 플로팅=6 / 카드형=7 / KOMBI=1 / 표시 안 함 (평소 화면)=9', '파일 없음 = 테마 따라감 (기본·클로즈업은 카펫, 네온은 플로팅, M TrackView는 0.2.8부터 표시 안 함)', 'nexthud_route_style', '길안내 중 화면 모양. KOMBI는 길안내 동안 NEXTHUD를 닫고 계기판 쪽 화살표(librghook-kombi)를 씀, 끝나고 10초 뒤 되찾음. 표시 안 함은 길안내 중에도 평상시 화면', '회전 정보', '부분 동작', 'KOMBI 선택지는 CarPlay KOMBI 화살표라 AA에선 nbt-aad 화살표로 대체됨(확인 필요)', 'nexthud.h 5664-5667, 5875'),
    ('NEXTHUD › 화면 정보', '여러 개일 때', '라디오', '번갈아 보기=0 / 이어서 흐르기=1', '번갈아 보기', 'nexthud_top_mode', '한 줄에 항목이 여럿일 때. 번갈아: 4초마다 하나씩 바뀜. 이어서: 한 줄로 붙여 옆으로 흐름. 네 줄에 함께 적용(0.4.0까지는 줄마다 따로)', '-', '동작', '0.5.0에 하나로 합침', 'nexthud.h in.mode'),
    ('NEXTHUD › 화면 정보 › 평상시', '윗줄', '체크 5개', '날짜·시간 / 노래·가수 / 주행시간·주행거리 / 지역·고도·주행 가능 거리 / 온도(바깥·오일·냉각수)', '지역·고도·주행 가능 거리 (0.5.3부터)', 'nexthud_line_date|time|song|artist|place|drive|dist|range|temp (0 끔, 1 윗줄, 2 아랫줄)', '경로가 없을 때 차 그림 아래 윗줄(행 92~121). 한 줄에서 고르면 다른 줄에서는 꺼짐. 날짜·시간은 "12.24.(목) 13:20", 주행은 "0:42  12.3km" 한 줄로', '항목마다 다름 (아래 표)', '확인 필요', '지역·주행거리: nexthud-aa가 차 속도·GPS를 넘김(실차 확인 전). 짝 지은 둘은 cpm.cpp linePair', 'nexthud.h pairLines'),
    ('NEXTHUD › 화면 정보 › 평상시', '아랫줄 (기어 가로면 안 나옴)', '체크 6개', '위와 같음', '노래·가수, 주행시간·주행거리, 온도 (0.5.3부터)', '위와 같은 파일 (값 2)', '경로가 없을 때 아랫줄(행 121~148). 기어 표시가 가로이면 그 자리에 RPM 막대가 있어 나오지 않음(M TrackView는 나옴)', '항목마다 다름', '부분 동작', '노래는 nbt-aad-media로 동작', 'nexthud.h 746'),
    ('NEXTHUD › 화면 정보 › 길안내 중', '윗줄', '체크 6개', '도로 이름 / 날짜·시간 / 노래·가수 / 주행시간·주행거리 / 지역·고도·주행 가능 거리 / 온도(바깥·오일·냉각수)', '도로 이름, 노래·가수 (0.5.3부터)', 'nexthud_rline_street|date|time|song|artist|place|drive|dist|range|temp', '길안내 중 거리 오른쪽 윗줄. 거리 숫자와 글자 아래를 맞추고 오른쪽 끝(x 264)에 정렬. 도로 이름은 다음 회전의 길, 지역은 지금 있는 시군구', '회전 정보, 항목별', '부분 동작', '남은 거리는 안드로이드 오토에서 값이 오지 않아 숨김(이슈 5)', 'nexthud.h 774-777'),
    ('NEXTHUD › 화면 정보 › 길안내 중', '아랫줄 (기어 가로면 안 나옴)', '체크 7개', '위와 같음', '주행시간·주행거리, 지역·고도·주행 가능 거리, 온도 (0.5.3부터)', '위와 같은 파일 (값 2)', '길 그림 아래 줄(행 121~148). 차로 표시가 있어도 같이 나옴', '항목별', '부분 동작', '', 'nexthud.h 4140 부근'),
    ('NEXTHUD › 화면 정보', '노래는 바뀔 때만 5초', '체크', '켬 / 끔', '켬 (0.5.3부터)', 'nexthud_no_song_once (있으면 끔)', '켜면 노래가 바뀐 뒤 5초만, 그동안 그 줄에 노래만 보여 줌 (멈췄다 같은 곡이면 다시 안 보임)', '노래 정보', '동작', '', 'nexthud.h 5668, 5784'),
    ('NEXTHUD › 시작 인사', '인트로 보여주기', '체크', '켬 / 끔', '켬', 'nexthud_no_intro (있으면 끔)', '부팅 뒤 처음 HUD를 맡을 때 한 번 인트로(테마별), 테마를 바꿀 때도 다시. 끄면 둘 다 없음', '-', '동작', '', 'nexthud.h 5646, 5920'),
    ('NEXTHUD › 시작 인사', '인사 문구', '라디오', '랜덤=0 / 행복한 하루=1 / 풀악셀, 안전하게=5 / GOOD VIBES=7', '랜덤', 'nexthud_greet', '인트로 뒤 5초 동안 날짜 자리에 인사 문구(아이폰 이름 포함 가능). 바꾸면 바로 5초 미리보기', '아이폰 이름(who)', '부분 동작', '이름(who)을 어댑터가 비워 둠 → 이름 없는 문구', 'nexthud.h 5648-5656, greetText'),
    ('NEXTHUD › 기어 표시', '기어 표시', '라디오', '세로로 보기=3 / 가로 (아랫줄 정보 안 나옴)=2 / 끄기=0', '세로로 보기 (0.5.3부터, 0.2.7~0.5.2는 가로, 원본은 끔)', 'nexthud_gear_line', '지금 기어, RPM 막대, 다음 회전까지의 거리 막대(안내마다 1/5에서 시작해 회전 때 가득, 1~3 km는 아래 1/5)를 함께 켜고 끔. 스포츠 모드의 토크·rpm 화면은 끄기에서만', 'CDS 기어, rpm, 길안내 거리', '확인 필요', '0.2.7에서 바꿈(patches/nexthud-06-v0.2.7-view.patch). 실차 확인 전', 'nexthudgauge.h'),
    ('NEXTHUD › 경고 › 과속 경고', '과속 경고 출처', '라디오', '둘 다 (순정 우선)=2 / 순정 경고=0 / 경찰청 데이터=1', '둘 다 (0.2.3부터, 원본은 순정 경고)', 'nexthud_speed_src', '길안내 중 보일 경고: 순정 내비 경고창 글, 경찰청 카메라 DB(500 m 안 진행 방향 카메라, 구간단속 시작~끝), 또는 둘 다', '순정 경고(warn), 위치·방향(lat/lon/course), 속도', '확인 필요', '순정 경고: 어댑터가 순정 내비의 경고 글을 읽어 넘김. 경찰청 데이터: 차 속도·GPS를 넘김(둘 다 실차 확인 전). 순정 경고를 꺼 두면 "경찰청 데이터"를 골라야 경고가 나옴', 'nexthud.h 1937-2100'),
    ('NEXTHUD › 경고 › 과속 경고', '순정 경고 위치 기록', '체크', '켬 / 끔', '켬', 'nexthud_no_learn (있으면 끔)', '순정 경고가 뜬 자리(위치·제한·방향)를 기억해 두고, 다음에 같은 방향 120 m 앞이면 미리 경고', '순정 경고, 위치', '확인 필요', '순정 경고와 위치를 모두 넘김(실차 확인 전)', 'nexthud.h 1817-1935'),
    ('NEXTHUD › 경고 › 거리 경고', '거리 경고', '라디오', '자동=0 / R 기어에서만=1 / 끄기=2', '자동', 'nexthud_near', '자동: 길안내가 없고 앞 가운데 센서 60 cm 안, 8 km/h 미만이면 주차 거리 화면(90 cm·12 km/h에서 나옴). R 기어에서는 설정과 상관없이 후진 화면', 'CDS 주차 센서, 기어, 속도', '확인 필요', 'R 기어 후진 화면은 동작. 자동은 nexthud-aa가 차 속도를 넘겨 들어갈 수 있음(실차 확인 전)', 'nexthud.h 6190-6230'),
    ('NEXTHUD › 베타 기능', '티맵 차로 표시 (화면 읽기)', '체크', '켬 / 끔', '끔', 'nexthud_aa_lanes (있으면 켬)', '(원본에 없음. 0.2.9) TMAP의 차로를 iDrive 화면에서 1초마다 읽어 NEXTHUD의 차로 그림으로 그림', 'iDrive의 안드로이드 오토 화면', '확인 필요', '안드로이드 오토 화면이 떠 있을 때만', 'src/lanecard.h'),
    ('NEXTHUD › 업데이트 · 관리', 'USB에서 설치 후 재시작 / 이전 버전으로 되돌리기 / HUD 디버그 로그', '버튼·체크', '-', '-', 'hud_debug', 'USB 업데이트, 되돌리기, 디버그 로그(깜빡이 시험 표시 포함)', '-', '해당 없음', '0.3.0부터 다시 보임(디버그 로그, 주행시간 표시, 차량 데이터 받기는 숨김). 누르기 전 주의 두 줄, HUD에 1/3~3/3과 재시작 뒤 결과. update.sh를 이 패키지에 맞춤(patches/nexthud-05-v0.1.0-usb-update.patch): USB의 nexthud-aa/plugin만 설치, 백업은 설치 도구와 같은 곳', 'README 3-다'),
    ('(숨김) 차 그림', '차 그림', '라디오', '정면 / 정면+클로즈업 / 옆모습+바퀴 / 뒷모습 / 뒷모습+클로즈업', '-', 'nexthud_car', 'v3.36부터 메뉴 버튼이 없음: 차 그림은 테마를 따름(앞모습, 클로즈업 테마는 클로즈업). 옆·뒷모습은 인트로·깜빡이·후진 연출에서만', '-', '해당 없음', '페이지는 남아 있으나 들어가는 버튼 없음', 'nexthud.h 5626'),
    ('(숨김) 경로 없을 때 HUD 정보 / 시계 시간대 / 노래 표시 방식 / 노래 앞 기호', '-', '라디오', '-', '시간대 UTC+9', 'kombi_info, kombi_clock_utc, kombi_info_song, kombi_info_note', 'CarPlay KOMBI 글자용 옛 페이지(v1.0부터 버튼 없음). 시간대 파일은 NEXTHUD 시계도 씀(기본 +9)', '-', '해당 없음', '시간대만 의미 있음', 'build.sh keep_states 주석, nexthud.h 726'),
]

# ---- 2. screen priority (순위, 화면, 들어가는 조건, 나오는 조건, 비고, AA 지금, 근거)
PRIO = [
    (1, '신호 시험 화면', 'USB 로그의 신호 시험(boot.sh) 중', '시험 끝', '개발용', '해당 없음', 'nexthud.h 6337'),
    (2, '후진 화면 / 거리 경고', 'R 기어, 또는 거리 경고 "자동" 조건(앞 가운데 센서 60 cm 안, 8 km/h 미만, 길안내 없음)', 'R 아님 그리고 센서 90 cm 넘음 또는 12 km/h 이상', '길안내·경고 위에도 뜸. 들어갈 때 앞모습 차가 돌고 화면이 페이드', '부분 동작', 'nexthud.h 6190-6262, 6339'),
    (3, 'USB 설치 안내', 'USB 설치 단계 글이 있을 때 몇 초', '끝', '', '확인 필요', 'nexthud.h 6341'),
    (4, '길안내 화면', '경로 있음(have=1, known=1), 길안내 방식이 "표시 안 함"이 아님', '경로 끝(그리고 도착 화면), 또는 상태가 5초 끊김', '과속 경고는 이 화면 안에서 보임(화살표 빨강 깜빡임, 윗줄에 경고 글)', '동작', 'nexthud.h 6343'),
    (5, '과속 경고 화면 (단독)', '경고가 켜졌고 경로 있음 (v3.48)', '-', '조건상 4번이 먼저 잡혀 사실상 나오지 않음. 경로가 없을 때 경고는 일부러 안 보임(순정이 이미 보여 줌)', '해당 없음', 'nexthud.h 6181, 6348'),
    (6, '도착 화면 3초', '남은 거리 60 m 안에서 경로가 끝남', '3초', '옆에서 본 도착 그림', '동작 안 함', 'nexthud.h 5797-5815 (남은 거리 rem=0이라 조건 불성립)'),
    (7, '평상시 화면', '위에 해당 없음', '-', '테마별 차 그림/M TrackView + 정보 줄, 스포츠 모드면 스포츠 패널', '동작', 'nexthud.h 6352'),
    ('-', 'HUD를 놓음 (순정으로)', 'NEXTHUD 끔, iDrive 순정 길안내 중(bmw=1), 길안내 방식 KOMBI로 길안내 중, 상태가 15초 없음(CarPlay 끊김), 6번 연속 열기 실패, 재시작 요청', '조건 풀림(상태가 살아 있어야 다시 엶)', 'HUD를 연 뒤 5~15초 상태 공백은 화면을 유지', '동작', 'nexthud.h 5875-5905'),
]

# ---- 3. features (영역, 기능, 조건, 동작, 수치·타이밍, 관련 설정, 필요한 데이터, AA 지금, AA 메모, 근거)
FEAT = [
    ('시작', '인트로', '부팅 후 처음 HUD를 열 때 한 번(인트로 켜짐, 경고 없음). 테마 변경 때 다시(경로·경고 없을 때)', '기본·클로즈업: 옆모습 차가 오른쪽에서 들어와 돌며 앞모습으로, 어두워졌다가 불이 켜짐(클로즈업은 다가온 뒤에 켜짐). M TrackView: 삼색 줄이 날아오고 빛이 훑은 뒤 회전계가 0→7→현재로(원본은 8). 드라이브 모드 색으로 시작(2초까지 기다림, 없으면 지난 주행 모드)', '프레임 40 ms', '인트로 보여주기, HUD 테마', 'CDS 모드', '동작', '', 'nexthud.h 5918-5960, CHANGELOG v1.1'),
    ('시작', '인사 문구', '인트로 뒤', '날짜 자리에 5초 인사 문구, 그다음 날짜', '5초', '인사 문구', '아이폰 이름(who)', '확인 필요', 'nbt-aad 로그의 블루투스 연결 폰 이름(실차 확인 전)', 'nexthud.h 5962'),
    ('평상시', '차 그림 (기본 테마)', '경로·경고 없음', '흰 선 앞모습 차(140×89), 램프가 실제 자리에서 켜짐. 차 아래 바닥빛(청록, 스포츠 빨강, 에코 하늘색)', '-', 'HUD 테마', 'CDS 램프·깜빡이·브레이크·모드', '동작', '', 'nexthud.h 1637-1700'),
    ('평상시', '주행 모드 색', '드라이브 모드가 스포츠/에코 프로', '기본 테마 차 전체를 네온 빨강(스포츠) 또는 하늘색(에코 프로)으로. 바뀔 때 가운데서 양옆으로 1.4초 번지며 빛줄기', '1.4초', '-', 'CDS driving.mode (4 컴포트, 3 스포츠, 9 에코 프로)', '동작', '원본 그대로(바꾼 패치는 later/에 보관)', 'nexthud.h 1680-1700, 1195'),
    ('평상시', '모드 배너', '드라이브 모드가 바뀜', 'SPORT(빨강 네온, 왼쪽에서 날아와 오른쪽으로. 0.2.7부터 스포츠+는 SPORT+) / COMFORT(가는 흰색) / ECO PRO(파랑) 글자 그림이 화면 가운데 2.6초', '2.6초', '-', 'CDS 모드', '동작', '', 'nexthud.h 5230 부근'),
    ('평상시', '스포츠 패널', '스포츠 모드(인사 문구 중 제외), 모든 테마', '정보 줄 자리에 토크 링(0~500 Nm), 가운데 rpm 큰 숫자, 기어 링(rpm 0~7000, 4800 앰버, 6000 빨강). 6000 이상 변속 빛 깜빡임, rpm 아래 가는 줄', 'rpm 80 ms마다 1/3씩 따라감, 최고값 1초 유지', '-', 'CDS rpm, torque, 기어', '확인 필요', '0.2.7부터 기어 표시가 끄기일 때만. 0.2.9에서 모습을 바꿈: 링 안의 숫자, 작은 단위, 고른 폰트, 하늘→흰→노랑→주황→빨강, 6000 rpm부터 빨강 깜빡임(src/nexthudsport.h)', 'nexthud.h 5141-5230'),
    ('평상시', '정보 줄', '경로 없음', '윗줄(행 92~121)·아랫줄(행 121~148)에 고른 항목. 글자와 아이콘은 흰색(0.6.0부터)', '번갈아 4초', '평상시 윗줄/아랫줄', '항목별', '부분 동작', '', 'nexthud.h 741-880'),
    ('평상시', '· 날짜 / 시간', '항목 켬', '"2026.12.16.(수)", "17:11"', '-', '시계 시간대(기본 +9)', '헤드유닛 시계', '동작', '', 'nexthud.h 725'),
    ('평상시', '· 노래 · 가수', '재생 중이고 제목 있음', '노래 제목과 가수', '-', '노래는 바뀔 때만 5초', 'song, artist, play', '동작', 'nbt-aad-media에서', 'nexthud.h 790'),
    ('평상시', '· 지역', '위치가 있음', '현재 시군구 이름(KOSTAT 2018 경계), 5초마다 갱신', '5초', '-', 'lat, lon', '확인 필요', '차 속도·GPS를 넘김(실차 확인 전)', 'nexthud.h 5818-5830'),
    ('평상시', '· 주행시간', '항상', '헤드유닛이 켜진 뒤 분', '-', '-', '헤드유닛 시계', '동작', '', 'nexthud.h 6119'),
    ('평상시', '· 주행거리', '속도가 있음', 'GPS 속도를 적분한 거리', '-', '-', 'speed (GPS)', '확인 필요', '차 자체 속도를 GPS 속도 자리에 넘김(실차 확인 전)', 'nexthud.h 5816'),
    ('평상시', '· 지역·고도·주행 가능 거리 / 온도', '항목 켬, 값이 하나라도 있음', '아이콘과 숫자. 예비 연료면 거리가 주황, 바깥 3°C 이하면 눈송이와 하늘색, 오일 예열 중이면 하늘색. 좁으면 고도, 바깥 온도부터 빠짐', '5초', '화면 정보', 'CDS 고도, 연료, 바깥 온도, 엔진 온도', '확인 필요', '0.5.0. 값이 이 차에서 오는지 확인 전', 'patches/nexthud-25-v0.5.0-car.patch'),
    ('평상시', '기어 표시', '기어 표시 설정', '지금 기어 하나(D3)와 RPM 막대. 수동 M: 정지 1초 이상에서 올림 변속이면 M', '-', '기어 표시', 'CDS 기어, CDS 차 속도', '동작', '', 'nexthud.h 935-975, 6355'),
    ('평상시', '깜빡이', '깜빡이 켬', '차 그림의 램프가 350 ms 켜짐/꺼짐. 4초 넘게 켜 두면 뒷모습으로 돌아감(설정). 차 그림이 없으면 화면 가장자리 화살표', '350 ms, 4초, 복귀 0.3초', '깜빡이 때 뒷모습으로', 'CDS 깜빡이', '동작', '', 'nexthud.h 6264-6320'),
    ('평상시', '기본 테마의 차', '테마 기본', '원본의 선 그대로, 낮춘 톤. 컴포트 은색, 에코 프로 페리도트에서 알피나 블루, 스포츠 라즈베리에서 핫핑크. 터널·도시 불빛이 지나감: 컴포트 번갈아 3초 쉼, 에코 도시만 느리게, 스포츠 터널만 1.5초 쉼(120 km/h부터 쉼이 절반, 서 있으면 새로 시작하지 않음). 전조등이 꺼져 있으면 선을 밝게. 깜빡이는 눈썹만 주황, 과속이면 램프가 빨강', '1.9초, 쉼 1.5~3초', 'HUD 테마', 'CDS 모드, 전조등, 속도', '확인 필요', '0.5.0(patches/nexthud-23-v0.5.0-light.patch). 전조등 값은 실차 확인 전', 'nexthudlight.h'),
    ('평상시', '클로즈업 테마', '테마 클로즈업', '앞 범퍼를 가까이. 어두운 채로 다가와 불이 켜짐. 색과 지나가는 빛은 기본 테마와 같음', '-', 'HUD 테마', 'CDS 모드', '동작', '', 'nexthud.h 1498-1590'),
    ('평상시', '사이버펑크 테마 (A 네온)', '테마 사이버펑크, 하위 테마 A 네온', '어두운 파란 선 차, 파란 전조등, 빨간 후미등, 넓은 분홍 바닥 조명과 젖은 바닥(0.4.0까지는 원본의 하늘색 차)', '-', 'HUD 테마', '-', '동작', '', 'nexthud.h 1680'),
    ('평상시', 'M TrackView', '테마 M TrackView', '회전계 막대(빛 색이 하늘→흰→노랑→주황→빨강), 7 아래 기어(D 또는 하늘색 M), 토크 줄(지금 빨강, 최근 1분 최대 흰색과 글), 정보 줄은 막대 아래(또는 위), 깜빡이는 아래 모서리 작게', '숫자는 가까우면 커짐, 6500 rpm부터 빨강 깜빡임', 'M TrackView 게이지 위치', 'CDS rpm, torque, 기어', '확인 필요', '0.2.8에서 숫자·토크 줄·깜빡임을 더함(레드존 패치는 later/에 보관)', 'CHANGELOG v1.1~v1.3'),
    ('평상시', 'G 미터 (Beta)', 'M TrackView의 하위 테마, 또는 스포츠 모드(설정, 사이버펑크와 거리의싸움꾼 제외)', '원 네 개(0.12, 0.25, 0.5, 1.0 G) 안의 점(가속은 아래로 빨강·핫핑크·보라, 감속은 위로 주황·노랑)과 10초 남는 흰 선(1초마다 옅어짐), 지금 G, 최근 1분의 최대', '0.33초마다 받아 부드럽게 이음', '하위 테마, 스포츠 모드에서 G 미터. M TrackView에서는 회전 300 m 앞부터 옆에 방향, 거리, 도로 이름', 'CDS 가속도', '확인 필요', '0.5.0. 방향(부호)은 차에서 확인 전', 'src/nexthudg.h'),
    ('길안내', '거리 숫자', '경로 있음', '왼쪽 위 방향 화살표 + 숫자(원본 40 px의 80%, 고정) + 단위. 오른쪽 위 20 px 한 줄(도로 이름·출구, 고른 항목 번갈아)', '4초', '길안내 중 윗줄', 'dist, dist_s, road, exit', '부분 동작', '출구 번호(exit) 없음', 'nexthud.h 4082-4140'),
    ('길안내', '카펫 (기본)', '길안내 방식 기본 또는 테마 따라감(기본·클로즈업)', '원근 도로 위 청록 카펫이 회전 지점에서 굽음. 1 km 넘게 남으면 직진으로, 1 km 안에서 굽고 300 m부터 회전이 커짐(z 2.4→1.5)', '1 km, 300 m', '길안내 방식', 'type, angle, dist', '동작', '', 'nexthud.h 4230-4330'),
    ('길안내', '플로팅', '길안내 방식 플로팅 또는 네온 테마', '흰 쿠페가 앞서 달리고, 세 줄무늬(왼쪽부터 핫핑크, 밝은 파랑, 하늘색)가 그 차까지 이어짐. 차로가 있으면 가야 할 차로 위로 옮겨 감. 300 m 앞부터 앞차가 도는 쪽으로 틀며 깜빡이를 켜고 커짐. 0 m에서도 사라지지 않고, 내 차가 돌면 그만큼 바로 섬. 과속이면 줄무늬가 빨갛게 깜빡임. 사이버펑크와 거리의싸움꾼 테마는 떠 있는 큰 화살표', '300 m', '길안내 방식', 'type, angle, dist, course, lanes', '동작', '0.4.0에서 바꿈(전에는 원본의 V자 화살표), 줄무늬는 0.6.0. 차에서는 아직 확인하지 않음', 'src/nexthudlead.h, patches/nexthud-15-v0.4.0-lead.patch, docs/design/turn-arrows.md'),
    ('길안내', '카드형', '길안내 방식 카드형', '카드 패널에 회전 그림과 거리, 기어는 왼쪽 아래', '-', '길안내 방식', '회전 정보', '동작', '', 'nexthud.h 3152-3437'),
    ('길안내', 'KOMBI', '길안내 방식 KOMBI', '길안내 동안 NEXTHUD를 닫고 계기판 쪽 평면 화살표·차로 줄. 끝나고 10초 뒤 되찾음', '10초', '길안내 방식', 'CarPlay KOMBI', '확인 필요', 'AA에서는 nbt-aad가 계기판에 그림', 'nexthud.h 5868-5876'),
    ('길안내', '차로', 'TMAP이 차로를 보낼 때(교차로 근처)', '가야 할 차로는 밝게, 차로 표시는 회전 200 m 전부터 도로에 칠해져 다가옴. 여러 차로면 각 차로마다 카펫. 다른 교차로 차로는 안 그림', '200 m, 130 m', '-', 'lanes, lane_live, lane_own', '동작', 'nbt-aad 차로', 'nexthud.h 4180-4230'),
    ('길안내', '남은 거리 막대', '남은 거리 항목 켬, 남은 거리 60 m 넘음', '아래쪽 가는 막대가 채워짐, 끝에 목적지 링과 빨간 점, 옆에 작은 거리(14 px)', '-', '길안내 중 줄의 남은 거리', 'rem, rem_u, rem_s', '동작 안 함', '어댑터가 rem=0', 'nexthud.h 4029-4080'),
    ('길안내', '다음 안내 (멀 때)', '안내까지 300 m 넘음', '"다음 안내 Xm"처럼 작게 이름 붙여 보임', '300 m', '-', 'dist', '동작', '', 'nexthud.h 4120'),
    ('길안내', '도착', '남은 거리 60 m 안, 또는 도착 안내', '옆에서 본 도착 그림, 경로가 끝나면 3초 더', '60 m, 3초', '-', 'rem', '동작 안 함', 'rem 없음: nbt-aad만 갖고 있음, QNX SDP 6.5(qcc, 라이선스)가 필요해 보류', 'nexthud.h 4300, 5797'),
    ('길안내', '지난 회전 붙잡기', 'TMAP이 회전 입구 0 m에서 다음 안내로 넘어갈 때', '지난 회전을 0 m로 유지: 방향이 35 %(최소 18도) 돌았거나 28 m(다음 안내가 가까우면 그 절반) 주행 또는 달린 시간 5초까지', '35 %, 28 m, 5초(서 있는 시간은 빼고, 길어도 60초)', '-', 'course, speed (GPS)', '확인 필요', '0.4.0에서 원본 1.6의 값으로 줄임(전에는 70 %, 60 m, 15초). 진행 방향·주행 거리로 풀리므로 nexthud-aa가 넘기는 값으로 판단(실차 확인 전). 전에는 값이 없어 늘 시간 제한까지 붙잡았음', 'nexthud.h 5703-5790'),
    ('길안내', '길안내 중 과속 경고', '경고 켜짐(출처 설정), 경로 있음', '경로 유지, 화살표가 300 ms마다 빨강 깜빡임, 윗줄에 경고 글("80km/h 구간", "80km/h · 250m", "30km/h 보호구역"). 제한을 넘을 때만 빨강, 아니면 앰버. 램프가 0.6초 주기로 깜빡(제한 아래 초록, 넘으면 빨강)', '300 ms, 0.6초', '과속 경고 출처', 'warn, warn_s / lat, lon, course, speed', '확인 필요', '경찰청 카메라 경고는 위치·방향·속도로 생김(실차 확인 전). 순정 경고는 없음', 'nexthud.h 2009-2100, 6165-6185'),
    ('경고', '경찰청 카메라', '출처가 경찰청 또는 둘 다, 방향(course) 있음', '진행 방향 500 m 안, 옆으로 30 m+거리/4 안의 가장 가까운 카메라. 지날 때까지. 차가 도는 동안(1초에 15도 넘게)에는 새로 띄우지 않음(0.2.11)', '500 m', '과속 경고 출처', 'lat, lon, course, speed + DB 27,309곳', '확인 필요', '차 속도·GPS를 넘김(실차 확인 전)', 'nexthud.h 1781-1816, nexthudcams.h'),
    ('경고', '구간단속', '구간 시작 카메라를 지남', '끝 카메라(30 km 안 가장 가까운)까지 "구간" 경고. 끝 카메라를 지나거나 그보다 1 km 더 멀어지면(다른 길), 끝 카메라가 없으면 15분, 있으면 40분 뒤 끝', '30 km, 1 km, 15/40분', '과속 경고 출처', '위치, 방향', '확인 필요', 'nexthud-aa가 위치·방향을 넘김(실차 확인 전). 평균속도 표시는 원본에 없음', 'nexthud.h 1941-2009'),
    ('경고', '순정 경고 기억', '순정 경고가 뜸', '그 자리를 기억(같은 방향 100 m 안 중복 제외), 다음에 120 m 앞이면 경고, 지나고 25초', '100 m, 120 m, 25초', '순정 경고 위치 기록', 'warn, lat, lon, course', '확인 필요', '순정 경고와 위치를 모두 넘김(실차 확인 전)', 'nexthud.h 1817-1935'),
    ('경고', '순정 경고창과 화면 다툼', '순정 내비 경고창이 뜸', '경고가 올 때(또는 글이 바뀔 때 15초에 한 번) 길안내를 다시 보내 NEXTHUD 그림을 위로. 경고 끝나면 0.3초 뒤', '15초, 0.3초', '-', 'warn, warn_n', '해당 없음', 'CarPlay KOMBI 경로 기준 동작', 'nexthud.h 6060-6100'),
    ('후진', '후진 화면', 'R 기어(모든 테마, 길안내·경고 위에도)', '위에서 본 차, 앞뒤 6구역씩 센서 호. 90 이상 초록, 45 이상 앰버, 45 미만 빨강, 30 미만 깜빡. 왼쪽에 가장 가까운 거리와 자리, 오른쪽 위 R', '-', '거리 경고', 'CDS 기어, PDC 센서', '동작', '실차 미확인', 'nexthud.h 5393-5465'),
    ('공통', '안전 영역', '항상', '행 4~148만 그림(아래는 순정 속도 줄). 윗줄 4~20, 가운데 22~107, 아랫줄 108~148', '-', '-', '-', '동작', '순정 HUD 자리(속도, 제한속도, 크루즈·ACC, 앞차, 차간 거리)는 건드리지 않음', 'nexthud.h 712-720'),
    ('공통', '설정 반영', '메뉴에서 바꿈', '바로 반영(메뉴가 알림 파일을 씀), 아니면 2초마다 다시 읽음', '즉시 / 2초', '-', '-', '동작', '', 'nexthud.h 5605-5612'),
    ('공통', '상태 끊김', '상태 파일이 5초 넘게 안 옴', '경로·경고를 지우고 화면 유지, 15초면 HUD를 놓음', '5초, 15초', '-', 't (상태 시각)', '동작', '어댑터가 nbt-aad 연결 중이면 갱신', 'nexthud.h 5878-5895'),
]

# ---- 4. inputs (키, 뜻, CarPlay에서 출처, nexthud-aa가 쓰는 값, 영향받는 기능, AA 지금)
INPUT = [
    ('have / known / rs', '경로 있음, 회전 정보 있음', 'iPhone 길안내(iAP2, rghook)', 'nbt-aad 계기판 신호에서 경로가 있으면 1', '길안내 화면 전체', '동작'),
    ('type / angle / side', '회전 종류와 각도, 통행 방향', 'iAP2 maneuver', 'nbt-aad 방향(J29)을 바꿔 씀, side=0(우측 통행)', '화살표, 카펫, 플로팅, 카드', '동작'),
    ('dist / units / dist_s', '회전까지 거리', 'iAP2', 'nbt-aad 거리 글자', '거리 숫자, 300 m/1 km 규칙', '동작'),
    ('road', '도로 이름', 'iAP2', 'nbt-aad 도로명', '윗줄 도로 이름', '동작'),
    ('exit', '출구 번호', 'iAP2', '빈 값 (안드로이드 오토에 고속도로 출구 번호 없음)', '출구 표시', '동작 안 함'),
    ('rem / rem_u / rem_s', '목적지까지 남은 거리', 'iAP2', '0 / 빈 값 (nbt-aad는 받지만 계기판 신호·로그에 없음, QNX SDP 6.5(qcc, 라이선스)가 필요해 보류)', '남은 거리 막대·항목, 도착 화면', '동작 안 함'),
    ('nl / lane0..7 / lane_live / lane_own', '차로', 'iAP2 lane guidance', 'nbt-aad 차로(가야 할 차로 2, 나머지 0)', '차로 표시', '동작'),
    ('warn / warn_s / warn_n', '순정 내비 경고창(글, 다시 쓴 횟수)', 'BMW 내비 KOMBI 경고 가로채기(rgkombi)', '순정 내비(client 1)의 0x0D 경고 글, 경고 중 0x0A 횟수, 5분 소식 없으면 끝(원본 규칙)', '순정 경고, 경고 기억', '확인 필요'),
    ('play / song / artist', '재생 상태, 노래, 가수', 'iAP2 now playing', 'nbt-aad-media(재생 중, 제목, 가수)', '노래 줄', '동작'),
    ('speed', 'GPS 속도(km/h×10)', 'iPhone으로 가는 GPS 문장(NMEA)', '차 자체 속도 cspeed×10 (CarPlayMenu가 적은 값, 없으면 -1)', '주행거리, 옆모습 바퀴, 거리 경고 자동, 경고 램프 초록/빨강, 붙잡기', '확인 필요'),
    ('lat / lon / course', '위치, 진행 방향', 'GPS 문장', 'CDS navigation.GPSPosition(1e-5도) / 1초마다 계산한 진행 방향(10 km/h 미만·정지 중에는 유지). 속도가 있을 때만(원본과 같음)', '지역, 경찰청 카메라, 구간단속, 경고 기억', '확인 필요'),
    ('who', '아이폰 이름', 'iAP2', 'nbt-aad 로그(/dev/shmem/nbt-aad.log)의 블루투스 연결 폰 이름, 연결 때 한 번', '인사 문구 이름', '확인 필요'),
    ('gen', 'CarPlay 화살표가 다시 그린 횟수', 'mm-ipod', '0', '길안내 재전송', '해당 없음'),
    ('bmw', 'iDrive 순정 길안내 중', 'rgkombi', 'iDrive 길안내를 보면 1', 'HUD를 놓음', '동작'),
    ('t', '상태 시각', 'rgkombi 매초', '어댑터 매초(nbt-aad 연결 중)', '열기/닫기, 끊김 처리', '동작'),
    ('CDS: 깜빡이, 램프, 기어, 브레이크, 모드', '차 데이터', 'CarPlayMenu 플러그인이 /dev/shmem/nexthud.car로', '같음 (CarPlay와 무관)', '차 그림 램프, 깜빡이, 기어, 모드 색·배너', '동작'),
    ('CDS: PDC 센서', '주차 센서 거리', 'CarPlayMenu', '같음', '후진 화면, 거리 경고', '동작'),
    ('CDS: rpm, torque', '엔진 회전수, 토크', 'CarPlayMenu', '같음', '스포츠 패널, M TrackView', '동작'),
    ('CDS: speedActual', '차 자체 속도', 'CarPlayMenu', '같음', '수동 M 판정(정지 1초). nexthud-aa가 speed 자리에도 넘김', '동작'),
    ('CDS: navigation.GPSPosition', '차 GPS 위치', '(NEXTHUD는 안 씀)', 'nexthud-02-v0.1.0-car-gps.patch: CarPlayMenu가 car 파일 끝줄 cgps로 적음 → 어댑터가 lat/lon/course로', '위치가 필요한 모든 기능', '확인 필요'),
]

# ---- 5. our changes against the spec (패치, 원본 동작, 바꾼 것, 요청, 명세 기준 판단 제안)
OURS = [
    ('nexthud-02-v0.1.0-car-gps.patch (적용)', 'GPS 위치는 iPhone으로 가는 GPS 문장에서만', 'CarPlayMenu가 CDS navigation.GPSPosition도 구독해 car 파일 끝줄에 적음(로그는 처음 3개만)', '원본 기능 살리기', 'AA에서 원본 기능(카메라, 구간단속, 지역, 주행거리, 거리 경고 자동, 붙잡기)을 살리는 입력. 적용'),
    ('nexthud-03-v0.1.0-number-font.patch (적용)', 'Pretendard 고정', '숫자 폰트 메뉴(Pretendard, Saira 얇게, Saira, Goldman, R One, Michroma, Michroma 굵게, Chakra Petch): 모든 숫자와 영어', '사용자 요청', '기본값(0)은 원본과 같은 그림(기어 색도 원본의 모드 색으로 되돌림). 적용'),
    ('nexthud-15-v0.4.0-lead.patch (적용)', '플로팅: V자 화살표', '앞서가는 흰 쿠페와 세 줄무늬(0.5까지 유리 화살촉)', '사용자 요청', '0.4.0. 원본에는 다섯 곳만 넣음'),
    ('nexthud-17-v0.4.0-fix16.patch (적용)', '원본 1.4의 버그', '원본 1.6의 버그 수정: 오른쪽 진입로 방향, 0 m 붙잡기 시간, 후진 화면의 기어 글자', '사용자 요청', '원본 1.6과 같은 값. 적용'),
    ('later/nexthud-turn-out.patch', '플로팅 화살표 20 m부터 흐려져 8 m에서 사라짐, 지난 회전 0 m 붙잡기', '0 m까지 크게, 바뀌면 1.2초 사라짐 연출, 붙잡기 끔', '사용자 요청', '0.4.0의 앞서가는 차(src/nexthudlead.h)가 대신함. 필요 없음'),
    ('later/nexthud-direction-indicator.patch', '플로팅: 왼쪽 위 거리 숫자만', '왼쪽 위에 회전 그림(56×28) 추가, 거리를 오른쪽으로', '사용자 요청', '원본 카드형이 이미 회전 그림을 씀. 개선이라 later/에 보관'),
    ('later/nexthud-mtv-redzone.patch', 'M TrackView 빛 색: 노랑 5000, 주황 6000, 빨강 6800', '노랑 4000, 주황 5000, 빨강 6000, 6000 이상 늘 어두운 빨강(레드존)', '사용자 의견', '원본 색 기준을 바꾸는 개선. later/에 보관'),
    ('later/nexthud-mode-car.patch', '스포츠: 차 전체 네온 빨강, 에코: 하늘색, 바뀔 때 번짐', '그릴만 핫핑크/코발트, 번짐은 그릴에만', '사용자 요청', '원본으로 되돌림. later/에 보관'),
    ('later/nexthud-sport-panel.patch', '토크 링: 모드 색, rpm 링: 초록/앰버/빨강, 기어: 모드 색', '흰 링 + 6000부터 핫핑크(설정 1이면 형광 연두·주황), 기어 흰색', '사용자 요청', '원본으로 되돌림. later/에 보관'),
]

# ---- 0. review: every feature of the original against nexthud-aa (분류, 영역, 기능, 원본 CarPlay, 지금 AA, 이유·메모, AA 지금, 근거)
CAT = {  # 분류 -> (줄 색, 뜻)
    '원본 그대로': ('D9F2E3', '원본 코드와 입력 그대로 동작 (CarPlay와 무관한 차 데이터 등)'),
    '원본 + 입력 연결': ('DCE9FB', '그리는 코드는 원본 그대로, CarPlay가 주던 입력을 nexthud-aa가 대신 넣음'),
    '우리가 변경': ('FCE4D6', '원본의 동작이나 메뉴를 바꾸거나 뺌'),
    '우리가 추가': ('E4DFEC', '원본에 없던 것을 새로 만듦'),
    '수용 불가 (입력 없음)': ('F9D6D5', '원본 기능이지만 안드로이드 오토 쪽에서 필요한 값이 오지 않아 놔둠'),
    'CarPlay 전용 (해당 없음)': ('E7E9EC', 'CarPlay에서만 의미가 있어 쓰지 않거나 설치하지 않음'),
    '보관 (나중에 검토)': ('FFF1CC', '만들었지만 원본 모습을 바꿔서 patches/later/에 두고 적용하지 않음'),
}
REVIEW = [
    ('원본 그대로', '시작', '인트로', '시동 후 인트로 그림', '같음', '', '동작', 'nexthud.h'),
    ('원본 그대로', '평상시', '차 그림의 선 (기본, 클로즈업 테마)', '경로가 없을 때 차 그림', '같음', '', '동작', 'nexthud.h'),
    ('우리가 변경', '평상시', '사이버펑크 테마(원본의 네온)', '하늘색 차, 분홍 화살표', '하위 테마 A~E. 처음 값은 새로 그린 A 네온', '0.2.11, A 네온은 0.5.0', '확인 필요', 'src/nexthudcyber.h, docs/design/cyberpunk.md'),
    ('우리가 추가', '평상시', '거리의싸움꾼 테마(도트)', '-', '싸움꾼이 차를 부수는 도트 그림, 도트 길', '0.2.11', '확인 필요', 'src/nexthuddot.h'),
    ('우리가 변경', '길안내', '플로팅: 앞서가는 차와 세 줄무늬', '떠 있는 V자 화살표, 20 m부터 흐려져 사라짐', '흰 쿠페를 따라감. 0 m에서도 남고, 돈 만큼 직진으로 이어짐', '0.4.0', '확인 필요', 'src/nexthudlead.h, docs/design/turn-arrows.md'),
    ('원본 그대로', '평상시', '주행 모드 색·모드 배너', '스포츠 빨강, 에코 프로 하늘색, 바뀔 때 번짐', '같음', '색을 바꾼 패치는 보관', '동작', 'nexthud.h 1680-1700'),
    ('우리가 변경', '평상시', 'M TrackView', '회전계 막대(0~8), 기어, 정보 줄', '0~7, 커지는 숫자, 6500 rpm 깜빡임, 토크 줄(지금 토크, 1분 최대 토크와 마력)', '0.2.8, 0.2.9. 고르면 길안내 방식은 표시 안 함', '확인 필요', 'patches/nexthud-07-v0.2.8-viewtrack.patch'),
    ('원본 그대로', '평상시', '정보 줄: 날짜·시간·주행시간', '윗줄·아랫줄에 표시', '같음', '', '동작', 'nexthud.h 741-746'),
    ('우리가 변경', '화면', '기어 표시', 'P R N D(M) 줄. 끔·윗줄·아랫줄·왼쪽 세로', '지금 기어 + RPM 막대 + 거리 막대. 세로(기본)·가로·끄기', '0.2.7. 기본값은 0.5.3부터 세로. 거리 숫자는 80% 고정에 방향 화살표, 차로는 8칸까지', '확인 필요', 'patches/nexthud-06-v0.2.7-view.patch'),
    ('우리가 추가', '메뉴', '베타 기능 > 티맵 차로 표시 (화면 읽기)', '-', 'iDrive 화면의 차로 표시를 1초마다 읽어 그림. 처음에는 꺼짐', '0.2.9. nexthud_aa_lanes', '확인 필요', 'src/adapter.h, src/lanecard.h'),
    ('우리가 변경', '화면', '스포츠 화면(기어 표시 끄기)', '빨강·초록 링, 큰 숫자와 단위', '트랙뷰 색 링, 링 안에 들어가는 숫자, 작은 단위', '0.2.9', '확인 필요', 'src/nexthudsport.h'),
    ('우리가 추가', '화면', 'G 미터 (Beta), 온도, 주행 가능 거리, 고도', '-', '차 값 다섯 개를 더 받아 그림. RPM·토크는 받는 횟수를 줄임', '0.5.0', '확인 필요', 'src/nexthudg.h, patches/nexthud-25-v0.5.0-car.patch, docs/design/car-info.md'),
    ('우리가 변경', '화면', '그림이 계기판에 나올 때', '그대로 그림', '기어 표시, 스포츠 화면, M TrackView 게이지를 숨김', '0.2.9. 설정은 그대로', '확인 필요', 'patches/nexthud-08-v0.2.9-beta-units.patch'),
    ('우리가 추가', '길안내', '그다음 회전의 자리', '-', '이번 안내 아래의 두 줄째. 메뉴는 0.5.2에서 뺌', '안드로이드 오토가 값을 보내지 않아 비어 있음', '부분 동작', 'patches/nexthud-06-v0.2.7-view.patch'),
    ('원본 그대로', '평상시', '깜빡이, 깜빡이 때 뒷모습', 'CDS 깜빡이', '같음', '', '동작', 'nexthudcds.h'),
    ('원본 그대로', '후진', '후진 화면, R 기어 거리 경고', 'CDS 주차 센서', '같음', '', '동작', 'nexthud.h 6190-6230'),
    ('원본 그대로', '공통', '순정 HUD 자리 보호', '속도·제한속도·크루즈·앞차·차간 거리 자리는 안 그림', '같음', '', '동작', 'nexthud.h 712-720'),
    ('원본 그대로', '공통', '설정 반영', '메뉴에서 바꾸면 바로, 아니면 2초마다', '같음', '', '동작', 'nexthud.h 5605-5612'),
    ('원본 + 입력 연결', '길안내', '회전 방향·거리·도로명', 'CarPlay 길안내(mm-ipod 훅)', 'nbt-aad가 계기판으로 보내는 신호를 읽어 넣음', '카펫·카드형은 원본 그림, 플로팅은 앞서가는 차(0.4.0)', '동작', 'src/kombidec.h, nhstate.h'),
    ('원본 + 입력 연결', '길안내', '차로', 'CarPlay 차로', 'nbt-aad 차로 (가야 할 차로 밝게)', '', '동작', 'nhstate.h'),
    ('원본 + 입력 연결', '길안내', '다음 안내 (멀 때)', '300 m보다 멀면 다음 안내', '같은 입력으로 동작', '', '동작', 'nexthud.h'),
    ('원본 + 입력 연결', '평상시', '노래·가수', '아이폰 재생 정보', 'nbt-aad 재생 정보(/dev/shmem/nbt-aad-media)', '', '동작', 'nhstate.h readMedia'),
    ('원본 + 입력 연결', '공통', '연결 중 HUD 유지', 'CarPlay 연결 중 NEXTHUD 화면', '안드로이드 오토 연결 중 유지, 끊기면 15초 뒤 순정', '', '동작', 'adapter.h'),
    ('원본 + 입력 연결', '공통', 'iDrive 길안내 중 순정에 양보', '순정 내비가 안내하면 NEXTHUD 닫음', 'iDrive 로그(sloginfo)로 판단해 같은 신호(bmw=1)', '', '동작', 'routewatch.h'),
    ('원본 + 입력 연결', '경고', '경찰청 과속 카메라', 'GPS 위치·방향으로 500 m 앞 카메라', '차 GPS와 속도, 1초마다 계산한 진행 방향을 넣음', '과속 경고 출처를 "경찰청 데이터"로', '확인 필요', 'nexthud.h 1781-1816'),
    ('원본 + 입력 연결', '경고', '구간단속', '시작~끝 카메라 사이 "구간" 경고', '같은 위치·방향 입력', '평균속도 표시는 원본에도 없음', '확인 필요', 'nexthud.h 1941-2009'),
    ('원본 + 입력 연결', '평상시', '지역 이름', 'GPS 위치로 시군구', '차 GPS', '', '확인 필요', 'nexthud.h 5818-5830'),
    ('원본 + 입력 연결', '평상시', '주행거리', 'GPS 속도를 더함', '차 자체 속도', '', '확인 필요', 'nexthud.h 5816'),
    ('원본 + 입력 연결', '경고', '거리 경고 "자동"', '8 km/h 미만, 앞 센서 60 cm', '차 자체 속도로 판단', '', '확인 필요', 'nexthud.h 6190-6230'),
    ('원본 + 입력 연결', '길안내', '지난 회전 붙잡기', '회전 직후 안내를 진행 방향·거리로 잠시 유지', '원본 1.6의 값으로 켬(35 %, 28 m, 5초)', '0.4.0. 전에는 0 m가 길게 남았음', '확인 필요', 'nexthud.h 5703-5790'),
    ('원본 + 입력 연결', '경고', '순정 내비 경고 출처, 순정 경고 기억', '순정 내비 경고창 글을 읽어 표시·기억', '어댑터가 이미 엿듣는 계기판 신호에서 순정 내비(client 1)의 경고 글을 읽어 넣음(원본 규칙)', '순정 경고를 꺼 두면 아무 일도 안 함. 그때는 출처를 "경찰청 데이터"로', '확인 필요', 'nhstate.h bmwMessage'),
    ('원본 + 입력 연결', '시작', '인사 문구의 이름', '아이폰 이름으로 인사', '안드로이드 오토 연결 때 nbt-aad 로그에서 블루투스 연결 폰 이름을 읽어 넣음', 'nbt-aad가 로그 문구를 바꾸면 이름만 빠짐', '확인 필요', 'nhstate.h PhoneScan'),
    ('우리가 변경', '메뉴', '"HUD에 CarPlay 길안내" 항목 뺌', 'CarPlay 길안내 훅 켜기', '메뉴에 없음', '안드로이드 오토는 훅이 필요 없음', '해당 없음', 'tools/package.sh'),
    ('원본 + 입력 연결', '메뉴', '"업데이트·관리" (USB 설치, 이전 버전, 디버그 로그)', 'USB의 G30 패치(nbtevo-carplay-advanced)', 'USB의 nexthud-aa/plugin(zip의 "USB에 복사" 폴더), 백업은 설치 도구와 같은 곳', '0.3.0부터 다시 보임. 진행 단계와 결과 안내를 더함', '해당 없음', 'patches/nexthud-05-v0.1.0-usb-update.patch, tests/test_update.sh'),
    ('우리가 변경', '부팅', '부팅 때 어댑터도 시작', 'NEXTHUD만 시작', 'boot.sh가 어댑터(libnexthud-aa.so)도 시작', '', '동작', 'tools/package.sh'),
    ('우리가 추가', '어댑터', '안드로이드 오토 길안내 중계', '-', 'nbt-aad의 신호를 받아 NEXTHUD에 넣음. NEXTHUD가 켜진 동안에는 계기판에 넘기지 않고, 꺼지면 넘김', '0.2.0. 켜진 동안 계기판의 nbt-aad 화살표·곡 제목은 쉼', '동작', 'src/relay.h, adapter.h'),
    ('우리가 추가', '어댑터', '차 속도·GPS·진행 방향 넣기', '-', 'CarPlayMenu가 GPS 위치도 적게 하고(nexthud-02-v0.1.0-car-gps.patch), 어댑터가 speed·lat·lon·course로', '진행 방향: 1초마다, 10 km/h 미만은 유지', '확인 필요', 'nhstate.h readCar'),
    ('우리가 추가', '메뉴', 'HUD 테마 > 숫자 폰트', '-', '모든 숫자와 영어: Pretendard(기본, 원본과 같음), Saira 얇게, Saira, Goldman, R One, Michroma, Michroma 굵게, Chakra Petch', '', '동작', 'nexthud-03-v0.1.0-number-font.patch'),
    ('우리가 추가', '도구', '설치 도구', 'carplay-advanced.sh(SSH)', '02_Install.cmd(Windows 더블클릭: 상태 먼저, 처음 설치·업데이트·상태 요약·켜고 끄기·제거, 주소·비밀번호 자동), install.sh(macOS·Linux)', '', '동작', '02_Install.cmd, tools/install.ps1, install.sh, unit.sh'),
    ('우리가 추가', '도구', 'PC 뷰어, 기능명세서', '-', 'PC에서 원본 그리기 코드로 화면 확인, 이 엑셀', '', '동작', 'viewer/, tools/spec_xlsx.py'),
    ('수용 불가 (입력 없음)', '길안내', '남은 거리 항목·막대', '목적지까지 남은 거리', '안 나옴 (rem=0)', 'nbt-aad는 휴대폰에서 받지만 계기판 신호·로그에 없음. nbt-aad를 고쳐야 하는데 QNX SDP 6.5(qcc, 라이선스)가 필요해 보류', '동작 안 함', 'nhstate.h'),
    ('수용 불가 (입력 없음)', '길안내', '도착 화면', '남은 거리 60 m 안이면 3초', '안 나옴', '남은 거리가 없음(QNX SDP 6.5(qcc, 라이선스)가 필요해 보류)', '동작 안 함', 'nexthud.h'),
    ('수용 불가 (입력 없음)', '길안내', '출구 번호', '고속도로 출구 번호', '안 나옴', '안드로이드 오토 메시지에 고속도로 출구 번호 칸이 없음(회전교차로 몇 번째 출구는 nbt-aad만 갖고 있음, QNX SDP 6.5(qcc, 라이선스)가 필요해 보류)', '동작 안 함', 'nhstate.h'),
    ('CarPlay 전용 (해당 없음)', '메뉴', 'CarPlay 전체 화면, 경고창 아래 차로 표시(시험)', 'CarPlay 화면 설정', '메뉴에 남아 있지만 안드로이드 오토와 무관', '', '해당 없음', 'CarPlayMenu.xml'),
    ('CarPlay 전용 (해당 없음)', '길안내', '길안내 방식 "KOMBI"', 'CarPlay 화살표를 계기판으로', '계기판은 nbt-aad가 그림', 'HUD에서 어떻게 보이는지 실차 확인 필요', '확인 필요', 'nexthud.h'),
    ('CarPlay 전용 (해당 없음)', '설치', 'CarPlay 길안내 훅(librghook), 터치패드 훅(libcppinch)', 'mm-ipod·Connectivity에 넣는 CarPlay용 훅', '설치하지 않음', '안드로이드 오토에 쓰이지 않음', '해당 없음', 'tools/package.sh'),
    ('보관 (나중에 검토)', '길안내', '방향 표시기 (플로팅 왼쪽 위 회전 그림)', '거리 숫자만', '적용 안 함', '원본 카드형이 이미 회전 그림을 씀', '해당 없음', 'later/nexthud-direction-indicator.patch'),
    ('보관 (나중에 검토)', '길안내', '회전 화살표 사라지는 연출', '20 m부터 흐려짐', '적용 안 함', '0.4.0의 앞서가는 차로 필요 없어짐', '해당 없음', 'later/nexthud-turn-out.patch'),
    ('보관 (나중에 검토)', '평상시', 'M TrackView 레드존', '노랑 5000, 주황 6000, 빨강 6800', '적용 안 함', '', '해당 없음', 'later/nexthud-mtv-redzone.patch'),
    ('보관 (나중에 검토)', '평상시', '모드 차 그릴 색', '차 전체 빨강·하늘색', '적용 안 함', '', '해당 없음', 'later/nexthud-mode-car.patch'),
    ('보관 (나중에 검토)', '평상시', '스포츠 게이지 색', '초록·앰버·빨강', '적용 안 함', '', '해당 없음', 'later/nexthud-sport-panel.patch'),
]


def review(wb):
    ws = wb.active
    ws.title = '기능 리뷰'
    heads = ['분류', '영역', '기능', '원본 (CarPlay)', '지금 (안드로이드 오토 + nexthud-aa)', '이유·메모', 'AA 지금', '근거']
    ws.append(heads)
    for c in ws[1]:
        c.font = Font(name=F, bold=True, color='FFFFFF', size=10)
        c.fill = HEAD
        c.alignment = Alignment(vertical='center', wrap_text=True)
        c.border = BOX
    for r in REVIEW:
        ws.append(list(r))
        fill = PatternFill('solid', fgColor=CAT[r[0]][0])
        for c in ws[ws.max_row]:
            c.fill = fill
            c.font = Font(name=F, size=10, bold=c.column in (1, 7))
            c.alignment = Alignment(vertical='top', wrap_text=True)
            c.border = BOX
    for i, w in enumerate([20, 9, 30, 32, 40, 36, 11, 26], 1):
        ws.column_dimensions[get_column_letter(i)].width = w
    ws.freeze_panes = 'D2'
    ws.auto_filter.ref = ws.dimensions
    # the legend beside the table: each colour, its meaning, how many rows
    ws.cell(row=1, column=10, value='색 (분류)').font = Font(name=F, bold=True, size=10)
    ws.cell(row=1, column=11, value='뜻').font = Font(name=F, bold=True, size=10)
    ws.cell(row=1, column=12, value='줄 수').font = Font(name=F, bold=True, size=10)
    for i, (k, (col, txt)) in enumerate(CAT.items(), 2):
        a = ws.cell(row=i, column=10, value=k)
        a.fill = PatternFill('solid', fgColor=col)
        a.font = Font(name=F, bold=True, size=10)
        ws.cell(row=i, column=11, value=txt).font = Font(name=F, size=10)
        ws.cell(row=i, column=11).alignment = Alignment(wrap_text=True, vertical='top')
        ws.cell(row=i, column=12, value=sum(1 for r in REVIEW if r[0] == k)).font = Font(name=F, size=10)
        for c in (10, 11, 12):
            ws.cell(row=i, column=c).border = BOX
    ws.column_dimensions['I'].width = 2
    ws.column_dimensions['J'].width = 22
    ws.column_dimensions['K'].width = 44
    ws.column_dimensions['L'].width = 7
    assert all(r[0] in CAT and r[6] in STATE for r in REVIEW)  # every row in a known class and state


def sheet(wb, title, headers, rows, widths, state_col=None, first=False):
    ws = wb.active if first else wb.create_sheet()
    ws.title = title
    ws.append(headers)
    for c in ws[1]:
        c.font = Font(name=F, bold=True, color='FFFFFF', size=10)
        c.fill = HEAD
        c.alignment = Alignment(vertical='center', wrap_text=True)
        c.border = BOX
    for r in rows:
        ws.append(list(r))
    for row in ws.iter_rows(min_row=2):
        for c in row:
            c.font = Font(name=F, size=10)
            c.alignment = Alignment(vertical='top', wrap_text=True)
            c.border = BOX
        if state_col is not None:
            c = row[state_col]
            if c.value in STATE:
                c.fill = PatternFill('solid', fgColor=STATE[c.value])
                c.font = Font(name=F, size=10, bold=True)
    for i, w in enumerate(widths, 1):
        ws.column_dimensions[get_column_letter(i)].width = w
    ws.freeze_panes = 'B2' if len(headers) > 3 else 'A2'
    ws.auto_filter.ref = ws.dimensions
    if state_col is not None:
        dv = DataValidation(type='list', formula1='"' + ','.join(STATE) + '"', allow_blank=True)
        ws.add_data_validation(dv)
        col = get_column_letter(state_col + 1)
        dv.add(f'{col}2:{col}{ws.max_row}')
    return ws


def main():
    wb = Workbook()
    review(wb)
    ws = wb.create_sheet()
    ws.title = '읽는 법'
    lines = [
        ('NEXTHUD 기능 명세서', True),
        ('대상: G30-ID6/NEXTHUD dc5f680 (G30-NEXTHUD v1.3 beta, CarPlay용). 소스에서 직접 읽어 정리 (src/nexthud.h, src/cpm.cpp, plugin/CarPlayMenu.xml, src/texts.py, CHANGELOG.md).', False),
        ('목적: 원본이 어떤 조건에서 무엇을 하는지 먼저 정하고, 안드로이드 오토(nexthud-aa)에서 무엇을 바꿀지 이 표를 기준으로 결정.', False),
        ('', False),
        ('시트', True),
        ('기능 리뷰: 원본 기능마다 지금 어떤 상태인지 분류(원본 그대로, 입력 연결, 변경, 추가, 수용 불가, CarPlay 전용, 보관)와 줄 색으로', False),
        ('메뉴 설정: iDrive 메뉴(NEXTHUD 설정 > NEXTHUD. 원본 이름은 CarPlay 고급 설정)의 모든 항목, 선택지, 기본값, 설정 파일, 동작', False),
        ('화면 우선순위: 어떤 조건에서 어떤 화면이 이기는지 (위가 우선)', False),
        ('기능 상세: 화면별 기능의 조건, 동작, 수치와 타이밍', False),
        ('입력 데이터: NEXTHUD가 읽는 값, CarPlay에서의 출처, nexthud-aa가 지금 주는 값', False),
        ('우리 변경 대조: nexthud-aa 패치가 원본의 어느 동작을 바꿨는지, 명세 기준 판단 제안', False),
        ('', False),
        ('"AA 지금" 칸 (안드로이드 오토 + nexthud-aa 현재)', True),
    ] + [(f'{k}: ' + {'동작': '원본처럼 동작 (실차 확인 여부는 메모 칸)', '부분 동작': '일부만 동작, 메모 칸에 빠지는 것', '동작 안 함': '필요한 데이터가 없어 동작하지 않음', '해당 없음': 'CarPlay 전용이거나 숨겨진 항목', '확인 필요': '실차나 추가 확인이 필요'}[k], False) for k in STATE] + [
        ('', False),
        ('"근거" 칸은 원본 소스의 파일과 줄(또는 버전 주석). 줄 번호는 dc5f680 기준.', False),
        ('메뉴 이름은 실제 iDrive 한국어 문구(texts.py), 메뉴 구조는 CarPlayMenu.xml과 build.sh가 남기는 페이지 기준.', False),
        ('지금 버전: nexthud-aa 0.4.0 (NEXTHUD v1.4 beta 5902ece + 패치).', False),
        ('실차 확인: 0.2.2로 주행해 HUD 유지, 화살표, 도로명, 날짜·시간, 지역 이름, 기어, 과속 경고(보호구역)를 봤음. 0.2.7부터 바뀐 화면은 PC에서만 확인. 자세한 것은 docs/design/testing.md.', False),
    ]
    for i, (t, b) in enumerate(lines, 1):
        c = ws.cell(row=i, column=1, value=t)
        c.font = Font(name=F, size=14 if i == 1 else 10, bold=b)
        c.alignment = Alignment(wrap_text=True, vertical='top')
        for k, v in STATE.items():
            if t.startswith(k + ':'):
                c.fill = PatternFill('solid', fgColor=v)
    ws.column_dimensions['A'].width = 120

    sheet(wb, '메뉴 설정', ['메뉴 경로', '항목', '종류', '선택지 (=저장 값)', '기본값', '설정 파일', '동작 (원본, CarPlay)', '필요한 데이터', 'AA 지금', 'AA 메모', '근거'],
          MENU, [26, 24, 9, 34, 20, 28, 52, 22, 11, 34, 24], state_col=8)
    sheet(wb, '화면 우선순위', ['순위', '화면', '들어가는 조건', '나오는 조건', '비고', 'AA 지금', '근거'], PRIO, [7, 22, 50, 34, 44, 11, 26], state_col=5)
    sheet(wb, '기능 상세', ['영역', '기능', '조건', '동작 (원본)', '수치·타이밍', '관련 설정', '필요한 데이터', 'AA 지금', 'AA 메모', '근거'],
          FEAT, [10, 22, 36, 60, 16, 20, 24, 11, 28, 24], state_col=7)
    sheet(wb, '입력 데이터', ['상태 키 / CDS', '뜻', 'CarPlay에서 출처', 'nexthud-aa가 주는 값', '영향받는 기능', 'AA 지금'], INPUT, [30, 28, 34, 36, 44, 11], state_col=5)
    sheet(wb, '우리 변경 대조', ['nexthud-aa 패치', '원본 동작', '바꾼 것', '요청', '판단: 적용 또는 later/ 보관'], OURS, [32, 46, 46, 22, 50])
    wb.save(OUT)
    print(OUT, len(MENU), len(PRIO), len(FEAT), len(INPUT), len(OURS))


if __name__ == '__main__':
    main()
