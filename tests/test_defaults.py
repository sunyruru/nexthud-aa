"""What a setting is before anyone chose (patches/nexthud-29-v0.5.3-defaults.patch): the menu (cpm.cpp) and the HUD (nexthud.h) have the
same defaults, and a page of choices has its default on top.   python3 tests/test_defaults.py <cpm.cpp> <nexthud.h> <CarPlayMenu.xml>"""
import re, sys
import xml.etree.ElementTree as ET
cpm, hud, xml = (open(f, encoding='utf-8').read() for f in sys.argv[1:4])
root = ET.fromstring(xml[xml.index('<pluginApps'):])
nums = lambda s: [int(v) for v in s.split(',')]
# the info lines
for menu, own, n in (('kLines', 'kItDef', 9), ('kRLines', 'kRtDef', 11)):
    body = re.search(r'const LineItem %s\[\w+\] = \{(.*?)\n\};' % menu, cpm, re.S).group(1)
    a = [int(v) for v in re.findall(r'\{ "nexthud_r?line_\w+", (\d),', body)]
    b = nums(re.search(own + r'\[[^\]]*\] = \{([^}]*)\}', hud).group(1))
    assert a == b and len(a) == n, f'{menu} {a}, {own} {b}'
# the pages of choices
tunes = {}
for f, a0, vals, d, a4 in re.findall(r'\{ "(nexthud_\w+)", 0, (\d+), \d+, \{([^}]*)\}, (\d+), "[^"]*"(?:, (\d+))?', cpm):
    vals = nums(vals)
    for k, v in enumerate(vals):
        tunes[str(int(a0) + k if k < 4 else int(a4) + k - 4)] = f, v, vals[int(d)]
seen, used = set(), {b.get('action') for b in root.iter('button')}
opened = {a.get('target') for a in root.iter('hmiAction') if a.get('id') in used}  # some pages are left over: no row leads to them
for page in root.iter('hmiState'):
    if page.get('id') not in opened:
        continue
    for c in page.iter('radiobutton'):
        if c.get('action') not in tunes:
            continue
        f, v, d = tunes[c.get('action')]
        if f not in seen:
            seen.add(f)
            assert v == d, f'{f}: {v} on top, the default is {d}'
            own = re.search(r'cfgNum\("%s", (\d+)' % f, hud)
            assert own, f'{f}: the HUD does not read it'
            if f != 'nexthud_route_style':  # none yet: the theme's (basic for the basic theme)
                assert int(own.group(1)) == d, f'{f}: the menu {d}, the HUD {own.group(1)}'
assert {'nexthud_theme', 'nexthud_gear_line', 'nexthud_speed_src', 'nexthud_mtv_gauge', 'nexthud_top_mode'} <= seen, seen
# on until switched off: no file; off until switched on: the file
for f, on in ('nexthud_no_song_once', 'false'), ('nexthud_no_learn', 'false'), ('nexthud_no_turn_rear', 'false'), ('nexthud_sport_g', 'true'):
    assert re.search(r'\{ "%s", \d+, \d+, "[^"]*", %s \}' % (f, on), cpm), f
    assert ('!cfgHas("%s")' % f in hud) == (on == 'false') and 'cfgHas("%s")' % f in hud, f
print('test_defaults: OK (%d pages of choices: %s)' % (len(seen), ' '.join(sorted(f[8:] for f in seen))))
