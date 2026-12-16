#!/bin/bash
# Build public D320 Qt/receiver/discovery sources only; no board or identity access.
set -euo pipefail
fail() { echo "ERROR: $*" >&2; exit 1; }
if [ "$#" -ne 2 ]; then
    echo "Usage: HOST_DIR=... ALLPLAY_SRC=... bash $0 SOURCE_ROOT NEW_OUTPUT_DIR" >&2
    exit 2
fi
: "${HOST_DIR:?matching Buildroot host directory required}"
: "${ALLPLAY_SRC:?AllPlay Git checkout required}"
jobs=${JOBS:-2}
case "$jobs" in ''|*[!0-9]*|0) fail 'JOBS must be a positive integer' ;; esac
for tool in git realpath python3 make tar sha256sum tee cp mkdir; do
    command -v "$tool" >/dev/null || fail "Missing host tool: $tool"
done
src=$(realpath -e "$1")
out=$(realpath -m "$2")
export HOST_DIR
HOST_DIR=$(realpath -e "$HOST_DIR")
upstream=$(realpath -e "$ALLPLAY_SRC")
test ! -e "$out" && test ! -L "$out" || fail 'Use a new output directory'
for input in "$src" "$HOST_DIR" "$upstream"; do
    case "$out/" in "$input/"*) fail 'Output must be outside all input directories' ;; esac
done
# wireless/build.sh expands compiler flags as words; paths with whitespace
# cannot be passed through that existing adapter reliably.
case "$out$HOST_DIR" in *[[:space:]]*) fail 'Output and HOST_DIR paths must not contain whitespace' ;; esac
pinned=9086b0d52c22e3cde3ff8e80872d9fba4590fb71
test "$(git -C "$upstream" rev-parse HEAD)" = "$pinned" || fail "ALLPLAY_SRC must be at $pinned"
test "$(realpath -e "$(git -C "$upstream" rev-parse --show-toplevel)")" = "$upstream" || fail 'ALLPLAY_SRC must identify the Git checkout root'
for dir in core platform host tools; do
    git -C "$upstream" cat-file -e "$pinned:$dir" || fail "Missing pinned upstream directory: $dir"
done
for tool in arm-linux-gnueabi-gcc arm-linux-gnueabi-g++ arm-linux-gnueabi-ar qmake; do
    test -x "$HOST_DIR/bin/$tool" || fail "Missing Buildroot tool: $tool"
done
sys="$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/usr"
for header in sdk_player/AWStreamPlayer.h alsa/asoundlib.h neaacdec.h opus/opus.h \
    openssl/evp.h bluetooth/bluetooth.h dbus-1.0/dbus/dbus.h qt5/QtWidgets/QWidget; do
    test -f "$sys/include/$header" || fail "Missing sysroot header: $header"
done
test -f "$sys/lib/dbus-1.0/include/dbus/dbus-arch-deps.h" || fail 'Missing dbus architecture headers'
for lib in sdk_player sdk_base asound faad opus crypto bluetooth dbus-1 Qt5Widgets Qt5Network Qt5Gui Qt5Core; do
    test -e "$sys/lib/lib$lib.so" || fail "Missing sysroot link library: lib$lib.so"
done
for lib in libfaad.so.2 libopus.so.0; do
    test -f "$sys/lib/$lib" || fail "Missing runtime library: $lib"
done
adapter_rel=overlay/buildroot/buildroot-201902/board/m238hvn03-lvds
inputs=(projection-output.h wireless/build.sh wireless/adapt-allplay.py wireless/audio-output.h wireless/h264-config.h wireless/receiver-lifecycle.h
    wireless/discover.c
    wireless/iap-check.cpp wireless/linktest.c wireless/mdns.cpp wireless/receiver.cpp wireless/tinyfs.h
    wireless/tests/h264-config-test.cpp
    wireless/tests/receiver-lifecycle-test.cpp
    cockpit/drive.cpp cockpit/drive.pro cockpit/alpine.png cockpit/DriveSC.ttf cockpit/Clock.ttf cockpit/OFL.txt)
for file in "${inputs[@]}"; do
    test -f "$src/$adapter_rel/$file" || fail "Missing adapter input: $file"
done

mkdir -p "$(dirname "$out")"
mkdir "$out"
mkdir "$out/upstream" "$out/adapter" "$out/qt" "$out/discover"
# Never build upstream worktree modifications or copy untracked private files.
git -C "$upstream" archive "$pinned" core platform host tools > "$out/allplay-source.tar"
tar -xf "$out/allplay-source.tar" -C "$out/upstream"
for file in "${inputs[@]}"; do
    mkdir -p "$out/adapter/$(dirname "$file")"
    cp -- "$src/$adapter_rel/$file" "$out/adapter/$file"
done
git -C "$upstream" status --porcelain=v1 > "$out/allplay-worktree-status.txt"
if git -C "$src" rev-parse --show-toplevel >/dev/null 2>&1; then
    git -C "$src" rev-parse HEAD > "$out/adapter-revision.txt"
    git -C "$src" status --porcelain=v1 -- "$adapter_rel" > "$out/adapter-worktree-status.txt"
else
    printf '%s\n' 'Source archive: no Git revision available; use source-SHA256SUMS.' > "$out/adapter-revision.txt"
fi
(
    cd "$out"
    sha256sum allplay-source.tar
    for file in "${inputs[@]}"; do sha256sum "adapter/$file"; done
) > "$out/source-SHA256SUMS"
{
    printf 'AllPlay commit: %s\nHOST_DIR: %s\n' "$pinned" "$HOST_DIR"
    "$HOST_DIR/bin/arm-linux-gnueabi-g++" --version
    "$HOST_DIR/bin/qmake" -query
    sha256sum "$sys/lib/libfaad.so.2" "$sys/lib/libopus.so.0"
} > "$out/toolchain.txt"

# This builds every upstream receiver object, not just the changed adapter.
bash "$out/adapter/wireless/build.sh" "$out/upstream" "$out/wireless" 2>&1 | tee "$out/wireless-build.log"
# Keep discovery paired with the receiver's terminal-state lifecycle. The seed
# image's older discovery service must not silently survive an application build.
"$HOST_DIR/bin/arm-linux-gnueabi-gcc" -Os -Wall -Wextra -Werror -s \
    "$out/adapter/wireless/discover.c" \
    -I"$sys/include/dbus-1.0" -I"$sys/lib/dbus-1.0/include" \
    -ldbus-1 -o "$out/discover/t113-discover" 2>&1 | tee "$out/discover-build.log"
(
    cd "$out/qt"
    "$HOST_DIR/bin/qmake" ../adapter/cockpit/drive.pro
    make -j"$jobs"
) 2>&1 | tee "$out/qt-build.log"

python3 - "$out/qt/m238-drive" "$out/wireless/t113-wireless" "$out/discover/t113-discover" <<'PY'
from pathlib import Path
import struct
import sys
for filename in sys.argv[1:]:
    data = Path(filename).read_bytes()[:20]
    if len(data) != 20 or data[:6] != b'\x7fELF\x01\x01' or struct.unpack_from('<H', data, 18)[0] != 40:
        raise SystemExit('Expected ARM32 little-endian application: ' + filename)
PY
(
    cd "$out"
    sha256sum qt/m238-drive wireless/t113-wireless discover/t113-discover \
        wireless/runtime-lib/libfaad.so.2 wireless/runtime-lib/libopus.so.0
) > "$out/app-SHA256SUMS"
{
    printf 'export DRIVE_BINARY=%q\n' "$out/qt/m238-drive"
    printf 'export RECEIVER_BINARY=%q\n' "$out/wireless/t113-wireless"
    printf 'export DISCOVER_BINARY=%q\n' "$out/discover/t113-discover"
    printf 'export RUNTIME_LIB_DIR=%q\n' "$out/wireless/runtime-lib"
} > "$out/app-paths.env"
cat "$out/app-paths.env"
printf 'Build completed. Source this Bash file before rootfs assembly: %s\n' "$out/app-paths.env"
