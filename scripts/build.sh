#!/bin/bash
# Run as the developer. No root privileges or board required.
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
cd "$src"
export SDK=$(realpath -e "${SDK:?Tina SDK required}")
export B=$SDK/out/t113_i/dshanpi_mcorew/buildroot/buildroot
out=$(realpath -m "${1:?new output directory required}")
test ! -e "$out"
test -x "$B/host/bin/arm-linux-gnueabi-g++"
sha256sum --quiet -c inputs.sha256
(cd overlay && sha256sum --quiet -c ../meta/overlay.sha256)
sha256sum --quiet -c meta/receiver.sha256
if [ -f SDK-PAIRING.json ]; then
    rev=$(python3 -c 'import json; print(json.load(open("SDK-PAIRING.json"))["source_commit"])')
else
    rev=$(git rev-parse HEAD)
    git diff --quiet HEAD -- app apps scripts overlay tests meta inputs.sha256
fi
[[ $rev =~ ^[0-9a-f]{40}$ ]]
mkdir -p "$out/bin" "$out/rootfs"
export TMPDIR=$out
bash scripts/build-apps.sh "$out/bin"
fakeroot env RX_SRC="$src" RX_BIN="$out/bin" RX_REV="$rev" TMPDIR="$out" bash scripts/stage.sh "$out" "$SDK"
python3 -B scripts/pack.py "$src" "$SDK" "$out"
