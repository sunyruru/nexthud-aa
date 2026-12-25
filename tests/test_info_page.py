"""The menu's page "Info" (tools/package.sh): the last row of page 20, its rows only lead back to it, no id twice, and every
language has its texts, with the version.   python3 tests/test_info_page.py <CarPlayMenu.xml> <CarPlayMenu_ALL_Texts.zip> <version>"""
import re, sys, zipfile
import xml.etree.ElementTree as ET
t = open(sys.argv[1], encoding='utf-8').read()
root = ET.fromstring(t[t.index('<pluginApps'):])
state = {s.get('id'): s for s in root.iter('hmiState')}
go = {a.get('id'): a.get('target') for a in root.iter('hmiAction')}
model = {m.get('id'): m.get('textId') for m in root.iter('textIdModel')}
row = list(state['20'].find('components'))[-1]
assert go[row.get('action')] == '1321' and model[row.get('model')] == '239', 'not the last row of page 20'
rows = list(state['1321'].find('components'))
assert all(go[b.get('action')] == '1321' for b in rows), 'a row leads elsewhere'
want = [model[state['1321'].get('textModel')]] + [model[b.get('model')] for b in rows]
assert want == [str(n) for n in range(240, 251)], want
new = [e.get('id') for e in root.iter() if (e.get('id') or '').isdigit() and 1309 <= int(e.get('id')) <= 1345 and e.tag != 'raAction']
assert len(new) == len(set(new)), 'an id twice'
wide = lambda s: sum(2 if ord(c) > 0x2000 else 1 for c in s)
with zipfile.ZipFile(sys.argv[2]) as z:
    for f in z.namelist():
        s = dict(re.findall(r'(?m)^(\d+)=(.*)$', z.read(f).decode('utf-8')))
        assert s['241'] == 'NEXTHUD-AA ' + sys.argv[3], f + ': ' + s['241']
        assert all(0 < wide(s[str(n)]) <= 35 for n in range(239, 251)), f + ': a row is empty or too long'
print('test_info_page: OK')
