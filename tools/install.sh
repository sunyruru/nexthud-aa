#!/bin/bash
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# NEXTHUD-AA from a computer (WSL / Linux / macOS) to the head unit over SSH, as NEXTHUD's carplay-advanced.sh does it: one login
# (ssh asks for the password once; it is never stored here), every file sent with cat and read back to compare (the head unit
# has no tar), then tools/unit.sh runs there. Park the car first; nothing here needs it to move.
#   tools/install.sh install   [--host root@169.254.199.99] [--dry-run]    the package (tools/package.sh) onto the head unit
#                              [--nbt <folder>]   with nbt-aad too: its release files (nbt-aad, kombi-player, Releases.zip unpacked)
#   tools/install.sh uninstall [--host ...]                                  everything back as it was
#   tools/install.sh status    [--host ...]                                  what is installed and running, nothing changed
#   tools/install.sh fonts     [--host ...]                                  the head unit's font files (read only)
#   tools/install.sh hud-off | hud-on [--host ...]   NEXTHUD's off switch: off = the adapter alone (the car's HUD as it was)
# Before a change, the files it may change are copied here (backups/<time>-<action>-before/); after it, the head unit's backup
# folder too (backups/<time>-<action>-unit/). Extra ssh options: NHA_SSH_OPTS. The default host is the head unit over ENET (an
# Ethernet cable to the car's OBD port), where its sshd listens on hu-jacinto; another way in (Wi-Fi) is --host root@<address>.
set -e
cd "$(dirname "$0")/.."
ROOT_DIR=$PWD
R=${NHA_ROOT:-}                                   # tests: the made-up head unit's folder (the paths below are under it)
STAGE=${NHA_STAGE:-/fs/sda1/opt/nexthud-aa-upload}
PKG=$ROOT_DIR/out/package/CarPlayMenu
UNIT=$ROOT_DIR/tools/unit.sh
LOCAL_BACKUPS=${NHA_LOCAL_BACKUPS:-$ROOT_DIR/backups}   # tests: elsewhere
HOST=root@169.254.199.99
ACTION=${1:-}
[ $# -gt 0 ] && shift
DRY=
NBT=
while [ $# -gt 0 ]; do
    case "$1" in
        --host) HOST=$2; shift 2 ;;
        --dry-run) DRY=--dry-run; shift ;;
        --nbt) NBT=$2; shift 2 ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
done
case "$ACTION" in install|uninstall|status|fonts|hud-off|hud-on) ;; *) sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'; exit 2 ;; esac

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then B=$'\033[1m'; G=$'\033[32m'; Y=$'\033[33m'; RD=$'\033[31m'; N=$'\033[0m'; else B=; G=; Y=; RD=; N=; fi
step() { printf '\n%s==> %s%s\n' "$B" "$*" "$N"; }
ok() { printf '  %s✓%s %s\n' "$G" "$N" "$*"; }
note() { printf '  %s!%s %s\n' "$Y" "$N" "$*"; }
die() { printf '\n  %s✗ ERROR:%s %s\n' "$RD" "$N" "$*" >&2; exit 1; }

FILES=$(sed -n "s/^FILES='\(.*\)'$/\1/p" "$UNIT")
[ -n "$FILES" ] || die "Cannot read the file list from tools/unit.sh."
if [ "$ACTION" = install ]; then
    step "The package"
    [ -d "$PKG" ] || die "No package: run tools/package.sh first."
    for f in $FILES; do [ -s "$PKG/$f" ] || die "The package lacks $f: run tools/package.sh again."; done
    ok "$(cat "$PKG/nexthud-aa.version")"
fi
for tool in ssh cmp mktemp; do command -v $tool > /dev/null || die "$tool is needed on this computer."; done

step "Connecting to $HOST"
WORK=$(mktemp -d)
SOCK=$WORK/ssh.sock
trap 'ssh -o ControlPath="$SOCK" -O exit "$HOST" > /dev/null 2>&1 || :; rm -rf "$WORK"' 0
echo "  (ssh asks for the head unit's root password once)"
# shellcheck disable=SC2086
ssh -o ControlMaster=yes -o ControlPath="$SOCK" -o HostKeyAlgorithms=+ssh-rsa -o MACs=+hmac-sha1 -o ConnectTimeout=15 -o ServerAliveInterval=10 -o ServerAliveCountMax=3 \
    ${NHA_SSH_OPTS:-} -fN "$HOST" || die "Cannot connect to $HOST (car parked, ignition on, cable or Wi-Fi connected?)."
remote() { ssh -o LogLevel=ERROR -o ControlPath="$SOCK" -o BatchMode=yes "$HOST" "$1"; }
node=$(remote 'uname -n' < /dev/null) || die "The head unit does not answer over the SSH connection."
case "$node" in
    hu-omap|hu-omap.*) ON= ;;
    hu-jacinto|hu-jacinto.*) ON="on -f hu-omap " ;;
    *) die "Unexpected node '$node': expected an NBT Evo (hu-jacinto or hu-omap)." ;;
esac
omap() { remote "$ON$1"; }
ok "Connected to $node$([ -n "$ON" ] && echo ' (commands go on to hu-omap)')."

send() {   # send <local file> <path on hu-omap>: sent, read back, compared
    omap "/bin/ksh -c 'cat > $2'" < "$1" || die "Upload of ${1##*/} failed."
    omap "/bin/cat $2" < /dev/null | cmp -s - "$1" || die "The uploaded ${1##*/} differs from the original."
}
fetch_file() {   # fetch_file <file on hu-omap> <local file>: compared by size
    omap "/bin/cat $1" < /dev/null > "$2" || return 1
    rs=$(omap "/bin/ksh -c 'wc -c < $1'" < /dev/null | tr -d ' \r') || return 1
    [ "$(wc -c < "$2" | tr -d ' ')" = "$rs" ] || { note "The copy of $1 differs in size."; return 1; }
}
fetch_tree() {   # fetch_tree <folder on hu-omap> <local folder>
    walk='walk() { for f in "$1"/*; do if [ -d "$f" ] && [ ! -L "$f" ]; then echo "D $f"; walk "$f"; elif [ -f "$f" ]; then echo "F $f"; fi; done; }; walk '
    listing=$(omap "/bin/ksh -c '$walk$1'" < /dev/null) || return 1
    mkdir -p "$2"
    while read -r kind path; do
        [ -n "$path" ] || continue
        lp=$2/${path#"$1"/}
        if [ "$kind" = D ]; then mkdir -p "$lp"; else fetch_file "$path" "$lp" || return 1; fi
    done <<< "$listing"
}
remote_kind() { omap "/bin/ksh -c 'if [ -L $1 ]; then echo link; elif [ -d $1 ]; then echo dir; elif [ -f $1 ]; then echo file; else echo absent; fi'" < /dev/null; }

step "Sending the installer$([ "$ACTION" = install ] && echo ' and the package')"
omap "/bin/ksh -c 'rm -rf $STAGE; mkdir -p $STAGE'" < /dev/null || die "Cannot create $STAGE on the head unit."
send "$UNIT" "$STAGE/unit.sh"
if [ "$ACTION" = install ]; then
    for f in $FILES; do send "$PKG/$f" "$STAGE/$f"; done
    if [ -n "$NBT" ]; then for f in "$NBT"/nbt-aad "$NBT"/kombi-player "$NBT"/*NbtAad*; do send "$f" "$STAGE/${f##*/}"; done; fi
    ok "$(echo $FILES | wc -w | tr -d ' ') files sent and compared, and the installer."
else
    [ ! -f "$PKG/nbt-env.sh" ] || send "$PKG/nbt-env.sh" "$STAGE/nbt-env.sh"   # another HUD program may have replaced ours
    ok "Sent and compared."
fi

STAMP=$(date +%Y%m%d-%H%M%S)
if { [ "$ACTION" = install ] || [ "$ACTION" = uninstall ]; } && [ -z "$DRY" ]; then
    step "Copying what may change to this computer first"
    PRE=$LOCAL_BACKUPS/$STAMP-$ACTION-before
    mkdir -p "$PRE"
    for p in /bin/start_screen.sh /opt/aa/nbt-aad.env /var/opt/nbtapp/data/com.github.sq00ky.android-auto/nbt-aad.env /var/opt/hmi/data/rw/Plugins/CarPlayMenu; do
        k=$(remote_kind "$R$p") || die "Cannot look at $p."
        case "$k" in
            file) mkdir -p "$PRE${p%/*}"; fetch_file "$R$p" "$PRE$p" || die "Cannot copy $p here."; echo "file    $p" >> "$PRE/manifest.txt" ;;
            dir) fetch_tree "$R$p" "$PRE$p" || die "Cannot copy $p here."; echo "folder  $p" >> "$PRE/manifest.txt" ;;
            *) echo "$k  $p" >> "$PRE/manifest.txt" ;;
        esac
    done
    ok "$PRE"
fi

step "$( case $ACTION in install) echo 'Installing on the head unit' ;; uninstall) echo 'Uninstalling on the head unit' ;; status) echo 'Status' ;; fonts) echo 'Font files on the head unit (read only)' ;; *) echo "NEXTHUD ${ACTION#hud-}" ;; esac )"
set +e
omap "/bin/ksh $STAGE/unit.sh $ACTION $([ "$ACTION" = install ] && echo "--stage $STAGE ${NBT:+--nbt $STAGE}") $DRY" < /dev/null | tee "$WORK/unit.out" | sed 's/^/    /'
rc=${PIPESTATUS[0]}
set -e
omap "/bin/ksh -c 'rm -rf $STAGE'" < /dev/null || note "Could not remove $STAGE on the head unit."
ub=$(sed -n 's/^NEXTHUD-AA [a-z]*; backup: //p' "$WORK/unit.out" | head -1)
if [ -n "$ub" ]; then
    step "Copying the head unit's backup folder to this computer"
    if fetch_tree "$R$ub" "$LOCAL_BACKUPS/$STAMP-$ACTION-unit"; then ok "$LOCAL_BACKUPS/$STAMP-$ACTION-unit (the head unit keeps it in $ub)"
    else note "Not copied; it stays on the head unit in $ub."; fi
fi
if [ "$rc" -ne 0 ]; then die "$ACTION did not complete (see above; the head unit's lines say what was put back)."; fi
echo
case "$ACTION" in
    install) [ -n "$DRY" ] && ok "Dry run: every check passed, nothing changed." || ok "Installed. Restart the head unit, then start Android Auto; tools/install.sh status shows what runs." ;;
    uninstall) ok "Uninstalled. NEXTHUD and the adapter stop at the next head unit restart (nbt-aad was never changed)." ;;
    *) ;;
esac
