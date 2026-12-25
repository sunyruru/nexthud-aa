"""The HUD theme page shows only the chosen theme's own row (patches/nexthud-16-v0.3.1-menu.patch): the page's order, and cpm.cpp's own
themeRows() run with a stand-in for the head unit's menu calls.   python3 tests/test_theme_menu.py <cpm.cpp> <CarPlayMenu.xml>"""
import re, subprocess, sys, tempfile
import xml.etree.ElementTree as ET
cpm = open(sys.argv[1], encoding='utf-8').read()
xml = open(sys.argv[2], encoding='utf-8').read()
app = ET.fromstring(xml[xml.index('<pluginApps'):])
page = list(app.find(".//hmiState[@id='1050']/components"))
a0, vals, a4 = re.search(r'\{ "nexthud_theme", 0, (\d+), \d+, \{([^}]*)\}, 0, "[^"]*", (\d+)', cpm).groups()
vals = [int(v) for v in vals.split(',')]
value = {str(int(a0) + k if k < 4 else int(a4)): v for k, v in enumerate(vals)}
order = [value[c.get('action')] for c in page if c.tag == 'radiobutton']
assert order == [0, 7, 1, 9, 8], f'theme order {order}'
leads = {c.get('id'): app.find(f".//hmiAction[@id='{c.get('action')}']").get('target') for c in page if c.tag == 'button'}
assert [leads.get(i) for i in ('1276', '1273', '1182')] == ['1274', '1250', '1169'], f'rows {leads}'  # road colour, looks, gauge
code = cpm[cpm.index('unsigned themeRow(u32 theme)'):cpm.index('bool flipOn(int f)')]
main = r'''
#include <cstdio>
#include <cstring>
typedef unsigned u32;
namespace bmw { class PluginApp {}; }
struct Tune { u32 val[7]; };
const int kTuneTheme = 0;
const Tune kTunes[1] = { { { %s } } };
int lvl, made, ended;
bool have = true;
int tuneLevel(int) { return lvl; }
void logLine(const char *) { printf("none"); }
void make(void *p, bool v) { made++; *(bool *)p = v; }
void end(void *) { ended++; }
void set(bmw::PluginApp *, unsigned row, unsigned prop, const void *p) { printf("%%u.%%u=%%d ", row, prop, *(const bool *)p); }
void *cdsSym(const char *n) {
  if (!strcmp(n, "_ZN3bmw6ParcelC1Eb")) return (void *)make;
  if (!strcmp(n, "_ZN3bmw6ParcelD1Ev")) return (void *)end;
  return have && !strcmp(n, "_ZN3bmw9PluginApp11setPropertyEjjRKNS_6ParcelE") ? (void *)set : 0;
}
%s
int main() {
  bmw::PluginApp a;
  for (lvl = -1; lvl < 5; lvl++) { themeRows(&a); puts(""); }
  have = false; themeRows(&a);
  return made != ended;
}
''' % (', '.join(map(str, vals)), code)
with tempfile.TemporaryDirectory() as d:
    open(d + '/t.cpp', 'w').write(main)
    subprocess.run(['g++', '-o', d + '/t', d + '/t.cpp'], check=True)
    out = subprocess.run([d + '/t'], check=True, capture_output=True, text=True).stdout.split('\n')
own = {0: 1276, 7: 1276, 1: 1273, 8: 1182, 9: 0}
for got, v in zip(out, [0] + vals):  # no known theme: as the basic one
    want = ' '.join(f'{r}.3={int(r == own[v])}' for r in (1276, 1273, 1182))
    assert got.strip() == want, f'theme {v}: {got}'
assert out[6] == 'none', 'a firmware without setProperty: nothing is called'
print('test_theme_menu: OK')
