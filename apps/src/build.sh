#!/bin/sh
# Run in a fresh build directory. Does not touch boot files or the live boards.
set -eu
umask 077
cd "$(dirname "$0")"
: "${B:?Set B to T113i Buildroot output}"
A=${A:-$HOME/A133-Tina5.0-v0.9}
export STAGING_DIR="$A/out/a133/b6/openwrt/staging_dir"
TOOL="$A/prebuilt/rootfsbuilt/aarch64/toolchain-sunxi-glibc-gcc-1130/toolchain/bin/aarch64-openwrt-linux-gnu-gcc"
SYS="$STAGING_DIR/target/usr"
ARM="$B/host/bin/arm-linux-gnueabi-gcc"
export Q2_SRC="$PWD/rawdata/rxplayer"
out=$(mktemp -d "${TMPDIR:-$PWD}/rebuild.XXXXXX")
mkdir "$out/rx" "$out/tx"
for n in test_fragments test_erasure test_repair; do
    cc -std=gnu99 -O2 -Wall -Wextra "direct/$n.c" -o "$out/$n"
    "$out/$n"
done
python3 -B rx-jitter/test.py rx-jitter/player.cpp
roles=rx
if test "${RX_ONLY:-0}" = 0; then roles="rx tx"; fi
for role in $roles; do
    for n in direct/direct display/rf80; do
        case "$n" in
           direct/direct) flags="-O2 -Wl,-z,relro,-z,now"; test "$role" != rx || flags="$flags -pthread" ;;
           display/rf80) flags="-Os" ;;
        esac
        set -- -std=gnu99 -Wall -Wextra $flags -s -I direct -o "$out/$role/${n#*/}" "$n.c"
        case "$role" in
          rx) "$ARM" "$@" -lcrypto ;;
          tx) "$TOOL" "$@" -I"$SYS/include" -L"$SYS/lib" -lcrypto ;;
        esac
    done
    set -- -Wall -Wextra -std=gnu99 -O2 -s -Wl,-z,relro,-z,now -o "$out/$role/d81" direct/direct81.c
    case "$role" in
       rx) "$ARM" "$@" -lcrypto -pthread ;;
       tx) "$TOOL" "$@" -I"$SYS/include" -L"$SYS/lib" -lcrypto -pthread ;;
    esac
    cp direct/group.sh display/signal.sh ../run.sh "$out/$role"
done
"$ARM" -std=c99 -Os -s -I"$B/staging/usr/include/freetype2" display/osd80.c -o "$out/rx/osd80" -lfreetype
"$ARM" -std=c99 -Os -s display/deprobe.c -o "$out/rx/deprobe" -lrt
"$ARM" -Os -s display/checkstrip.c -o "$out/rx/checkstrip"
LIVE_DIRECT=1 sh rx-jitter/build.sh "$B" "$PWD/rx-jitter/player.cpp" "$out/rx/dsmedia"
if test "${RX_ONLY:-0}" = 0 && test "${SKIP_GO:-0}" != 1; then
    (cd dslink && go test ./cmd/livefeed ./fixture ./proto &&
     GOOS=linux GOARCH=arm64 CGO_ENABLED=0 go build -trimpath -ldflags="-s -w" -o "$out/tx/livefeed" ./cmd/livefeed)
fi
echo "$out"
