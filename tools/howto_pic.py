#!/usr/bin/env python3
# docs/img/how-it-works.png: 동작 원리 그림. HUD 화면은 docs/img/guide-screens.png(tools/samples.py)의 첫 칸.
#   python tools/howto_pic.py      (Edge, Pillow, 받아 둔 NEXTHUD의 Pretendard 글꼴 필요)
import base64, io, os, subprocess, tempfile
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/')
W, H = 831, 1590
b = io.BytesIO()
Image.open(ROOT + '/docs/img/guide-screens.png').convert('RGB').crop((14, 34, 429, 274)).save(b, 'PNG')
hud = base64.b64encode(b.getvalue()).decode()
font = 'file:///' + ROOT + '/out/pkg-build/nexthud/tools/nexthud/fonts/Pretendard-SemiBold.otf'
INK, SUB, PHONE, CAR, BOX = '#14212b', '#52626e', '#0a93ad', '#c97a00', '#ffffff'

def t(x, y, s, size=26, fill=INK, a='start'):
    return f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" text-anchor="{a}">{s}</text>'
def box(x, y, w, h, fill=BOX, stroke='#c5d0d8', r=14, sw=2):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>'
def line(d, c, sw=9):  # 굵은 선과 화살촉
    return f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{sw}" stroke-linejoin="round" marker-end="url(#m{"p" if c == PHONE else "c" if c == CAR else "g"})"/>'
def chip(x, y, w, s, c):
    return box(x, y, w, 50, c, c, 25) + t(x + w / 2, y + 34, s, 25, '#fff', 'middle')
def head(i, c):
    return f'<marker id="m{i}" viewBox="0 0 10 10" refX="4" refY="5" markerWidth="3.2" markerHeight="3.2" orient="auto"><path d="M0 0L10 5L0 10Z" fill="{c}"/></marker>'

s = [f'<defs>{head("p", PHONE)}{head("c", CAR)}{head("g", "#7b8a95")}</defs>', f'<rect width="{W}" height="{H}" fill="#edf2f5"/>',
     t(48, 82, '휴대폰 길안내가 HUD 그림이 되기까지', 42), t(48, 126, 'nbt-aad가 받은 길안내 신호로 NEXTHUD-AA가 그림을 그립니다.', 25, SUB)]
# 휴대폰
s += [box(84, 168, 112, 186, INK, INK, 18), box(92, 180, 96, 162, '#dfe9ee', '#dfe9ee', 8),
      f'<path d="M124 334V262Q124 244 142 244H168" fill="none" stroke="{PHONE}" stroke-width="12"/><path d="M160 226L186 244L160 262Z" fill="{PHONE}"/>',
      t(236, 236, '휴대폰', 36), t(236, 278, '티맵 같은 내비 앱이 길을 안내합니다.', 26, SUB)]
# 헤드유닛
s += [box(30, 446, 771, 566, '#dce5ea', '#aebcc6', 22), t(782, 486, '차 안의 헤드유닛 (iDrive)', 24, SUB, 'end'),
      line('M140 362V494', PHONE), t(172, 410, '무선 안드로이드 오토', 25, PHONE),
      box(54, 512, 723, 106), t(82, 556, 'nbt-aad', 34), t(82, 595, '안드로이드 오토를 차에서 켜 주고, 길안내 신호를 보냅니다.', 25, SUB),
      line('M140 618V801', PHONE), chip(82, 662, 116, '우회전', PHONE), chip(210, 662, 110, '180 m', PHONE), chip(332, 662, 132, '강남대로', PHONE), t(172, 752, '신호를 받음', 25, PHONE),
      box(500, 640, 277, 122, '#fff6e6', CAR), t(520, 678, '차에서 읽는 값', 26, CAR), t(520, 712, '기어, RPM, 속도, 위치', 24, SUB), t(520, 744, '+ 단속 카메라 자료', 24, SUB),
      line('M638 762V801', CAR),
      box(54, 820, 723, 168, INK, INK), t(82, 872, 'NEXTHUD-AA', 38, '#fff'), t(82, 916, '신호와 차의 값을 모아 HUD 화면을 직접 그립니다.', 26, '#c9d6de'),
      t(82, 956, '테마, 게이지, 차 그림이 되는 까닭입니다.', 26, '#c9d6de')]
# HUD
s += [line('M415 988V1058', '#7b8a95'), t(447, 1048, '완성된 그림', 25, SUB),
      f'<path d="M96 1078H735L801 1400H30Z" fill="#000" stroke="#8fa0ac" stroke-width="5" stroke-linejoin="round"/>',
      f'<image href="data:image/png;base64,{hud}" x="188" y="1092" width="456" height="264"/>',
      f'<path d="M180 1104V1286" stroke="{PHONE}" stroke-width="6"/><path d="M180 1298V1346" stroke="{CAR}" stroke-width="6"/>',
      t(166, 1203, '휴대폰', 23, '#4cc9df', 'end'), t(166, 1330, '차', 23, '#f0a63a', 'end'),
      t(415, 1386, '앞 유리의 순정 HUD', 24, '#c9d6de', 'middle'),
      f'<rect x="40" y="1420" width="22" height="22" rx="4" fill="{PHONE}"/>', t(74, 1440, '휴대폰에서 온 것: 화살표, 거리, 길 이름', 24),
      f'<rect x="520" y="1420" width="22" height="22" rx="4" fill="{CAR}"/>', t(554, 1440, '차에서 온 것: 기어, RPM', 24)]
# 끄면
s += [f'<path d="M30 1466H801" stroke="#aebcc6" stroke-width="2"/>', t(40, 1506, 'NEXTHUD를 끄면', 27),
      t(40, 1541, '신호가 계기판으로 그대로 가서 nbt-aad의 기본 화살표가 나옵니다.', 24, SUB), t(40, 1572, '언제든 메뉴에서 다시 켤 수 있습니다.', 24, SUB)]
html = f'<meta charset="utf-8"><style>@font-face{{font-family:P;src:url("{font}")}}body{{margin:0}}svg{{display:block;font-family:P}}</style><svg width="{W}" height="{H}" viewBox="0 0 {W} {H}" xmlns="http://www.w3.org/2000/svg">{"".join(s)}</svg>'
with tempfile.TemporaryDirectory(dir=ROOT + '/out', ignore_cleanup_errors=True) as d:
    open(d + '/p.html', 'w', encoding='utf-8').write(html)
    out = ROOT + '/docs/img/how-it-works.png'
    subprocess.run(['C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', '--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run', '--force-device-scale-factor=2',
                    '--user-data-dir=' + d + '/prof', f'--window-size={W},{H}', '--screenshot=' + out, 'file:///' + d.replace('\\', '/') + '/p.html'], check=True, capture_output=True, timeout=80)
    im = Image.open(out).convert('RGB'); print(im.size)
    im.save(out, optimize=True); print(os.path.getsize(out))
