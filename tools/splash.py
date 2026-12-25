#!/usr/bin/env python3
# 02_Install.cmd's first screen: three pictures of the dot theme's fighter and car (tools/dots.py), as text a Windows console
# draws: half blocks, two dots a letter, 24-bit colours; black is the window's own background.
#   python tools/splash.py      (needs numpy, Pillow)   -> tools/splash.txt (the pictures parted by form feeds; Ui-Splash in ui.ps1)
import os
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, 'dots.py'), encoding='utf-8').read()
g = {'__file__': os.path.join(here, 'dots.py')}
exec(src[:src.index('pal=[KEY]')], g)  # its drawing only: the rest writes nexthuddotpic.h
KEY, W, H, Z = g['KEY'], 118, 54, (0, 0, 0)
LETTERS = dict(g['AL'], N='10001 11001 11001 10101 10011 10011 10001', X='10001 10001 01010 00100 01010 10001 10001',
               H='10001 10001 10001 11111 10001 10001 10001', U='10001 10001 10001 10001 10001 10001 01110',
               T='11111 00100 00100 00100 00100 00100 00100')
LETTERS['-'] = '000 000 000 111 000 000 000'

def paste(cv, im, x, y):
    a = np.array(im)
    for yy, xx in zip(*np.nonzero((a != KEY).any(2))):
        if 0 <= x + xx < W and 0 <= y + yy < H:
            c = tuple(int(v) for v in a[yy, xx])
            cv[y + yy, x + xx] = Z if c == (1, 1, 1) else c

def text(cv, s, x, y, top, bottom):
    for c in s:
        rows = LETTERS[c].split()
        for j, row in enumerate(rows):
            for i, b in enumerate(row):
                if b == '1': cv[y + j, x + i] = top if j < 4 else bottom
        x += len(rows[0]) + 1
    return x

def picture(pose, state, spark):
    cv = np.zeros((H, W, 3), int)
    paste(cv, g['car'](state, True), 25, -4)
    paste(cv, g['fighter'](pose), -9 if pose == 'kick' else -14, -5)
    if spark: paste(cv, g['spark'](.1), 32, 7)
    for x in range(W): cv[42, x] = (70, 50, 40) if x % 6 < 4 else (110, 80, 60)
    text(cv, '-AA', text(cv, 'NEXTHUD', 30, 45, (255, 255, 255), (170, 190, 230)), 45, (255, 150, 60), (214, 78, 30))
    return cv

def ansi(cv):
    out = []
    for y in range(0, H, 2):
        s, was = '', None
        for x in range(W):
            a, b = (tuple(int(v) for v in cv[y + k, x]) for k in (0, 1))
            if a == b == Z: now, ch = None, ' '
            elif a == Z: now, ch = (b, None), '▄'
            else: now, ch = (a, None if b == Z else b), '▀'
            if now != was:
                s += '\x1b[0m' if now is None else '\x1b[38;2;%d;%d;%d;' % now[0] + ('49m' if now[1] is None else '48;2;%d;%d;%dm' % now[1])
                was = now
            s += ch
        out.append(s + '\x1b[0m')
    return '\r\n'.join(out)

pics = [picture('idle', 0, False), picture('kick', 2, True), picture('kick', 2, False)]
open(os.path.join(here, 'splash.txt'), 'w', encoding='utf-8', newline='').write('\f'.join(ansi(p) for p in pics))
