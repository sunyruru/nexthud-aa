#!/bin/bash
# Host builds (Linux / WSL). NBT = nbt-aad's milestone-7 folder (its graph, display and client code make the frames).
#   tools/host.sh test       decoder round trip (tests/test_kombidec), the relay (tests/test_relay), the lanes off the screen (tests/test_lanebar)
#   tools/host.sh scenario   viewer/scenario.js (the drive, in process)
#   tools/host.sh build      out/adapter_host and out/drive
#   tools/host.sh it         integration: the drive through nbt-aad's KombiClient over TCP to a stand-in KOMBI, the adapter
#                            listening on lo as on the head unit (root: a packet socket), every step checked in its state file
#   tools/host.sh live       the adapter writing viewer/live/ and the drive looping every 4 s (viewer: index.html?live)
set -e
cd "$(dirname "$0")/.."
NBT=${NBT:-$HOME/work/nbt-aad/milestone-7}
[ -f "$NBT/src/cluster/j29_graph.hpp" ] || { echo "NBT=$NBT is not nbt-aad's milestone-7 folder"; exit 1; }
mkdir -p out
FLAGS="-std=gnu++0x -O1 -g -Wall -DNBT_HOST_TEST -I$NBT/include -I$NBT/src -Isrc -Itools"
build() {
  g++ $FLAGS tools/adapter_host.cpp -o out/adapter_host
  g++ $FLAGS tools/drive.cpp "$NBT/src/cluster/j29_display.cpp" "$NBT/src/cluster/j29_client.cpp" -o out/drive
}
case "${1:-test}" in
  test)
    g++ $FLAGS tests/test_kombidec.cpp -o out/test_kombidec
    out/test_kombidec
    g++ $FLAGS tests/test_relay.cpp -o out/test_relay
    out/test_relay
    g++ $FLAGS tests/test_gfill.cpp -o out/test_gfill
    out/test_gfill
    gcc -O2 -fPIC -c src/lanenet.c -o out/lanenet.o
    g++ $FLAGS tests/test_lanecard.cpp out/lanenet.o -o out/test_lanecard
    out/test_lanecard
    g++ $FLAGS -Wno-unused-function -fPIC -shared tests/test_lanereader.cpp out/lanenet.o -o out/test_lanereader.so -ldl
    rm -f out/lanereader.log out/lanereader.bin
    reader() { env NEXTHUD_AA=3 NEXTHUD_AA_LOG=out/lanereader.log LD_PRELOAD=$PWD/out/test_lanereader.so "$@" /bin/cat < /dev/null; }
    reader SCREEN_BAD=hang & H=$!  # 10 s: beside the others
    for w in 1440 1920 1280; do reader SCREEN_W=$w SCREEN_RAW=out/lanecard-$w.raw WANT=3; done
    reader SCREEN_W=1280 SCREEN_RAW=out/lanecard-none.raw WANT=0
    reader SCREEN_W=1280 SCREEN_RAW=out/lanecard-away.raw WANT=0  # lanes under the car: found and kept, not shown
    reader SCREEN_BAD=fail
    reader SCREEN_BAD=size SCREEN_W=2560
    grep -q 'screen 1440 x 540' out/lanereader.log && grep -q 'failed: screen 2560 x 960' out/lanereader.log && grep -q 'lanes read' out/lanereader.log
    # two guidances with a card, two without, two with the lanes elsewhere: each picture once a guidance; nothing else in the file
    [ "$(python3 tools/lanepics.py out/lanereader.bin out/lanereader.png)" = "known next known next blur blur blur blur row" ] || { echo "the screen's pictures for the USB log: not once a guidance"; exit 1; }
    wait $H ;;
  scenario)
    g++ $FLAGS tools/scenario.cpp "$NBT/src/cluster/j29_display.cpp" -o out/scenario
    out/scenario > viewer/scenario.js
    echo "viewer/scenario.js: $(grep -c '^  {' viewer/scenario.js) steps" ;;
  build)
    build ;;
  it)
    build
    PORT=${PORT:-30699}
    rm -f out/it.state out/it.log out/it-kombi.log
    : > out/it.slog
    echo "connected       4242 0 0 0 0" > out/it.aastate   # nbt-aad's state file: Android Auto connected
    # a stand-in KOMBI (it answers, as the car's does), and the adapter as on the head unit: listening to that traffic
    out/adapter_host --port $PORT --state out/it-kombi.state --log out/it-kombi.log --seconds 60 > /dev/null &
    KPID=$!
    out/adapter_host --sniff 127.0.0.1:$PORT --state out/it.state --log out/it.log --seconds 60 --slog out/it.slog \
      --slog-settle 0 --aa-state out/it.aastate > /dev/null &
    APID=$!
    trap 'kill $KPID $APID 2> /dev/null' EXIT
    sleep 0.3
    set +e
    out/drive --port $PORT --step-ms 600 --check out/it.state --bmw-slog out/it.slog
    RC=$?
    # after the last route step nbt-aad is quiet: with Android Auto connected the state file stays fresh (NEXTHUD keeps the HUD)
    T1=$(stat -c %Y out/it.state); sleep 2.5; T2=$(stat -c %Y out/it.state)
    [ "$T2" -gt "$T1" ] || { echo "CHECK: the state file stopped while Android Auto is connected"; RC=1; }
    kill $APID $KPID 2> /dev/null
    wait $APID $KPID 2> /dev/null
    echo "--- listening adapter's log (out/it.log)"
    cat out/it.log
    grep -q 'repeats [1-9]' out/it.log || { echo "CHECK: no repeated segment seen (lo shows each twice)"; RC=1; }
    grep -q 'gaps 0, junk 0' out/it.log || { echo "CHECK: gaps or junk in the TCP streams"; RC=1; }
    # the relay, as nbt-aad.env points nbt-aad at it: NEXTHUD off = everything reaches the KOMBI; on = nothing does, NEXTHUD has it all;
    # off again = the KOMBI shows the route it did not get
    for mode in off on; do
      rm -f out/it-alive out/it-relay.log out/it-kombi.log out/it-kombi.state
      : > out/it.slog
      out/adapter_host --port $PORT --state out/it-kombi.state --log out/it-kombi.log --seconds 90 --slog out/it.slog --slog-settle 0 > /dev/null &
      KPID=$!
      out/adapter_host --relay 127.0.0.1:$PORT --port $((PORT + 1)) --alive out/it-alive --state out/it.state --log out/it-relay.log \
        --seconds 90 --slog out/it.slog --slog-settle 0 --aa-state out/it.aastate > /dev/null &
      APID=$!
      if [ $mode = on ]; then
        python3 -c 'import time
while 1:
  open("out/it-alive","r+" if __import__("os").path.exists("out/it-alive") else "w").write("%-11d\n" % (time.monotonic_ns()//1000000)); time.sleep(.25)' &
        NPID=$!
      fi
      sleep 0.6
      echo "--- relay, NEXTHUD $mode"
      out/drive --port $((PORT + 1)) --step-ms 600 --check $([ $mode = on ] && echo out/it.state || echo out/it-kombi.state) \
        --bmw-slog out/it.slog | tail -1
      [ ${PIPESTATUS[0]} = 0 ] || RC=1
      if [ $mode = on ]; then
        grep -q connected out/it-kombi.log && { echo "CHECK: a frame reached the KOMBI while NEXTHUD had the HUD"; RC=1; }
        kill $NPID; rm -f out/it-alive
      fi
      kill $APID; wait $APID $KPID 2> /dev/null & sleep 0.5; kill $KPID 2> /dev/null; wait 2> /dev/null
      grep -q 'dropped 0' out/it-relay.log || { echo "CHECK: the relay dropped something"; RC=1; }
    done
    exit $RC ;;
  live)
    build
    PORT=${PORT:-30602}
    mkdir -p viewer/live
    : > viewer/live/slog.txt
    out/adapter_host --port $PORT --state viewer/live/nexthud.state --log viewer/live/adapter.log --slog viewer/live/slog.txt \
      --slog-settle 0 &
    APID=$!
    trap 'kill $APID 2> /dev/null' EXIT INT TERM
    sleep 0.3
    out/drive --port $PORT --step-ms ${STEP_MS:-4000} --label viewer/live/step.txt --bmw-slog viewer/live/slog.txt --loop ;;
  *) echo "usage: $0 test|scenario|build|it|live"; exit 1 ;;
esac
