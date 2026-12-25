#!/bin/bash
# Every check of this repository, in order (WSL / Linux). Nothing is sent to a car.
#   tools/check.sh      (NBT = nbt-aad's milestone-7 folder, NEXTHUD = a NEXTHUD clone; defaults under ~/work)
set -e -o pipefail
{  # read whole before it runs: bash reads a script in pieces while it runs, and on /mnt/d one stopped half-way
cd "$(dirname "$0")/.."
export NBT=${NBT:-$HOME/work/nbt-aad/milestone-7}
echo "== decoder round trip";            bash tools/host.sh test | tail -1
echo "== adapter over TCP (nbt-aad's own client)"; bash tools/host.sh it | grep -E '^drive:|CHECK'
echo "== head-unit library";             bash tools/qnx.sh | tail -2
echo "== package (+ boot.sh and installer tests on a made-up head unit)"; bash tools/package.sh > out/package.log 2>&1 || { tail -30 out/package.log; exit 1; }; grep -E "test_boot|^OK|test_install" out/package.log
echo "== installer from a computer (stand-in ssh)"; bash tests/test_install_pc.sh | tail -1
if command -v powershell.exe > /dev/null; then  # WSL on Windows: 02_Install.cmd's installer too
  echo "== Windows installer (stand-in ssh)"; powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(wslpath -w tests/test_install_win.ps1)" | tr -d '\r' | tail -1
  echo "== Windows installer in English"; L=out/lang-test; rm -rf $L; mkdir -p $L; bash tools/bundle.sh $L/t.zip > /dev/null; python3 -m zipfile -e $L/t-en.zip $L
  for n in 1 2 3; do powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(wslpath -w tests/test_install_lang.ps1)" -Dir "$(wslpath -w $L/t-en)" -Part $n < /dev/null > $L/$n.log 2>&1 & done; wait
  for n in 1 2 3; do grep -q 'test_install_lang: OK' $L/$n.log || { cat $L/$n.log; exit 1; }; done; echo "test_install_lang: OK"; rm -rf $L
fi
echo "== all checks passed"
exit
}
