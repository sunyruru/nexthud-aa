"""The front car's light (src/nexthudlight.h): what each of its pixels is, from NEXTHUD's own drawings (kCarOff140; the close-up's
kCloseOff, 1.7 times it): how bright its line is at night and by day, where the bonnet and the windscreen shine, and its lamps
(nexthudcyber.h's shapes).
    python3 tools/frontlight.py <NEXTHUD>/src/nexthudart.h     writes src/nexthudlightpic.h"""
import re, sys
from collections import deque
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
SRC = Path(__file__).resolve().parent.parent / 'src'
CX = 69.5
art = open(sys.argv[1], encoding='utf-8').read()
def table(name):
    return [int(v) for v in re.search(name + r'\[\d+\] = \{(.*?)\};', art, re.S)[1].replace('\n', '').split(',') if v.strip()]
def nib(a):
    a = list(np.asarray(a).reshape(-1)) + [0]; return [int(a[i]) | int(a[i + 1]) << 4 for i in range(0, len(a) - 1, 2)]
def arr(name, dim, v, note):
    v = [str(int(i)) for i in np.asarray(v).reshape(-1)]
    return '// %s\nalignas(8) const u8 %s%s = {\n%s\n};\n' % (note, name, dim, '\n'.join('  ' + ','.join(v[i:i + 40]) + ',' for i in range(0, len(v), 40)))
def light(name, to, W, H, Z, box, wd, wb, out_):  # Z: its size, of kCarOff140's; wd, wb: how wide its lamps' lines are, out_: how much further out
    Q = 8
    pal, px = table(name + 'Pal'), table(name + 'Px')
    idx = [(px[i >> 1] >> (i & 1) * 4) & 15 for i in range(W * H)]
    base = np.array([max(pal[i * 4:i * 4 + 3]) for i in idx], float).reshape(H, W) / 245
    yy, xx = (np.mgrid[0:H, 0:W] + .5) / Z - .5  # as kCarOff140's rows and columns, which the shapes are in
    u = np.abs(xx - CX)  # from the middle

    def poly(P):  # both sides
        m = Image.new('L', (W * Q, H * Q), 0); d = ImageDraw.Draw(m)
        for s in (-1, 1):
            d.polygon([((CX + .5 + s * a) * Q * Z, b * Q * Z) for a, b in P], fill=255)
        return np.array(m.resize((W, H), Image.BOX)) / 255
    def blur(a, r):
        return np.array(Image.fromarray((np.clip(a, 0, 1) * 255).astype('u1')).filter(ImageFilter.GaussianBlur(r * Z))) / 255
    def strokes(name, w):
        code = open(SRC / 'nexthudcyber.h', encoding='utf-8').read()
        T = [[int(v) for v in r.split(',')] for r in re.findall(r'\{ ([\d, -]+) \}', re.search(name + r'\[\d+\]\[5\] = \{(.*?)\};', code, re.S)[1])]
        m = Image.new('L', (W * Q, H * Q), 0); d = ImageDraw.Draw(m); k = 256 / 215
        for s in (-1, 1):
            for r in T:
                p = [((CX + .5 + s * (r[i] * k / 8 + out_)) * Q * Z, (88.5 + (r[i + 1] / 8 - 86) * k) * Q * Z) for i in (1, 3)]
                d.line(p, fill=255, width=int(w * Q * Z))
                for a, b in p:
                    e = w * Q * Z / 2; d.ellipse((a - e, b - e, a + e, b + e), fill=255)
        return np.array(m.resize((W, H), Image.BOX)) / 255

    # the outline: what water from outside the picture touches
    pad = np.zeros((H + 2, W + 2)); pad[1:-1, 1:-1] = base; out = np.zeros_like(pad, bool); q = deque([(0, 0)]); out[0, 0] = True
    while q:
        y, x = q.popleft()
        for j, i in ((y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)):
            if 0 <= j < H + 2 and 0 <= i < W + 2 and not out[j, i] and pad[j, i] < .35:
                out[j, i] = True; q.append((j, i))
    RIM = np.where(yy < 2, 1, np.clip(blur(out[1:-1, 1:-1].astype(float), 1.6) * 3.2, 0, 1))
    KID = poly([(0, 39), (30, 39), (32, 44), (26, 57.5), (0, 57.5)]); KIN = poly([(3, 43.4), (27, 43.4), (27.6, 46), (23, 55), (4.6, 55)])
    LAMP = poly([(31.5, 43.2), (45, 40.4), (57.5, 38.4), (61, 41), (60.6, 49.4), (50, 51.6), (37, 52), (31.5, 49.2)])
    GLASS = poly([(0, 6), (31, 7), (43, 23.4), (0, 23.4)]); HOOD = poly([(0, 25.6), (44, 26), (56, 36.4), (31, 40), (0, 38.6)])
    WHEEL = np.clip((yy - 80.5) * 2, 0, 1) * np.clip((u - 42) / 3, 0, 1); LOW = np.clip((yy - 57) / 4, 0, 1)
    def tones(rim, kid, crease, bump, bar, wheel):
        t = np.full((H, W), crease)
        for v, m in ((bump, LOW), (kid, KID), (bar, KIN)):
            t = t + (v - t) * m
        t = np.maximum(t, rim * RIM * (1 - .35 * LOW))
        return t + (wheel - t) * WHEEL
    # every pixel: its line without the lamps', at night, by day (of 255); 16 kinds of it
    P = np.stack([(1 - LAMP) * 255, tones(.62, .5, .34, .24, .16, .16) * 255, tones(1., .95, .8, .72, .5, .55) * 255], -1).reshape(-1, 3)
    P = np.where(P[:, :1] < 1, 0, P); lit = base.reshape(-1) > 0
    rng = np.random.default_rng(1); C = np.unique(np.round(P[lit]), axis=0); C = C[rng.choice(len(C), 16, replace=False)]; C[0] = 0
    for _ in range(60):
        k = ((P[:, None] - C) ** 2).sum(-1).argmin(1)
        for i in range(1, 16):
            if (lit & (k == i)).any():
                C[i] = P[lit & (k == i)].mean(0)
    err = np.abs(P - C[k])[lit]
    print(name, 'kinds: mean error of 255: %s, worst %s' % (err.mean(0).round(1), err.max(0).round()))
    S = np.round((HOOD * .26 + GLASS * .18) / .26 * 15).astype(int)[:, W // 2:]  # the right half
    drl, brow = strokes('kFront', wd), strokes('kBar', wb)
    X0, X1, Y0, Y1 = box
    L = [np.clip(np.round(a * 255), 0, 255).astype(int)[Y0:Y1, W // 2 + X0:W // 2 + X1] for a in (drl, blur(drl, 2.2) * 2.2, brow, blur(brow, 1.6) * 1.2)]
    n = 'kFl' + to
    return ('const int %sW = %d, %sH = %d, %sX = %d, %sY = %d, %sLW = %d, %sLH = %d;\n' % (n, W, n, H, n, X0, n, Y0, n, X1 - X0, n, Y1 - Y0)
        + '// its 16 kinds of pixels: the line without the lamps\', at night, by day\nalignas(8) const u8 %sKind[16][3] = { ' % n + ', '.join('{ %d, %d, %d }' % tuple(np.round(c)) for c in C) + ' };\n'
        + arr(n + 'Px', '[%d]' % (W * H // 2), nib(k), 'the kind of each, 4 bits') + arr(n + 'Shine', '[%d]' % ((W // 2 * H + 1) // 2), nib(S), 'the right half: how much the bonnet and the glass shine, 4 bits')
        + arr(n + 'Lamp', '[4][%d]' % (L[0].size), L, 'the right lamp: its daytime light, its glow, its brow, that one\'s glow'))
open(SRC / 'nexthudlightpic.h', 'w', encoding='utf-8', newline='\n').write(
    '// made by tools/frontlight.py: the front car (NEXTHUD\'s kCarOff140) for nexthudlight.h\n#pragma once\n' + light('kCarOff140', '', 140, 89, 1, (22, 62, 35, 58), 1.5, 1.45, 0)
    + '// the close-up\'s (kCloseOff): its lamps a little further out, their lines finer\n' + light('kCloseOff', 'C', 238, 151, 1.7, (38, 110, 59, 100), 1.15, 1.1, 1.7))
