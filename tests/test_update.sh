#!/bin/bash
# The menu's "Install from USB and restart" and "Go back to the previous version" (the package's update.sh,
# patches/nexthud-05-v0.1.0-usb-update.patch) on a made-up head unit: its paths moved under a temp dir, boot.sh and restart.sh stand-ins.
#   tests/test_update.sh out/package/CarPlayMenu
set -e
PKG=$(cd "${1:-out/package/CarPlayMenu}" && pwd)
T=$(mktemp -d)
trap 'rm -rf $T' EXIT
FAILS=0
ok() { echo "  ok: $*"; }
bad() { echo "  FAILED: $*"; FAILS=$((FAILS + 1)); }
check() { if eval "$2"; then ok "$1"; else bad "$1"; fi; }
R=$T/var/opt/hmi/data/rw
P=$R/Plugins/CarPlayMenu
B=$T/var/opt/nexthud-aa-backups
mkdir -p $R/Plugins $R/carplaymenu $T/dev/shmem $T/mnt $T/fs/sda1/opt
sed -e "s#/var/opt#$T/var/opt#g; s#/fs/sda1/opt#$T/fs/sda1/opt#g; s#/dev/shmem#$T/dev/shmem#g" \
    -e "s#for m in /mnt/\* /fs/\* /media/\*#for m in $T/mnt/*#; s/^sleep 5\$/sleep 1/" $PKG/update.sh > $T/update.sh
grep -q '^sleep 1$' $T/update.sh || { echo "update.sh: the 5 s of the last line moved (test needs updating)"; exit 1; }
grep -q "for m in $T/mnt/\*" $T/update.sh || { echo "update.sh: the USB scan line moved (test needs updating)"; exit 1; }
pkg() {  # pkg DIR VERSION: the package with stand-ins for boot.sh and restart.sh, as version VERSION
  mkdir -p "$1"; cp -p $PKG/* "$1"/
  printf '#!/bin/ksh\nexit 0\n' > "$1/boot.sh"
  printf '#!/bin/ksh\ncat %s/dev/shmem/nexthud.note >> %s/restarted\n' $T $T > "$1/restart.sh"   # what the HUD said last
  echo "nexthud-aa $2, NEXTHUD test" > "$1/nexthud-aa.version"
  cp $T/update.sh "$1/update.sh"
}
run() { sleep 1; rm -f $T/restarted;   # backups are named by the second (two in one second: their order goes by the pid)
  ksh $T/update.sh "$1" > /dev/null 2>&1; }
pkg $P v1
echo 3 > $R/carplaymenu/nexthud_font   # a menu setting: stays
note() { cat $T/dev/shmem/nexthud.note 2>/dev/null; }

echo "1. USB install (a stick with the zip's USB folder)"
pkg $T/mnt/umass0/nexthud-aa/plugin v2
run usb && ok "exit 0" || bad "exit $?"
check "v2 in place" "grep -q 'nexthud-aa v2' $P/nexthud-aa.version"
check "every file as on the stick" "diff -r $T/mnt/umass0/nexthud-aa/plugin $P > /dev/null"
check "v1 in a committed backup" "grep -q v1 $B/*-usb/plugin/nexthud-aa.version && ls $B/*-usb/COMMITTED > /dev/null"
check "head unit restarted" "[ -f $T/restarted ]"
check "HUD said done" "note | grep -q '완료. 1분쯤 화면이 꺼집니다'"
check "menu settings kept" "[ \"\$(cat $R/carplaymenu/nexthud_font)\" = 3 ]"

echo "2. Go back"
run back && ok "exit 0" || bad "exit $?"
check "v1 again" "grep -q 'nexthud-aa v1' $P/nexthud-aa.version"
check "restarted" "[ -f $T/restarted ]"
echo "3. Go back again: forward to v2"
run back && ok "exit 0" || bad "exit $?"
check "v2 again" "grep -q 'nexthud-aa v2' $P/nexthud-aa.version"
check "only the newest two backups" "[ \$(ls -d $B/2* | wc -l) -eq 2 ]"

echo "3b. Back to a version from before 0.2: nbt-aad's guidance straight to the KOMBI again"
A=com.github.sq00ky.android-auto; E=$T/var/opt/nbtapp/data/$A/nbt-aad.env
mkdir -p $T/var/opt/nbtapp/apps/$A ${E%/*}; : > $T/var/opt/nbtapp/apps/$A/nbt-aad; echo NBT_X=1 > $E
NHA_ROOT=$T ksh $P/nbt-env.sh on > /dev/null; grep -q '=30602' $E || bad "env not set up"
o=$(ls -d $B/2*/plugin | tail -1); rm $o/nbt-env.sh   # the one before, made an old one
NHA_ROOT=$T run back || true
if [ -f $P/nbt-env.sh ]; then ok "refused: not a whole package of this version"; else check "nbt-aad.env as it was" "[ \"\$(cat $E)\" = NBT_X=1 ]"; fi
rm -rf $P; pkg $P v2; rm -rf $B/*
echo "4. A stick with a file missing: nothing changes"
pkg $T/mnt/umass0/nexthud-aa/plugin v3; rm $T/mnt/umass0/nexthud-aa/plugin/libcpprobe.so
run usb && bad "exit 0" || ok "refused"
check "v2 still in place" "grep -q 'nexthud-aa v2' $P/nexthud-aa.version && [ ! -f $T/restarted ]"
check "HUD said why" "note | grep -q '실패: 파일 빠짐 (v2 유지)'"
echo "5. NEXTHUD-for-CarPlay's folder is not taken; ours one folder down is"
rm -rf $T/mnt/umass0/nexthud-aa; mkdir -p $T/mnt/umass0/nbtevo-carplay-advanced/plugin
pkg $T/mnt/umass0/sub/nexthud-aa/plugin v4   # one folder down: found
run usb && ok "exit 0 (the package one folder down)" || bad "exit $?"
check "v4 in place" "grep -q 'nexthud-aa v4' $P/nexthud-aa.version"
echo "6. The zip's folder as it is, with the space in its name"
rm -rf $T/mnt/umass0/*; pkg "$T/mnt/umass0/USB에 복사/nexthud-aa/plugin" v5
run usb && ok "exit 0" || bad "exit $?"
check "v5 in place" "grep -q 'nexthud-aa v5' $P/nexthud-aa.version"
check "the HUD's last line, then the restart" "grep -q '완료. 1분쯤 화면이 꺼집니다' $T/restarted"
check "for boot.sh: old, new, line" "[ \"\$(cat $R/carplaymenu/nexthud-update)\" = \"\$(printf 'nexthud-aa v4\nnexthud-aa v5\n업데이트 완료: v5')\" ]"
echo "7. Two different versions on the stick, none, and the folder without its name: nothing changes, the HUD says why"
pkg $T/mnt/umass0/nexthud-aa/plugin v6; echo x >> $T/mnt/umass0/nexthud-aa/plugin/libnexthud-aa.so
run usb && bad "exit 0" || ok "refused"
check "how many" "note | grep -q '실패: 다른 버전 2개가 있음'"
check "nothing left for boot.sh" "[ ! -f $R/carplaymenu/nexthud-update ]"
sed -i 's/^    sleep 3$/    sleep 0/' $T/update.sh   # its 30 s of waiting for a stick
mv $T/mnt/umass0/nexthud-aa/plugin $T/mnt/umass0/plugin; rm -rf "$T/mnt/umass0/USB에 복사"
run usb && bad "exit 0" || ok "refused"
check "the folder's name" "note | grep -q '실패: nexthud-aa 폴더 없음'"
check "v5 still in place" "grep -q 'nexthud-aa v5' $P/nexthud-aa.version && [ ! -f $T/restarted ]"
echo "8. The power cut (kill -9) on the way"
rm -rf $T/mnt/umass0/*; pkg $T/mnt/umass0/nexthud-aa/plugin v7; sleep 1
cp $T/update.sh $T/whole.sh
cut() {  # cut BEFORE: the script killed just before the line that begins so
  awk -v p="$1" 'index($0, p) == 1 && !d { print "kill -9 $$"; d = 1 } { print }' $T/whole.sh > $T/update.sh
  grep -q '^kill -9 \$\$$' $T/update.sh || bad "no line '$1' in update.sh"
  run usb && bad "not cut" || ok "cut before: $1"; cp $T/whole.sh $T/update.sh; }
cut 'ksh -n "$STAGE/boot.sh"'
check "copied, not switched: v5 whole" "grep -q 'nexthud-aa v5' $P/nexthud-aa.version && [ \$(ls $P | wc -l) -eq \$(ls $PKG | wc -l) ]"
cut "echo 'File transaction completed.'"
check "just switched: v7" "grep -q 'nexthud-aa v7' $P/nexthud-aa.version"
run back && ok "back: exit 0" || bad "back: exit $?"
check "v5 again, though that backup has no COMMITTED" "grep -q 'nexthud-aa v5' $P/nexthud-aa.version"
echo "9. The restart does not come (the package's restart.sh, no restart command here)"
: > $T/starter; sed "s#/dev/shmem#$T/dev/shmem#g; s#/dev/starter#$T/starter#g; s#^P=.*#P=$T/none#; s#sleep 300#sleep 2#" $PKG/restart.sh > $T/restart9.sh
( while [ ! -f $T/dev/shmem/nexthud.quit ]; do sleep 1; done; echo 1 > $T/dev/shmem/nexthud.closed ) &
ksh $T/restart9.sh > /dev/null 2>&1
check "the HUD says what to do" "note | grep -q '볼륨 버튼을 30초 누르세요'"
sleep 3; check "and not for ever" "[ ! -f $T/dev/shmem/nexthud.note ]"
[ $FAILS -eq 0 ] && echo "test_update: OK" || { echo "test_update: $FAILS failed"; exit 1; }
