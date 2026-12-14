#!/bin/sh
# Install only compiled receiver artifacts into a staged rootfs, never identities.
set -eu
out=$(CDPATH= cd -- "${1:?wireless build output required}" && pwd)
target=$(CDPATH= cd -- "${2:?staged root filesystem required}" && pwd)
for file in t113-wireless runtime-lib/libfaad.so.2 runtime-lib/libopus.so.0; do
    [ -s "$out/$file" ] || { echo "Missing build artifact: $file" >&2; exit 1; }
done
install -d "$target/usr/bin" "$target/usr/lib"
install -m 0755 "$out/t113-wireless" "$target/usr/bin/t113-wireless"
install -m 0644 "$out/runtime-lib/libfaad.so.2" "$target/usr/lib/libfaad.so.2"
install -m 0644 "$out/runtime-lib/libopus.so.0" "$target/usr/lib/libopus.so.0"
