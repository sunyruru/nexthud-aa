#!/usr/bin/env python3
# The pieces of the screen a USB log kept (nexthud-aa-lanes.bin, src/aa_qnx.cpp keepPic) as one picture: lane rows (known, unknown),
# the turn after this one (next), arrows found elsewhere (row), the screen without a card (blur, 16 points a dot).   python tools/lanepics.py nexthud-aa-lanes.bin OUT.png
import re, sys
from PIL import Image, ImageDraw
d = open(sys.argv[1], 'rb').read(); at = 0; rows = []
while m := re.compile(rb'LANES (known|unknown|next|blur|row) (\d+) (\d+) (\d+)( \d+ \d+)?\n').match(d, at):
    w, h = int(m[3]), int(m[4]); p = d[m.end():m.end() + w * h]; at = m.end() + w * h
    if len(p) < w * h: break  # cut off while it was written
    im = Image.new('RGB', (w, h)); im.putdata([((v >> 5) * 255 // 7, (v >> 2 & 7) * 255 // 7, (v & 3) * 85) for v in p])
    rows.append((f"{int(m[2])} s {m[1].decode()}{(m[5] or b'').decode()}", im.resize((w * 8, h * 8), 0) if m[1] == b'blur' else im.resize((w * 2, h * 2))))
s = Image.new('RGB', (max([r.width for _, r in rows] + [300]) + 170, sum(r.height + 8 for _, r in rows) + 8), (30, 30, 34)); g = ImageDraw.Draw(s); y = 8
for t, r in rows:
    g.text((6, y), t, (255, 255, 255)); s.paste(r, (162, y)); y += r.height + 8
s.save(sys.argv[2]); print(*[t.split()[2] for t, _ in rows])
