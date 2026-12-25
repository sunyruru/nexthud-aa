#!/usr/bin/env python3
"""The HUD's icons (the driver, 2026-12-24: a camera and the distance, not a limit sign: the car's own HUD has that one), 15 px high,
as characters of the 20 px text: src/nexthudicons.h. All drawn here, none of BMW's; "출구" dot by dot: the font's is a blur at this size.
  python3 tools/icons.py NEXTHUD_SOURCE_DIR   (for Pretendard; -v: out/icons.png too)
U+E001 a camera, E002 a section check, E003 a protected zone, E004 the motorway's exit, E005 the time driven (E015: its clock, in cyan),
E006 the distance driven (E016: its pin and ruler, in cyan).
And the units (kUn, nexthud.h unitText): km, m, km/h .. in Pretendard drawn at their own size, not a larger letter shrunk: small letters
6, 7 or 8 px high, each letter put where its uprights fall on the pixels; y counts from the figures' foot."""
import math, os, sys
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = os.path.join(sys.argv[1], 'tools/nexthud/fonts/Pretendard-SemiBold.otf')
K, H = 16, 15


class Icon:
    def __init__(s, w):
        s.w, s.im = w, Image.new('L', (w * K, H * K))
        s.d = ImageDraw.Draw(s.im)

    def poly(s, p, v=255):
        s.d.polygon([(x * K, y * K) for x, y in p], fill=v)

    def dot(s, x, y, r, v=255):
        s.d.ellipse([(x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K], fill=v)

    def ring(s, x, y, r, w):
        s.dot(x, y, r)
        s.dot(x, y, r - w, 0)

    def line(s, p, w, v=255):
        s.d.line([(x * K, y * K) for x, y in p], fill=v, width=round(w * K), joint='curve')
        for x, y in p[0], p[-1]:
            s.dot(x, y, w / 2, v)

    def box(s, x0, y0, x1, y1, r, v=255):
        s.d.rounded_rectangle([x0 * K, y0 * K, x1 * K - 1, y1 * K - 1], r * K, fill=v)

    def text(s, x, y, t, z, v=255):  # its middle at y
        s.d.text((x * K, y * K), t, font=ImageFont.truetype(FONT, round(z * K)), fill=v, anchor='lm')

    def glyph(s):  # four levels, as NEXTHUD's glyphs()
        lv = [min(3, (v + 42) // 85) for v in s.im.resize((s.w, H), Image.BOX).tobytes()]
        lv += [0] * (-len(lv) % 4)
        return bytes(lv[i] | lv[i + 1] << 2 | lv[i + 2] << 4 | lv[i + 3] << 6 for i in range(0, len(lv), 4))


def camera(word=''):
    c = Icon(18 + (22 if word else 0))
    c.box(0, 0, c.w, H, 2.6)
    a = math.radians(-17)
    r = lambda p: [(9 + (x - 9) * math.cos(a) - (y - 6) * math.sin(a), 6 + (x - 9) * math.sin(a) + (y - 6) * math.cos(a)) for x, y in p]
    c.line([(15, 2.6), (15, 12.6)], 1.8, 0)  # the post, the arm, the body with its hood, the lens
    c.line([(11.5, 8), (15, 11)], 1.6, 0)
    c.poly(r([(4, 4), (13.4, 4), (13.4, 9.4), (4, 9.4)]), 0)
    c.poly(r([(1.6, 2.6), (13.8, 2.6), (13.8, 4.4), (1.6, 4.4)]), 0)
    c.dot(*r([(6.4, 6.9)])[0], 1.5)
    if word:
        c.text(17.6, 7.5, word, 11, 0)
    return c


EXIT = """
.....#..... .#########.
.#########. .........#.
....###.... .........#.
..##...##.. .........#.
###########            
.....#..... ###########
.#########. .....#.....
.........#. .....#.....
.#########. .....#.....
.#......... .....#.....
.#########. ...........
""".strip('\n').split('\n')


def leave():
    c = Icon(41)
    c.box(0, 0, c.w, H, 2.6)
    c.box(1, 1, c.w - 1, H - 1, 1.8, 0)
    for y, row in enumerate(EXIT):
        for x, v in enumerate(row):
            if v == '#':
                c.box(3 + x, 2 + y, 4 + x, 3 + y, 0)
    c.line([(30, 11.6), (30, 9), (33.5, 5.6)], 1.8)
    c.poly([(31.2, 2.8), (37.6, 2.8), (36.8, 8.4)])
    return c


def car(c, x, y):  # from its side, the front on the right
    t = lambda p: [(x + a, y + b) for a, b in p]
    c.line(t([(1, 8), (.8, 4.6), (1.6, 3.4), (4.6, 3), (8, .7), (14, .7), (17.6, 3.4), (22.2, 4.2), (23.8, 5.6), (24, 8), (22, 8)]), 1.2)
    c.line(t([(9, 8), (16, 8)]), 1.2)
    c.line(t([(6.8, 3.5), (17, 3.5)]), .9)
    c.line(t([(11, 1), (11, 3.5)]), .9)
    c.ring(x + 19, y + 8, 2.6, 1.2)


def driven():
    a, b = Icon(30), Icon(30)
    car(a, 4, 3.5)
    a.dot(6.5, 9, 6.1, 0)
    b.ring(6.5, 9, 5.5, 1.3)
    b.line([(6.5, 6), (6.5, 9), (8.6, 10.2)], 1.2)
    return a, b


def way():
    a, b = Icon(31), Icon(31)
    b.dot(4.5, 4.5, 3.9)
    b.poly([(1.2, 6.4), (7.8, 6.4), (4.5, 11.6)])
    b.dot(4.5, 4.5, 1.5, 0)
    b.box(4, 13, 31, 15, 0)
    for i in range(7):
        b.box(4 + i * 4, 11, 5 + i * 4, 13, 0)
    t = [(12.6, 9.5), (12.4, 6), (13.4, 4.6), (17, 4), (21, 1.5), (30.4, 1.5)]
    a.line(t, 1.2)
    a.line([(20, 4.5), (30.4, 4.5)], .9)
    a.line([(25.5, 1.5), (25.5, 4.5)], .9)
    a.line([(21.6, 9.5), (30.4, 9.5)], 1.2)
    a.ring(17.6, 8.4, 2.4, 1.2)
    return a, b


def thermo():
    c = Icon(9)
    c.line([(4.5, 2.6), (4.5, 11)], 4.6)
    c.dot(4.5, 11.2, 3.7)
    c.line([(4.5, 2.6), (4.5, 10)], 2.2, 0)
    c.line([(4.5, 6.5), (4.5, 11)], 1.3)
    return c


def snow():
    c = Icon(15)
    for k in range(6):
        a = math.radians(k * 60 + 30)
        r = lambda d, e: (7.5 + d * math.cos(a) - e * math.sin(a), 7.5 + d * math.sin(a) + e * math.cos(a))
        c.line([r(0, 0), r(6.7, 0)], 1.5)
        c.line([r(6.3, 2.1), r(4, 0), r(6.3, -2.1)], 1.3)
    return c


def pump():
    c = Icon(15)
    c.box(1, 1, 9.6, 14.2, 1.4)
    c.box(2.8, 2.8, 7.8, 6.4, .5, 0)
    c.box(0, 13, 10.6, 15, .4)
    c.line([(9.5, 8.4), (11.4, 8.4), (11.4, 11.4), (13.6, 11.4), (13.6, 5), (11, 2.4)], 1.5)
    return c


def oilcan():
    c = Icon(22)
    c.poly([(4, 6), (14.4, 6), (15.6, 7.6), (20, 4.4), (21, 5.6), (14.6, 13), (4, 13)])
    c.poly([(5.6, 7.6), (13.6, 7.6), (15.2, 9.4), (13.8, 11.4), (5.6, 11.4)], 0)
    c.line([(4, 7), (1, 5.6), (1, 9.4), (4, 11)], 1.5)
    c.line([(9.5, 6), (9.5, 3.4)], 1.4)
    c.line([(7, 3), (12, 3)], 1.4)
    c.dot(20.6, 9.4, 1.5)
    return c


def coolant():
    c = Icon(17)
    c.line([(8.5, 1.4), (8.5, 8)], 2.2)
    c.dot(8.5, 8.6, 2.3)
    c.line([(9, 2), (12, 2)], 1.5)
    c.line([(9, 5), (12, 5)], 1.5)
    w = lambda y: [(1 + i * .5, y + 1.0 * math.sin(i * .5 * 2 * math.pi / 5)) for i in range(31)]
    c.line([p for p in w(10.2) if p[0] < 5.2], 1.5)
    c.line([p for p in w(10.2) if p[0] > 11.8], 1.5)
    c.line(w(13.4), 1.5)
    return c


def mount():
    c = Icon(18)
    c.poly([(0, 13.5), (6.6, 2), (10, 7.8), (11.6, 5.6), (17.6, 13.5)])
    c.poly([(2.8, 12), (6.6, 5.2), (10.6, 12)], 0)
    return c


HD = 12
def fit(c, h=HD, maxw=99):
    b = c.im.getbbox(); im = c.im.crop(b); k = min(h * K / im.height, maxw * K / im.width)
    w = max(1, round(im.width * k / K)); hh = max(1, round(im.height * k / K))
    r = Icon(w); im = im.resize((w * K, hh * K), Image.LANCZOS); r.im.paste(im, (0, (h - hh) * K)); return r


t, d = driven(), way()
G = {0xe001: camera(), 0xe002: camera('구간'), 0xe003: camera('보호'), 0xe004: leave(), 0xe005: t[0], 0xe006: d[0], 0xe007: fit(thermo()), 0xe008: fit(snow()), 0xe009: fit(pump()), 0xe00a: fit(oilcan(), 12, 18), 0xe00b: fit(coolant()), 0xe00c: fit(mount(), 12, 16), 0xe015: t[1], 0xe016: d[1]}
data, rows = b'', []
for cp, c in sorted(G.items()):
    rows.append('  { 0x%x, %d, %d, %d, 0, 9, %d },' % (cp, len(data), c.w, H, c.w + 2))
    data += c.glyph()
o = ['// Generated by tools/icons.py: do not edit. The icons as characters of the 20 px text (nexthud.h glyph()); its words in Pretendard',
     '// SemiBold, (c) Kil Hyung-jin, SIL Open Font License 1.1.', '#pragma once', 'namespace nexthud {',
     'alignas(8) const unsigned char kIconData[%d] = {' % len(data)]
o += ['  ' + ','.join(map(str, data[i:i + 32])) + ',' for i in range(0, len(data), 32)] + ['};']
o += ['alignas(8) const Glyph kIconGlyphs[%d] = {' % len(rows)] + rows + ['};']
o += ['alignas(8) const Font kIcon = { kIconGlyphs, %d, kIconData, 30 };' % len(rows), '}  // namespace nexthud']


def unit(ch, px):  # the sharpest of a few places and widths
    f = ImageFont.truetype(FONT, round(px * K))
    im = Image.new('L', (40 * K, 40 * K))
    ImageDraw.Draw(im).text((8 * K, 30 * K), ch, font=f, fill=255, anchor='ls', stroke_width=2)
    b = im.getbbox()
    im = im.crop((b[0], 0, b[2], 40 * K))
    best = None
    for k in range(-2, 3):
        t = im.resize((int(im.width * (1 + k * .03)), 40 * K))
        for x in range(0, K, 2):
            c = Image.new('L', ((t.width // K + 3) * K, 40 * K))
            c.paste(t, (x, 0))
            c = c.resize((c.width // K, 40), Image.BOX)
            v = c.tobytes()
            score = sum(p * p for p in v) / 255 / sum(v) - abs(k) * .004
            if not best or score > best[0]:
                best = score, c
    c = best[1].point(lambda v: min(3, (v + 42) // 85))
    b = c.getbbox()
    c = c.crop(b)
    lv = list(c.tobytes()) + [0] * (-c.width * c.height % 4)
    return c.width, c.height, b[1] - 30, bytes(lv[i] | lv[i + 1] << 2 | lv[i + 2] << 4 | lv[i + 3] << 6 for i in range(0, len(lv), 4))


xh = -ImageFont.truetype(FONT, 1000).getbbox('x', anchor='ls')[1]
data, sets = b'', []
for n, chs in (6, 'kmcipftyd/hCG°'), (7, 'kmcipftyd/hCG°'), (8, 'kmcipftyd/hCG°'), (5, 'NmPSkWlbft-'):
    rows = []
    for ch in sorted(chs):
        w, h, y, d = unit(ch, n * 1000 / xh)
        rows.append('  { 0x%x, %d, %d, %d, 0, %d, %d },' % (ord(ch), len(data), w, h, y, w + 1))
        data += d
    sets.append(rows)
o.pop()
o += ['alignas(8) const unsigned char kUnData[%d] = {' % len(data)]
o += ['  ' + ','.join(map(str, data[i:i + 32])) + ',' for i in range(0, len(data), 32)] + ['};']
for i, rows in enumerate(sets):
    o += ['alignas(8) const Glyph kUn%dGlyphs[%d] = {' % (i, len(rows))] + rows + ['};']
o += ['alignas(8) const Font kUn[3] = {  // the units: small letters 6, 7, 8 px high'] + ['  { kUn%dGlyphs, %d, kUnData, 0 },' % (i, len(r)) for i, r in enumerate(sets[:3])] + ['};', 'alignas(8) const Font kUt = { kUn3Glyphs, %d, kUnData, 0 };  // M TrackView\'s torque line: 5 px' % len(sets[3]), '}  // namespace nexthud']
open(os.path.join(ROOT, 'src/nexthudicons.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(o) + '\n')
print('src/nexthudicons.h: %d icons, %d bytes' % (len(rows), len(data)))
if '-v' in sys.argv:
    p, x = Image.new('L', (420, 17)), 1
    for c in G.values():
        p.paste(c.im.resize((c.w, H), Image.BOX).point(lambda v: min(3, (v + 42) // 85) * 85), (x, 1))
        x += c.w + 4
    os.makedirs(os.path.join(ROOT, 'out'), exist_ok=True)
    p.resize((420 * 6, 17 * 6), Image.NEAREST).save(os.path.join(ROOT, 'out/icons.png'))
