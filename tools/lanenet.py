#!/usr/bin/env python3
# Trains the small net that tells the lane arrows of TMAP's green card apart (src/lanecard.h; docs/design/lane-guidance.md) and writes it as ONNX.
# https://github.com/kraiskil/onnx2c makes the C of it: tools/lanenet.sh. Needs numpy, Pillow, torch, onnx. About a minute.
#   python tools/lanenet.py OUT.onnx
# Learnt from drawn arrows of every width, bend and head, and from figures, letters and scraps as "no arrow"; TMAP's own arrows are only looked at in the test.
import math, os, random, re, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
G = 28
# class: (direction, second one), J29 numbers as kd::Lane: 1 on, 2/3 half left/right, 6/7 left/right, 8/9 U-turn left/right
CLASSES = [(0, 0), (1, 0), (2, 0), (3, 0), (6, 0), (7, 0), (8, 0), (9, 0), (1, 6), (1, 7), (6, 7), (8, 6), (9, 7), (1, 2), (1, 3)]
FLIP = [0, 1, 3, 2, 5, 4, 7, 6, 9, 8, 10, 12, 11, 14, 13]
FONTS = [r'C:\Windows\Fonts\malgun.ttf', r'C:\Windows\Fonts\malgunbd.ttf', r'C:\Windows\Fonts\arial.ttf', r'C:\Windows\Fonts\arialbd.ttf']


def fit(a):
    """a glyph's own box (0..255) onto the 28 x 28 grid, as lanecard.h does it: 24 points for the longer side, in the middle"""
    ys, xs = np.nonzero(a > 100)
    if not len(ys):
        return np.zeros((G, G), np.uint8)
    a = a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    h, w = a.shape
    s = max(h, w)
    q = ((np.arange(G * 2) * 2 + 1) * s * 65536 // 96) - 2 * s * 65536 // 24  # two looks a point; 24 points = s
    ix, iy = (q + w * 32768 - s * 32768) >> 16, (q + h * 32768 - s * 32768) >> 16
    ok = (ix >= 0) & (ix < w), (iy >= 0) & (iy < h)
    v = a[np.ix_(np.clip(iy, 0, h - 1), np.clip(ix, 0, w - 1))].astype(int) * (ok[1][:, None] & ok[0][None])
    return (v.reshape(G, 2, G, 2).sum((1, 3)) >> 2).astype(np.uint8)


def arrow(rng, cls):
    S = 4 * rng.randint(26, 46)  # drawn four times as large
    im = Image.new('L', (S * 3, S * 3))
    d = ImageDraw.Draw(im)
    t = S * rng.uniform(.11, .26)
    hw, hl = t * rng.uniform(1.7, 3.6), t * rng.uniform(1.1, 2.3)
    cx, y1 = S * 1.5, S * 2.0
    top = S * 1.0
    swept = rng.uniform(-.25, .35)

    def line(p):
        for a, b in zip(p, p[1:]):
            d.line([a, b], fill=255, width=max(int(t), 1))
        for x, y in p[1:-1]:
            d.ellipse([x - t / 2, y - t / 2, x + t / 2, y + t / 2], fill=255)

    def head(x, y, ang):  # its point at x, y
        u = (math.cos(ang), math.sin(ang)); n = (-u[1], u[0])
        bx, by = x - u[0] * hl, y - u[1] * hl
        d.polygon([(x, y), (bx + n[0] * hw / 2 - u[0] * swept * hl, by + n[1] * hw / 2 - u[1] * swept * hl), (bx, by),
                   (bx - n[0] * hw / 2 - u[0] * swept * hl, by - n[1] * hw / 2 - u[1] * swept * hl)], fill=255)

    def bend(pts, r):  # its corners round
        out = [pts[0]]
        for a, b, c in zip(pts, pts[1:], pts[2:]):
            la, lc = math.dist(a, b), math.dist(b, c); k = min(r, la * .9, lc * .9)
            p, q = [(b[0] + (e[0] - b[0]) * k / l, b[1] + (e[1] - b[1]) * k / l) for e, l in ((a, la), (c, lc))]
            out += [((1 - s) ** 2 * p[0] + 2 * s * (1 - s) * b[0] + s * s * q[0], (1 - s) ** 2 * p[1] + 2 * s * (1 - s) * b[1] + s * s * q[1]) for s in [i / 8 for i in range(9)]]
        return out + [pts[-1]]

    both = CLASSES[cls][1] != 0; turn = CLASSES[cls][0] in (8, 9)
    rng_flat = rng.uniform(.6, 1)  # a U's top round or flat
    for w in CLASSES[cls]:
        if w == 1:
            line([(cx, y1), (cx, top + hl * .8)]); head(cx, top, -math.pi / 2)
        elif w in (2, 3):
            s = -1 if w == 2 else 1
            a = math.radians(rng.uniform(32, 58)); L = S * rng.uniform(.42, .7); y = y1 - S * rng.uniform(.3, .5)
            e = (cx + s * L * math.sin(a), y - L * math.cos(a)); k = 1 - hl * .8 / L
            line(bend([(cx, y1), (cx, y), (cx + s * L * k * math.sin(a), y - L * k * math.cos(a))], S * rng.uniform(.02, .25)))
            head(*e, math.atan2(-math.cos(a), s * math.sin(a)))
        elif w in (6, 7):
            s = -1 if w == 6 else 1
            L = max(S * rng.uniform(.38, .75), hl * 1.25 + t * .4); y = top + S * (rng.uniform(.14, .3) if turn else rng.uniform(.38, .62) if both else rng.uniform(.18, .45))
            up = rng.uniform(0, .12) * S  # some rise a little
            line(bend([(cx, y1), (cx, y), (cx + s * (L - hl * .8), y - up * (1 - hl * .8 / L))], S * rng.uniform(.02, .32)))
            head(cx + s * L, y - up, math.atan2(-up, s * L))
        elif w in (8, 9):
            s = -1 if w == 8 else 1
            W = max(S * rng.uniform(.34, .72), hw * .5 + t * .75); q = W / 2 * rng.uniform(.55, 1); y = top + q + (S * rng.uniform(.18, .32) if both else 0); e = min(y + S * rng.uniform(.3, .7), y1)
            line([(cx, y1), (cx, y)])
            line([(cx + s * W / 2 + W / 2 * math.cos(math.pi * i / 16) * -s, y - q * math.sin(math.pi * i / 16) ** rng_flat) for i in range(17)])
            line([(cx + s * W, y), (cx + s * W, max(e - hl * .8, y + 1))]); head(cx + s * W, e, math.pi / 2)
    return im


def scrap(rng):
    S = 4 * rng.randint(20, 46)
    im = Image.new('L', (S * 3, S * 3)); d = ImageDraw.Draw(im); k = rng.random()
    if k < .62:
        s = rng.choice('0123456789' * 4 + 'mk.kmABCDEFGHJKLMNPRSTUVYZabdefhnrtuy' + '강남대로사거리교차출구방면시청역서울부산ㄱㄴㅏㅣ' + '←-/+·')
        if s == '←': s = '1'
        d.text((S, S), s, 255, ImageFont.truetype(rng.choice(FONTS), S))
        if rng.random() < .2: d.text((S * 1.55, S), rng.choice('0123456789m'), 255, ImageFont.truetype(rng.choice(FONTS), S))
    elif k < .72:
        w, h = S * rng.uniform(.1, 1), S * rng.uniform(.1, 1)
        (d.rectangle if rng.random() < .5 else d.ellipse)([S, S, S + w, S + h], fill=255, outline=255)
    elif k < .84:
        p = [(S * rng.uniform(1, 2), S * rng.uniform(1, 2)) for _ in range(rng.randint(3, 6))]
        d.polygon(p, fill=255) if rng.random() < .4 else d.line(p, fill=255, width=int(S * .15))
    else:  # an arrow cut through, or two run together
        im = arrow(rng, rng.randrange(1, len(CLASSES))); x0, y0, x1, y1 = im.getbbox()
        if rng.random() < .75:
            f = rng.uniform(.4, .62)  # the head end gone, or a side
            im = im.crop((x0, int(y0 + (y1 - y0) * f), x1, y1)) if rng.random() < .7 else im.crop((int(x0 + (x1 - x0) * f), y0, x1, y1))
        else:
            o = arrow(rng, rng.randrange(1, len(CLASSES))); b = o.getbbox(); o = o.crop(b)
            n = Image.new('L', (x1 - x0 + o.width, max(y1 - y0, o.height))); n.paste(im.crop((x0, y0, x1, y1)), (0, 0)); n.paste(o, (x1 - x0 - 4, 0)); im = n
    return im


def one(rng, cls):
    im = scrap(rng) if cls == 0 else arrow(rng, cls)
    b = im.getbbox()
    if not b:
        return np.zeros((G, G), np.uint8)
    im = im.crop((b[0] - rng.randint(0, 7), b[1] - rng.randint(0, 7), b[2] + 8, b[3] + 8))
    k = rng.uniform(3.4, 4.6)
    im = im.resize((max(int(im.width / k), 3), max(int(im.height / k * rng.uniform(.9, 1.1)), 3)), Image.BILINEAR if rng.random() < .5 else Image.LANCZOS)
    a = np.asarray(im, float) * rng.uniform(.75, 1.15) + np.random.default_rng(rng.getrandbits(32)).normal(0, rng.uniform(0, 14), (im.height, im.width))
    return fit(np.clip(a, 0, 255).astype(np.uint8))


def part(a):
    seed, n = a; rng = random.Random(seed); X, Y = [], []
    for i in range(n):
        c = 0 if rng.random() < .3 else rng.randrange(1, len(CLASSES))
        g = one(rng, c); X.append(g); Y.append(c)
        if c: X.append(g[:, ::-1]); Y.append(FLIP[c])
    return np.array(X), np.array(Y)


def data(seed, n):
    from multiprocessing import Pool
    with Pool(6) as p:
        r = p.map(part, [(seed * 100 + i, n // 12) for i in range(12)])
    return np.concatenate([a for a, _ in r]), np.concatenate([b for _, b in r])


def tmap():
    """TMAP's arrows as measured on its phone screen: never learnt from"""
    s = open(os.path.join(ROOT, 'tests/data/tmap-arrows.txt'), encoding='utf-8').read()
    out = []
    for m in re.finditer(r'^(\d+) (\d+)\n((?:[.#]{28}\n){28})', s, re.M):
        a = np.array([[255 * (c == '#') for c in l] for l in m[3].split()], np.uint8)
        c = CLASSES.index((int(m[1]), int(m[2])))
        out += [(fit(a), c), (fit(a[:, ::-1]), FLIP[c])]
    return np.array([a for a, _ in out]), np.array([c for _, c in out])


if __name__ == '__main__':
    import torch, torch.nn as nn, time
    torch.manual_seed(1); torch.set_num_threads(6)
    t0 = time.time(); X, Y = data(1, 42000); V, W = data(2, 6000); print('drawn', X.shape, V.shape, round(time.time() - t0), 's')
    T = lambda a: torch.tensor(a[:, None], dtype=torch.float32) / 255
    X, Y, V, W = T(X), torch.tensor(Y), T(V), torch.tensor(W)
    net = nn.Sequential(nn.Conv2d(1, 8, 3, 2, 1), nn.ReLU(), nn.Conv2d(8, 16, 3, 2, 1), nn.ReLU(), nn.Conv2d(16, 24, 3, 2, 1), nn.ReLU(), nn.Flatten(), nn.Linear(24 * 16, len(CLASSES)))
    E = 14; B = 128; opt = torch.optim.AdamW(net.parameters(), 4e-3, weight_decay=1e-3); sch = torch.optim.lr_scheduler.OneCycleLR(opt, 6e-3, total_steps=E * (len(X) // B + 1)); loss = nn.CrossEntropyLoss(label_smoothing=.03)
    for e in range(E):
        for i in torch.randperm(len(X)).split(B):
            opt.zero_grad(); loss(net(X[i]), Y[i]).backward(); opt.step(); sch.step()
    with torch.no_grad():
        o = net(V); p = o.argmax(1); m = o.topk(2, 1).values; m = m[:, 0] - m[:, 1]
        print('new drawn ones right: %.2f %%' % (100 * (p == W).float().mean()), ' scraps taken for arrows with a clear margin: %.2f %%' % (100 * ((p > 0) & (m > 2))[W == 0].float().mean()),
              ' arrows wrong with a clear margin: %.2f %%' % (100 * ((p != W) & (p > 0) & (m > 2))[W > 0].float().mean()), ' refused: %.1f %%' % (100 * (m <= 2)[W > 0].float().mean()))
        R, Q = tmap(); o = net(T(R)); m = o.topk(2, 1).values
        print("TMAP's own (never learnt):", [(CLASSES[a], CLASSES[b], round(float(c), 1)) for a, b, c in zip(Q, o.argmax(1).tolist(), (m[:, 0] - m[:, 1]))])
        print('weights', sum(p.numel() for p in net.parameters()), round(time.time() - t0), 's')
    torch.onnx.export(net.eval(), torch.zeros(1, 1, G, G), sys.argv[1], input_names=['glyph'], output_names=['score'], opset_version=13, dynamo=False)
    np.savez(sys.argv[1] + '.npz', x=(R), o=o.numpy(), q=Q)  # tests/test_lanecard.cpp's: the C must give the same
