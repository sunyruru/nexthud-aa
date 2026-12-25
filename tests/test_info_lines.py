"""The menu's pages for the lines and the warnings (patches/nexthud-22-v0.5.0-screen.patch): one page for both screens with one choice of how
several share a line, no row to a page that is gone, what is left only in the route's drive row (issue 5), and every file the rows write is one nexthud.h reads.
    python3 tests/test_info_lines.py <cpm.cpp> <nexthud.h> <CarPlayMenu.xml> <CarPlayMenu_ALL_Texts.zip>"""
import re, subprocess, sys, tempfile, zipfile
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
    assert sum(n.startswith('남은 거리') for n in names) == (2 if p == '720' else 0), names  # on a route in the drive's row
    assert sum('날짜' in n for n in names) == 2 and sum('주행거리' in n for n in names) == 2, names  # each line: the date and time, the drive's
    assert '지역' not in names, names  # in the next one
    assert sum('주행 가능 거리' in n for n in names) == 2 and sum(n.startswith('온도') for n in names) == 2, names  # both lines, both screens
assert '1356' not in state and [t for *_, t in rows('418')].count('800') == 1 and '1153' not in go.values(), 'the speed warning is on the first page, the distance screen has no row'
assert 'nexthud_near' not in hud, 'the distance screen: always automatic'
assert '아랫줄' in text['213'], text['213']  # the sideways gear bar takes the lower line
for f in re.findall(r'"(nexthud_r?line_\w+|nexthud_top_mode)"', cpm):
    assert f in hud or f.replace('nexthud_', '') in hud, f
assert not any(b.get('action') == '1223' for b in root.iter('button')) and 'cfgNum("nexthud_next"' not in hud, 'the next guidance has no row: always two lines'
# cpm.cpp's own setLine() on made-up setting files: a tap turns a row on, the next one off, and the check marks say what the files say
part = lambda a, b: cpm[cpm.index(a):cpm.index(b)]
main = r'''
#include <cstdio>
#include <map>
#include <string>
typedef unsigned u32;
std::map<std::string, u32> file; std::map<unsigned, bool> mark;
struct App { void updateModel(unsigned m, bool on) { mark[m] = on; } } app, *g_app = &app;
void cfgPath(const char *n, char *b, unsigned cap) { snprintf(b, cap, "%s", n); }
u32 flagNum(const char *p, u32 def, u32, u32) { return file.count(p) ? file[p] : def; }
void writeNum(const char *n, u32 v) { file[n] = v; }
void pokeNexthud() {}
void logLine(const char *) {}
''' + part('struct LineItem {', 'void cfgPath(') + part('const LineItem *linePair(', 'bool tuneReset()') + r'''
int main() {
  int bad = 0;
  auto all = [&](const LineItem *t, int n) {
    for (int i = 0; i < n; i++)
      for (u32 line = 1; line < 3; line++)
        for (int tap = 0; tap < 4; tap++) {
          u32 want = lineOf(t[i]) == line ? 0 : line;
          setLine(t[i], line);
          const LineItem *two = linePair(t[i]);
          if (lineOf(t[i]) != want || (two && lineOf(*two) != want) || mark[t[i].model[0]] != (want == 1) || mark[t[i].model[1]] != (want == 2))
            printf("%s line %u -> %u: file %u, marks %d %d\n", t[i].label, line, want, lineOf(t[i]), mark[t[i].model[0]], mark[t[i].model[1]]), bad++;
        }
  };
  all(kLines, kLineN), all(kRLines, kRLineN);
  return bad != 0;
}'''
with tempfile.TemporaryDirectory() as d:
    open(d + '/t.cpp', 'w').write(main)
    subprocess.run(['g++', '-o', d + '/t', d + '/t.cpp'], check=True)
    r = subprocess.run([d + '/t'], capture_output=True, text=True)
    assert r.returncode == 0, 'a row that does not go off:\n' + r.stdout
print('test_info_lines: OK')
