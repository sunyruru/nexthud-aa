#!/bin/ksh
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# NEXTHUD-AA on the head unit (NBT Evo, hu-omap): install, uninstall, status. Sent and started by tools/install.sh from a computer;
# its safeguards follow NEXTHUD's installer (carplay-advanced.sh): one run at a time (a lock), every changed file first copied to a
# backup folder and compared, the switch done last by renames, and a rollback of every rename if anything fails on the way.
#   unit.sh install --stage <folder with the package files> [--nbt <folder with nbt-aad's release files>]
#   unit.sh uninstall
#   unit.sh status
#   unit.sh diag               what the computer's [6] saves: status, disks, folders, start_screen.sh (read only)
#   unit.sh restore            only /bin/start_screen.sh back as it was (our line out), when the screen does not start; needs no /var
#   unit.sh fonts              the font files on the head unit (read only): is a BMW font there for HUD theme > Number font
#   unit.sh hud-off | hud-on   NEXTHUD's own off switch (the file nexthud_off in its switches folder, as its iDrive menu writes
#                              it; read every 2 s): off = the adapter runs and writes the state file, the HUD stays the car's
#
# What install changes (uninstall puts each back):
#   /var/opt/hmi/data/rw/Plugins/CarPlayMenu   the plugin folder (tools/package.sh; an earlier one of ours goes to the backup)
#   /bin/start_screen.sh                       one boot-hook line after the first line (runs the plugin's boot.sh at boot)
#   nbt-aad.env                                two lines (plugin/nbt-env.sh): nbt-aad's route guidance goes through the adapter
# With --nbt (no nbt-aad there yet, or its hand install to be updated): nbt-aad as its own install guide puts it, unmodified:
#   /opt/aa/nbt-aad, kombi-player    /opt/hmi/ID5/data/ro/Plugins/NbtAad (the files before: /opt/aa/*.nha-old)
#   /var/opt/aa/kombi-nav            only when it is new: "Show navigation in HUD/gauge cluster" ticked, NEXTHUD needs it
# Not changed: an nbt-aad that is there (without --nbt; one from NBTApps never), its iDrive menu choices, NEXTHUD's
# switches folder (/var/opt/hmi/data/rw/carplaymenu; hud-off / hud-on write one switch there).
# A CarPlay Advanced Settings / NEXTHUD for CarPlay (the same plugin folder, its own boot hook) is replaced: its folder and hook line
# are kept in the backups folder (replaced-*) and uninstall puts them back.
# It stops only for: not hu-omap, a file missing in the stage, the start file not writable or not right, another run going on.
#
# Tests run this on folders: NHA_ROOT=<folder> puts every path under it (and allows a node other than hu-omap).
umask 022
trap '' 13   # the computer's connection may drop: go on to the end (or the rollback) without its screen
R=${NHA_ROOT:-}
PLUGIN=$R/var/opt/hmi/data/rw/Plugins/CarPlayMenu
PLUGIN_DISK=/fs/sda1/opt/hmi/data/ID5/Plugins/CarPlayMenu   # the same folder on the disk: /var is a link the launcher makes later
SETTINGS=$R/var/opt/hmi/data/rw/carplaymenu
START_SCREEN=$R/bin/start_screen.sh
# nbt-aad: an NBTApps package (app and data folders under /var/opt/nbtapp) or a hand install (/opt/aa, data /var/opt/aa), as
# nbt-aad's own nbt_paths.hpp tells them apart
if [ -f "$R/var/opt/nbtapp/apps/com.github.sq00ky.android-auto/nbt-aad" ]; then
    NBT_DIR=$R/var/opt/nbtapp/apps/com.github.sq00ky.android-auto
    NBT_DATA=$R/var/opt/nbtapp/data/com.github.sq00ky.android-auto
    ENV=$NBT_DATA/nbt-aad.env
else
    NBT_DIR=$R/opt/aa
    NBT_DATA=$R/var/opt/aa
    ENV=$NBT_DIR/nbt-aad.env
fi
NBT_BIN=$NBT_DIR/nbt-aad
MAP_SETTING=$R/var/opt/aa/kombi-video          # nbt-aad's Cluster map profile (video_settings.hpp): no file = Off
BACKUPS=$R/var/opt/nexthud-aa-backups
ORIG=$BACKUPS/originals                       # the first install's original start_screen.sh
LOCK=$R/var/opt/nexthud-aa.lock
NBT_PLUGIN=$R/opt/hmi/ID5/data/ro/Plugins/NbtAad
NBT_PLUGIN_FILES='NbtAad.manifest NbtAad.xml NbtAad_ALL_Texts.zip NbtAad_ALL_Images.zip libNbtAad.so'
SHMEM=${NHA_SHMEM:-$R/dev/shmem}
MARK='NEXTHUD-AA boot hook'
CPA_MARK='CarPlayMenu boot hook'              # CarPlay Advanced Settings / NEXTHUD's own hook line
FILES='CarPlayMenu.manifest CarPlayMenu.xml CarPlayMenu_ALL_Texts.zip libCarPlayMenu.so libcpprobe.so libcpreboot.so libnexthud-aa.so nbt-env.sh boot.sh restart.sh update.sh version hud_only nexthud-aa.version LICENSE NOTICE-nexthud-aa'
LINE="CPM_BOOT=$PLUGIN_DISK/boot.sh; [ -f \$CPM_BOOT ] || CPM_BOOT=${PLUGIN#$R}/boot.sh; [ -f \$CPM_BOOT ] && /bin/ksh \$CPM_BOOT > /dev/null 2>&1   # $MARK (nexthud-aa)"

if [ -z "${TMPDIR:-}" ] && [ ! -d /tmp ] && [ -d "$SHMEM" ]; then TMPDIR=$SHMEM; export TMPDIR; fi   # ksh here-documents

ACTION=$1
[ $# -gt 0 ] && shift
STAGE=
NBT=
DRY=0
while [ $# -gt 0 ]; do
    case "$1" in
        --stage) STAGE=$2; shift 2 ;;
        --nbt) NBT=$2; shift 2 ;;
        --dry-run) DRY=1; shift ;;
        *) echo "ERROR: unknown argument: $1" >&2; exit 2 ;;
    esac
done
LOG=
say() { echo "$*"; [ -n "$LOG" ] && echo "$*" >> "$LOG"; return 0; }
die() { say "ERROR: $*"; exit 1; }
exists() { [ -e "$1" ] || [ -L "$1" ]; }
copy_verified() { cp "$1" "$2" || die "Cannot copy $1 to $2"; diff "$1" "$2" > /dev/null 2>&1 || die "Copy verification failed: $2"; }
alive() { [ -n "$1" ] && kill -0 "$1" 2> /dev/null; }
pid_in() { p=; [ -f "$1" ] && read -r p < "$1"; case "$p" in ''|*[!0-9]*) p= ;; esac; echo "$p"; }
nav_target() {   # nbt-aad.env lines of others that send nbt-aad's arrows somewhere (an install keeps them aside)
    [ -f "$ENV" ] || return 0
    while IFS= read -r l || [ -n "$l" ]; do
        case "$l" in NBT_KOMBI_NAV_HOST=127.0.0.1|NBT_KOMBI_NAV_PORT=30602) ;; NBT_KOMBI_NAV_HOST=*|NBT_KOMBI_NAV_PORT=*) echo "$l" ;; esac
    done < "$ENV"
}

env_sh() {   # plugin/nbt-env.sh: the new one while installing, else the one in the plugin folder (/var not there: on the disk), else the
             # one that came with this script (from the computer; on the stick in plugin/): another HUD program may have replaced ours
    h=${0%/*}; [ "$h" != "$0" ] || h=.
    for s in "${STAGE:-none}/nbt-env.sh" "${BACKUP:-none}/plugin/nbt-env.sh" "$PLUGIN/nbt-env.sh" "$R$PLUGIN_DISK/nbt-env.sh" "$h/nbt-env.sh" "$h/plugin/nbt-env.sh"; do
        [ -f "$s" ] && { NHA_ROOT=$R ksh "$s" "$@"; return $?; }
    done
    return 0
}

# ---------------------------------------------------------------------------------------------------------------- where we run
case "$ACTION" in install|uninstall|status|diag|restore|fonts|hud-off|hud-on) ;; *) echo "usage: unit.sh install --stage <folder> | uninstall | status | diag | restore | fonts | hud-off | hud-on" >&2; exit 2 ;; esac
if [ -z "$R" ]; then
    case "$(uname -n)" in hu-omap|hu-omap.*) ;; *) die "Run on hu-omap (this is $(uname -n)); tools/install.sh gets there by itself." ;; esac
fi
for tool in cat cp diff grep mkdir mv rm; do
    command -v "$tool" > /dev/null 2>&1 || die "Required command is missing: $tool"
done

# ---------------------------------------------------------------------------------------------------------------- status
show_status() {
    say "== NEXTHUD-AA status"
    if [ -f "$PLUGIN/libnexthud-aa.so" ]; then
        say "plugin: installed ($(cat "$PLUGIN/nexthud-aa.version" 2> /dev/null | { read -r v; echo "$v"; }))"
    elif [ -d "$PLUGIN" ]; then
        say "plugin: another one (CarPlay Advanced Settings / NEXTHUD for CarPlay): install replaces it, uninstall puts it back"
    else
        say "plugin: not installed"
    fi
    h=$(grep -c "$MARK" "$START_SCREEN" 2> /dev/null); say "boot hook: ${h:-0} line(s) in ${START_SCREEN#$R}"
    if [ -f "$SETTINGS/nexthud_off" ]; then say "NEXTHUD switch: off (the HUD stays the car's; tools/install.sh hud-on)"; else say "NEXTHUD switch: on"; fi
    if [ -f "$NBT_BIN" ]; then
        say "nbt-aad: ${NBT_BIN#$R} ($(ls -l "$NBT_BIN" | { read -r a b c d n r; echo "$n"; }) bytes)"   # the installer knows the release by it
    else
        say "nbt-aad: not found at ${NBT_BIN#$R}"
    fi
    t=$(nav_target)
    if [ -n "$t" ]; then
        say "nbt-aad.env sends the arrows elsewhere:"
        echo "$t" | while IFS= read -r l; do say "  $l"; done
    elif [ "$(env_sh is)" = on ]; then
        say "nbt-aad.env: route guidance through NEXTHUD-AA"
    else
        say "nbt-aad.env: route guidance straight to the KOMBI (it takes the HUD from NEXTHUD): install again, then restart"
    fi
    if [ -f "$NBT_DATA/kombi-nav" ] || [ -f "$NBT_DIR/kombi-nav" ]; then say "turn arrows (nbt-aad menu): on"
    else say "turn arrows (nbt-aad menu): off: tick 'Show navigation in HUD/gauge cluster' (Settings > Cluster & HUD)"; fi
    m=$(cat "$MAP_SETTING" 2> /dev/null | { read -r v; echo "$v"; })
    case "$m" in
        ''|off|0) say "cluster map profile (nbt-aad menu): Off (right for NEXTHUD)" ;;
        *) say "cluster map profile (nbt-aad menu): $m: the map takes the guidance, no turn arrows reach NEXTHUD: set it to Off (Settings > Cluster & HUD > Cluster map profile)" ;;
    esac
    [ -f "$SHMEM/nbt-aad-kombi-video.active" ] && say "cluster map player: running now (it draws on the cluster/HUD; NEXTHUD needs the profile Off)"
    p=$(pid_in "$SHMEM/nexthud-aa.adapter.pid")
    if alive "$p"; then say "adapter: running (pid $p)"; else say "adapter: not running"; fi
    # iDrive loads app plugins only on a car coded for apps; a loaded one leaves these in memory (gone at a restart). docs/design/coding.md
    if grep -q 'CarPlayMenu: start' "$SHMEM/carplaymenu.log" 2> /dev/null || [ -f "$SHMEM/nexthud.car" ] || [ -f "$SHMEM/nbt-aad-app.log" ]; then say "coding for iDrive apps: there (iDrive loaded a plugin)"
    elif alive "$p"; then say "coding for iDrive apps: missing (iDrive loaded no plugin since the restart): code 3000 HMI REMOTE_HMI"
    else say "coding for iDrive apps: not known yet (install, restart, look again)"; fi
    p=$(pid_in "$SHMEM/carplaymenu-nexthud.pid")
    if alive "$p"; then say "NEXTHUD: running (keeper pid $p)"; else say "NEXTHUD: not running"; fi
    [ -f "$SHMEM/nexthud.car" ] && say "car file (from the iDrive menu plugin): there" || say "car file (from the iDrive menu plugin): missing (NEXTHUD draws no route without it)"
    if [ -f "$SHMEM/nexthud.state" ]; then
        say "state file:"
        while IFS= read -r l; do
            case "$l" in t=*|bmw=*|have=*|type=*|dist_s=*|road=*|nl=*) say "  $l" ;; esac
        done < "$SHMEM/nexthud.state"
    else
        say "state file: none yet"
    fi
    if [ -f "$SHMEM/nexthud-aa.log" ]; then
        say "adapter log (last lines):"
        n=$(wc -l < "$SHMEM/nexthud-aa.log"); i=0
        while IFS= read -r l; do i=$((i + 1)); [ $i -gt $((n - 8)) ] && say "  $l"; done < "$SHMEM/nexthud-aa.log"
    fi
    return 0
}
if [ "$ACTION" = status ]; then show_status; exit 0; fi
if [ "$ACTION" = diag ]; then  # read only
    show_status
    run() { say "== $*"; "$@" 2>&1; }
    run uname -a; run date; run df -k; run mount
    run ls -l "$PLUGIN" "$SETTINGS" "$BACKUPS" "$ORIG" "$LOCK" "$NBT_DIR" "${START_SCREEN%/*}/start_screen.sh"
    run ls -l "$SHMEM"
    run cat "$START_SCREEN"
    say "== nbt-aad build"; grep Build "$SHMEM/nbt-aad.log" 2> /dev/null
    say "== processes"; pidin ar 2> /dev/null | grep -e nbt-aad -e nexthud -e /bin/cat -e kombi -e HmiMain
    exit 0
fi
if [ "$ACTION" = fonts ]; then  # read only: lists, never copies or changes
    say "== font files on the head unit (name, size in bytes)"
    n=0
    for d in /opt /fs/sda0 /fs/sda1 /usr /var /etc /lib; do
        [ -d "$R$d" ] || continue
        find "$R$d" -type f \( -name '*.ttf' -o -name '*.TTF' -o -name '*.otf' -o -name '*.OTF' -o -name '*.ttc' -o -name '*.TTC' -o -name '*.pfr' -o -name '*.PFR' \) 2> /dev/null
    done | while read -r f; do
        n=$((n + 1))
        [ $n -le 300 ] || continue
        say "$(ls -l "$f" 2> /dev/null | awk '{print $5}')  ${f#$R}"
    done
    say "== end (nothing was changed)"
    exit 0
fi
if [ "$ACTION" = hud-off ] || [ "$ACTION" = hud-on ]; then
    [ -f "$PLUGIN/libnexthud-aa.so" ] || die "NEXTHUD-AA is not installed."
    if [ "$ACTION" = hud-off ]; then
        mkdir -p "$SETTINGS" && echo 1 > "$SETTINGS/nexthud_off" || die "Cannot write ${SETTINGS#$R}/nexthud_off."
        say "NEXTHUD off: within 2 s the HUD is the car's own; the adapter keeps writing the state file (tools/install.sh status)."
    else
        rm -f "$SETTINGS/nexthud_off" || die "Cannot remove ${SETTINGS#$R}/nexthud_off."
        say "NEXTHUD on: it opens the HUD within 2 s while the adapter's state file is fresh."
    fi
    exit 0
fi

# ---------------------------------------------------------------------------------------------------------------- checks
[ -f "$START_SCREEN" ] || [ "$ACTION" = restore ] || die "${START_SCREEN#$R} not found: not an NBT Evo with the expected system image?"
[ ! -L "$START_SCREEN" ] || die "Refusing ${START_SCREEN#$R}: it is a link, not the system file."
if [ "$ACTION" = uninstall ]; then
    ours=0
    [ -f "$PLUGIN/libnexthud-aa.so" ] && ours=1
    grep -q "$MARK" "$START_SCREEN" 2> /dev/null && ours=1
    grep -q '^# nexthud-aa: ' "$ENV" 2> /dev/null && ours=1
    if [ $ours -eq 0 ]; then say "Nothing of NEXTHUD-AA is installed: nothing changed."; exit 0; fi
fi
OTHER=   # CarPlay Advanced Settings / NEXTHUD for CarPlay: replaced
if [ "$ACTION" = install ]; then
    [ -n "$STAGE" ] && [ -d "$STAGE" ] || die "install needs --stage <folder with the package files>."
    for f in $FILES; do [ -s "$STAGE/$f" ] || die "The package is incomplete: $f missing or empty in $STAGE."; done
    grep -q "$CPA_MARK" "$START_SCREEN" 2> /dev/null && OTHER=1
    exists "$PLUGIN" && [ ! -f "$PLUGIN/libnexthud-aa.so" ] && OTHER=1
    [ -z "$OTHER" ] || say "Replacing CarPlay Advanced Settings / NEXTHUD for CarPlay (kept; uninstall puts it back)."
    case "$NBT_DIR" in */nbtapp/*) [ -z "$NBT" ] || { say "Note: nbt-aad is from NBTApps: left to NBTApps."; NBT=; } ;; esac
    if [ -n "$NBT" ]; then
        for f in nbt-aad $NBT_PLUGIN_FILES; do [ -s "$NBT/$f" ] || die "The package is incomplete: $f missing or empty in $NBT."; done
    elif [ ! -f "$NBT_BIN" ]; then say "Note: no nbt-aad on this head unit: nothing to show until it is installed."
    fi
    t=$(nav_target)
    [ -z "$t" ] || say "Note: nbt-aad.env sends the arrows elsewhere ($(echo $t)); these lines are kept aside, uninstall puts them back."
fi

# ---------------------------------------------------------------------------------------------------------------- transaction
ACTIVE=0
LOCKED=0
BACKUP=
REMOUNTED=
remount_rw() {   # remount_rw <file>: the filesystem holding it writable (as nbt-aad's guide does for /opt/aa); back to read-only at the end
    mp=
    df_out=$(df -P "$1" 2> /dev/null) || df_out=
    i=0
    while read -r d_fs d_blocks d_used d_avail d_cap d_mount; do
        i=$((i + 1))
        if [ $i -eq 2 ]; then mp=$d_mount; fi
    done <<EOF
$df_out
EOF
    case "$mp" in /*) ;; *) mp=$R/fs/sda0 ;; esac
    case " $REMOUNTED " in *" $mp "*) return 0 ;; esac
    say "Remounting $mp read-write (read-only again at the end)."
    was=$REMOUNTED
    REMOUNTED="$REMOUNTED $mp"   # before it is done: a stop right after it still ends read-only
    mount -uw "$mp" 2> /dev/null || mount -o remount rw "$mp" || { REMOUNTED=$was; die "Cannot remount $mp writable."; }
}
writable_in() {   # writable_in <folder>: a file can be made there (remounted if needed)
    t=$1/.nexthud-aa.probe
    # cp, as NEXTHUD's installer does: ": > file" did not notice the read-only /bin in a car (and a failing ":" ends ksh)
    if ! { cp "$START_SCREEN" "$t"; } 2> /dev/null; then remount_rw "$1"; copy_verified "$START_SCREEN" "$t"; fi
    rm -f "$t"
}
# nbt-aad's three parts: <the new one> <in place> <the one before>, all on one disk, so each step is a rename
NBT_NEW=$R/opt/aa/.nha-new
nbt_parts() {   # nbt_parts <function>
    "$1" "$NBT_NEW/nbt-aad" "$R/opt/aa/nbt-aad" "$R/opt/aa/nbt-aad.nha-old"
    "$1" "$NBT_NEW/kombi-player" "$R/opt/aa/kombi-player" "$R/opt/aa/kombi-player.nha-old"
    "$1" "$NBT_NEW/NbtAad" "$NBT_PLUGIN" "$R/opt/aa/NbtAad.nha-old"   # not beside it: iDrive would load it as a second app
}
nbt_forget() { if exists "$2"; then rm -rf "$3"; elif exists "$3"; then mv "$3" "$2"; fi; }   # the last run's; back first if that one was cut off
nbt_in() {
    exists "$1" || return 0
    if exists "$2"; then mv "$2" "$3" || die "Cannot move ${2#$R} aside."; fi
    mv "$1" "$2" || die "Cannot put ${2#$R} in place."
}
nbt_back() {
    if exists "$3"; then rm -rf "$2"; mv "$3" "$2" || failed=1
    elif exists "$2" && [ -f "$BACKUP/nbt-new-${2##*/}" ] && ! exists "$1"; then rm -rf "$2" || failed=1; fi
}
nbt_note() { exists "$2" || echo new > "$BACKUP/nbt-new-${2##*/}"; }   # not there before: a rollback takes it out
NBT_SWITCH=0
rollback() {
    say 'Rolling back. Do not restart the head unit until this finishes.'
    failed=0
    if [ $NBT_SWITCH -eq 1 ]; then
        nbt_parts nbt_back
        [ -f "$BACKUP/nbt-new-kombi-nav" ] && rm -f "$R/var/opt/aa/kombi-nav"
    fi
    if exists "$BACKUP/putback" && exists "$PLUGIN" && ! exists "$BACKUPS/replaced-plugin"; then mv "$PLUGIN" "$BACKUPS/replaced-plugin" || failed=1; fi
    if exists "$BACKUP/plugin-moved"; then   # our earlier plugin was moved to the backup
        if exists "$PLUGIN"; then mv "$PLUGIN" "$BACKUP/failed-plugin" || failed=1; fi
        mv "$BACKUP/plugin" "$PLUGIN" || failed=1
    elif [ "$ACTION" = install ] && exists "$PLUGIN" && ! exists "$BACKUP/staged-plugin"; then
        mv "$PLUGIN" "$BACKUP/failed-plugin" || failed=1   # a fresh install: the stage had been moved in
    fi
    if ! exists "$PLUGIN" && exists "$BACKUP/plugin"; then mv "$BACKUP/plugin" "$PLUGIN" || failed=1; fi
    for pair in "$START_SCREEN:start_screen.sh"; do
        live=${pair%:*}; saved=$BACKUP/${pair##*:}
        if [ -f "$saved" ] && ! diff "$saved" "$live" > /dev/null 2>&1; then
            cp "$saved" "$live.nexthud-aa-restore" && mv -f "$live.nexthud-aa-restore" "$live" || failed=1
        elif [ -f "$BACKUP/${pair##*:}.absent" ] && exists "$live"; then
            rm -f "$live" || failed=1
        fi
    done
    [ -f "$START_SCREEN" ] && chmod 755 "$START_SCREEN"
    if [ $failed -eq 0 ]; then echo 'rolled back' > "$BACKUP/ROLLED_BACK"; say 'Everything is as it was before this run.'
    else echo 'manual recovery needed' > "$BACKUP/ROLLBACK_FAILED"; say "ROLLBACK INCOMPLETE: keep $BACKUP (it holds every original)."; fi
}
finish() {
    result=$1
    trap '' 1 2 15   # the rollback and the clean-up are not to be cut short
    trap - 0
    set +e
    [ "$ACTIVE" -eq 1 ] && rollback
    rm -f "$START_SCREEN.nexthud-aa-new" "${START_SCREEN%/*}/.nexthud-aa.probe" "$R/opt/.nexthud-aa.probe" 2> /dev/null
    [ -n "$NBT" ] && rm -rf "$NBT_NEW"
    for mp in $REMOUNTED; do mount -ur "$mp" 2> /dev/null || say "Note: $mp is still writable (mount -ur failed)."; done
    if [ "$LOCKED" -eq 1 ]; then rm -rf "$LOCK"; fi
    exit "$result"
}
trap 'finish $?' 0
stops() { trap 'exit 129' 1; trap 'exit 130' 2; trap 'exit 143' 15; }
stops

if [ "$DRY" -eq 1 ]; then say "DRY RUN: the checks passed; nothing changed."; exit 0; fi
if [ "$ACTION" = restore ]; then   # no lock, no backup folder: /var may not be there when the screen has not started
    new=$START_SCREEN.nexthud-aa-new
    remount_rw "${START_SCREEN%/*}"
    if [ -s "$START_SCREEN" ] && ksh -n "$START_SCREEN" 2> /dev/null; then
        grep -q "$MARK" "$START_SCREEN" || { say "${START_SCREEN#$R} has no line of ours: nothing changed."; env_sh off; exit 0; }
        grep -v "$MARK" "$START_SCREEN" > "$new"
    else
        for o in "$ORIG/start_screen.sh" "$R/fs/sda1/opt/nexthud-aa-backups/originals/start_screen.sh"; do [ -s "$o" ] && break; done
        [ -s "$o" ] || die "${START_SCREEN#$R} is damaged and no original was found."
        cp "$o" "$new" || die "Cannot copy the original."
    fi
    [ -s "$new" ] && ksh -n "$new" 2> /dev/null || die "The restored file is not right; nothing changed."
    chmod 755 "$new" && mv -f "$new" "$START_SCREEN" || die "Cannot replace ${START_SCREEN#$R}."
    say "Restored: ${START_SCREEN#$R} (the plugin folder is left; it no longer starts)."
    env_sh off   # nbt-aad's guidance straight to the KOMBI again
    exit 0
fi
mkdir -p "${LOCK%/*}" "$BACKUPS" || die "Cannot create ${BACKUPS#$R}."
if [ -d "$LOCK" ] && ! alive "$(pid_in "$LOCK/pid")"; then rm -rf "$LOCK"; say "Note: removed the lock of a run that had ended."; fi
trap '' 1 2 15   # a stop between the lock and its note would leave it
mkdir "$LOCK" 2> /dev/null || die "Another run or a stale lock: ${LOCK#$R} (remove it if no other run is active)."
LOCKED=1
echo $$ > "$LOCK/pid"
stops
# before anything is copied: can it be done at all
writable_in "${START_SCREEN%/*}"
[ -z "$NBT" ] || writable_in "$R/opt"
say "Checks passed."
stamp=$(date '+%Y%m%d-%H%M%S')
BACKUP=$BACKUPS/$stamp-$$-$ACTION
mkdir "$BACKUP" || die 'Cannot create a unique backup folder.'
LOG=$BACKUP/operation.log
say "NEXTHUD-AA $ACTION; backup: ${BACKUP#$R}"
echo "$ACTION" > "$BACKUP/action"

# 1. backups ---------------------------------------------------------------------------------------------------------------
copy_verified "$START_SCREEN" "$BACKUP/start_screen.sh"
mkdir -p "$ORIG" || die "Cannot create ${ORIG#$R}."
if [ ! -f "$ORIG/start_screen.sh" ]; then
    grep -v "$MARK" "$START_SCREEN" > "$ORIG/start_screen.sh.part" || : > "$ORIG/start_screen.sh.part"
    mv "$ORIG/start_screen.sh.part" "$ORIG/start_screen.sh"
fi

# 2. the new files, made beside the old ones (one rename each to switch) ------------------------------------------------------
NEW_SS=$START_SCREEN.nexthud-aa-new
PUTBACK=   # what the first install replaced
[ "$ACTION" = uninstall ] && { [ -d "$BACKUPS/replaced-plugin" ] || [ -s "$BACKUPS/replaced-hook" ]; } && PUTBACK=1
first=1
while IFS= read -r l || [ -n "$l" ]; do
    case "$l" in *"$MARK"*|*"$CPA_MARK"*) [ "$ACTION" = uninstall ] && case "$l" in *"$CPA_MARK"*) echo "$l" ;; esac; continue ;; esac
    echo "$l"
    if [ $first -eq 1 ]; then
        if [ "$ACTION" = install ]; then echo "$LINE"
        elif [ -n "$PUTBACK" ] && [ -s "$BACKUPS/replaced-hook" ] && ! grep -q "$CPA_MARK" "$START_SCREEN"; then cat "$BACKUPS/replaced-hook"; fi
    fi
    first=0
done < "$START_SCREEN" > "$NEW_SS" || die "Cannot write ${NEW_SS#$R}."
ksh -n "$NEW_SS" > /dev/null 2>&1 || die "The new ${START_SCREEN#$R} does not parse with ksh -n; nothing changed."
chmod 755 "$NEW_SS"
if [ "$ACTION" = install ]; then
    mkdir "$BACKUP/staged-plugin" || die 'Cannot create the stage folder.'
    for f in $FILES; do copy_verified "$STAGE/$f" "$BACKUP/staged-plugin/$f"; done
    chmod 755 "$BACKUP/staged-plugin/"*.so "$BACKUP/staged-plugin/"*.sh
    mkdir -p "${PLUGIN%/*}" || die "Cannot create ${PLUGIN%/*}."
    if [ -n "$NBT" ]; then
        rm -rf "$NBT_NEW"; mkdir -p "$NBT_NEW/NbtAad" "${NBT_PLUGIN%/*}" || die "Cannot create ${NBT_NEW#$R}."
        for f in nbt-aad kombi-player; do   # kombi-player: in every release since v1.9.131
            [ -s "$NBT/$f" ] && { copy_verified "$NBT/$f" "$NBT_NEW/$f"; chmod 755 "$NBT_NEW/$f"; }
        done
        for f in $NBT_PLUGIN_FILES; do copy_verified "$NBT/$f" "$NBT_NEW/NbtAad/$f"; done
        chmod 644 "$NBT_NEW/NbtAad/"*; chmod 755 "$NBT_NEW/NbtAad/libNbtAad.so"
        nbt_parts nbt_forget
        nbt_parts nbt_note
    fi
fi

# 3. the switch (rollback from here on) -------------------------------------------------------------------------------------
ACTIVE=1
if [ -n "$NBT" ]; then
    NBT_SWITCH=1
    nbt_parts nbt_in
    if [ -f "$BACKUP/nbt-new-nbt-aad" ] && [ ! -f "$R/var/opt/aa/kombi-nav" ]; then
        echo new > "$BACKUP/nbt-new-kombi-nav"
        mkdir -p "$R/var/opt/aa" && echo 1 > "$R/var/opt/aa/kombi-nav" || die "Cannot write /var/opt/aa/kombi-nav."
    fi
fi
if [ "$ACTION" = uninstall ] && [ ! -f "$PLUGIN/libnexthud-aa.so" ]; then :   # not ours: left
elif exists "$PLUGIN"; then mv "$PLUGIN" "$BACKUP/plugin" || die "Cannot move ${PLUGIN#$R} to the backup."; : > "$BACKUP/plugin-moved"; fi
if [ "$ACTION" = install ]; then mv "$BACKUP/staged-plugin" "$PLUGIN" || die "Cannot put the plugin in place."; fi
if [ -n "$PUTBACK" ] && [ -d "$BACKUPS/replaced-plugin" ] && ! exists "$PLUGIN"; then
    : > "$BACKUP/putback"; mv "$BACKUPS/replaced-plugin" "$PLUGIN" || die "Cannot put the earlier plugin back."
fi
mv -f "$NEW_SS" "$START_SCREEN" || die "Cannot replace ${START_SCREEN#$R}."
[ -z "${NHA_FAIL_AFTER_SWITCH:-}" ] || die "test: failing after the switch (NHA_FAIL_AFTER_SWITCH)"
ACTIVE=0
: > "$BACKUP/COMMITTED"
rm -f "$SETTINGS/nexthud-update"   # a menu update's end not yet said on the HUD (boot.sh): this install came after it
if [ -n "$OTHER" ] && [ ! -d "$BACKUPS/replaced-plugin" ] && [ ! -f "$BACKUP/plugin/libnexthud-aa.so" ]; then   # out of the dated backups: those are pruned
    [ -d "$BACKUP/plugin" ] && mv "$BACKUP/plugin" "$BACKUPS/replaced-plugin"
    grep "$CPA_MARK" "$BACKUP/start_screen.sh" > "$BACKUPS/replaced-hook"
    if [ -f "$SETTINGS/nexthud_off" ]; then echo 1 > "$BACKUPS/replaced-off"; else rm -f "$BACKUPS/replaced-off"; fi
fi
if [ -n "$PUTBACK" ]; then
    [ -f "$BACKUPS/replaced-off" ] || rm -f "$SETTINGS/nexthud_off"
    rm -f "$BACKUPS/replaced-hook" "$BACKUPS/replaced-off"
    say "The HUD program that was there before is back (CarPlay Advanced Settings / NEXTHUD for CarPlay)."
fi

# 4. after ---------------------------------------------------------------------------------------------------------------------
if [ "$ACTION" = install ]; then t=$(env_sh on 2>&1); else t=$(env_sh off 2>&1); fi
[ -z "$t" ] || say "$t"
if [ "$ACTION" = uninstall ]; then
    for pf in "$SHMEM/nexthud-aa.pid" "$SHMEM/nexthud-aa.adapter.pid"; do   # the keeper first, so it starts no new adapter
        p=$(pid_in "$pf")
        if alive "$p"; then kill "$p" 2> /dev/null && say "Stopped ${pf##*/} (pid $p)."; fi
        rm -f "$pf"
    done
    if [ -f "$ORIG/start_screen.sh" ] && diff "$ORIG/start_screen.sh" "$START_SCREEN" > /dev/null 2>&1; then
        say "${START_SCREEN#$R} is again the original."
    else
        say "Note: ${START_SCREEN#$R} without our line differs from the first install's original (changed since by something else)."
    fi
    say "Uninstalled. The plugin folder is in the backup. NEXTHUD stops at the next head unit restart."
else
    [ -z "$NBT" ] || say "nbt-aad installed: ${NBT_BIN#$R} and ${NBT_PLUGIN#$R}."
    say "Installed: ${PLUGIN#$R} and the boot hook."
    say "Next: restart the head unit (NEXTHUD, the adapter and the iDrive menu start at boot), then start Android Auto."
fi
exit 0
