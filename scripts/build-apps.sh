#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(realpath "$1")
export PYTHONDONTWRITEBYTECODE=1
RX_ONLY=1 sh apps/src/build.sh >"$out/compile.log" 2>&1 || { tail -40 "$out/compile.log"; exit 1; }
built=$(tail -1 "$out/compile.log")
test -x "$built/rx/d81"
cp -a "$built/rx" "$out/rx"
"$B/host/bin/arm-linux-gnueabi-g++" -std=c++14 -Os -s -Wall -Wextra -Werror \
  -I"$B/staging/usr/include/freetype2" app/panel.cpp -o "$out/dspanel" -lfreetype
python3 -B apps/tools/test_rawpair.py
for flag in AP P2P IEEE80211N IEEE80211AC WPS CTRL_IFACE DRIVER_NL80211; do
    grep -qx "CONFIG_$flag=y" inputs/wpa/config-options.txt
done
for f in "$out"/rx/*.sh apps/tools/install-pair.sh; do sh -n "$f"; done
