#!/bin/sh
# Usage: sh build.sh BUILDROOT_OUT R1_PLAYER_CPP NEW_BINARY
set -eu
[ "$#" = 3 ] || { echo "usage: sh build.sh BUILDROOT_OUT R1_PLAYER_CPP NEW_BINARY" >&2; exit 2; }
[ ! -e "$3" ] && [ ! -L "$3" ] || { echo "output exists" >&2; exit 1; }
src=$(cd "$(dirname "$0")" && pwd)
umask 077
tmp=$(mktemp -d)
trap 'rm -f "$tmp/player.cpp" "$tmp/pcm_queue.hpp" "$tmp/dsmedia"; rmdir "$tmp"' EXIT
python3 -B "$src/generate.py" "$2" "$tmp"
if [ "${LIVE_DIRECT:-0}" = 1 ]; then
    python3 -B "$src/live.py" "$tmp/player.cpp"
fi
"$1/host/bin/arm-linux-gnueabi-g++" -std=c++14 -Os -Wall -Wextra -Werror -s \
    -Wl,-z,relro,-z,now -I"$src" "$tmp/player.cpp" -o "$tmp/dsmedia" \
    -lsdk_player -lsdk_base -lasound -lopus -pthread
cp "$tmp/dsmedia" "$3"
sha256sum "$3"
