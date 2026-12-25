#!/bin/bash
# The logs on a USB stick (patches/nexthud-14-v0.4.0-log.patch) in the packaged boot.sh, run with ksh on temp folders: a copy of it with
# /mnt and /dev/shmem in the temp folder and its waits 50 times shorter; stand-ins for the head unit's tools.
#   tests/test_usblog.sh <packaged boot.sh> <packaged CarPlayMenu.xml>
# 1. off (the menu's file not there): nothing written, also with a folder NEXTHUD_LOG on the stick
# 2. on, no folder: made on the USB stick (/mnt/umass*), nowhere else; the logs come
# 3. a copy that fails (the stick full) does not replace the last good one
# 3a. state.txt: our version, the settings with their values, nbt-aad's sound settings (patches/nexthud-24-v0.5.0-crash.patch)
#     most.txt: the driver assistants' MOST messages out of nbt-aad's log, guide.txt: its turns without their roads, nothing else of it
# 3b. a new crash dump: the system log (no password lines) and ours at once, the dump, the system log once more; an old dump or
#     another file does not start it; a system log that hangs does not stop the logger; 5 times at most
# 4. switched off: a last copy, the packet recorder ended, "USB 빼도 됩니다" on the HUD, nothing written any more
# 5. on again: a new folder; the menu's row and the one above it
set -e
BOOT=$(realpath "$1"); XML=$(realpath "$2")
T=$(mktemp -d); S=$T/shm; ST=$T/mnt/umass0100t12
cleanup() { set +e; kill -9 $(cat $S/carplaymenu-usblog.pid $S/carplaymenu-usblog.pid.tcpdump) 2> /dev/null; pkill -9 -f "$T/" 2> /dev/null; rm -rf $T; return 0; }
trap cleanup EXIT
fail() { echo "test_usblog: FAILED: $*"; cat $S/carplaymenu.log 2> /dev/null; find $T/mnt; exit 1; }
wait_for() { for i in $(seq 100); do eval "$1" 2> /dev/null && return 0; sleep .1; done; return 1; }
mkdir -p $S $T/bin $T/carplaymenu $T/Plugins/CarPlayMenu $ST/NEXTHUD_LOG $T/mnt/other
echo m > $T/Plugins/CarPlayMenu/CarPlayMenu.manifest; echo 1 > $T/Plugins/CarPlayMenu/hud_only
printf '#!/bin/sh\necho "  1 1 /bin/ksh 10r RUNNING"\n' > $T/bin/pidin
printf '#!/bin/sh\n[ -f %s/full ] && case "$*" in *nexthud.log*) echo cut > "$3"; exit 1;; esac\nexec /bin/cp "$@"\n' $T > $T/bin/cp
printf '#!/bin/sh\nexec sleep 1000.%s\n' $$ > $T/bin/tcpdump
printf '#!/bin/sh\necho "x HMI a line"; echo "x wifi Passphrase: secret1"; echo "x psk=secret2"\n[ -f %s/hang ] && exec sleep 1000.%s\nexit 0\n' $T $$ > $T/bin/sloginfo
chmod +x $T/bin/*
mkdir -p $T/dump $T/aa $T/aad; echo old > $T/dump/old.core; : > $T/aad/speech-bt; printf 'NBT_AUDIO_MODE=bt\nNBT_WFD_PASS=secret3\n' > $T/aa/nbt-aad.env
echo "nexthud-aa 9.9.9, test" > $T/Plugins/CarPlayMenu/nexthud-aa.version; echo 8 > $T/carplaymenu/nexthud_theme; printf 2 > $T/carplaymenu/nexthud_font
sed -E "s#/dev/shmem#$S#g; s#/mnt/#$T/mnt/#g; s#/fs/\*#$T/none/*#g; s#/media/\*#$T/none/*#g; s#^( *)PATH=/bin#\1PATH=$T/bin:/bin#; s#for d in /usr/sbin#for d in $T/bin /usr/sbin#; s#\[ -x \\\$d/tcpdump \] \&\& T=#[ -z \"\$T\" ] \&\& [ -x \$d/tcpdump ] \&\& T=#
  s#/var/dump/#$T/dump/#g; s#na=/opt/aa;#na=$T/aa;#; s#nd=/var/opt/aa;#nd=$T/aad;#
  s#sleep 60#sleep 1.2#g; s#sleep 15#sleep .3#g; s#sleep 10;#sleep .2;#g; s#sleep 5;#sleep .1;#g" "$BOOT" > $T/boot.sh
grep -q 'nexthud_usblog' $T/boot.sh || fail "no switch in boot.sh"
echo one > $S/nexthud.log; echo a > $S/nexthud-aa.log
printf '%s\n' '[MOSTLOG] logging MOST traffic: first 3' '[MOSTLOG] +9 status tx=1 var=1/1 0100->FFFF C0/01 fkt=C19 Status(C) tag=1 len=1: 01' \
  '[MOSTLOG] +9 status tx=1 var=1/1 0100->FFFF 50/01 fkt=C19 Status(C) tag=1 len=1: 53' '[Phone] secret4 C0/' "[KombiNav] SHOW type 8 -> direction 7 | 300 m | road 'secret5'" > $S/nbt-aad.log
env "PATH=$T/bin:$PATH" CPM_DIR=$T/carplaymenu CPM_PLUGIN_DIR=$T/Plugins/CarPlayMenu CPM_LOG=$S/carplaymenu.log CPM_USBLOG=1 ksh $T/boot.sh > /dev/null 2>&1 || true
wait_for "grep -q 'USB log started' $S/carplaymenu.log" || fail "the logger did not start"
sleep 1
[ -z "$(ls -A $ST/NEXTHUD_LOG)" ] || fail "1: written with the switch off"
rmdir $ST/NEXTHUD_LOG
: > $T/carplaymenu/nexthud_usblog
wait_for "[ -f $ST/NEXTHUD_LOG/*/nexthud.log ]" || fail "2: no log on the stick"
L=$(echo $ST/NEXTHUD_LOG/20*)
[ "$(cat $L/nexthud.log)" = one ] && [ -f $L/nexthud-aa.log ] || fail "2: the logs' contents"
[ ! -e $T/mnt/other/NEXTHUD_LOG ] || fail "2: a folder made on something that is no USB stick"
wait_for "[ -s $S/carplaymenu-usblog.pid.tcpdump ]" || fail "2: no packet recorder"
echo two > $S/nexthud.log
wait_for "[ \"\$(cat $L/nexthud.log)\" = two ]" || fail "2: no second copy"
: > $T/full; echo three > $S/nexthud.log; echo b > $S/nexthud-aa.log
wait_for "[ \"\$(cat $L/nexthud-aa.log)\" = b ]" || fail "3: the other logs stopped"
[ "$(cat $L/nexthud.log)" = two ] || fail "3: the good log replaced by a cut one: $(cat $L/nexthud.log)"
[ ! -e $L/nexthud.log.new ] || fail "3: the cut copy left"
rm $T/full
for x in 'NEXTHUD-AA: nexthud-aa 9.9.9, test' nexthud_theme=8 nexthud_font=2 speech-bt=on native-audio=off NBT_AUDIO_MODE=bt; do
  grep -q -- "$x" $L/state.txt || fail "3a: no $x in state.txt: $(head -20 $L/state.txt)"
done
[ "$(wc -l < $L/most.txt)" = 2 ] && grep -q 'C0/01 fkt=C19' $L/most.txt || fail "3a: the MOST messages: $(cat $L/most.txt)"
[ "$(cat $L/guide.txt)" = "[KombiNav] SHOW type 8 -> direction 7 | 300 m" ] || fail "3a: nbt-aad's guidance lines: $(cat $L/guide.txt)"
sed 's/300 m/400 m/' $S/nbt-aad.log > $ST/nbt-aad.log; rm $S/nbt-aad.log  # none in memory: nbt-aad's own on the stick (issue 17)
wait_for "grep -q '400 m' $L/guide.txt" && [ "$(wc -l < $L/most.txt)" = 2 ] || fail "3a: nbt-aad's log at the top of the stick not read"
rm $ST/nbt-aad.log
sleep 1; echo x > $T/dump/SyslinkTraces.txt; sleep 1
[ -z "$(ls $L/sloginfo_* 2> /dev/null)" ] || fail "3b: started without a new crash dump"
[ -f $L/dumps/old.core ] || fail "3b: the old dump not copied with the minute"
touch -d '2001-02-03 04:05' $T/dump/old.core; sleep 2  # the clock set back: ls writes another date for the same file (issue 8)
[ -z "$(ls $L/sloginfo_* 2> /dev/null)" ] || fail "3b: started for an old dump whose date looks different"
echo atcrash > $S/nexthud-aa.log; echo core > $T/dump/audioconn.core
wait_for "[ -s $L/sloginfo_1b.txt ]" || fail "3b: no system log after a crash dump"
grep -q 'a line' $L/sloginfo_1a.txt && [ "$(cat $L/nexthud-aa.log)" = atcrash ] && [ "$(cat $L/dumps/audioconn.core)" = core ] || fail "3b: the logs at the crash"
: > $T/hang; echo core > $T/dump/wd_err_1.log
wait_for "[ -s $L/sloginfo_2b.txt ]" || wait_for "[ -s $L/sloginfo_2b.txt ]" || fail "3b: a system log that hangs stopped the logger"
rm $T/hang
for i in 3 4 5 6 7; do echo core > $T/dump/n$i.core; sleep 3; done
[ -s $L/sloginfo_5b.txt ] && [ ! -e $L/sloginfo_6a.txt ] || fail "3b: not 5 times at most: $(ls $L)"
grep -rqs secret $ST && fail "3b: a password on the stick: $(grep -rls secret $ST)"
tp=$(cat $S/carplaymenu-usblog.pid.tcpdump); kill -0 $tp || fail "4: the packet recorder is not there"
echo four > $S/nexthud.log; rm $T/carplaymenu/nexthud_usblog
wait_for "grep -q 'USB 빼도 됩니다' $S/nexthud.note" || fail "4: no word on the HUD"
[ "$(cat $L/nexthud.log)" = four ] || fail "4: no last copy"
kill -0 $tp 2> /dev/null && fail "4: the packet recorder still runs"
a=$(ls -lR --time-style=full-iso $ST | md5sum); sleep 1.5
[ "$a" = "$(ls -lR --time-style=full-iso $ST | md5sum)" ] || fail "4: still writing"
: > $T/carplaymenu/nexthud_usblog
wait_for "[ \$(ls -d $ST/NEXTHUD_LOG/20* | wc -l) = 2 ]" || fail "5: not on again"
python3 - "$XML" <<'P' || fail "5: the menu"
import re, sys
x = open(sys.argv[1], encoding='utf-8').read()
p = x[x.index('<hmiState id="1111"'):]; p = p[:p.index('</hmiState>')]
assert re.findall(r'action="(\d+)"', p) == ['400', '405', '1311', '1315'], p
P
echo "test_usblog: OK"
