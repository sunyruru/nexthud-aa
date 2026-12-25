#!/bin/bash
# The packaged boot.sh (tools/package.sh): run with ksh on temp folders, as NEXTHUD's tests run theirs (CPM_DIR, CPM_PLUGIN_DIR,
# CPM_LOG), with a stand-in for /bin/cat that records how it was started.
#   tests/test_boot.sh <packaged boot.sh> [<NEXTHUD source tree>]
# 1. the adapter is started: NEXTHUD_AA=1, no NEXTHUD_AA_PORT (its own: 30602), LD_PRELOAD = the plugin's libnexthud-aa.so; the keeper's pid file written
# 2. a second boot.sh while the keeper runs starts no second one
# 3. safe mode: not started
# 4. without CPM_NEXTHUD_AA (a test of something else): not started
# 4b. the head unit restarted or the adapter killed: started again each time, nbt-aad's guidance through it again also when nbt-aad's
#     settings file was made new; safe mode: nbt-aad's guidance straight to the KOMBI
# 4c. how the menu's update ended (update.sh's nexthud-update) said once on the HUD when NEXTHUD opened it; not while update.sh runs
# 5. NEXTHUD's own boot.sh tests (tests/test_carplay_bootguard.py) pass on the packaged boot.sh
set -e
BOOT=$(realpath "$1")
SRC=${2:+$(realpath "$2")}
T=$(mktemp -d)
cleanup() {   # the keeper and the stand-in it started; the trap's own status must not become the script's
  set +e
  p=$(cat $T/aa.pid 2> /dev/null)
  [ -n "$p" ] && kill $p 2> /dev/null || true
  pkill -f "$T/bin/aahost" 2> /dev/null || true
  rm -rf $T
  return 0
}
trap cleanup EXIT
fail() { echo "test_boot: FAILED: $*"; cat $T/log 2>/dev/null; exit 1; }
mkdir -p $T/carplaymenu $T/Plugins/CarPlayMenu $T/bin
echo m > $T/Plugins/CarPlayMenu/CarPlayMenu.manifest
: > $T/Plugins/CarPlayMenu/libnexthud-aa.so; echo 1 > $T/Plugins/CarPlayMenu/hud_only   # as packaged: no boot-loop guard
cat > $T/bin/pidin <<'P'
#!/bin/sh
echo "  1 1 /bin/ksh 10r RUNNING"
P
cat > $T/bin/aahost <<P
#!/bin/sh
echo "NEXTHUD_AA=\$NEXTHUD_AA NEXTHUD_AA_PORT=\$NEXTHUD_AA_PORT LD_PRELOAD=\$LD_PRELOAD" >> $T/started
sleep 30
P
chmod +x $T/bin/pidin $T/bin/aahost
run() {
  env "PATH=$T/bin:$PATH" CPM_DIR=$T/carplaymenu CPM_PLUGIN_DIR=$T/Plugins/CarPlayMenu CPM_LOG=$T/log \
      CPM_AA_HOST=$T/bin/aahost CPM_AA_PID=$T/aa.pid CPM_AA_LOG=$T/aa.log "$@" ksh "$BOOT" > /dev/null 2>&1 || true
}
run CPM_NEXTHUD_AA=1
sleep 1
grep -q "nexthud-aa started" $T/log || fail "1: not started"
[ -s $T/aa.pid ] || fail "1: no keeper pid file"
grep -qx "NEXTHUD_AA=1 NEXTHUD_AA_PORT= LD_PRELOAD=$T/Plugins/CarPlayMenu/libnexthud-aa.so" $T/started || fail "1: started as: $(cat $T/started)"
run CPM_NEXTHUD_AA=1
sleep 1
grep -q "nexthud-aa already running" $T/log || fail "2: no 'already running'"
[ $(wc -l < $T/started) -eq 1 ] || fail "2: started twice"
kill $(cat $T/aa.pid) 2>/dev/null || true
rm -f $T/aa.pid $T/started
touch $T/carplaymenu/safe_mode
run CPM_NEXTHUD_AA=1
sleep 1
[ ! -f $T/started ] || fail "3: started in safe mode"
rm -f $T/carplaymenu/safe_mode
run
sleep 1
[ ! -f $T/started ] || fail "4: started without CPM_NEXTHUD_AA"
cp "$(dirname "$0")/../plugin/nbt-env.sh" $T/Plugins/CarPlayMenu/
A=com.github.sq00ky.android-auto; E=$T/r/var/opt/nbtapp/data/$A/nbt-aad.env
mkdir -p $T/r/var/opt/nbtapp/apps/$A ${E%/*}; : > $T/r/var/opt/nbtapp/apps/$A/nbt-aad; echo NBT_X=1 > $E; cp $E $T/env0
export NHA_ROOT=$T/r
for i in 1 2 3; do   # three boots; the RAM files of the one before are gone, nbt-aad's settings file is a new one
  kill $(cat $T/aa.pid 2> /dev/null) 2> /dev/null || true; pkill -f "$T/bin/aahost" 2> /dev/null || true
  rm -f $T/aa.pid $T/aa.log $T/started $T/log; cp $T/env0 $E
  run CPM_NEXTHUD_AA=1; sleep 1
  [ "$(wc -l < $T/started)" -eq 1 ] || fail "4b: boot $i: not started"
  grep -qx NBT_KOMBI_NAV_PORT=30602 $E || fail "4b: boot $i: nbt-aad's guidance not through the adapter"
done
for i in 2 3 4; do   # the adapter killed (a crash): back in 3 s
  pkill -9 -f "$T/bin/aahost"; for w in 1 2 3 4 5 6 7 8 9 10 11 12; do sleep 1; [ "$(wc -l < $T/started)" -ge $i ] && break; done
  [ "$(wc -l < $T/started)" -eq $i ] || { cat $T/started $T/aa.log; ps -ef | grep -e aahost -e boot.sh; fail "4b: not started again after crash $((i - 1))"; }
done
kill $(cat $T/aa.pid) 2> /dev/null || true; pkill -f "$T/bin/aahost" || true; rm -f $T/aa.pid
touch $T/carplaymenu/safe_mode; run CPM_NEXTHUD_AA=1; rm -f $T/carplaymenu/safe_mode
cmp -s $E $T/env0 || fail "4b: safe mode: nbt-aad.env not as before"
unset NHA_ROOT
mkdir -p $T/shm; B0=$BOOT; BOOT=$T/boot-shm.sh; sed "s#/dev/shmem#$T/shm#g" $B0 > $BOOT
U=$T/carplaymenu/nexthud-update; V=$T/Plugins/CarPlayMenu/nexthud-aa.version
said() { rm -f $T/shm/nexthud.*; echo "nexthud-aa $1, NEXTHUD test" > $V; printf 'nexthud-aa 0.3.0\nnexthud-aa 0.3.1\n업데이트 완료: 0.3.1\n' > $U; run; }
heard() { for w in 1 2 3 4 5 6 7 8 9; do [ -s $T/shm/nexthud.note ] && break; sleep 1; done; [ "$(cat $T/shm/nexthud.note 2>/dev/null)" = "$1" ] || fail "4c: the HUD says '$(cat $T/shm/nexthud.note 2>/dev/null)', not '$1'"; }
said 0.3.1; sleep 1; [ -f $U ] && [ ! -f $T/shm/nexthud.note ] || fail "4c: said before the HUD is NEXTHUD's"
echo 1 > $T/shm/nexthud.alive; heard "NEXTHUD-AA|업데이트 완료: 0.3.1"; [ ! -f $U ] || fail "4c: would be said again"
said 0.3.0; echo 1 > $T/shm/nexthud.alive; heard "업데이트가 끝나지 않음|이전 버전 사용: 0.3.0"
said 0.4.0; sleep 1; [ ! -f $U ] && [ ! -f $T/shm/nexthud.note ] || fail "4c: another version since: nothing to say"
echo 1 > $T/shm/carplaymenu-updating; said 0.3.1; echo 1 > $T/shm/nexthud.alive; sleep 5
[ -f $U ] && [ ! -f $T/shm/nexthud.note ] || fail "4c: said while update.sh still runs"
rm -f $U $V; BOOT=$B0
echo "test_boot: the adapter's start in boot.sh OK"
if [ -n "$SRC" ] && [ -f "$SRC/tests/test_carplay_bootguard.py" ]; then
  cp -r "$SRC" $T/nexthud
  cp "$BOOT" $T/nexthud/plugin/boot.sh
  (cd $T/nexthud && python3 -m unittest -q tests.test_carplay_bootguard 2>&1 | tail -3) | tee $T/ut
  grep -q "^OK" $T/ut || fail "5: NEXTHUD's boot.sh tests"
fi
exit 0
