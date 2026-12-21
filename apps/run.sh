#!/bin/sh
# Foreground, one session. Must be in a fresh, root-only staging directory.
set -eu
umask 077
cd "$(dirname "$0")"
case "$(uname -m)" in
  armv7l) role=RX; test -x ./dsmedia && test -x ./osd80 || exit 2 ;;
  aarch64) role=TX; test -x ./livefeed || exit 2 ;;
  *) exit 2 ;;
esac
test "$(id -u)" = 0
ls -nd . | awk '$1=="drwx------" && $3=="0"{ok=1} END{exit !ok}'
test -x ./rf80 && test -x ./direct
case ${1:-repair} in
  repair) media=./d81 ;;
  fec) media=./direct ;;
  *) echo "usage: sh run.sh [repair|fec]" >&2; exit 2 ;;
esac
test -x "$media"
if pidof rf80 osd80 livefeed direct dsmedia d80 d81 >/dev/null 2>&1; then
  echo 'A paired display session is already active.' >&2; exit 1
fi
mkdir session.lock || exit 1
group= radio= poller= strip= stream= codec=
cleanup(){
  trap - EXIT
  trap '' INT HUP TERM
  for i in "$stream" "$codec" "$radio" "$poller" "$strip" "$group"; do
    if test -n "$i"; then kill -TERM "$i" 2>/dev/null || :; fi
  done
  wait || :
  rm -f session.lock/stream
  rmdir session.lock
}
trap cleanup EXIT
trap 'exit 0' INT HUP TERM
mkfifo session.lock/stream
sh group.sh run </dev/null >group.log 2>&1 & group=$!
# Wait for this instance to own the link, never use old status by itself.
n=0
while test "$n" -lt 150; do
  kill -0 "$group" 2>/dev/null || { echo 'Group setup failed.' >&2; exit 1; }
  if test -s group.pid && test "$(cat group.pid)" = "$group" &&
    grep -qx "connected role=$role mhz=5805" group.status 2>/dev/null; then break; fi
  sleep 1
  n=$((n+1))
done
test "$n" -lt 150 || exit 1
iw dev wlan0 info | grep -F 'channel 161 (5805 MHz), width: 80 MHz, center1: 5775 MHz'
sh signal.sh </dev/null >signal.log 2>&1 & poller=$!
./rf80 </dev/null >rf.log 2>&1 & radio=$!
if test "$role" = RX; then
  ./osd80 </dev/null >osd.log 2>&1 & strip=$!
  "$media" rx >session.lock/stream 2>media.log & stream=$!
  ./dsmedia --local <session.lock/stream >/dev/null 2>pcm.log & codec=$!
else
  "$media" tx <session.lock/stream 2>media.log & stream=$!
  # Hold the writer open while the authenticated media handshake completes.
  exec 8>session.lock/stream
  n=0
  while ! grep -q '^pair=confirmed ' media.log 2>/dev/null; do
    kill -0 "$stream" 2>/dev/null || exit 1
    test "$n" -lt 95 || exit 1
    sleep 1
    n=$((n+1))
  done
  ./livefeed -seconds 3600 >&8 8>&- 2>feed.log & codec=$!
  exec 8>&-
fi
rc=0
wait "$stream" || rc=$?
stream=
wait "$codec" || rc=$?
codec=
exit "$rc"
