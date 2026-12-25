"""The menu's pages for the lines and the warnings (patches/nexthud-z-zzzscreen.patch): one page for both screens with one choice of how
several share a line, no row to a page that is gone, no time left (issue 5), and every file the rows write is one nexthud.h reads.
    python3 tests/test_info_lines.py <cpm.cpp> <nexthud.h> <CarPlayMenu.xml> <CarPlayMenu_ALL_Texts.zip>"""
import re, sys, zipfile
import xml.etree.ElementTree as ET
cpm, hud, xml = (open(f, encoding='utf-8').read() for f in sys.argv[1:4])
root = ET.fromstring(xml[xml.index('<pluginApps'):])
state = {s.get('id'): s for s in root.iter('hmiState')}
go = {a.get('id'): a.get('target') for a in root.iter('hmiAction')}
model = {m.get('id'): m.get('textId') for m in root.iter('textIdModel')}
with zipfile.ZipFile(sys.argv[4]) as z:
    ko = next(s for s in (z.read(f).decode('utf-8') for f in z.namelist()) if '평상시' in s)
text = dict(re.findall(r'(?m)^(\d+)=(.*)$', ko))
def rows(page):
    return [(c.tag, text[model[c.get('textModel') or c.get('model')]], go.get(c.get('action'))) for c in state[page].find('components')]
page = rows('700')
assert [t for k, _, t in page if k == 'button'] == ['490', '720'], page
assert sum(k == 'radiobutton' for k, *_ in page) == 2, page  # in turn, or one after the other
assert '500' not in state and '760' not in state
assert all(t in state for t in go.values() if t), 'a row to a page that is gone'
for p in ('490', '720'):
    names = [n for k, n, _ in rows(p) if k == 'checkbox']
    assert names and not any('남은' in n for n in names), names
    assert sum('날짜' in n for n in names) == 2 and sum('시간' in n and '날짜' not in n for n in names) == 2, names  # each line: the date and time, the drive's
    assert sum('주행 가능 거리' in n for n in names) == 2 and sum(n.startswith('온도') for n in names) == 2, names  # both lines, both screens
assert [t for *_, t in rows('1356')] == ['800', '1153'], rows('1356')
assert '아랫줄' in text['213'], text['213']  # the sideways gear bar takes the lower line
for f in re.findall(r'"(nexthud_r?line_\w+|nexthud_top_mode)"', cpm):
    assert f in hud or f.replace('nexthud_', '') in hud, f
assert not any(b.get('action') == '1223' for b in root.iter('button')) and 'cfgNum("nexthud_next"' not in hud, 'the next guidance has no row: always two lines'
print('test_info_lines: OK')
