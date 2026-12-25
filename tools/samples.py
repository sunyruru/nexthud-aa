#!/usr/bin/env python3
# The guide's and README's pictures docs/img/guide-*.png (drive modes, screens, gauges, number fonts), drawn by the viewer's engine
# (viewer/sim.wasm.js, tools/sim.sh): NEXTHUD's own screens with made-up data. Run again after tools/sim.sh.
#   python tools/samples.py [node [sheet ...]]      (needs node and Pillow)
import base64, gzip, json, os, re, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROUTE = {'route': 1, 'gear': 7}
AT = {**ROUTE, 'type': 12, 'angle': 0, 'dist': 45, 'rem': 45, 'road': '테스트로'}  # nearly there; end: the route ends
SPORT = {'mode': 3, 'gear': 8, 'rpm': 4750, 'tq': 296}
LANES = 'nl=4\nlane0=0 1000 1 -90 0 0 0\nlane1=0 1000 1 0 0 0 0\nlane2=0 1000 1 0 0 0 0\nlane3=2 90 2 0 90 0 0\nlane_live=1\nlane_own=1\n'
# x: altitude, range, reserve, outside x10, oil, coolant; g: the accelerations one after the other, across and along, m/s2 x 100, the last one stays
WARM, KANGNAM = '50 412 0 174 96 90', [37.5116, 127.0592]
G = ['-540 0', '590 0', '0 690', '0 -640']
CYBER = [('A 네온', 4), ('B 야간 도시', 3), ('C 번개', 0), ('D 불꽃', 2), ('E 홀로그램', 1)]
FONTS = [('Pretendard (기본)', 0), ('Saira 얇게', 8), ('Saira', 3), ('Goldman', 4), ('R One', 5), ('Michroma', 6), ('Michroma 굵게', 7), ('Chakra Petch', 2)]
NOLINE = {'line_drive': 0, 'line_dist': 0}
RANGE, TEMP = {**NOLINE, 'line_range': 1, 'line_temp': 0}, {**NOLINE, 'line_place': 0, 'line_temp': 1}
SHEETS = {  # file: (columns, [(label, what is not as in the script's V: NEXTHUD's simulator values, cfg: the menu's files)])
    'guide-modes': (2, [('컴포트', {}), ('에코 프로', {'mode': 9}), ('스포츠', SPORT), ('스포츠, 기어 표시 끄기', {**SPORT, 'cfg': {'gear_line': 0}})]),
    'guide-screens': (3, [
        ('길안내 방식: 기본', ROUTE), ('길안내 방식: 플로팅', {**ROUTE, 'cfg': {'route_style': 6}}), ('길안내 방식: 카드형', {**ROUTE, 'cfg': {'route_style': 7}}),
        ('테마: 사이버펑크', {'cfg': {'theme': 1}}), ('테마: 사이버펑크, 길안내 중', {**ROUTE, 'cfg': {'theme': 1}}), ('테마: 클로즈업', {'cfg': {'theme': 7}}),
        ('테마: M TrackView', {'mode': 3, 'rpm': 5400, 'tq': 240, 'cfg': {'theme': 8}}), ('과속 경고', {'warn': 1}), ('후진할 때 거리', {'gear': 2})]),
    '../design/img/now': (3, [  # docs/design/current.md
        ('플로팅: 900 m', {**ROUTE, 'dist': 900, 'cfg': {'route_style': 6}}), ('플로팅: 회전 40 m', {**ROUTE, 'dist': 40, 'cfg': {'route_style': 6}}), ('플로팅: 과속', {**ROUTE, 'warn': 1, 'over': 1, 'cfg': {'route_style': 6}})]
        + [('사이버펑크 ' + n, {'cfg': {'theme': 1, 'neon_style': k}}) for n, k in CYBER] + [('사이버펑크 %s: 길안내' % n, {**ROUTE, 'cfg': {'theme': 1, 'neon_style': k}}) for n, k in CYBER]
        + [('거리의싸움꾼', {'cfg': {'theme': 9}}), ('거리의싸움꾼: 길안내', {**ROUTE, 'cfg': {'theme': 9}})]),
    '../design/img/cards': (3, [(n, {**ROUTE, 'cfg': {'route_style': 7}, **v}) for n, v in (  # docs/design/cards.md
        ('우회전 180 m', {}), ('80 m, 차로', {'dist': 80, 'lanes': LANES}), ('긴 이름, 오른쪽 깜빡이', {'dist': 1200, 'road': '분당수서간도시고속화도로', 'sig': 2}),
        ('유턴', {'type': 4, 'angle': -180, 'dist': 250}), ('단속 카메라', {'warn': 1}), ('게이지 끄기', {'cfg': {'route_style': 7, 'gear_line': 0}}))]),
    '../design/img/arrival-words': (3, [(f'{h}시', {**AT, 'end': 1, 'hour': h, 'cfg': c}) for h, c in (  # docs/design/arrival.md: after the end
        (7, {}), (14, {}), (19, {}), (23, {}), (23, {'theme': 1}), (14, {'theme': 8}))]),
    '../design/img/arrival': (3, [  # docs/design/arrival.md
        ('전: 마지막 회전이 남음', {**ROUTE, 'dist': 40, 'road': '테스트로'}), ('목적지 60 m 안', AT), ('안내가 끝난 뒤 6초', {**AT, 'end': 1})]
        + [(n, {**AT, 'cfg': c}) for n, c in (('카드형', {'route_style': 7}), ('사이버펑크', {'theme': 1}), ('거리의싸움꾼', {'theme': 9}), ('M TrackView', {'theme': 8}), ('M TrackView, 게이지 아래', {'theme': 8, 'mtv_gauge': 1}), ('M TrackView, G 미터', {'theme': 8, 'mtv_gauge': 2}))]),
    'guide-trackview': (3, [
        ('게이지 위', {'rpm': 2100, 'tq': 230, 'cfg': {'theme': 8}}), ('게이지 위, 4500 rpm', {'mode': 3, 'gear': 8, 'rpm': 4500, 'tq': 342, 'cfg': {'theme': 8}}), ('6500 rpm부터 깜빡임', {'mode': 3, 'gear': 8, 'rpm': 6700, 'tq': 245, 'cfg': {'theme': 8}}),
        ('게이지 아래', {'rpm': 2100, 'tq': 230, 'cfg': {'theme': 8, 'mtv_gauge': 1}}), ('길안내 중: 회전 300 m 앞부터', {**ROUTE, 'rpm': 3100, 'tq': 180, 'cfg': {'theme': 8}}), ('과속 경고', {'warn': 1, 'rpm': 2600, 'tq': 120, 'cfg': {'theme': 8}})]),
    'guide-gauges': (3, [(n + s, {**v, 'cfg': {**v.get('cfg', {}), 'gear_line': g}}) for n, g in (('세로로 보기', 3), ('가로', 2), ('끄기', 0)) for s, v in (
        ('', {'rpm': 2200}), (': 길안내', {**ROUTE, 'dist': 250, 'rpm': 3400}), (': 비상등, 차로', {**ROUTE, 'dist': 120, 'rpm': 900, 'sig': 3, 'lanes': LANES, 'cfg': {'route_style': 6}}))]),
    'guide-info': (3, [
        ('지역 · 고도 · 주행 가능 거리', {'x': WARM, 'at': KANGNAM, 'cfg': RANGE}), ('예비 연료면 주황', {'mode': 9, 'x': '830 48 1 174 96 90', 'at': [37.3705, 128.3900], 'cfg': RANGE}),
        ('온도: 바깥 · 오일 · 냉각수', {'mode': 3, 'gear': 8, 'rpm': 2600, 'x': WARM, 'cfg': TEMP}), ('추울 때와 예열 중은 하늘색', {'x': '50 412 0 -20 41 62', 'cfg': TEMP}),
        ('길안내 중 아랫줄', {**ROUTE, 'x': WARM, 'cfg': {'rline_drive': 0, 'rline_place': 0}}),
        ('M TrackView 두 줄', {'rpm': 2100, 'tq': 230, 'x': WARM, 'at': KANGNAM, 'cfg': {**RANGE, 'theme': 8, 'line_temp': 2}})]),
    'guide-g': (3, [
        ('스포츠: 가속', {**SPORT, 'g': G + ['60 430'], 'cfg': {'sport_g': 1}}), ('스포츠: 코너', {**SPORT, 'g': G + ['470 40'], 'cfg': {'sport_g': 1}}), ('스포츠: 감속', {**SPORT, 'g': G + ['-80 -610'], 'cfg': {'sport_g': 1}}),
        ('M TrackView: 가속 시작', {**SPORT, 'rpm': 4500, 'g': G + ['100 250'], 'cfg': {'theme': 8, 'mtv_gauge': 2}}), ('M TrackView: 회전 190 m 앞', {**ROUTE, 'dist': 190, 'rpm': 2100, 'g': G + ['-330 -250'], 'cfg': {'theme': 8, 'mtv_gauge': 2}}),
        ('M TrackView: 과속 경고', {'warn': 1, 'rpm': 2600, 'g': G + ['0 0'], 'cfg': {'theme': 8, 'mtv_gauge': 2}})]),
    'guide-fonts': (3, [(n + s, {**v, 'cfg': {**v.get('cfg', {}), 'font': f}}) for n, f in FONTS for s, v in (
        (': 스포츠', {**SPORT, 'cfg': {'gear_line': 0}}), (': 길안내와 기어', {**ROUTE, 'dist': 350, 'rpm': 2200}), (': 과속 경고와 영어 노래', {'warn': 1, 'song': 'Love Dive', 'artist': 'IVE', 'cfg': {'no_song_once': 1, 'line_drive': 0, 'line_dist': 0, 'line_temp': 0}}))]),
}
NAMES = {'theme': {0: '기본', 1: '사이버펑크', 7: '클로즈업', 8: 'M TrackView', 9: '거리의싸움꾼'}, 'mode': {4: '컴포트', 9: '에코 프로', 3: '스포츠'},
         'route_style': {6: '길안내 플로팅', 7: '길안내 카드형'}, 'gear_line': {0: '기어 표시 끄기', 2: '기어 가로'}, 'mtv_gauge': {1: '게이지 아래', 2: '게이지 G 미터'}, 'sport_g': {1: '스포츠 G 미터 켬'},
         'font': {n: '폰트 ' + s for s, n in FONTS if n}, 'neon_style': {n: '하위 테마 ' + s for s, n in CYBER}}
def how(v):  # under each picture's name: the theme, the drive mode and the menu settings that are not as at first, to get the same picture
    c = v.get('cfg', {})
    return ', '.join([NAMES['theme'][c.get('theme', 0)] + ' 테마', NAMES['mode'][v.get('mode', 4)] + ' 모드'] + [NAMES[k][c[k]] for k in ('neon_style', 'mtv_gauge', 'sport_g', 'route_style', 'gear_line', 'font') if c.get(k) in NAMES[k]])


JS = r'''
const fs = require('fs'), [core, wasm, shots, out] = process.argv.slice(2), Sim = require(core), W = fs.readFileSync(wasm), C = '/var/opt/hmi/data/rw/carplaymenu/nexthud_';
const far = m => m >= 1000 ? [(m / 1000).toFixed(1), 0] : [String(m), 2];
JSON.parse(shots).forEach((o, i) => {
  const V = { route: 0, warn: 0, mode: 4, gear: 7, rpm: 1500, tq: 90, dist: 180, rem: 0, type: 2, angle: 90, road: '강남대로', song: '밤편지', artist: '아이유', sig: 0, lanes: 'nl=0\n', cfg: {}, ...o };
  let px = null;
  const s = new Sim(W, { frame: p => { px = Buffer.from(p); }, ...(V.hour === undefined ? {} : { wall: n => Date.UTC(2026, 5, 1, (V.hour + 15) % 24) + n }) });  // hour: Korea's
  s.setFile(C + 'no_intro', '1\n');
  for (const k in V.cfg) s.setFile(C + k, V.cfg[k] + '\n');
  const [ds, du] = far(V.dist), [rs, ru] = V.rem ? far(V.rem) : ['', 0], rev = V.gear === 2, none = '253 253 253 253 253 253 1';
  s.advanceTo(V.sig ? 14250 : 14000, now => {
    const near = V.route && now < 7000 && V.dist < 300, D = near ? 300 : V.dist, S = near ? '300' : ds;  // the distance gauge fills from where the guidance started
    s.setFile('/dev/shmem/nexthud.state', `t=${Math.floor(now)}\nbmw=0\nhave=${V.end && now > 12600 ? 0 : V.route}\nknown=${V.end && now > 12600 ? 0 : V.route}\ntype=${V.type}\nangle=${V.angle}\ndist=${D}\nunits=${du}\ndist_s=${S}\n` +
      `rem=${V.rem}\nrem_u=${ru}\nrem_s=${rs}\nroad=${V.road}\nexit=\n${V.lanes}warn=${V.warn}\nwarn_s=${V.warn ? '60 km/h구간' : ''}\nwarn_n=1\n${V.at ? `lat=${Math.round(V.at[0] * 1e5)}\nlon=${Math.round(V.at[1] * 1e5)}\n` : ''}play=1\ngen=1\nspeed=${V.over ? 900 : 500}\nwho=\nsong=${V.song}\nartist=${V.artist}\nend\n`);
    s.setFile('/dev/shmem/nexthud.car', `nexthud-car 1\ngtest 0\nturn ${V.sig} 1\nhead 0 1\nbrights 0\nparking 0\ngear ${V.gear} 1\nbrake 0 1\nmode ${V.mode} 1\n` +
      `carx ${V.x || '-9999 -9999 -9999 -9999 -9999 -9999'} ${V.g ? V.g[Math.max(0, Math.min(V.g.length - 1, Math.floor(now / 1000) - 6))] : '-9999 -9999'}\npdcf ${none}\npdcr ${rev ? '80 45 45 45 45 80 1' : none}\npdcs ${rev ? 1 : 2} 1\nrawf -\nrawr -\nraws -\nrawm -\nrawf2 -\nrawr2 -\n` +
      `rawsh {"shiftIndicator":0}\nrawds -\nrpm ${V.rpm} 1\ntorque ${V.tq} 1\nrawe - | -\nrawm35 -\nend\n`);
  });
  if (!px) throw new Error('no picture for shot ' + i);
  fs.writeFileSync(out + '/' + i, px);
});
'''
with tempfile.TemporaryDirectory() as t:
    gz = re.search(r'SIM_WASM_GZ = "([^"]+)"', open(ROOT + '/viewer/sim.wasm.js').read()).group(1)
    open(t + '/sim.wasm', 'wb').write(gzip.decompress(base64.b64decode(gz)))
    open(t + '/shots.js', 'w', encoding='utf-8').write(JS)
    f = ImageFont.truetype(next(p for p in ('C:/Windows/Fonts/malgunbd.ttf', '/usr/share/fonts/truetype/nanum/NanumGothic.ttf') if os.path.exists(p)), 20)
    small = f.font_variant(size=15)
    W, H, TOP, GAP = 415, 240, 56, 14
    for name, (cols, shots) in SHEETS.items():
        if sys.argv[2:] and name not in sys.argv[2:]:
            continue
        subprocess.run([sys.argv[1] if len(sys.argv) > 1 else 'node', t + '/shots.js', ROOT + '/viewer/simcore.js', t + '/sim.wasm', json.dumps([v for _, v in shots]), t], check=True)
        pic = Image.new('RGB', (cols * (W + GAP) + GAP, -(-len(shots) // cols) * (H + TOP + GAP)), (38, 42, 48))
        d = ImageDraw.Draw(pic)
        for i, (label, v) in enumerate(shots):
            x, y = GAP + i % cols * (W + GAP), i // cols * (H + TOP + GAP)
            im = Image.frombytes('RGBA', (277, 160), open(t + '/%d' % i, 'rb').read(), 'raw', 'BGRA').convert('RGB')
            pic.paste(im.resize((W, H), Image.LANCZOS), (x, y + TOP))
            d.text((x + 2, y + 4), label, font=f, fill=(225, 230, 236))
            d.text((x + 2, y + 32), how(v), font=small, fill=(150, 160, 172))
            assert d.textlength(how(v), font=small) < W, how(v)
        pic.save(ROOT + '/docs/img/%s.png' % name, optimize=True)
        print(name, pic.size, os.path.getsize(ROOT + '/docs/img/%s.png' % name))
