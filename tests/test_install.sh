#!/bin/bash
# tools/unit.sh on a made-up head unit (folders under a temp dir, NHA_ROOT), with ksh as on the unit and a stand-in pidin.
#   tests/test_install.sh <package folder (out/package/CarPlayMenu)>
set -e
PKG=$(realpath "$1")
UNIT=$(realpath "$(dirname "$0")/../tools/unit.sh")
T=$(mktemp -d)
R=$T/root
trap 'set +e; kill $(jobs -p) 2> /dev/null; rm -rf $T; true' EXIT
FAILS=0
ok() { echo "  ok: $*"; }
bad() { echo "  FAILED: $*"; FAILS=$((FAILS + 1)); }
check() { if eval "$2"; then ok "$1"; else bad "$1"; fi; }

mkdir -p $T/bin $R/bin $R/opt/aa $R/var/opt/hmi/data/rw/Plugins $R/var/opt/aa $R/dev/shmem
cat > $T/bin/pidin <<'P'
#!/bin/sh
# pidin -p <pid> -F '%a %W': the pid and effective uid 0 (root on the head unit)
[ "$1" = -p ] && echo "$2 0"
exit 0
P
chmod +x $T/bin/pidin
export PATH="$T/bin:$PATH"
printf '#!/bin/sh\necho "start screen"\n/bin/something &\n' > $R/bin/start_screen.sh
chmod 755 $R/bin/start_screen.sh
printf 'binary... NBT_KOMBI_NAV_HOST ...binary\n' > $R/opt/aa/nbt-aad
printf 'NBT_FOO=1\n# a comment\nNBT_BAR=2' > $R/opt/aa/nbt-aad.env   # no newline at the end
cp $R/bin/start_screen.sh $T/ss.orig
cp $R/opt/aa/nbt-aad.env $T/env.orig
: > $R/var/opt/aa/kombi-nav
unit() { NHA_ROOT=$R ksh "$UNIT" "$@" > $T/out 2>&1; rc=$?; return $rc; }
P=$R/var/opt/hmi/data/rw/Plugins/CarPlayMenu
SS=$R/bin/start_screen.sh
ENV=$R/opt/aa/nbt-aad.env
sorted() { grep -v '^#' "$1" | grep . | sort; }

echo "1. install"
unit install --stage "$PKG" && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "plugin in place, same files as the package" "diff -r '$PKG' '$P' > /dev/null"
check "boot hook: one line, second line of start_screen.sh" "[ \$(grep -c 'NEXTHUD-AA boot hook' $SS) = 1 ] && sed -n 2p $SS | grep -q 'NEXTHUD-AA boot hook'"
check "start_screen.sh otherwise unchanged" "grep -v 'NEXTHUD-AA boot hook' $SS | diff - $T/ss.orig > /dev/null"
check "start_screen.sh parses with ksh -n, mode 755" "ksh -n $SS 2> /dev/null && [ -x $SS ]"
check "nbt-aad.env: our lines in, the rest as it was" "grep -qx NBT_KOMBI_NAV_HOST=127.0.0.1 $ENV && grep -qx NBT_KOMBI_NAV_PORT=30602 $ENV && [ \"\$(sorted $ENV | grep -v NBT_KOMBI_NAV)\" = \"\$(sorted $T/env.orig)\" ]"
check "no lock left" "[ ! -e $R/var/opt/nexthud-aa.lock ]"
check "the hook line runs the plugin's boot.sh (disk path first)" "sed -n 2p $SS | grep -q 'CPM_BOOT=/fs/sda1/opt/hmi/data/ID5/Plugins/CarPlayMenu/boot.sh; \[ -f \$CPM_BOOT \] || CPM_BOOT=/var/opt/hmi/data/rw/Plugins/CarPlayMenu/boot.sh'"
cp $SS $T/ss.installed; cp $ENV $T/env.installed

echo "2. status"
unit status
check "installed, hook, nbt-aad, env, arrows on" "grep -q 'plugin: installed (nexthud-aa ' $T/out && grep -q 'boot hook: 1 line' $T/out && grep -q 'nbt-aad: /opt/aa/nbt-aad (39 bytes)' $T/out && grep -q 'nbt-aad.env: route guidance through NEXTHUD-AA' $T/out && grep -q 'turn arrows (nbt-aad menu): on' $T/out"
check "map profile Off is reported as right" "grep -q 'cluster map profile (nbt-aad menu): Off' $T/out"
check "car file missing is reported" "grep -q 'car file (from the iDrive menu plugin): missing' $T/out"
check "coding: not known before a restart" "grep -q 'iDrive apps: not known' $T/out"
sleep 300 & A=$!; echo $A > $R/dev/shmem/nexthud-aa.adapter.pid; echo 'CarPlayMenu: boot.sh: nexthud-aa started' > $R/dev/shmem/carplaymenu.log
unit status; check "coding: missing when boot.sh ran and iDrive loaded nothing" "grep -q 'iDrive apps: missing' $T/out"
echo 'CarPlayMenu: start (HUD-only menu): hud=0' >> $R/dev/shmem/carplaymenu.log
unit status; check "coding: there once iDrive loaded the menu" "grep -q 'iDrive apps: there' $T/out"
rm $R/dev/shmem/carplaymenu.log; : > $R/dev/shmem/nbt-aad-app.log
unit status; check "coding: there by nbt-aad's menu alone" "grep -q 'iDrive apps: there' $T/out"
kill $A; rm $R/dev/shmem/nbt-aad-app.log $R/dev/shmem/nexthud-aa.adapter.pid
cp $ENV $T/env.keep; printf '\nNBT_KOMBI_NAV_HOST=10.0.0.9\n' >> $ENV
unit status
check "an env that sends the arrows elsewhere is reported" "grep -q 'sends the arrows elsewhere' $T/out && grep -qx '  NBT_KOMBI_NAV_HOST=10.0.0.9' $T/out"
cp $T/env.orig $ENV
unit status; check "an env without our lines is reported" "grep -q 'straight to the KOMBI' $T/out"
cp $T/env.keep $ENV

echo "2b. NEXTHUD's off switch"
unit hud-off && ok "hud-off exit 0" || bad "hud-off exit $?"
check "the switch file NEXTHUD reads" "[ -f $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off ]"
unit status; check "status says off" "grep -q 'NEXTHUD switch: off' $T/out"
unit hud-on && ok "hud-on exit 0" || bad "hud-on exit $?"
check "switch file gone" "[ ! -e $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off ]"

echo "3. install again"
sleep 1
unit install --stage "$PKG" && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "still one hook line" "[ \$(grep -c 'NEXTHUD-AA boot hook' $SS) = 1 ]"
check "env unchanged by a second install" "diff $ENV $T/env.installed > /dev/null"
check "the earlier plugin went to the backup" "ls -d $R/var/opt/nexthud-aa-backups/*-install/plugin > /dev/null 2>&1"

echo "4. a failure after the switch rolls everything back"
echo 'NBT_NEW=1' >> $ENV; cp $ENV $T/env.before4
ls $P > $T/plugin.before4
sleep 1
NHA_FAIL_AFTER_SWITCH=1 unit install --stage "$PKG" && bad "exit 0" || ok "exit $?"
check "rolled back" "grep -q 'Everything is as it was' $T/out && ls -d $R/var/opt/nexthud-aa-backups/*/ROLLED_BACK > /dev/null 2>&1"
check "start_screen.sh, env and plugin as before" "diff $SS $T/ss.installed > /dev/null && diff $ENV $T/env.before4 > /dev/null && ls $P | diff - $T/plugin.before4 > /dev/null"
check "no lock left" "[ ! -e $R/var/opt/nexthud-aa.lock ]"

echo "5. uninstall (running keeper and adapter stopped)"
cat $T/env.orig > $T/env.want5; printf '\nNBT_NEW=1\n' >> $T/env.want5
sleep 300 & echo $! > $R/dev/shmem/nexthud-aa.pid; KP=$!
sleep 300 & echo $! > $R/dev/shmem/nexthud-aa.adapter.pid; AP=$!
sleep 1
unit uninstall && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "start_screen.sh is the original again" "diff $SS $T/ss.orig > /dev/null && grep -q 'is again the original' $T/out"
check "plugin folder gone (kept in the backup)" "[ ! -e $P ] && ls -d $R/var/opt/nexthud-aa-backups/*-uninstall/plugin > /dev/null 2>&1"
check "nbt-aad.env: only our lines gone" "diff $ENV $T/env.want5 > /dev/null"
check "keeper and adapter stopped" "! kill -0 $KP 2> /dev/null && ! kill -0 $AP 2> /dev/null"

echo "6. uninstall again: nothing to do"
unit uninstall && ok "exit 0" || bad "exit $?"
check "says so" "grep -q 'Nothing of NEXTHUD-AA is installed' $T/out"

echo "6b. a CarPlay NEXTHUD installed over ours: the uninstall takes our lines out and leaves theirs (issue 9)"
unit install --stage "$PKG" && ok "exit 0" || { bad "exit $?"; cat $T/out; }
rm -rf $P; mkdir -p $P; echo theirs > $P/libCarPlayMenu.so
mkdir -p $T/sent; cp "$PKG/nbt-env.sh" $T/sent/; cp "$UNIT" $T/sent/unit.sh   # as the computer sends them
over() { NHA_ROOT=$R NHA_SHMEM=$R/dev/shmem ksh $T/sent/unit.sh "$@" > $T/out 2>&1; }
cp $SS $T/ss.over; cp $ENV $T/env.over
over uninstall && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "nbt-aad.env: only our lines gone" "diff $ENV $T/env.want5 > /dev/null"
check "start_screen.sh: our line gone" "diff $SS $T/ss.orig > /dev/null"
check "their plugin left" "[ \"\$(cat $P/libCarPlayMenu.so)\" = theirs ]"
cp $T/env.over $ENV   # their installer also put its own start_screen.sh back
over uninstall && check "only the lines in nbt-aad.env left: taken out too" "diff $ENV $T/env.want5 > /dev/null" || bad "exit $?"
mkdir -p $T/stick/plugin; mv $T/sent/unit.sh $T/stick/; mv $T/sent/nbt-env.sh $T/stick/plugin/; cp $T/env.over $ENV   # by hand from the USB stick (guide, 12)
(cd $T/stick && NHA_ROOT=$R NHA_SHMEM=$R/dev/shmem ksh unit.sh uninstall > $T/out 2>&1) && check "the same from the stick" "diff $ENV $T/env.want5 > /dev/null" || bad "exit $?"
mv $T/stick/unit.sh $T/sent/
over uninstall; check "then nothing is left" "grep -q 'Nothing of NEXTHUD-AA is installed' $T/out"
rm -rf $P

echo "7. what is there before does not stop it (dry runs: nothing changed)"
cp $SS $T/ss.7; cp $ENV $T/env.7
mkdir -p $P; echo x > $P/libCarPlayMenu.so
unit install --stage "$PKG" --dry-run && check "foreign plugin folder: to be replaced" "grep -q '^Replacing CarPlay' $T/out" || bad "foreign plugin: refused"
rm -rf $P
echo '/bin/ksh boot.sh   # CarPlayMenu boot hook (carplay-advanced.sh)' >> $SS; cp $SS $T/ss.7
unit install --stage "$PKG" --dry-run && check "CarPlay Advanced hook: to be replaced" "grep -q '^Replacing CarPlay' $T/out" || bad "CarPlay Advanced hook: refused"
grep -v 'CarPlayMenu boot hook' $T/ss.orig > $SS; cp $SS $T/ss.7
printf 'old nbt-aad\n' > $R/opt/aa/nbt-aad
unit install --stage "$PKG" --dry-run && ok "an old nbt-aad: not refused" || bad "an old nbt-aad: refused"
check "nothing changed by the dry runs" "diff $SS $T/ss.7 > /dev/null && diff $ENV $T/env.7 > /dev/null && [ ! -e $P ]"

echo "8. nbt-aad installed by NBTApps (app and data folders under /var/opt/nbtapp)"
NA=$R/var/opt/nbtapp/apps/com.github.sq00ky.android-auto; ND=$R/var/opt/nbtapp/data/com.github.sq00ky.android-auto
rm -f $R/opt/aa/nbt-aad $R/var/opt/aa/kombi-nav; mkdir -p $NA $ND
printf 'binary... NBT_KOMBI_NAV_HOST ...binary\n' > $NA/nbt-aad; : > $ND/kombi-nav; echo g30 > $R/var/opt/aa/kombi-video
unit install --stage "$PKG" --dry-run && ok "found, checks pass" || { bad "exit $?"; cat $T/out; }
unit status
check "arrows read from the package's data folder" "grep -q 'turn arrows (nbt-aad menu): on' $T/out && grep -q 'nbt-aad: /var/opt/nbtapp/apps/' $T/out"
check "a map profile on is reported as blocking the arrows" "grep -q 'cluster map profile (nbt-aad menu): g30: the map takes the guidance' $T/out"
rm -rf $R/var/opt/nbtapp; : > $R/opt/aa/kombi-nav 2> /dev/null || true
unit install --stage "$PKG" --dry-run && check "no nbt-aad anywhere: a note" "grep -q 'no nbt-aad on this head unit' $T/out" || bad "no nbt-aad: refused"

echo "9. fonts: the head unit's font files listed, nothing changed"
mkdir -p $R/opt/hmi/fonts && printf 'font' > $R/opt/hmi/fonts/BMWTypeNext-Bold.otf && printf 'x' > $R/opt/hmi/fonts/readme.txt
before=$(find $R -type f | sort | md5sum)
unit fonts && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "the font file listed with its size" "grep -q '4  /opt/hmi/fonts/BMWTypeNext-Bold.otf' $T/out"
check "other files not listed" "! grep -q readme.txt $T/out"
check "nothing changed" "[ \"$(find $R -type f | sort | md5sum)\" = \"$before\" ]"

if [ $FAILS -gt 0 ]; then echo "test_install: $FAILS FAILED"; exit 1; fi
echo "test_install: OK"
