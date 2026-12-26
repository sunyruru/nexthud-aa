#!/bin/bash
# NEXTHUD-AA: NEXTHUD's HUD pictures for Android Auto. Builds NEXTHUD (github.com/G30-ID6/NEXTHUD) at a fixed commit, unchanged
# apart from the edits below, plus this repository's adapter, and lays out the plugin folder as it sits on the head unit
# (/var/opt/hmi/data/rw/Plugins/CarPlayMenu, as NEXTHUD's HUD-only install leaves it). Nothing is sent to a car.
#   tools/package.sh           -> out/package/CarPlayMenu/  (+ out/package/BUILD.txt)
# Needs: clang + ld.lld 18, llvm-nm (as nm), python3, ksh (the boot script is checked with ksh -n, as NEXTHUD's installer does).
#
# Kept from NEXTHUD: the NEXTHUD process (libcpprobe.so, started by boot.sh), the HUD-only iDrive menu (libCarPlayMenu-hud.so: the
# NEXTHUD switches, and the car file /dev/shmem/nexthud.car NEXTHUD needs), libcpreboot.so (update.sh restarts with it), boot.sh, restart.sh.
# Left out: CarPlay's route hook into mm-ipod (librghook*.so) and the touchpad hook into Connectivity (libcppinch.so).
# Edits: patches/nexthud-*.patch (CarPlayMenu also reads the car's GPS position for the adapter; HUD theme > Number font, src/nexthudfonts.h; the gauges, the next turn's arrow and one size of its distance, src/nexthudgauge.h; M TrackView's figures and torque line, src/nexthudtrack.h; patches/later/ is not applied); boot.sh also starts the adapter (libnexthud-aa.so) as it starts NEXTHUD and its USB log also keeps nexthud-aa.log; the menu is
# called "NEXTHUD Settings" and its first page loses "CarPlay directions in HUD" (it would link the mm-ipod hook, not installed) and
# "Restart to apply" (nothing on the page needs it, and it restarts the head unit at once); "Update and tools" keeps only the USB update and going back (its
# two switches, trip time and car data, are hidden: turning the car data off takes gear, lamps and rpm off the HUD), with our version and what to expect;
# boot.sh says on the HUD after the restart how the update ended; "Update and tools" also has the switch for the logs on a USB stick
# (patches/nexthud-14-v0.4.0-log.patch) under a row that says when to use it;
# the neon theme is called Cyberpunk.
set -e
{  # read whole before it runs: bash reads a script in pieces while it runs, and on /mnt/d one stopped half-way
cd "$(dirname "$0")/.."
ROOT=$PWD
NEXTHUD=${NEXTHUD:-$HOME/work/NEXTHUD}
NEXTHUD_REV=${NEXTHUD_REV:-5902ece}  # G30-NEXTHUD-v1.4-beta; v1.5's fixes without its removal of the neon theme: patches/nexthud-01-v0.2.1-v1.5-fixes.patch
export PATH=$ROOT/out/shim:/usr/lib/llvm-18/bin:$PATH
mkdir -p out/shim
command -v nm > /dev/null || ln -sf /usr/lib/llvm-18/bin/llvm-nm out/shim/nm
[ -d "$NEXTHUD/.git" ] || { echo "NEXTHUD=$NEXTHUD is not a NEXTHUD clone"; exit 1; }
command -v ksh > /dev/null || { echo "ksh is needed (apt install ksh)"; exit 1; }

B=out/pkg-build
P=out/package/CarPlayMenu
rm -rf $B out/package
mkdir -p $B/nexthud $P
git -C "$NEXTHUD" archive "$NEXTHUD_REV" | tar -x -C $B/nexthud
cp src/nexthudfonts.h src/nexthudcard.h src/nexthudgauge.h src/nexthudgfill.h src/nexthudgshape.h src/nexthudtrack.h src/nexthudgmtv.h src/nexthudsport.h src/nexthudcyber.h src/nexthudroad.h src/nexthuddot.h src/nexthuddotpic.h src/nexthudlead.h src/nexthudleadpic.h src/nexthudicons.h src/nexthudg.h src/nexthudsec.h src/nexthudlight.h src/nexthudlightpic.h src/nexthudday.h src/nexthuddaypic.h $B/nexthud/src/  # M TrackView's figures and torque line (nexthudtrack.h, tools/mtvband.py; patches/nexthud-07-v0.2.8-viewtrack.patch), the number fonts (tools/fonts.py; patches/nexthud-03-v0.1.0-number-font.patch) and the gauges (tools/gauges.py; patches/nexthud-06-v0.2.7-view.patch)
for f in patches/nexthud-*.patch; do  # the driver's changes to NEXTHUD's pictures (patches/README.md)
  (cd $B/nexthud && patch -s -p1 --no-backup-if-mismatch) < $f || { echo "$f does not apply to NEXTHUD $NEXTHUD_REV"; exit 1; }
  echo "NEXTHUD: $f applied"
done
# every settings row needs its functions: one without them does nothing when tapped (the number font until 0.2.0)
python3 - $B/nexthud/src/cpm.cpp <<'PY' || exit 1
import re, sys
s = open(sys.argv[1], encoding='utf-8').read()
want, have = int(re.search(r'const int kTuneN = (\d+)', s).group(1)), len(re.findall(r'\{ onTune\d+,', s))
if want != have:
    sys.exit(f'cpm.cpp: {want} settings, but functions for {have}')
vals, n = re.search(r'\{ "nexthud_font", 0, \d+, \d+, \{([^}]*)\}.*?(\d+) \},', s).groups()  # each font its row and its function
if not len(vals.split(',')) == int(n) == len(re.findall(r'onTune21\d', re.search(r'\{ onTune210,[^}]*\}', s).group())):
    sys.exit(f'cpm.cpp: the number font has {n} choices, values {vals}')
PY
FULL_REV=$(git -C "$NEXTHUD" rev-parse "$NEXTHUD_REV")
echo "NEXTHUD $FULL_REV: building"
(cd $B/nexthud && ./build.sh > ../nexthud-build.log 2>&1) || { echo "NEXTHUD build failed:"; tail -30 $B/nexthud-build.log; exit 1; }
bash tools/qnx.sh > $B/qnx.log 2>&1 || { cat $B/qnx.log; exit 1; }
N=$B/nexthud/plugin

# the plugin folder (HUD-only names, as NEXTHUD's installer stages them)
cp $N/CarPlayMenu.manifest $N/libcpprobe.so $N/libcpreboot.so $N/restart.sh $N/update.sh $N/version $P/
cp $N/libCarPlayMenu-hud.so $P/libCarPlayMenu.so
echo 1 > $P/hud_only
cp out/qnx/libnexthud-aa.so plugin/nbt-env.sh $P/
echo "nexthud-aa $(git -c safe.directory='*' describe --tags --always 2>/dev/null | sed 's/^v//')$(git -c safe.directory='*' diff --quiet HEAD 2>/dev/null || echo '+changes'), NEXTHUD $(git -C "$NEXTHUD" rev-parse --short "$NEXTHUD_REV")" > $P/nexthud-aa.version
cut -d, -f1 $P/nexthud-aa.version > $P/version  # what NEXTHUD's scripts write in their logs: our version, not the original's
cp NOTICE $P/NOTICE-nexthud-aa
cp LICENSE $P/LICENSE
# the head unit's factory root login as NEXTHUD's own installer has it (carplay-advanced.sh SSH_PASSWORD; it logs in with it the
# same way): 02_Install.cmd (tools/install.ps1) logs in with it, so nobody types it. Not in the plugin folder (not installed).
# Only not readable at a glance: it is public, and install.ps1 has to read it.
( eval "$(grep -m1 '^SSH_PASSWORD=' $B/nexthud/carplay-advanced.sh | sed 's/[[:space:]]\{1,\}#.*$//')"; [ -n "$SSH_PASSWORD" ] || exit 1
  printf '%s' "$SSH_PASSWORD" | python3 -c 'import base64, sys; print(base64.b64encode(bytes(b ^ 0x5a for b in sys.stdin.buffer.read())).decode())' ) > out/package/hu.dat || { echo "no SSH_PASSWORD in NEXTHUD's carplay-advanced.sh"; exit 1; }

python3 - $N/CarPlayMenu-hud.xml $P/CarPlayMenu.xml $N/boot.sh $P/boot.sh $N/CarPlayMenu_ALL_Texts.zip $P/CarPlayMenu_ALL_Texts.zip "$(cut -d, -f1 $P/nexthud-aa.version | cut -d' ' -f2)" <<'PY'
import re, sys, zipfile
import xml.etree.ElementTree as ET
src, dst, boot_src, boot_dst, texts_src, texts_dst, ver = sys.argv[1:8]

# the menu's name (text 1) in every language, the neon theme's (text 164): Cyberpunk, our version in the USB update's row (96),
# what to expect before it is pressed (235, 236: new) and when to switch the USB log on (237: new); the page "Info" (239 its row,
# 240 its title, 241 .. 250 its rows; docs/design/about-page.md): the version and who made what. A row holds about 17 Korean letters
INFO = lambda ko: ['› 정보', '정보', 'NEXTHUD-AA ' + ver, '만든 사람: sunyruru', '원본: NEXTHUD-CarPlay', '(충남||불나방 님)', '원본의 바탕: st1ng 님의',
                   'nbtevo-carplay-advanced', '안드로이드 오토: NBT-AAD', '(nanaisu 님)', '무료 프로그램입니다', '판매와 유료 설치를 금지합니다'] if ko else \
                  ['› Info', 'Info', 'NEXTHUD-AA ' + ver, 'Made by sunyruru', 'Original: NEXTHUD-CarPlay', '(충남||불나방)', 'The original is based on',
                   "st1ng's nbtevo-carplay-advanced", 'Android Auto: NBT-AAD', '(nanaisu)', 'Free of charge', 'Not for sale or paid installs']
NAME = {'ko': 'NEXTHUD 설정', 'ko-KR': 'NEXTHUD 설정', 'zh': 'NEXTHUD 设置', 'zh-CN': 'NEXTHUD 设置', 'zh-TW': 'NEXTHUD 設定'}
with zipfile.ZipFile(texts_src) as a, zipfile.ZipFile(texts_dst, 'w', zipfile.ZIP_DEFLATED) as b:
    for i in a.infolist():
        t, n = re.subn(r'(?m)^1=.*$', '1=' + NAME.get(i.filename[:-4], 'NEXTHUD Settings'), a.read(i).decode('utf-8'))
        t, m = re.subn(r'(?m)^164=(Neon|네온)$', '164=' + ('사이버펑크' if i.filename[:2] == 'ko' else 'Cyberpunk'), t)
        t, v = re.subn(r'(?m)^96=\[[^\]]*\]', '96=[' + ver + ']', t)
        assert n == m == v == 1, i.filename + ': no text 1, 96 or 164 (NEXTHUD changed: src/texts.py)'
        assert not re.search(r'(?m)^2(3[5679]|4[0-9]|50)=', t), i.filename + ': a text of 235 .. 237 or 239 .. 250 is taken'
        ko = i.filename[:2] == 'ko'
        t = t.rstrip('\n') + '\n235=' + ('차를 세우고, USB를 빼지 마세요' if ko else 'Stop the car, leave the USB stick in') \
            + '\n236=' + ('화면이 1분쯤 꺼졌다 켜집니다' if ko else 'The screen goes off for a minute') \
            + '\n237=' + ('문제를 찾을 때만 켜세요' if ko else 'Only to look for a problem') + '\n' \
            + ''.join('%d=%s\n' % r for r in enumerate(INFO(ko), 239))
        b.writestr(i, t.encode('utf-8'), zipfile.ZIP_DEFLATED)

# the menu: page 20 without "CarPlay directions in HUD" (action 8) and "Restart to apply" (9); "Update and tools >" (1111) without
# trip time (108) and car data (1207); above the buttons that restart, rows that say so (they only lead back to that page)
text = open(src, encoding='utf-8').read()
head = text[:text.index('<pluginApps')]
root = ET.fromstring(text[text.index('<pluginApps'):])
page = root.find("pluginApp/hmiStates/hmiState[@id='20']/components")
drop = {8, 9}
gone = [c for c in page if c.get('action') and int(c.get('action')) in drop]
assert len(gone) == len(drop), 'menu rows 8 and 9 not found on page 20 (NEXTHUD changed: look at build.sh HUDXML)'
for c in gone:
    page.remove(c)
left = [int(c.get('action')) for c in page if c.get('action')]
assert 414 in left and 1112 in left, 'the NEXTHUD (414) or the update row (1112) is not on page 20'
def comps(state):
    return root.find(f"pluginApp/hmiStates/hmiState[@id='{state}']/components")
tools = comps(1111)
for c in [c for c in tools if c.get('action') in ('108', '1207')]:
    tools.remove(c)
assert [c.get('action') for c in tools] == ['400', '405', '1315'], 'page 1111 is not the USB update, going back and the USB log (NEXTHUD changed)'
used = {e.get('id') for e in root.iter() if e.get('id')}
assert not used & {'1309', '1310', '1311', '1312', '1313', '1314', '1319', '1320'}, 'the new rows\' ids are taken'
models = next(e for e in root.iter() if any(c.tag == 'textIdModel' for c in e))
for mid, tid in (('1309', '235'), ('1310', '236'), ('1319', '237')):
    ET.SubElement(ET.SubElement(models, 'textIdModel', id=mid, textId=tid), 'synonyms')
ET.SubElement(root.find('pluginApp/actions'), 'hmiAction', id='1311', target='1111')
for state, at, bid, mid in ((402, 0, '1312', '1309'), (402, 1, '1313', '1310'), (407, 0, '1314', '1310'), (1111, 2, '1320', '1319')):
    comps(state).insert(at, ET.Element('button', action='1311', id=bid, model=mid, text=''))
# the page "Info" (1321), the last row of page 20: rows to read; pressed, they lead back to it (as 1311's)
assert not used & {str(n) for n in range(1321, 1346)}, 'the ids of the page "Info" are taken'
for n in range(12):
    ET.SubElement(ET.SubElement(models, 'textIdModel', id=str(1324 + n), textId=str(239 + n)), 'synonyms')
ET.SubElement(root.find('pluginApp/actions'), 'hmiAction', id='1322', target='1321')
ET.SubElement(page, 'button', action='1322', id='1323', model='1324', text='')
info = ET.SubElement(ET.SubElement(root.find('pluginApp/hmiStates'), 'hmiState', id='1321', text='Info', textModel='1325'), 'components')
for n in range(10):
    ET.SubElement(info, 'button', action='1322', id=str(1336 + n), model=str(1326 + n), text='')
head = head.replace('-->', '\n       nexthud-aa (tools/package.sh): without "CarPlay directions in HUD" (8), "Restart to apply" (9); Update and tools without trip time (108) and car data (1207) -->', 1)
open(dst, 'w', encoding='utf-8').write(head + ET.tostring(root, encoding='unicode').replace('text="CarPlay Advanced Settings"', 'text="NEXTHUD Settings"') + '\n')
print('menu page 20 rows (actions):', left)

# boot.sh: the adapter started beside NEXTHUD (a keeper as NEXTHUD's; not in safe mode)
boot = open(boot_src, encoding='utf-8').read()
anchor = 'if [ -f $D/safe_mode ]; then log "safe mode: no links"; exit 0; fi'
assert boot.count(anchor) == 1, 'boot.sh: the safe-mode line is not there once (NEXTHUD changed)'
block = r'''# nexthud-aa: how the menu's update ended (update.sh left $D/nexthud-update: the old version, the new one, the line for the HUD),
# said once NEXTHUD has the HUD (its alive file: Android Auto connected); not seen within 30 minutes: at the next boot. Not while
# update.sh still runs (it runs this script before the restart). Neither version: installed otherwise since, nothing to say.
UF=$D/nexthud-update
if [ -z "$ONLY" ] && [ -f $UF ] && [ ! -f /dev/shmem/carplaymenu-updating ]; then
  a=; b=; c=
  { IFS= read -r a; IFS= read -r b; IFS= read -r c; } < $UF
  v=$(cat $PL/nexthud-aa.version 2>/dev/null); v=${v%%,*}
  case "$v" in
    "$b") c="NEXTHUD-AA|$c" ;;
    "$a") c="업데이트가 끝나지 않음|이전 버전 사용: ${v#nexthud-aa }" ;;
    *) c= ;;
  esac
  log "the menu's update from $a to $b: now $v"
  if [ -z "$c" ]; then rm -f $UF; else
    (
      trap '' HUP
      w=0
      while [ $w -lt 600 ] && [ ! -f /dev/shmem/nexthud.alive ]; do sleep 3; w=$((w + 1)); done
      [ -f /dev/shmem/nexthud.alive ] && [ -f $UF ] && { rm -f $UF; sleep 3; hudmsg "$c" 8; }
    ) > /dev/null 2>&1 < /dev/null &
  fi
fi

# nexthud-aa: the Android Auto adapter (libnexthud-aa.so): nbt-aad's route guidance goes through it (nbt-env.sh: two lines
# in nbt-aad.env, looked at again at every boot, so an nbt-aad or a NEXTHUD-AA put in later is right after one restart) and becomes
# NEXTHUD's state file. Run as NEXTHUD is (LD_PRELOAD of /bin/cat), kept by a loop without an end: nbt-aad's arrows need it too.
# Its log: /dev/shmem/nexthud-aa.log. Tests (as NEXTHUD's CPM_*): only with CPM_NEXTHUD_AA=1; CPM_AA_HOST, CPM_AA_PID, CPM_AA_LOG.
APID=${CPM_AA_PID:-/dev/shmem/nexthud-aa.pid}
ALOG=${CPM_AA_LOG:-/dev/shmem/nexthud-aa.log}
if { [ -z "$CPM_DIR" ] || [ -n "$CPM_NEXTHUD_AA" ]; } && [ ! -f $D/safe_mode ] && [ -f $PL/libnexthud-aa.so ]; then
  h=$(cat $APID 2>/dev/null)
  case "$h" in ''|*[!0-9]*) h= ;; esac
  if [ -n "$h" ] && kill -0 "$h" 2>/dev/null && isksh "$h"; then
    log "nexthud-aa already running (keeper pid $h)"
  else
    m=$(ksh $PL/nbt-env.sh on 2>&1); [ -z "$m" ] || log "$m"
    (
      trap '' HUP
      n=0
      while [ -f $PL/libnexthud-aa.so ]; do
        NEXTHUD_AA=1 LD_PRELOAD=$PL/libnexthud-aa.so ${CPM_AA_HOST:-/bin/cat} < /dev/null > /dev/null 2>&1
        r=$?
        n=$((n + 1))
        [ $n -le 100 ] && echo "nexthud-aa: the adapter ended ($r), run $n" >> $ALOG
        if [ $n -lt 10 ]; then sleep 3; else sleep 30; fi
      done
    ) > /dev/null 2>&1 < /dev/null &
    echo $! > $APID
    log "nexthud-aa started (keeper pid $!)"
  fi
elif [ -f $D/safe_mode ] && [ -f $PL/nbt-env.sh ]; then
  m=$(ksh $PL/nbt-env.sh off 2>&1); [ -z "$m" ] || log "$m"
fi

'''
logs = 'for f in /dev/shmem/carplaymenu.log /dev/shmem/nexthud.log '  # the USB log (NEXTHUD_LOG on a stick): the adapter's too
assert boot.count(logs) == 1, 'boot.sh: the USB log list is not there once (NEXTHUD changed)'
boot = boot.replace(logs, logs + '/dev/shmem/nexthud-aa.log /dev/shmem/nexthud-aa-lanes.bin ')
hung = '''hung 4 minutes: ended" >> "$ULOG"; } )'''  # the watchdog: its "copying" would stay on the HUD
assert boot.count(hung) == 1, 'boot.sh: the update watchdog is not there once (NEXTHUD changed)'
boot = boot.replace(hung, '''hung 4 minutes: ended" >> "$ULOG"; hudmsg "USB 설치|실패: 4분 동안 응답 없음" 12; } )''')
open(boot_dst, 'w', encoding='utf-8', newline='\n').write(boot.replace(anchor, block + anchor))
PY
python3 tools/lang.py menu $P/CarPlayMenu_ALL_Texts.zip  # the menu in more languages: lang/<language>/menu.txt; none: unchanged
python3 tools/lang.py menu-base $P/CarPlayMenu.xml $P/CarPlayMenu_ALL_Texts.zip > $B/menu-base.txt
diff -q --strip-trailing-cr $B/menu-base.txt lang/menu-base.txt > /dev/null || echo "lang/menu-base.txt is old: cp $B/menu-base.txt lang/"
ksh -n $P/boot.sh || { echo "boot.sh does not parse with ksh -n"; exit 1; }
grep -q 'isksh()' $P/boot.sh || grep -q 'isksh ()' $P/boot.sh || { echo "boot.sh: no isksh function (NEXTHUD changed)"; exit 1; }
ksh -n $P/restart.sh
# the tests, at the same time (each on its own temp folder); test_harsh needs root
one() { n=$1; shift; "$@" > $B/$n.log 2>&1; echo $? > $B/$n.rc; }
T='test_boot test_usblog test_env test_update test_install test_theme_menu test_info_page test_info_lines test_defaults test_sections test_arrive test_lang'
one test_boot bash tests/test_boot.sh $P/boot.sh $B/nexthud &
one test_usblog bash tests/test_usblog.sh $P/boot.sh $P/CarPlayMenu.xml &
one test_env bash tests/test_env.sh &
one test_theme_menu python3 tests/test_theme_menu.py $B/nexthud/src/cpm.cpp $P/CarPlayMenu.xml &
one test_info_page python3 tests/test_info_page.py $P/CarPlayMenu.xml $P/CarPlayMenu_ALL_Texts.zip "$(cut -d, -f1 $P/nexthud-aa.version | cut -d' ' -f2)" &
one test_info_lines python3 tests/test_info_lines.py $B/nexthud/src/cpm.cpp $B/nexthud/src/nexthud.h $P/CarPlayMenu.xml $P/CarPlayMenu_ALL_Texts.zip &
one test_defaults python3 tests/test_defaults.py $B/nexthud/src/cpm.cpp $B/nexthud/src/nexthud.h $P/CarPlayMenu.xml &
one test_lang python3 tests/test_lang.py $P/CarPlayMenu_ALL_Texts.zip &
one test_sections bash -c "g++ -w -O1 -I $B/nexthud tests/test_sections.cpp -o $B/test_sections && $B/test_sections" &
one test_arrive bash -c "g++ -w -O1 -I $B/nexthud tests/test_arrive.cpp -o $B/test_arrive && $B/test_arrive" &
one test_update bash tests/test_update.sh $P &
one test_install bash tests/test_install.sh $P &
if [ "$(id -u)" = 0 ]; then T="$T test_harsh"; one test_harsh bash tests/test_harsh.sh $P & fi
wait
for t in $T; do [ "$(cat $B/$t.rc)" = 0 ] || { cat $B/$t.log; echo "$t FAILED"; exit 1; }; grep -E '^OK|^test_' $B/$t.log; done

{
  echo "nexthud-aa package ($(git -c safe.directory="*" describe --tags --always 2>/dev/null)$(git -c safe.directory="*" diff --quiet HEAD 2>/dev/null || echo ', uncommitted changes'))"
  echo "NEXTHUD $FULL_REV ($(cat $N/version)) + $(cd patches && echo nexthud-*.patch)"
  echo "built with $(clang --version | head -1)"
  echo
  (cd $P && ls -l | tail -n +2)
  echo
  echo "imports of libnexthud-aa.so:"
  grep '^  ' $B/qnx.log
} > out/package/BUILD.txt
cat out/package/BUILD.txt
exit
}
