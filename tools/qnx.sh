#!/bin/bash
# The head-unit library (QNX 6.5, ARMv7) as NEXTHUD builds its own: clang + ld.lld, no QNX SDK, libc.so.3 as an empty stub
# (the imports are resolved on the unit). Prints what it imports and checks NEXTHUD's 8-byte alignment rule.
#   tools/qnx.sh            -> out/qnx/libnexthud-aa.so
set -e
cd "$(dirname "$0")/.."
CLANG=${CLANG:-clang}
LLD=${LLD:-ld.lld}
command -v $CLANG > /dev/null || CLANG=/usr/lib/llvm-18/bin/clang
command -v $LLD > /dev/null || LLD=/usr/lib/llvm-18/bin/ld.lld
NM=${NM:-/usr/lib/llvm-18/bin/llvm-nm}
CF=(-target armv7-none-eabi -march=armv7-a -mfloat-abi=soft -ffreestanding -fPIC -Os -mno-unaligned-access -fno-exceptions -fno-rtti -nostdlib -Wall -Wno-unused-function)
LD=($LLD -shared --hash-style=sysv -z max-page-size=4096 --no-undefined-version)
mkdir -p out/qnx/stubs
echo > out/qnx/stubs/empty.c
$CLANG "${CF[@]}" -x c -c out/qnx/stubs/empty.c -o out/qnx/stubs/empty.o
"${LD[@]}" -soname libc.so.3 -o out/qnx/stubs/libc.so.3 out/qnx/stubs/empty.o
$CLANG "${CF[@]}" -Isrc -c src/aa_qnx.cpp -o out/qnx/aa_qnx.o
# the lane arrows' net alone uses the floating point unit, as nbt-aad does; its calls pass no floats, so the two go together
$CLANG "${CF[@]/-mfloat-abi=soft/-mfloat-abi=softfp}" -mfpu=vfpv3 -O2 -x c -c src/lanenet.c -o out/qnx/lanenet.o
"${LD[@]}" -soname libnexthud-aa.so -o out/qnx/libnexthud-aa.so out/qnx/aa_qnx.o out/qnx/lanenet.o -Lout/qnx/stubs -l:libc.so.3 --allow-shlib-undefined
echo "imports (from libc.so.3 on the unit; sockets by dlopen):"
$NM -D --undefined-only out/qnx/libnexthud-aa.so | awk '{print "  " $NF}'
ALLOWED='^(getenv|open|write|read|lseek|pipe|spawn|close|usleep|fcntl|dlopen|dlsym|signal|_exit|getpid|__get_errno_ptr|clock_gettime|memcpy|memset|ioctl|setenv|alarm)$'
BAD=$($NM -D --undefined-only out/qnx/libnexthud-aa.so | awk '{print $NF}' | grep -Ev "$ALLOWED" || true)
[ -z "$BAD" ] || { echo "unexpected imports: $BAD"; exit 1; }
# NEXTHUD's rule (an odd address handed to the system restarted the head unit): every global of ours on an 8-byte boundary
# (compiler-made .L tables are only read by our own code; _DYNAMIC is the linker's, 4-aligned in NEXTHUD's libcpreboot.so too)
MIS=$($NM -C --defined-only out/qnx/libnexthud-aa.so | awk '$2 ~ /^[dDbBrR]$/ && $3 !~ /^\.L/ && $3 != "_DYNAMIC" {print $1, $3, $4, $5}' |
  while read a n; do [ $(( 0x$a % 8 )) -eq 0 ] || echo "$a $n"; done)
[ -z "$MIS" ] || { echo "not 8-byte aligned: $MIS"; exit 1; }
echo "alignment: every global 8-byte aligned"
ls -l out/qnx/libnexthud-aa.so
