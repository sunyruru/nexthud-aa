#!/bin/ksh
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# nbt-aad's route guidance through the adapter (src/adapter.h, the relay) or straight to the KOMBI: our block at the top of
# nbt-aad.env, put in and taken out. In the plugin folder on the head unit; unit.sh, boot.sh and update.sh run it.
#   nbt-env.sh on     our block in (nothing when it is there)
#   nbt-env.sh off    everything as it was: our block out, the driver's own lines for the same settings back
#   nbt-env.sh is     prints on or off
# A hand install's file (/opt/aa) is on the read-only disk: made writable for the moment of a change, as nbt-aad's guide does.
# nbt-aad reads the file when it starts, so a change counts from the next start of nbt-aad (a head unit restart).
# Tests: NHA_ROOT=<folder> puts every path under it.
R=${NHA_ROOT:-}
APP=com.github.sq00ky.android-auto
B='# nexthud-aa: route guidance through NEXTHUD-AA (do not edit; its uninstall takes it out)'
E='# nexthud-aa: end'
N='# nexthud-aa: this file was not there before'
K='#nexthud-aa-kept#'
# "Save logs to USB" on in the menu: nbt-aad also logs the MOST messages (boot.sh puts the driver assistants' on the stick)
M=; [ -f $R/var/opt/hmi/data/rw/carplaymenu/nexthud_usblog ] && M=' (log)'
ENV=
for v in $R/var/opt $R/fs/sda1/opt; do   # /var is a link the launcher makes later in the boot
  [ -z "$ENV" ] && [ -f $v/nbtapp/apps/$APP/nbt-aad ] && ENV=$v/nbtapp/data/$APP/nbt-aad.env
done
if [ -z "$ENV" ]; then
  [ -f $R/opt/aa/nbt-aad ] || [ -f $R/opt/aa/nbt-aad.env ] || exit 0   # no nbt-aad
  ENV=$R/opt/aa/nbt-aad.env
fi
has() { [ -f "$ENV" ] && grep -q "$1" "$ENV" 2>/dev/null; }
is() { has "^$B" && has '^NBT_KOMBI_NAV_HOST=127.0.0.1$' && has '^NBT_KOMBI_NAV_PORT=30602$'; }
rest() {   # the file without our block; $1 = the start of the driver's own lines for the two settings: kept aside or given back
  [ -f "$ENV" ] || return 0
  o=0
  while IFS= read -r l || [ -n "$l" ]; do
    case "$l" in
      "$B"*) o=1; continue ;;
      "$E"*) o=0; continue ;;
      "$N"*) continue ;;
    esac
    [ $o = 1 ] && case "$l" in NBT_KOMBI_NAV_HOST=127.0.0.1|NBT_KOMBI_NAV_PORT=30602|NBT_MOST_LOG=1) continue ;; *) o=0 ;; esac
    l=${l#"$K"}
    case "$l" in NBT_KOMBI_NAV_HOST=*|NBT_KOMBI_NAV_PORT=*) l=$1$l ;; esac
    print -r -- "$l"
  done < "$ENV"
}
put() { new "$@" && return 0   # the disk read-only? once more with it writable
  mp=$(df -P "${ENV%/*}" 2>/dev/null | { read -r l; read -r a b c d e m; echo "$m"; })
  [ -n "$mp" ] && mount -uw "$mp" || return 1
  new "$@"; r=$?
  mount -ur "$mp"
  return $r
}
new() {   # the new file in place by one rename, with the old one's mode
  if [ -f "$ENV" ]; then cp -p "$ENV" "$ENV.nha-new" 2>/dev/null || cp "$ENV" "$ENV.nha-new" || return 1; fi
  "$@" > "$ENV.nha-new" && [ -s "$ENV.nha-new" ] && mv -f "$ENV.nha-new" "$ENV" && return 0
  rm -f "$ENV.nha-new"
  return 1
}
with() {
  print -r -- "$B"
  if [ ! -f "$ENV" ] || has "^$N"; then print -r -- "$N"; fi
  print NBT_KOMBI_NAV_HOST=127.0.0.1
  print NBT_KOMBI_NAV_PORT=30602
  [ -n "$M" ] && print NBT_MOST_LOG=1
  print -r -- "$E$M"
  rest "$K"
}
case "$1" in
  is) if is; then print on; else print off; fi ;;
  on)
    is && has "^$E$M\$" && exit 0
    [ -d "${ENV%/*}" ] || exit 0
    { put with; } 2>/dev/null || { print "nbt-env: cannot write ${ENV#$R}"; exit 1; }
    print "nbt-env: ${ENV#$R}: route guidance through NEXTHUD-AA" ;;
  off)
    has '^# nexthud-aa: ' || exit 0
    if has "^$N" && [ -z "$(rest '')" ]; then rm -f "$ENV"
    else { put rest ''; } 2>/dev/null; fi
    has '^# nexthud-aa: ' && { print "nbt-env: cannot write ${ENV#$R}"; exit 1; }
    print "nbt-env: ${ENV#$R}: as it was before" ;;
  *) print 'usage: nbt-env.sh on | off | is' >&2; exit 2 ;;
esac
exit 0
