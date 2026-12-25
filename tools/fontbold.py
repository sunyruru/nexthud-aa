#!/usr/bin/env python3
# fonts/MichromaBold.ttf: Michroma (one weight, thin on the HUD) made heavier: each outline joined with its own stroke. ASCII only.
#   python3 tools/fontbold.py   (needs fonttools, skia-pathops; run once, the result is kept)
import os
from fontTools import subset
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont
import pathops

STROKE = 240  # of 2048 to the em: the width nearest BMW M's numbers (docs/design/hud-area.md)


def open5(f):  # the stroke closed the 5's gap at the left and it read as a 6: its two outlines made one, the gap 444..682 again
    n = f.getBestCmap()[ord('5')]
    r = DecomposingRecordingPen(f.getGlyphSet())
    f.getGlyphSet()[n].draw(r)
    k = [i for i, (o, a) in enumerate(r.value) if o == 'moveTo']
    out, inn = r.value[k[0]:k[1] - 1], r.value[k[1]:-1]
    assert len(k) == 2 and out[0][1] == ((395, 615),) and inn[0][1] == ((450, 615),), 'the 5 is drawn another way: look at it'
    i = next(j for j, (o, a) in enumerate(inn) if a[-1] == (713, 682))
    t = TTGlyphPen(None)
    t.moveTo((177, 444))
    for o, a in out[3:-1] + [('lineTo', ((203, 682),)), ('lineTo', ((713, 682),))] + inn[i + 1:-2]:
        getattr(t, o)(*a)
    t.closePath()
    f['glyf'][n] = g = t.glyph()
    g.recalcBounds(f['glyf'])
    f['hmtx'][n] = f['hmtx'][n][0], g.xMin


D = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'fonts')
f = TTFont(os.path.join(D, 'Michroma-Regular.ttf'))
o = subset.Options()
o.layout_features, o.hinting = [], False
s = subset.Subsetter(o)
s.populate(unicodes=range(32, 127))
s.subset(f)
gs, new = f.getGlyphSet(), {}
for n in f.getGlyphOrder():
    r = DecomposingRecordingPen(gs)
    gs[n].draw(r)
    p = pathops.Path()
    r.replay(p.getPen(glyphSet=None))
    p.simplify(fix_winding=True)
    if r.value:
        q = pathops.Path(p)
        q.stroke(STROKE, pathops.LineCap.BUTT_CAP, pathops.LineJoin.MITER_JOIN, 4)
        p = pathops.op(p, q, pathops.PathOp.UNION, fix_winding=True)
    p.convertConicsToQuads()
    t = TTGlyphPen(None)
    p.draw(TransformPen(Cu2QuPen(t, 1.0), (1, 0, 0, 1, STROKE / 2, 0)))
    new[n] = t.glyph()
for n, g in new.items():
    f['glyf'][n] = g
    g.recalcBounds(f['glyf'])
    f['hmtx'][n] = (f['hmtx'][n][0] + (0 if n == 'space' else STROKE), getattr(g, 'xMin', 0) or 0)
open5(f)
for r in f['name'].names:
    if r.nameID in (1, 3, 4, 6, 16):
        r.string = 'MichromaBold'
f.save(os.path.join(D, 'MichromaBold.ttf'))
