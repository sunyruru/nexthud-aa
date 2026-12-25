#!/bin/bash
# tools/unit.sh on a made-up head unit as strict as the car's: /bin on its own read-only filesystem, only the tools hu-omap is known
# to have (no touch, sync, awk, sed, head, tail), and what goes wrong on the way: no room, no remount, the connection gone, a kill.
#   sudo tests/test_harsh.sh [package folder] [ksh]     (root: each case has its own mounts; the cases run at the same time)
if [ "$1" != --case ]; then
  cd "$(dirname "$0")/.."
  PKG=$(cd "${1:-out/package/CarPlayMenu}" && pwd); SH=${2:-$(command -v ksh)}; T=$(mktemp -d); rc=0
  for c in install full noremount pipe hup kill9 stagegone hang restore diag nbt nbtup nbtfull nbthup replace; do
    ( mkdir $T/$c; timeout 60 unshare -m bash tests/test_harsh.sh --case $c $T/$c "$PKG" "$SH" "$PWD/tools/unit.sh" > $T/$c.log 2>&1; echo $? > $T/$c.rc ) &
  done; wait
  for c in install full noremount pipe hup kill9 stagegone hang restore diag nbt nbtup nbtfull nbthup replace; do echo "$c:"; grep -E '^  (ok|FAILED)' $T/$c.log; [ "$(cat $T/$c.rc)" = 0 ] || { rc=1; sed 's/^/    | /' $T/$c.log; }; done
  rm -rf $T; [ $rc = 0 ] && echo "test_harsh: OK" || echo "test_harsh: FAILED"; exit $rc
fi
C=$2 R=$3/root PKG=$4 SH=$5 UNIT=$6 F=0
ok() { echo "  ok: $*"; }; bad() { echo "  FAILED: $*"; F=1; }
check() { if eval "$2"; then ok "$1"; else bad "$1"; fi; }
mkdir -p $R/bin $R/opt $R/var/opt/aa $R/var/opt/hmi/data/rw/Plugins $R/dev/shmem $R/stage $3/t
for t in cat cp diff grep mkdir mv rm ls chmod date df sleep; do ln -s "$(command -v $t)" $3/t/$t; done; ln -s "$SH" $3/t/ksh
printf '#!/bin/bash\nwhile [ $# -gt 0 ]; do [ "$1" = -p ] && p=$2; shift; done; echo "$p 0"\n' > $3/t/pidin
if [ $C = noremount ]; then printf '#!/bin/bash\nexit 1\n' > $3/t/mount; else
printf '#!/bin/bash\ncase "$1" in -uw) /usr/bin/mount -o remount,rw "$2";; -ur) /usr/bin/mount -o remount,ro "$2";; *) exit 1;; esac\n' > $3/t/mount; fi
chmod 755 $3/t/pidin $3/t/mount
mount -t tmpfs -o size=$([ $C = full ] && echo 8k || echo 1m) none $R/bin
printf '#!/bin/ksh\necho start\n' > $R/bin/start_screen.sh; chmod 755 $R/bin/start_screen.sh
[ $C = full ] && /usr/bin/head -c 4096 /dev/zero > $R/bin/other 2> /dev/null
cp $R/bin/start_screen.sh $3/orig; mount -o remount,ro $R/bin
cp $PKG/* $R/stage/
case $C in nbt*) mount -t tmpfs -o size=$([ $C = nbtfull ] && echo 20k || echo 1m) none $R/opt; N=$R/nbtrel; mkdir $N   # nbt-aad to install too: /opt read-only as well
  for f in nbt-aad kombi-player NbtAad.manifest NbtAad.xml NbtAad_ALL_Texts.zip NbtAad_ALL_Images.zip libNbtAad.so; do echo "new $f" > $N/$f; done ;; esac
O=$R/opt/hmi/ID5/data/ro/Plugins/NbtAad; case $C in nbt|nbtfull) ;; *) mkdir -p $R/opt/aa; echo old > $R/opt/aa/nbt-aad ;; esac
case $C in nbtup|nbthup) mkdir -p $O; echo old > $O/libNbtAad.so; echo old > $O/NbtAad.xml; echo MINE=1 > $R/opt/aa/nbt-aad.env ;; esac
[ $C = nbtfull ] && /usr/bin/head -c 8192 /dev/zero > $R/opt/other
tree() { ( cd $R/opt && find . -type f | sort | xargs md5sum ); }
case $C in nbt*) tree > $3/opt.a; mount -o remount,ro $R/opt ;; esac
ronbt() { ! ( echo x > $R/opt/zz ) 2> /dev/null && [ ! -e $R/opt/aa/.nha-new ]; }
newnbt() { check "$1: nbt-aad's files as released, executable" "diff $R/opt/aa/nbt-aad $N/nbt-aad && diff $R/opt/aa/kombi-player $N/kombi-player && [ -x $R/opt/aa/nbt-aad ] && [ -x $R/opt/aa/kombi-player ] && [ \$(ls $O | wc -l) = 5 ] && for f in \$(ls $O); do diff $O/\$f $N/\$f || exit 1; done"; check "$1: /opt read-only, nothing left" ronbt; }
P=$R/var/opt/hmi/data/rw/Plugins/CarPlayMenu; SS=$R/bin/start_screen.sh; L=$R/var/opt/nexthud-aa.lock
unit() { env -i PATH=$T_ NHA_ROOT=$R NHA_SHMEM=$R/dev/shmem "$SH" $UNIT "$@"; }
T_=$3/t
ro() { ! ( echo x > $R/bin/zz ) 2> /dev/null; }
clean() { check "$1: nothing changed" "cmp -s $SS $3/orig && [ ! -e $P ]"; check "$1: /bin read-only, no lock, no leftovers" "ro && [ ! -e $L ] && [ -z \"\$(ls -A $R/bin | grep nexthud)\" ]"; }
good() { check "$1: installed" "grep -q 'NEXTHUD-AA boot hook' $SS && diff -r $PKG $P > /dev/null"; check "$1: /bin read-only, no lock" "ro && [ ! -e $L ]"; }
set -- "$1" "$2" "$3"
case $C in
install) unit install --stage $R/stage > $3/o 2>&1; echo "rc=$?"; cat $3/o; good install; check "no missing tool" "! grep -qiE 'not found|inaccessible' $3/o"
  unit status > $3/o 2>&1; cat $3/o; check "status: no missing tool" "! grep -qiE 'not found|inaccessible' $3/o"
  unit hud-off > /dev/null && unit hud-on > /dev/null && ok "hud-off, hud-on" || bad "hud-off, hud-on"
  unit install --stage $R/stage > /dev/null 2>&1; good again; unit uninstall > $3/o 2>&1; cat $3/o; clean uninstall "" $3 ;;
full|noremount) unit install --stage $R/stage > $3/o 2>&1 && bad "exit 0"; cat $3/o; check "said why" "grep -q ERROR $3/o"; clean $C "" $3 ;;
pipe) unit install --stage $R/stage 2>&1 | true; sleep 0.2; good "screen gone" ;;
hup) rm $3/t/mv; printf '#!/bin/bash\n/bin/sleep 0.05; /bin/mv "$@"; r=$?; /bin/sleep 0.05; exit $r\n' > $3/t/mv; chmod 755 $3/t/mv   # slower at the switch: hit there
  ( exec env -i PATH=$T_ NHA_ROOT=$R NHA_SHMEM=$R/dev/shmem "$SH" $UNIT install --stage $R/stage > $3/o 2>&1 ) & sleep ${HUP_AT:-0.$((RANDOM % 40 + 10))}; kill -1 $! 2> /dev/null; sleep 0.03; kill -1 $! 2> /dev/null; wait; cat $3/o
  if grep -q 'boot hook' $SS; then good "hup too late"; else clean hup "" $3; fi ;;
kill9) mkdir -p $L; echo 999999 > $L/pid; unit install --stage $R/stage > $3/o 2>&1; cat $3/o; good "after a lock left by a dead run" ;;
stagegone) rm $R/stage/libcpprobe.so; unit install --stage $R/stage > $3/o 2>&1 && bad "exit 0"; cat $3/o; check "said why" "grep -q ERROR $3/o"; clean stagegone "" $3 ;;
hang) unit install --stage $R/stage > /dev/null 2>&1; rm -rf $P; s=$SECONDS; env -i PATH=$T_ /usr/bin/timeout 20 "$SH" $SS > $3/o 2>&1; check "start_screen.sh goes on with the plugin folder gone" "grep -q '^start' $3/o && [ $((SECONDS - s)) -lt 5 ]" ;;
restore) unit install --stage $R/stage > /dev/null 2>&1; mv $R/var/opt $R/var/opt-later   # the launcher has not made /var yet
  unit restore > $3/o 2>&1; cat $3/o; check "our line out, without /var" "cmp -s $SS $3/orig && [ -x $SS ] && ro"
  unit restore > $3/o 2>&1; check "a second time: nothing to do" "grep -q 'no line of ours' $3/o"
  mv $R/var/opt-later $R/var/opt; mount -o remount,rw $R/bin; : > $SS; mount -o remount,ro $R/bin
  unit restore > $3/o 2>&1; cat $3/o; check "a damaged file: the kept original" "cmp -s $SS $3/orig && ro" ;;
diag) unit install --stage $R/stage > /dev/null 2>&1; find $R -type f | sort | xargs md5sum > $3/a; unit diag > $3/o 2>&1; echo "rc=$?"; find $R -type f | sort | xargs md5sum > $3/b
  check "nothing changed" "cmp -s $3/a $3/b"; check "start_screen.sh, disks, folders in it" "grep -q 'NEXTHUD-AA boot hook' $3/o && grep -q '== df -k' $3/o && grep -q libnexthud-aa.so $3/o" ;;
nbt) unit install --stage $R/stage --nbt $N > $3/o 2>&1; cat $3/o; good nbt; newnbt nbt; check "no missing tool" "! grep -qiE 'not found|inaccessible' $3/o"
  check "Show navigation ticked" "[ -f $R/var/opt/aa/kombi-nav ]"; rm $R/var/opt/aa/kombi-nav
  unit install --stage $R/stage --nbt $N > $3/o 2>&1; newnbt again; check "a choice on iDrive is not set again" "[ ! -e $R/var/opt/aa/kombi-nav ]"
  unit uninstall > $3/o 2>&1; clean uninstall "" $3; newnbt "after our uninstall" ;;
nbtup) unit install --stage $R/stage --nbt $N > $3/o 2>&1; cat $3/o; good nbtup; newnbt nbtup
  check "the version before is kept, its env untouched, no menu choice made" "grep -qx old $R/opt/aa/nbt-aad.nha-old && grep -qx old $R/opt/aa/NbtAad.nha-old/libNbtAad.so && grep -qx MINE=1 $R/opt/aa/nbt-aad.env && [ ! -e $R/var/opt/aa/kombi-nav ]" ;;
nbtfull) unit install --stage $R/stage --nbt $N > $3/o 2>&1 && bad "exit 0"; cat $3/o; check "said why" "grep -q ERROR $3/o"; clean nbtfull "" $3; tree > $3/opt.b; check "/opt as before" "diff $3/opt.a $3/opt.b && ronbt" ;;
nbthup) printf '#!/bin/bash\ncase "$1" in -uw) /usr/bin/mount -o remount,rw "$2"; r=$?; /bin/sleep 0.04; exit $r;; -ur) /usr/bin/mount -o remount,ro "$2";; *) exit 1;; esac\n' > $3/t/mount
  rm $3/t/mkdir; printf '#!/bin/bash\n/bin/mkdir "$@"; r=$?; /bin/sleep 0.04; exit $r\n' > $3/t/mkdir; chmod 755 $3/t/mkdir
  rm $3/t/mv; printf '#!/bin/bash\n/bin/sleep 0.03; /bin/mv "$@"; r=$?; /bin/sleep 0.03; exit $r\n' > $3/t/mv; chmod 755 $3/t/mv
  ( exec env -i PATH=$T_ NHA_ROOT=$R NHA_SHMEM=$R/dev/shmem "$SH" $UNIT install --stage $R/stage --nbt $N > $3/o 2>&1 ) & sleep ${HUP_AT:-0.$((RANDOM % 60 + 10))}; kill -1 $! 2> /dev/null; sleep 0.03; kill -1 $! 2> /dev/null; wait; cat $3/o
  if grep -q 'boot hook' $SS; then good "hup too late"; newnbt "hup too late"; else clean hup "" $3; tree > $3/opt.b; check "nbt-aad as before" "diff $3/opt.a $3/opt.b && ronbt"; fi ;;
replace) mount -o remount,rw $R/bin; printf '#!/bin/ksh\n/bin/ksh x/boot.sh   # CarPlayMenu boot hook (carplay-advanced.sh)\necho start\n' > $SS; cp $SS $3/orig; mount -o remount,ro $R/bin
  mkdir $P; echo theirs > $P/libCarPlayMenu.so; cp -r $P $3/theirs
  unit install --stage $R/stage > $3/o 2>&1; cat $3/o; good replace; check "their hook line out" "! grep -q 'CarPlayMenu boot hook' $SS"
  /usr/bin/sleep 1; unit install --stage $R/stage > /dev/null 2>&1; good "an update after it"; unit hud-off > /dev/null
  env -i PATH=$T_ NHA_ROOT=$R NHA_SHMEM=$R/dev/shmem NHA_FAIL_AFTER_SWITCH=1 "$SH" $UNIT uninstall > $3/o 2>&1; good "an uninstall that failed"
  /usr/bin/sleep 1; unit uninstall > $3/o 2>&1; cat $3/o
  check "uninstall: theirs is back, on" "cmp -s $SS $3/orig && diff -r $P $3/theirs && [ ! -e $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off ] && ro && [ ! -e $L ]"
  /usr/bin/sleep 1; unit install --stage $R/stage > /dev/null 2>&1; /usr/bin/sleep 1; unit uninstall > /dev/null 2>&1; check "once more" "cmp -s $SS $3/orig && diff -r $P $3/theirs" ;;
esac
exit $F
