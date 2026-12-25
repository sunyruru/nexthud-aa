# carsim 의 시나리오. sc_이름(make, rnd) 하나가 차 한 대. 돌려주는 값: 메모, 또는 ('BUG', 메모).
from carsim import *


def sc_base(make, rnd):
    """멈춘 채 안내 중, 아무것도 안 함: 안내가 계속 나와야 한다"""
    c = make()
    c.start()
    cars_basic(c)
    p = Phone(c, m=300, s=30)
    p.start()
    c.sleep(25)
    t = c.now()
    c.sleep(20)
    r = c.spans(t)
    return ('ok' if [x[2] for x in r] == [True] else 'BUG', str([(round(a, 1), round(b, 1), v) for a, b, v in r]))


# ---- 보기 도구
def shown(d):  # 길안내 그림이 정말 나왔나 (테마 이름 안내 5초 등은 아님)
    return 'route' in d['scene'] and 'notice' not in d['scene']


def gone(c, since, least=1.0):
    """since 부터 길안내 그림이 아닌 구간들 (least 초보다 긴 것)"""
    return [(round(a, 1), round(b - a, 1)) for a, b, v in c.spans(since, shown) if not v and b - a >= least]


def why(c):  # 두 기록에서 사라진 까닭으로 보이는 줄
    k = ('CLEAR', 'APPROACH', 'YIELD', 'not shown', 'route off', 'shown again', 'rejected')
    return '; '.join([l.strip() for n in ('nbt-aad.log', 'out.adapter') for l in c.log(n).splitlines() if any(x in l for x in k)][-5:])


def verdict(c, since, least=1.0):
    g = gone(c, since, least)
    return ('BUG', '길안내 사라짐 (시각, 길이) %s: %s' % (g[:6], why(c))) if g else ('ok', '계속 나옴')


# ---- 버그 1: 멈춰서 설정을 바꾸는데 길안내가 사라짐
def sc_b1_two_min(make, rnd):
    """D로 서서 거리 그대로, 2분 넘게 메뉴 만지기"""
    c = make(speed=8)
    c.start()
    cars_basic(c)
    p = Phone(c, m=280, s=30)
    p.start()
    c.sleep(20)
    t = c.now()
    for i in range(16):
        c.menu('tune nexthud_font %d' % (0, 4, 5, 2)[i % 4])
        c.sleep(10)
    return verdict(c, t)


def sc_b1_settings_90s(make, rnd):
    """멈춘 뒤 90초 안에 테마, 하위 테마, 길안내 모양을 여러 번: 설정 바꾸기만으로 사라지나 (테마 이름 5초는 뺀다)"""
    c = make(speed=6)
    c.start()
    cars_basic(c)
    p = Phone(c, m=280, s=30)
    p.start()
    c.sleep(20)
    t = c.now()
    for l in ('nexthud_theme 1', 'nexthud_neon_style 1', 'nexthud_neon_style 2', 'nexthud_neon_style 3', 'nexthud_neon_style 4', 'nexthud_theme 0', 'nexthud_theme 9', 'nexthud_theme 7',
              'nexthud_theme 1', 'nexthud_neon_style 0', 'nexthud_gear_line 3', 'nexthud_gear_line 2'):
        c.menu('tune ' + l)
        c.sleep(7)
    r = c.spans(t, lambda d: d['have'] and d['known'])
    return ('ok', '안내 값은 끊기지 않음; 테마 이름에 가려진 시간 %s' % gone(c, t)) if [x[2] for x in r] == [True] else ('BUG', '%s %s' % (r, why(c)))


def sc_b1_track_and_back(make, rnd):
    """M TrackView 로 바꿨다가 돌아오기 (길안내 모양이 '표시 안 함'으로 바뀌는 테마)"""
    c = make()
    c.start()
    cars_basic(c)
    Phone(c, m=280, s=30).start()
    c.sleep(20)
    c.menu('tune nexthud_theme 8')
    c.sleep(8)
    c.menu('tune nexthud_theme 1')
    t = c.now()
    c.sleep(22)
    back = [a for a, b, v in c.spans(t) if v]
    return ('BUG' if not back or back[0] - t > 15 else 'ok', '길안내 값이 돌아오기까지 %s초, 그 뒤 테마 이름이 5초 가림 (들어오는 그림이 도는 동안 메뉴 값을 읽지 않음)' % (round(back[0] - t, 1) if back else '안 돌아옴, 22'))


def sc_b1_roads_far(make, rnd):
    """TMAP 이 같은 안내의 길 이름을 돌려 보내고(nbt-aad 이슈 129) 다음 안내까지 60초 이상 남음: 설정은 안 만짐"""
    return roads_far(make)


def roads_far(make, **kw):
    c = make(**kw)
    c.start()
    cars_basic(c, kmh=30)
    p = Phone(c, m=400, s=40, roads=('Road_A', 'Road_B', 'Road_C'))
    p.start()
    c.sleep(20)
    t = c.now()
    p.s = 80  # 신호 대기에 걸려 남은 시간이 늘어남
    c.cds('driving.speedActual', speedActual=0)
    c.sleep(30)
    return verdict(c, t)


def sc_b1_one_road_far(make, rnd):
    """위와 같지만 길 이름은 하나 (비교)"""
    c = make()
    c.start()
    cars_basic(c, kmh=30)
    p = Phone(c, m=400, s=40)
    p.start()
    c.sleep(20)
    t = c.now()
    p.s = 80
    c.sleep(30)
    return verdict(c, t)


def status_gap(make, st, sec, s=80, **kw):
    c = make(**kw)
    c.start()
    cars_basic(c)
    p = Phone(c, m=700, s=40)
    p.start()
    c.sleep(20)
    p.s = s
    c.sleep(5)
    t = c.now()
    p.status = st
    c.mark('폰 상태 %d' % st)
    c.sleep(sec)
    p.status = 1
    c.mark('폰 상태 1')
    c.sleep(25)
    return verdict(c, t)


def sc_gap_reroute_5s(make, rnd):
    """다시 찾는 중 5초"""
    return status_gap(make, 3, 5)


def sc_gap_reroute_12s(make, rnd):
    """다시 찾는 중 12초, 돌아온 뒤 다음 안내까지 80초: 계속 안 나오나"""
    return status_gap(make, 3, 12)


def sc_gap_reroute_12s_near(make, rnd):
    """위와 같지만 돌아온 뒤 30초 남음 (비교)"""
    return status_gap(make, 3, 12, 30)


def restart(make, who, sec=0.5):
    c = make()
    c.start()
    cars_basic(c)
    Phone(c, m=280, s=30).start()
    c.sleep(20)
    t = c.now()
    c.mark(who + ' 다시 시작')
    c.stop(who)
    c.sleep(sec)
    c.start(who)
    c.sleep(40)
    return verdict(c, t, 3 if who != 'hud' else 20)


def sc_restart_adapter(make, rnd):
    """어댑터만 다시 시작 (멈춰 있어 거리 그대로)"""
    return restart(make, 'adapter')


def sc_restart_hud(make, rnd):
    """NEXTHUD 만 다시 시작"""
    return restart(make, 'hud')


def sc_slog_replay(make, rnd):
    """시스템 로그에 순정 길안내 시작 줄이 한 번 나옴 (지도 미리 보기 등): 끝 줄이 없으면 돌아오나"""
    c = make()
    c.start()
    cars_basic(c)
    Phone(c, m=280, s=30).start()
    for i in range(20):  # 차의 로그에는 늘 다른 줄이 흐른다 (첫 줄부터 3초는 읽지 않는다)
        open(SHM + 'sim.slog', 'a').write('Jan 01 00:00:00    5    10     0  other line\n')
        c.sleep(1)
    t = c.now()
    c.slog('NavNBTEvoController RouteGuidanceStarted')
    c.sleep(20)
    return verdict(c, t)


# ---- 버그 2: 사이버펑크, 기어 세로
def gauge(make, theme, line, **kw):
    c = make(dump=1000, **kw)
    c.start()
    cars_basic(c, rpm=800)
    p = Phone(c, m=1400, s=40)
    p.start()
    c.sleep(16)
    c.menu('tune nexthud_theme %d' % theme)
    c.menu('tune nexthud_gear_line %d' % line)
    c.sleep(10)
    c.mark('깜빡이 켬')
    c.cds('controls.turnSignal', turnSignal=1)
    c.sleep(5)
    c.cds('controls.turnSignal', turnSignal=2)
    c.sleep(5)
    p.m = 300
    c.mark('300 m')
    c.sleep(6)
    p.status = 2
    c.mark('안내 끝')
    c.sleep(10)
    return ('ok', '그림은 눈으로 본다')


def sc_b2_cyber_upright(make, rnd):
    """사이버펑크 + 세로: 1.4 km, 깜빡이 왼쪽/오른쪽, 300 m, 안내 끝"""
    return gauge(make, 1, 3)


# ---- 버그 3: 앞 장애물 화면
F2 = ('left1', 'left2', 'left3', 'left4', 'right4', 'right3', 'right2', 'right1')


def pdc(c, v, name='PDCRangeFront2'):
    c.cds('sensors.' + name, **{name: dict(zip(F2, v))})


def near(make, vals, route=False, kmh=0, before=None, fat=False):
    c = make()
    c.start()
    cars_basic(c, kmh=kmh)
    if before:
        before(c)
    if route:
        Phone(c, m=280, s=30).start()
    if fat:  # 값마다 파일에 들어가는 한도보다 길게 (차가 이만큼 길게 보내는지는 모른다)
        pad = 'x' * 150
        g = dict(zip(F2, [253] * 8), pad=pad)
        for n in ('PDCRangeRear', 'PDCRangeRear2'):
            c.cds('sensors.' + n, **{n: g})
        c.cds('navigation.GPSPosition', GPSPosition=dict(latitude=37.1234567, longitude=127.1234567, pad=pad))
        for n in ('driving.shiftIndicator', 'driving.drivingStyle', 'driving.mode35up', 'sensors.PDCStatus', 'engine.torque'):
            c.cds(n, **{n.split('.')[1]: 1, 'pad': pad})
        c.cds('driving.mode', mode=1, pad=pad), c.cds('engine.RPMSpeed', RPMSpeed=12345, pad=pad)
    c.sleep(20)
    t = c.now()
    c.mark('앞 물체 %s' % (vals,))
    pdc(c, vals)
    c.sleep(8)
    ok = any(v and b - a > 2 for a, b, v in c.spans(t, lambda d: 'reverse' in d['scene']))
    car = c.log('nexthud.car')
    tail = [l for l in car.replace('\0', '').splitlines() if l.startswith(('pdcf', 'cspeed'))]
    return ('ok' if ok else 'BUG', '%s; 차 값 %s, 파일 길이 %d' % ('앞 거리 화면 나옴' if ok else '앞 거리 화면이 안 나옴', tail, len(car.rstrip('\0'))))


def sc_b3_middle(make, rnd):
    """멈춤, 안내 없음, 앞 가운데 30 cm"""
    return near(make, [253, 253, 253, 30, 30, 253, 253, 253])


def sc_b3_route(make, rnd):
    """같지만 길안내 중"""
    return near(make, [253, 253, 253, 30, 30, 253, 253, 253], route=True)


def sc_b3_corner(make, rnd):
    """같지만 앞 모서리 (왼쪽 바깥 20 cm)"""
    return near(make, [20, 25, 253, 253, 253, 253, 253, 253])


def sc_b3_fat(make, rnd):
    """앞 가운데 30 cm, 다른 차 값이 모두 한도까지 길 때 (차 값 파일이 잘려 속도를 잃나)"""
    return near(make, [253, 253, 253, 30, 30, 253, 253, 253], fat=True)


def sc_b3_first_pair(make, rnd):
    """차가 첫 번째 이름(PDCRangeFront)도 한 번 보낸 적이 있을 때"""
    return near(make, [253, 253, 253, 30, 30, 253, 253, 253], before=lambda c: c.cds('sensors.PDCRangeFront', PDCRangeFront=dict(outLeft=255)))


def sc_b3_zero(make, rnd):
    """0 cm (아주 가까움)"""
    return near(make, [253, 253, 0, 0, 0, 0, 253, 253])


LOOKS = [('neon%d' % k, 1, k) for k in range(5)] + [('basic', 0, 0), ('close', 7, 0), ('dot', 9, 0), ('mtv', 8, 0)]


def sc_fuzz_blink_sheet(make, rnd, seed=[0]):
    """기어 세로, 테마 하나(seed 0..8): 0 m / 길안내 없음에서 왼쪽, 오른쪽 깜빡이 (그림 모음용)"""
    name, th, ne = LOOKS[make.seed]
    c = make(dump=1, speed=4, sett=dict(nexthud_theme=th, nexthud_neon_style=ne, nexthud_gear_line=3, nexthud_no_intro=1, nexthud_route_style=6 if th == 1 else 5))
    c.start()
    cars_basic(c, rpm=715)
    p = Phone(c, m=1400, s=40)
    p.start()
    c.sleep(8)
    for what in ('0', 'idle'):
        if what == 'idle':
            p.status = 2
            c.sleep(9)  # nbt-aad 는 끝남을 8초 기다린다
        else:
            p.m = float(what)
        c.sleep(3.5)
        for v in (1, 2):
            c.cds('controls.turnSignal', turnSignal=v)
            c.mark('W %s %s %s' % (name, what, 'LR'[v - 1]))
            c.sleep(1.5)
            c.mark('E')
            c.cds('controls.turnSignal', turnSignal=0)
            c.sleep(0.6)
    return ('ok', '그림 모음')


def sc_b1_two_min_track(make, rnd):
    """0 m 에서 멈춰 2분 넘게 (차 기록과 같은 순서), P 가 아니라 D"""
    c = make(speed=8)
    c.start()
    cars_basic(c)
    p = Phone(c, m=0, s=-1)
    p.start()
    c.sleep(20)
    t = c.now()
    c.sleep(135)
    return verdict(c, t)


def sc_clock_on(make, rnd):
    """시계 줄(길안내가 없을 때 신호로 옴)을 켠 채: 다시 찾기 12초 뒤 30초 남은 안내가 돌아오나, 1분마다 시계가 바뀌어도 되나"""
    return status_gap(make, 3, 12, 30, flags=('kombi-nav', 'kombi-clock', 'kombi-media'))


def sc_torn(make, rnd):
    """상태 파일을 비우고 쓰는 사이가 30 ms 벌어짐: 화면이 끊기나"""
    c = make(torn=30)
    c.start()
    cars_basic(c)
    p = Phone(c, m=900, s=40, mps=8)
    p.start()
    c.sleep(20)
    t = c.now()
    c.sleep(40)
    return verdict(c, t, 0.05)


def sc_hud_stall(make, rnd):
    """NEXTHUD 가 12초 멈췄다가 깨어남 (어댑터는 10초 넘으면 계기판에 넘긴다)"""
    c = make()
    c.start()
    cars_basic(c)
    p = Phone(c, m=900, s=40, mps=2)
    p.start()
    c.sleep(20)
    c.mark('NEXTHUD 멈춤'), c.pause('hud', 12), c.mark('깨어남')
    t = c.now() + 2
    c.sleep(25)
    return verdict(c, t)


def sc_adapter_stall(make, rnd):
    """어댑터가 7초 멈췄다가 깨어남"""
    c = make()
    c.start()
    cars_basic(c)
    p = Phone(c, m=900, s=40, mps=2)
    p.start()
    c.sleep(20)
    c.pause('adapter', 7)
    t = c.now() + 2
    c.sleep(25)
    return verdict(c, t)


# ---- 넓게 흔들기: 폰은 계속 안내 중(남은 시간 45초 아래, nbt-aad 가 보여 주는 조건)이고, 설정과 차 상태와 신호를 마구 바꾼다.
# 어느 순간이든 "지금 화면이 어때야 하나"를 알고 있으므로, 바뀐 뒤 충분히 지났는데 다르면 버그로 적는다.
TUNE = dict(nexthud_theme=(0, 1, 9, 8, 7), nexthud_neon_style=(0, 1, 2, 3, 4), nexthud_route_style=(5, 1, 6, 7, 9), nexthud_gear_line=(2, 3, 0), nexthud_font=(0, 4, 5, 2, 3, 6, 7, 8),
            nexthud_road_color=(0, 1, 2, 3, 4, 5, 6), nexthud_near=(0, 1), nexthud_mtv_gauge=(0, 1), nexthud_greet=(0, 1, 5, 7), nexthud_speed_src=(0, 1, 2))
# nexthud_song_once 는 0.5.2 까지, nexthud_no_song_once 는 0.5.3 부터: 없는 쪽은 아무 일도 하지 않는다
FLIP = ('nexthud_no_intro', 'nexthud_no_song', 'nexthud_song_once', 'nexthud_no_song_once', 'nexthud_no_turn_rear', 'nexthud_no_learn')
LINE = ('nexthud_line_date', 'nexthud_line_time', 'nexthud_line_song', 'nexthud_line_range', 'nexthud_rline_street', 'nexthud_rline_rem', 'nexthud_rline_song')


def sc_fuzz_all(make, rnd, secs=100, plan=None):
    """난수 하나 = 100초(가상) 주행: 설정, 기어, 깜빡이, 속도, 안내 바뀜, 짧은 끊김, 프로그램 멈춤과 다시 시작"""
    c = make(speed=5, sett=dict(nexthud_gear_line=2), torn=rnd.choice((0, 0, 20)), frame=rnd.choice((60, 80)), flags=('kombi-nav',) + rnd.choice(((), ('kombi-clock',), ('kombi-clock', 'kombi-media'))))
    c.start()
    e = dict(theme=0, style=5, gauge=2, gear='1', turn=0, rpm=750, kmh=0, guide=True, near=0, off=False)  # 지금 있어야 할 모습
    tl, dirty = [], {}

    def touch(*keys, grace=3.0):
        t = c.now()
        for k in keys:
            dirty.setdefault(k, []).append((t, t + grace))
        tl.append((t, dict(e)))
    cars_basic(c)
    p = Phone(c, typ=8, m=900, s=30)

    def turned(ph):  # 회전 지점을 지나면 TMAP 은 곧 다음 안내를 보낸다
        ph.typ, ph.roads, ph.m = rnd.choice((7, 8, 9, 10, 26, 36)), ('Road_%d' % rnd.randrange(99),), float(rnd.choice((300, 700, 1500)))
        touch('dist', grace=22), touch('route', grace=6)
    p.turned = turned
    p.start()
    touch('route', grace=20), touch('theme', 'gear', 'turn', 'rpm', 'dist', 'gauge', grace=20)
    c.sleep(20)
    end = c.now() + secs
    while c.now() < end:
        a = rnd.choices(('tune', 'theme', 'style', 'flip', 'line', 'turn', 'gear', 'speed', 'next', 'road', 'gap', 'quiet', 'stall', 'hud', 'media', 'mode', 'rpm', 'wait'),
                        (5, 3, 3, 1, 2, 4, 3, 4, 4, 2, 2, 1, 1, .5, 1, 1, 2, 3))[0]
        if a in ('tune', 'theme', 'style'):
            f = dict(theme='nexthud_theme', style='nexthud_route_style').get(a) or rnd.choice([k for k in TUNE if k not in ('nexthud_theme', 'nexthud_route_style')])
            v = rnd.choice(TUNE[f])
            c.menu('tune %s %d' % (f, v))
            if f == 'nexthud_theme':
                was = e['theme']
                e['theme'], e['style'] = v, {1: 6, 8: 9}.get(v, 5)
                touch('theme', 'gauge')
                touch('route', grace=14)  # 테마 이름 5초, 기존 경로 안내에서 돌아올 때 10초
            elif f == 'nexthud_route_style':
                touch('route', grace=16 if e['style'] == 1 or v == 1 else 3)
                e['style'] = v
                touch('route', grace=16 if v == 1 else 3)
            elif f == 'nexthud_gear_line':
                e['gauge'] = {2: 2, 3: 1, 0: 0}[v]
                touch('gauge')
        elif a == 'flip':
            c.menu('flip ' + rnd.choice(FLIP))
        elif a == 'line':
            c.menu('line %s %d' % (rnd.choice(LINE), rnd.choice((1, 2))))
        elif a == 'turn':
            e['turn'] = rnd.choice((0, 1, 2, 3))
            c.mark('깜빡이 %d' % e['turn']), c.cds('controls.turnSignal', turnSignal=e['turn'])
            touch('turn', grace=92 if e['turn'] in (0, 3) else 3)  # 비상등 붙잡기(90초)는 원본의 규칙
        elif a == 'gear':
            g = rnd.choice((5, 6, 8, 12, 2, 3, 1))
            e['gear'] = {1: 'N', 2: 'R', 3: 'P'}.get(g) or str(g - 4)
            c.mark('기어 ' + e['gear']), c.cds('driving.gear', gear=g)
            touch('gear'), touch('route', 'dist', grace=6)
        elif a == 'speed':
            kmh = 0 if e['gear'] in 'PN' else rnd.choice((0, 0, 7, 20, 50, 100))
            e['kmh'], p.mps = kmh, kmh / 3.6
            c.mark('속도 %d' % kmh), c.cds('driving.speedActual', speedActual=kmh)
            touch('dist', grace=5)
        elif a == 'next' or p.m <= 0 and rnd.random() < .5:
            p.typ, p.roads, p.m = rnd.choice((5, 6, 7, 8, 9, 10, 25, 26, 35, 36, 41)), ('Road_%d' % rnd.randrange(99),), float(rnd.choice((40, 150, 300, 700, 1500, 3000)))
            c.mark('다음 안내 %d, %d m' % (p.typ, p.m)), touch('dist', grace=22), touch('route', grace=6)
        elif a == 'road':
            n = rnd.randrange(99)
            p.roads = tuple('Road_%d%s' % (n, x) for x in 'abc'[:rnd.choice((1, 2, 3))])
            c.mark('길 이름 %d개가 돌아감' % len(p.roads))
            touch('dist', grace=22)
        elif a in ('gap', 'quiet'):
            c.mark(a)
            if a == 'gap':
                p.status = 3
            else:
                p.quiet = True
            c.sleep(rnd.uniform(1, 6))
            p.status, p.quiet = 1, False
            touch('dist', 'route', grace=6)
        elif a == 'stall':
            who, sec = rnd.choice(('adapter', 'phone', 'menu', 'hud')), rnd.uniform(1, 9)
            c.mark('%s 가 %.0f초 멈춤' % (who, sec))
            touch('route', 'dist', 'theme', 'gear', 'turn', 'rpm', 'gauge', grace=sec + 6)
            c.pause(who, sec)
        elif a == 'hud':
            c.mark('NEXTHUD 다시 시작'), c.stop('hud'), c.start('hud')
            touch('route', 'dist', 'theme', 'gear', 'turn', 'rpm', 'gauge', grace=22)
        elif a == 'media':
            c.phone('media ' + rnd.choice(('song=Song %d|artist=Someone|state=playing' % rnd.randrange(9), '')))
        elif a == 'mode':
            c.cds('driving.mode', mode=rnd.randrange(1, 8))
        elif a == 'rpm':
            e['rpm'] = rnd.choice((0, 715, 2000, 5200, 6500))
            c.mark('rpm %d' % e['rpm']), c.cds('engine.RPMSpeed', RPMSpeed=e['rpm']), touch('rpm')
        tl.append((c.now(), dict(e)))
        c.sleep(rnd.choice((.05, .3, 1, 3, 6)))
    # ---- 견주기
    def settled(k, t):
        return not any(a - .3 <= t <= b for a, b in dirty.get(k, []))
    bad, i, lastt = {}, 0, None
    tr = c.trace()
    for t, d in tr:
        while i + 1 < len(tl) and tl[i + 1][0] <= t:
            i += 1
        x = tl[i][1]
        if t < tl[0][0] or d['scene'] == '' or 'intro' in d['scene']:  # 들어오는 그림이 도는 동안은 아무 값도 읽지 않는다 (sc_intro_* 가 따로 본다)
            continue
        rev = x['gear'] == 'R'
        want = x['style'] not in (1, 9) and not rev
        ck = []
        if settled('route', t) and settled('gear', t) and x['gear'] != 'P':  # P 에서 숨는 것은 정해진 규칙
            ck.append(('안내', shown(d), want or (x['style'] == 1 and None)))
        if settled('theme', t):
            ck.append(('테마', (d['theme'], d['mtv']), (x['theme'] if x['theme'] in (1, 7) else 0, int(x['theme'] == 8))))
        if settled('gear', t):
            ck.append(('기어', str(d['gear']), x['gear']))
            if settled('route', t):
                ck.append(('후진 화면', 'reverse' in d['scene'], rev))
        if settled('turn', t):
            ck.append(('깜빡이', d['turn'], x['turn']))
        if settled('rpm', t):
            ck.append(('rpm', d['rpm'], x['rpm']))
        if settled('dist', t) and settled('route', t) and want and p.mps == 0 and x['kmh'] == 0 and shown(d) and x['gauge'] and x['style'] != 7:
            m = d['dist']
            if m == 0:  # 막대: 채우는 규칙은 버전마다 다르지만(1000 m부터, 또는 안내마다 1/5부터) 0 m 에서는 늘 가득
                ck.append(('거리 막대', d['gdist'] > 15500, True))
        for n, got, exp in ck:
            if exp is not None and got != exp:
                bad.setdefault(n, []).append((t, got, exp))
    if tr:
        for (a, _), (b, _) in zip(tr, tr[1:]):
            if b - a > 7 and settled('route', a) and settled('route', b):
                bad.setdefault('그림 끊김', []).append((a, round(b - a, 1), 0))
    r = []
    for n, l in bad.items():
        run = [l[0]]
        for v in l[1:] + [(1e9, 0, 0)]:  # 1초 넘게 이어진 것만
            if v[0] - run[-1][0] > 1.2:
                if run[-1][0] - run[0][0] > 1.0 or n == '그림 끊김':
                    r.append('%s %.1f~%.1f: %s (있어야 할 것 %s)' % (n, run[0][0], run[-1][0], run[0][1], run[0][2]))
                run = []
            run.append(v)
    p.end()
    return ('BUG', ' / '.join(r[:4])) if r else ('ok', '%d장' % len(tr))


def intro_reverse(make, theme, when, **sett):
    c = make(speed=2, sett=dict(nexthud_theme=theme, **sett))
    if when == 'start':
        c.start()
        cars_basic(c)
        c.phone('ui connected')
        t = c.now()
        c.cds('driving.gear', gear=2)
    else:
        c.start()
        cars_basic(c)
        c.phone('ui connected')
        c.sleep(25)
        c.menu('tune nexthud_theme %d' % theme)
        c.menu('tune nexthud_theme %d' % when)
        c.sleep(1)
        c.cds('driving.gear', gear=2)
        c.sleep(3)  # 후진 화면이 나온 뒤, 테마 이름(5초)이 끝나면 그림이 끼어든다
        t = c.now()
    c.sleep(16)
    sp = [s for s in c.spans(t, lambda d: 'reverse' in d['scene']) if not s[2]]
    gap = round(sum(b - a for a, b, _ in sp), 1)
    return ('BUG' if gap > (4.5 if when == 'start' else 2) else 'ok', '후진인데 후진 화면이 안 나온 시간 %.1f초 %s' % (gap, [(round(a - t, 1), round(b - t, 1)) for a, b, _ in sp]))


def sc_intro_start_reverse(make, rnd):
    """HUD 가 켜지자마자 후진 (주차장에서 바로 뒤로 나오기), 기본 테마"""
    return intro_reverse(make, 0, 'start')


def sc_intro_start_reverse_mtv(make, rnd):
    """HUD 가 켜지자마자 후진, M TrackView"""
    return intro_reverse(make, 8, 'start')


def sc_intro_off_start_reverse(make, rnd):
    """HUD 가 켜지자마자 후진, 시작 그림을 끈 경우 (피하는 방법)"""
    return intro_reverse(make, 0, 'start', nexthud_no_intro=1)


def sc_intro_off_theme_reverse(make, rnd):
    """테마를 바꾸고 곧바로 후진, 시작 그림을 끈 경우 (피하는 방법)"""
    return intro_reverse(make, 0, 8, nexthud_no_intro=1)


def sc_intro_theme_reverse(make, rnd):
    """테마를 바꾸고 곧바로 후진: 테마 이름이 끝난 뒤 들어오는 그림이 후진 화면을 덮나"""
    return intro_reverse(make, 0, 8)


ANY = dict(env=dict(NBT_KOMBI_NAV_APPROACH='off'))  # nbt-aad 메뉴 Show directions 의 At any distance(항상): 50초 규칙이 없다


def sc_any_roads_far(make, rnd):
    """b1_roads_far 와 같지만 Show directions 가 "항상" """
    return roads_far(make, **ANY)


def sc_any_reroute_12s(make, rnd):
    """gap_reroute_12s 와 같지만 Show directions 가 "항상" """
    return status_gap(make, 3, 12, **ANY)


def sc_restart_adapter_drive(make, rnd):
    """달리는 중에 어댑터만 다시 켜짐: 거리 신호만으로 돌아오나"""
    c = make()
    c.start()
    cars_basic(c, kmh=36)
    p = Phone(c, m=900, s=30, mps=10)
    p.start()
    c.sleep(20)
    c.stop('adapter'), c.start('adapter')
    t = c.now()
    c.sleep(40)
    p.typ, p.roads, p.m = 7, ('Road_B',), 500.0
    c.mark('다음 안내'), c.sleep(8)
    return verdict(c, t, 4)


def intro_mid(make, theme, wait=3, **sett):
    """인트로가 도는 중간에 R, 6초 뒤 D: 곧 후진 화면이 나오고, D 뒤에는 평소 화면으로"""
    c = make(speed=2, sett=dict(nexthud_theme=theme, **sett))
    c.start()
    cars_basic(c), c.phone('ui connected')
    c.sleep(wait)
    t = c.now()
    c.mark('R'), c.cds('driving.gear', gear=2)
    c.sleep(16)
    on = [a for a, b, v in c.spans(t, lambda d: 'reverse' in d['scene']) if v]
    u = c.now()
    c.mark('D'), c.cds('driving.gear', gear=5)
    c.sleep(16)
    back = [a for a, b, v in c.spans(u, lambda d: 'idle' in d['scene'] and 'reverse' not in d['scene']) if v]
    late, back = on[0] - t if on else 99, back[0] - u if back else 99
    return ('BUG' if late > 3.6 or back > 3.6 else 'ok', 'R 뒤 후진 화면까지 %.1f초, D 뒤 평소 화면까지 %.1f초' % (late, back))


def sc_intro_mid_reverse(make, rnd):
    """인트로 중간에 R, 기본 테마"""
    return intro_mid(make, 0)


def sc_reverse_plain(make, rnd):
    """견줄 기준: 인트로가 다 끝난 평소 화면에서 R (차가 돌아서는 그림이 있다)"""
    return intro_mid(make, 0, wait=25)


def sc_intro_mid_reverse_cyber(make, rnd):
    """인트로 중간에 R, 사이버펑크"""
    return intro_mid(make, 1)


def sc_intro_mid_reverse_close(make, rnd):
    """인트로 중간에 R, 클로즈업"""
    return intro_mid(make, 7)


def sc_intro_mid_reverse_mtv(make, rnd):
    """인트로 중간에 R, M TrackView"""
    return intro_mid(make, 8)


def sc_intro_whole(make, rnd):
    """R 이 아니면 인트로가 끝까지 나오나 (N, D, P 로 바꿔도)"""
    c = make(speed=2)
    c.start()
    cars_basic(c, gear=3), c.phone('ui connected')
    for g in (1, 5, 3):
        c.sleep(2.5), c.cds('driving.gear', gear=g)
    c.sleep(12)
    l = [x for x in c.log('nexthud.log').splitlines() if ' frames' in x]
    return ('ok' if l and 'stopped' not in l[0] and int(l[0].split(' of ')[0].split()[-1]) > 64 else 'BUG', l[0][-60:] if l else '인트로 기록 없음')


def sc_car_values(make, rnd):
    """온도, 연료, 고도, 가속도가 nexthud.car 에 제대로 적히나. 토크와 가속도는 보여 줄 때만 구독하나"""
    c, bad = make(speed=5), []

    def carx():
        c.sleep(1)
        return next((l.split()[1:] for l in open(SHM + 'nexthud.car') if l.startswith('carx ')), None)

    def want(what, w):
        got = carx()
        if got != w.split():
            bad.append('%s: %s, 나온 것 %s' % (what, w, ' '.join(got or ['없음'])))
    c.start()
    cars_basic(c, mode=4)
    want('처음', ' '.join(['-9999'] * 8))
    c.cds('navigation.GPSExtendedInfo', GPSExtendedInfo=dict(altitude=132, heading=10, quality=3, speed=40))
    c.cds('sensors.fuel', fuel=dict(range=48, reserve=1, tanklevel=9))
    c.cds('sensors.temperatureExterior', temperatureExterior=-2.5)
    c.cds('engine.temperature', temperature=dict(engine=62, oil=41))
    want('값이 온 뒤', '132 48 1 -25 41 62 -9999 -9999')
    n = len(c.log('carplaymenu.log'))
    c.cds('driving.acceleration', acceleration=dict(lateral=1.5, longitudinal=-3))
    if carx()[6:] != ['-9999', '-9999']:
        bad.append('구독하지 않은 가속도가 들어옴')
    c.menu('flip nexthud_sport_g'), c.cds('driving.mode', mode=3), c.sleep(3)
    c.cds('driving.acceleration', acceleration=dict(lateral=1.5, longitudinal=-3))
    want('스포츠', '132 48 1 -25 41 62 150 -300')
    c.cds('driving.mode', mode=4), c.sleep(5)
    if 'torque off' in c.log('carplaymenu.log')[n:]:
        bad.append('모드를 바꾸자마자 끊음')
    c.sleep(12)
    l = c.log('carplaymenu.log')[n:]
    if 'torque on, acceleration on' not in l or 'torque off, acceleration off' not in l:
        bad.append('구독 기록: ' + ' / '.join(x[-60:] for x in l.splitlines() if 'CDS: torque' in x))
    c.cds('driving.acceleration', acceleration=dict(lateral=2, longitudinal=2)), c.sleep(1)
    if c.log('carplaymenu.log').count('모르는 메뉴 명령') != 2:  # 처음(구독 전)과 지금
        bad.append('끊은 뒤에도 값이 들어옴')
    return 'BUG' if bad else 'ok', '; '.join(bad)


def sc_car_rpm_gap(make, rnd):
    """간격을 준 RPM 이 안 오는 차: 달리는데 6초 동안 없으면 간격 없이 다시 구독"""
    c = make(speed=5)
    c.start()
    cars_basic(c, kmh=30)
    for v in range(31, 43):
        c.sleep(1), c.cds('driving.speedActual', speedActual=v)
    c.sleep(1)
    ok = 'no rpm while driving' in c.log('carplaymenu.log')
    c.cds('engine.RPMSpeed', RPMSpeed=2100), c.sleep(1)
    ok = ok and any(l.startswith('rpm 2100 ') for l in open(SHM + 'nexthud.car'))
    c.cds('engine.RPMSpeed', RPMSpeed=300), c.sleep(3)
    stop = any(l.startswith('rpm 0 ') for l in open(SHM + 'nexthud.car'))
    return ('ok' if ok and stop else 'BUG'), '다시 구독 %s, 시동 끔 0 %s' % (ok, stop)


# 재현되지만 이미 아는 것(docs/design/sim-gaps.md). 고치면 여기서 지운다. 여기에 없는 BUG 는 새로 어긋난 것이다.
KNOWN = dict(
    b1_roads_far='길 이름이 바뀌면 새 안내로 봄 + 50초 규칙 (nbt-aad)', gap_reroute_12s='8초 넘는 다시 찾기 + 50초 규칙 (nbt-aad)', gap_reroute_12s_near='8초 넘는 다시 찾기 (nbt-aad)',
    any_reroute_12s='8초 넘는 다시 찾기 (nbt-aad)', clock_on='8초 넘는 다시 찾기 (nbt-aad)', restart_adapter='어댑터가 다시 켜지면 다음 안내까지 모름', restart_adapter_drive='어댑터가 다시 켜지면 다음 안내까지 모름',
    slog_replay='순정 길안내에 양보하는 규칙', b3_route='길안내 중에는 앞 거리 화면이 없음 (정해진 규칙)', b3_corner='모서리 센서는 안 봄 (정해진 규칙)',
    b3_first_pair='첫 이름의 센서 값이 한 번이라도 오면 둘째 이름을 안 봄 (NEXTHUD)')
# 옛 버전(v0.3.0, v0.4.0)에만 있는 것: 지금 소스에서 다시 나오면 BUG 다
OLD = dict({n: '들어오는 그림이 후진 화면을 막음 (이슈 2, 고침)' for n in ('intro_start_reverse', 'intro_start_reverse_mtv', 'intro_theme_reverse', 'intro_mid_reverse',
                                                                 'intro_mid_reverse_cyber', 'intro_mid_reverse_close', 'intro_mid_reverse_mtv')},
           b1_two_min='서 있으면 2분 뒤 숨김 (이슈 1, 고침)', b1_two_min_track='서 있으면 2분 뒤 숨김 (이슈 1, 고침)')
