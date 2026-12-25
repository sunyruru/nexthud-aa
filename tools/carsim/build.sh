#!/bin/bash
# carsim: 한 버전의 네 프로그램을 PC용으로 만든다 (32비트, char 는 부호 없음: 차의 ARM 과 같게).
#   build.sh v0.3.0 | work     -> /tmp/qa.carsim/<버전>/bin/{phone,adapter,hud,menu}
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
V=${1:?버전}
T=/tmp/qa.carsim/$V
case $V in *.san) V=${V%.san}; SAN=address,undefined ;; esac  # work.san: 화면과 메뉴를 메모리 검사와 함께
case $V in *.draft) V=${V%.draft}; DRAFT=${CARSIM_PATCH:?고칠 시안 파일} ;; esac  # work.draft: 아직 넣지 않은 시안 하나를 더해 시험
NEXTHUD=${NEXTHUD:-$HOME/work/NEXTHUD}
NBT=${NBT:-$HOME/work/nbt-aad/milestone-7}
G="git -c safe.directory=*"
C=$REPO/tools/carsim
rm -rf "$T/repo" "$T/nexthud" "$T/bin"; mkdir -p "$T/repo" "$T/nexthud" "$T/bin" "$T/obj"
if [ "$V" = work ]; then (cd "$REPO" && tar -c src patches tools/adapter_host.cpp tools/package.sh) | tar -x -C "$T/repo"
else (cd "$REPO" && $G archive "$V" src patches tools/adapter_host.cpp tools/package.sh) | tar -x -C "$T/repo"; fi
REV=$(sed -n 's/^NEXTHUD_REV=\${NEXTHUD_REV:-\([0-9a-f]*\)}.*/\1/p' "$T/repo/tools/package.sh")
$G -C "$NEXTHUD" archive "$REV" | tar -x -C "$T/nexthud"
cp "$T"/repo/src/nexthud*.h "$T/nexthud/src/"
for f in "$T"/repo/patches/nexthud-*.patch $DRAFT; do (cd "$T/nexthud" && patch -s -p1 --no-backup-if-mismatch) < "$f" || { echo "안 맞는 패치 $f"; exit 1; }; done
(cd "$T/nexthud" && mkdir -p out && sed -n "/^python3 -c '\$/,/out\/tilt.inc\$/p" build.sh | bash)  # HMI 패치 표 (여기서는 쓰이지 않지만 소스가 찾는다)
# 어느 화면을 그렸는지 남기는 한 줄을 그리기 함수 첫머리에 (사본에만; 그림과 판단은 그대로)
python3 - "$T/nexthud/src" <<'PY'
import glob, re, sys
want = ['screenIdle', 'screenRoute', 'screenReverse', 'screenWarning', 'screenNote', 'screenTest', 'themeNotice', 'arriveSide', 'drawGauges', 'playFrontIntro', 'playMtvIntro']
left = set(want)
for f in glob.glob(sys.argv[1] + '/nexthud*.h'):
    s = open(f, encoding='utf-8').read()
    def ins(m):
        left.discard(m.group(1))
        return m.group(0) + ' carsim_scene |= %du;' % (1 << want.index(m.group(1)))
    t = re.sub(r'(?m)^(?:static |inline )?void (%s)\([^;{}]*\) \{' % '|'.join(want), ins, s)
    if t != s: open(f, 'w', encoding='utf-8', newline='\n').write(t)
print('화면 이름 못 찾음:', sorted(left)) if left else None
PY
SAN=${SAN:+-fsanitize=$SAN -fno-omit-frame-pointer}
CF="-m32 -g -O1 -funsigned-char -Wno-everything $SAN"
W="-Wl,--wrap=clock_gettime,--wrap=usleep,--wrap=open,--wrap=time,--wrap=dlsym,--wrap=dlopen"
S=$T/nexthud/src; O=$T/obj; CC=${CLANG:-/usr/lib/llvm-18/bin/clang}; CX=$CC++
P="g++ -m32 -g -O1 -funsigned-char -w -std=gnu++0x -DNBT_HOST_TEST -I$NBT/include -I$NBT/src -I$NBT/tests"
gcc -m32 -g -O1 -w -c "$C/clock.c" -o $O/clock.o & gcc -m32 -g -O1 -w -c "$C/menu_io.c" -o $O/menu_io.o &
($CX $CF -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffreestanding -I"$S" -I"$T/nexthud" -c "$C/hud.cpp" -o $O/hud.o) & HP=$!
($CX $CF -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffreestanding -I"$S" -I"$T/nexthud" -c "$C/menu.cpp" -o $O/menu.o) & MP=$!
wait $HP; wait $MP; wait
$CX -m32 $SAN $W $O/hud.o $O/clock.o -o $T/bin/hud -ldl -lpthread
$CX -m32 $SAN $W -rdynamic $O/menu.o $O/menu_io.o $O/clock.o -o $T/bin/menu -ldl -lpthread
D=$NBT/src
$P "$C/phone.cpp" $D/cluster/{j29_client,j29_display,nav_core,hud6wa_display,hud_terminal}.cpp $D/most/client.cpp $NBT/tests/fake_dsi_client.cpp $O/clock.o $W -ldl -lpthread -o $T/bin/phone
$P -I"$T/repo/src" -I"$T/repo/tools" "$C/adapter.cpp" $O/clock.o $W -ldl -lpthread -o $T/bin/adapter
ls $T/bin
