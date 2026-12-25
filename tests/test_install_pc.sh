#!/bin/bash
# tools/install.sh against a made-up head unit: a stand-in ssh runs each remote command here (the head unit's folders under a
# temp dir, NHA_ROOT), so the whole computer side runs: connect, send and compare, the copies before, unit.sh, the backup fetch.
#   tests/test_install_pc.sh
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d)
R=$T/root
trap 'rm -rf $T' EXIT
FAILS=0
ok() { echo "  ok: $*"; }
bad() { echo "  FAILED: $*"; FAILS=$((FAILS + 1)); }
check() { if eval "$2"; then ok "$1"; else bad "$1"; fi; }
mkdir -p $T/bin $R/bin $R/opt/aa $R/var/opt/hmi/data/rw/Plugins $R/dev/shmem $R/fs/sda1/opt
cat > $T/bin/ssh <<'S'
#!/bin/bash
# a stand-in for ssh: the master connection and its exit do nothing; anything else runs the command here
cmd=; host=
while [ $# -gt 0 ]; do
  case "$1" in
    -O) [ "$2" = exit ] && exit 0; shift 2 ;;
    -o) shift 2 ;;
    -f|-N|-fN|-T) shift ;;
    -*) shift ;;
    *) if [ -z "$host" ]; then host=$1; else cmd="$cmd $1"; fi; shift ;;
  esac
done
[ -z "$cmd" ] && exit 0
echo "$cmd" >> "$NHA_SSH_LOG"
exec /bin/sh -c "$cmd"
S
printf '#!/bin/sh\n[ "$1" = -n ] && echo hu-omap || /bin/uname "$@"\n' > $T/bin/uname
printf '#!/bin/sh\n[ "$1" = -p ] && echo "$2 0"\nexit 0\n' > $T/bin/pidin
chmod +x $T/bin/*
export PATH="$T/bin:$PATH" NHA_ROOT=$R NHA_STAGE=$R/fs/sda1/opt/nexthud-aa-upload NHA_LOCAL_BACKUPS=$T/backups NHA_SSH_LOG=$T/ssh.log NO_COLOR=1
printf '#!/bin/sh\necho start\n' > $R/bin/start_screen.sh
printf 'x NBT_KOMBI_NAV_HOST x\n' > $R/opt/aa/nbt-aad
printf 'NBT_FOO=1\n' > $R/opt/aa/nbt-aad.env
cp $R/bin/start_screen.sh $T/ss.orig; cp $R/opt/aa/nbt-aad.env $T/env.orig
P=$R/var/opt/hmi/data/rw/Plugins/CarPlayMenu

echo "1. install --dry-run"
bash tools/install.sh install --dry-run > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "nothing changed, stage removed" "[ ! -e $P ] && diff $R/bin/start_screen.sh $T/ss.orig > /dev/null && [ ! -e $NHA_STAGE ]"
echo "2. install"
bash tools/install.sh install > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "plugin in place, same as the package" "diff -r out/package/CarPlayMenu $P > /dev/null"
check "copies before the change, here" "ls $T/backups/*-install-before/bin/start_screen.sh $T/backups/*-install-before/opt/aa/nbt-aad.env > /dev/null 2>&1 && grep -q 'absent  /var/opt/hmi/data/rw/Plugins/CarPlayMenu' $T/backups/*-install-before/manifest.txt"
check "the head unit's backup folder, here" "ls $T/backups/*-install-unit/operation.log $T/backups/*-install-unit/start_screen.sh > /dev/null 2>&1"
check "every file sent was read back (one cat per file)" "[ \$(grep -c '^ */bin/cat .*nexthud-aa-upload/' $T/ssh.log) -ge 15 ]"
check "stage removed" "[ ! -e $NHA_STAGE ]"
check "next step said" "grep -q 'Restart the head unit' $T/out"
echo "3. status"
bash tools/install.sh status > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "shows the install" "grep -q 'plugin: installed' $T/out && grep -q 'boot hook: 1 line' $T/out"
echo "3b. hud-off from here"
bash tools/install.sh hud-off > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "switch written, no copies made for it" "[ -f $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off ] && ! ls -d $T/backups/*-hud-off-* > /dev/null 2>&1"
bash tools/install.sh hud-on > /dev/null 2>&1
echo "4. uninstall"
bash tools/install.sh uninstall > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "start_screen.sh and env as before the install" "diff $R/bin/start_screen.sh $T/ss.orig > /dev/null && diff $R/opt/aa/nbt-aad.env $T/env.orig > /dev/null"
check "plugin copied here before the uninstall" "[ -f \$(ls -d $T/backups/*-uninstall-before)/var/opt/hmi/data/rw/Plugins/CarPlayMenu/libnexthud-aa.so ]"
echo "5. a refusal is an error here too"
mkdir -p $R/var/opt/nexthud-aa.lock; echo $$ > $R/var/opt/nexthud-aa.lock/pid   # another run, alive
bash tools/install.sh install > $T/out 2>&1 && bad "exit 0" || check "exit 1 with the head unit's reason" "grep -q 'Another run' $T/out && grep -q 'did not complete' $T/out"
rm -rf $R/var/opt/nexthud-aa.lock
echo "6. nbt-aad too (--nbt)"
rm -rf $R/opt/aa; mkdir $T/nbt; for f in nbt-aad kombi-player NbtAad.manifest NbtAad.xml NbtAad_ALL_Texts.zip NbtAad_ALL_Images.zip libNbtAad.so; do echo "new $f" > $T/nbt/$f; done
bash tools/install.sh install --nbt $T/nbt > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
check "nbt-aad and its iDrive plugin in place" "diff $T/nbt/nbt-aad $R/opt/aa/nbt-aad && diff $T/nbt/kombi-player $R/opt/aa/kombi-player && diff $T/nbt/libNbtAad.so $R/opt/hmi/ID5/data/ro/Plugins/NbtAad/libNbtAad.so && diff -r out/package/CarPlayMenu $P"
A=com.github.sq00ky.android-auto; NA=$R/var/opt/nbtapp/apps/$A; ND=$R/var/opt/nbtapp/data/$A
for w in "NBTApps only" "NBTApps and /opt/aa"; do   # nbt-aad itself takes NBTApps' where both are there (nbt_paths.hpp)
  echo "7. nbt-aad from $w: installed, then removed"
  bash tools/install.sh uninstall > /dev/null 2>&1; rm -rf $R/opt/aa $R/var/opt/nbtapp; mkdir -p $NA $ND $R/opt/aa
  echo app > $NA/nbt-aad; chmod 755 $NA/nbt-aad; echo NBT_APP=1 > $ND/nbt-aad.env; cp $ND/nbt-aad.env $T/env.app
  [ "$w" = "NBTApps only" ] || { echo hand > $R/opt/aa/nbt-aad; echo NBT_HAND=1 > $R/opt/aa/nbt-aad.env; }
  (cd $R/opt/aa && find . -type f -exec md5sum {} +) > $T/hand
  bash tools/install.sh install --nbt $T/nbt > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
  check "guidance through the adapter in NBTApps' env, nbt-aad and /opt/aa untouched" "grep -qx NBT_KOMBI_NAV_PORT=30602 $ND/nbt-aad.env && grep -qx NBT_APP=1 $ND/nbt-aad.env && grep -qx app $NA/nbt-aad && (cd $R/opt/aa && find . -type f -exec md5sum {} +) | diff - $T/hand"
  bash tools/install.sh status > $T/out 2>&1
  check "status names it" "grep -q 'nbt-aad: /var/opt/nbtapp/apps/' $T/out && grep -q 'nbt-aad.env: route guidance thr' $T/out"
  bash tools/install.sh uninstall > $T/out 2>&1 && ok "exit 0" || { bad "exit $?"; cat $T/out; }
  check "its env as before the install" "diff $ND/nbt-aad.env $T/env.app && [ ! -e $P ]"
done
if [ $FAILS -gt 0 ]; then echo "test_install_pc: $FAILS FAILED"; exit 1; fi
echo "test_install_pc: OK"
