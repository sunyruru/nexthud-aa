#!/bin/bash
# 차에 가까운 통합 시뮬레이션, 명령 하나로 (WSL, root). 만드는 것은 모두 /tmp/qa.carsim 에.
#   tools/carsim/run.sh                      마지막에 배포한 버전(v0.5.0)을 빌드해 시나리오 모두
#   tools/carsim/run.sh -v work              지금 작업 중인 소스로
#   tools/carsim/run.sh -v v0.5.0 이름 ...   시나리오 고르기 (--seeds 0:50 이름: 난수 여러 번, --dump 500: 그림도 남김)
#   tools/carsim/run.sh -v work.san          메모리 검사를 넣은 빌드로 (느리다)
#   CARSIM_PATCH=/절대/경로.patch tools/carsim/run.sh -v work.draft   시안 하나를 더해서
#   소스가 바뀐 때만 다시 빌드한다. NOBUILD=1 이면 바뀌어도 그대로 쓴다
set -e
C=$(cd "$(dirname "$0")" && pwd)
V=v0.5.0; for ((i = 1; i <= $#; i++)); do [ "${!i}" = -v ] && { j=$((i + 1)); V=${!j}; }; done
exec 9> /tmp/qa.carsim.lock; flock 9  # 두 명령이 같은 곳에 함께 빌드하지 않게
B=/tmp/qa.carsim/$V/bin/adapter  # 마지막에 만들어지는 것
SRC="$C"; case $V in work*) SRC="$C $CARSIM_PATCH $C/../../src $C/../../patches $C/../adapter_host.cpp" ;; esac
if [ ! -x $B ] || { [ -z "$NOBUILD" ] && [ -n "$(find $SRC -type f ! -name '*.py' ! -name run.sh -newer $B | head -1)" ]; }; then  # 소스가 바뀐 때만
  bash "$C/build.sh" $V > /tmp/qa.carsim.build.log 2>&1 || { tail -20 /tmp/qa.carsim.build.log; exit 1; }
fi
flock -u 9; exec 9>&-
PYTHONDONTWRITEBYTECODE=1 exec python3 "$C/carsim.py" "$@"
