#!/bin/bash
# plugin/nbt-env.sh on made-up folders (NHA_ROOT), with ksh as on the unit.
S=$(realpath "$(dirname "$0")/../plugin/nbt-env.sh")
T=$(mktemp -d); trap 'rm -rf $T' EXIT
F=0; check() { if eval "$2"; then echo "  ok: $1"; else echo "  FAILED: $1"; F=1; fi; }
run() { NHA_ROOT=$T/r ksh "$S" "$@" > $T/out 2>&1; }
A=com.github.sq00ky.android-auto
fresh() { rm -rf $T/r; mkdir -p $T/r/var/opt/nbtapp/{apps,data}/$A $T/r/opt/aa; }
for where in app disk hand; do
  fresh
  case $where in
    app) E=$T/r/var/opt/nbtapp/data/$A/nbt-aad.env; : > $T/r/var/opt/nbtapp/apps/$A/nbt-aad ;;
    disk) mkdir -p $T/r/fs/sda1; mv $T/r/var/opt $T/r/fs/sda1/opt; E=$T/r/fs/sda1/opt/nbtapp/data/$A/nbt-aad.env; : > $T/r/fs/sda1/opt/nbtapp/apps/$A/nbt-aad ;;
    hand) E=$T/r/opt/aa/nbt-aad.env; : > $T/r/opt/aa/nbt-aad ;;
  esac
  printf 'NBT_FOO=a\\nb "c" $d\n  # note\r\nNBT_KOMBI_NAV_HOST=10.0.0.1\n\nNBT_BAR=2\n' > $E; chmod 640 $E; cp $E $T/before
  run on
  check "$where: ours in, first" "[ \"\$(sed -n '2,3p' $E)\" = \"\$(printf 'NBT_KOMBI_NAV_HOST=127.0.0.1\nNBT_KOMBI_NAV_PORT=30602')\" ] && [ \$(grep -c '^NBT_KOMBI_NAV_' $E) = 2 ] && [ \"\$(stat -c %a $E)\" = 640 ]"
  cp $E $T/on; run on; check "$where: a second time changes nothing" "cmp -s $E $T/on && [ ! -s $T/out ]"
  run is; check "$where: is" "grep -qx on $T/out"
  echo NBT_KOMBI_NAV_PORT=5 >> $E; sed -i '/^NBT_KOMBI_NAV_HOST/d' $E; run on   # half of it gone
  check "$where: a broken block is made whole" "[ \$(grep -c '^NBT_KOMBI_NAV_' $E) = 2 ] && [ \$(grep -c 'nexthud-aa: end' $E) = 1 ]"
  sed -i '/NAV_PORT=5$/d' $E
  run off; check "$where: off: byte for byte as before" "cmp -s $E $T/before && [ ! -e $E.nha-new ]"
  run off; check "$where: off again: nothing" "cmp -s $E $T/before && [ ! -s $T/out ]"
  run on; mkdir -p $T/r/var/opt/hmi/data/rw/carplaymenu; : > $T/r/var/opt/hmi/data/rw/carplaymenu/nexthud_usblog; run on
  check "$where: USB log on: the MOST messages asked for, once" "[ \$(grep -c '^NBT_MOST_LOG=1$' $E) = 1 ] && [ \$(grep -c '^NBT_KOMBI_NAV_' $E) = 2 ]"
  cp $E $T/on; run on; check "$where: ... again: nothing" "cmp -s $E $T/on && [ ! -s $T/out ]"
  rm $T/r/var/opt/hmi/data/rw/carplaymenu/nexthud_usblog; run on
  check "$where: USB log off: no longer" "! grep -q NBT_MOST_LOG $E && run is && grep -qx on $T/out"
  run off; check "$where: ... off: byte for byte" "cmp -s $E $T/before"
  rm $E; run on; check "$where: no file: made" "grep -qx NBT_KOMBI_NAV_PORT=30602 $E"
  run off; check "$where: ... and gone again" "[ ! -e $E ]"
  run on; echo NBT_X=1 >> $E; run off; check "$where: ... kept when the driver wrote into it" "[ \"\$(cat $E)\" = NBT_X=1 ]"
done
if [ "$(id -u)" = 0 ]; then   # /opt/aa on a read-only disk, as in the car (QNX's mount -uw / -ur)
  mkdir $T/b; printf '#!/bin/bash\ncase "$1" in -uw) o=rw;; -ur) o=ro;; *) exit 1;; esac; exec /usr/bin/mount -o remount,$o "$2"\n' > $T/b/mount; chmod 755 $T/b/mount
  mount -t tmpfs none $T/r/opt/aa; : > $T/r/opt/aa/nbt-aad; echo NBT_X=1 > $E; mount -o remount,ro $T/r/opt/aa
  PATH=$T/b:$PATH run on; check "read-only disk: written, read-only again" "grep -qx NBT_KOMBI_NAV_PORT=30602 $E && ! touch $E 2> /dev/null"
  PATH=$T/b:$PATH run off; check "read-only disk: off" "[ \"\$(cat $E)\" = NBT_X=1 ] && ! touch $E 2> /dev/null"
  umount $T/r/opt/aa
fi
fresh; run on; check "no nbt-aad: nothing" "[ -z \"\$(find $T/r -type f)\" ]"
fresh; : > $T/r/var/opt/nbtapp/apps/$A/nbt-aad; E=$T/r/var/opt/nbtapp/data/$A/nbt-aad.env; echo NBT_X=1 > $E
mkdir $E.nha-new; run on; check "cannot be written: said, the file as it was" "grep -q 'cannot write' $T/out && [ \"\$(cat $E)\" = NBT_X=1 ]"
[ $F = 0 ] && echo "test_env: OK" || { echo "test_env: FAILED"; exit 1; }
