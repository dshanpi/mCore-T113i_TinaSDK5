#!/bin/bash
set -euo pipefail
cd "$RX_SRC"
root=$1/rootfs
test "$(id -u)" = 0 && test -d "$root" && test -z "$(ls -A "$root")"
tar --numeric-owner -xpf inputs/runtime.tar -C "$root"
# The pinned runtime has unused dhcpcd data directories, without its executable.
test "$(realpath "$root/lib/dhcpcd")" = "$root/lib/dhcpcd"
test "$(realpath "$root/var/db/dhcpcd")" = "$root/var/db/dhcpcd"
rm -rf -- "$root/lib/dhcpcd" "$root/var/db/dhcpcd"
chmod 755 "$root/etc" "$root/etc/init.d"
sh overlay/buildroot/buildroot-201902/board/dskvm-rx/post-build.sh "$root"
chown -R root:root "$root"
# Root-trusted Unix sockets require every ancestor to be protected.
chmod 0755 "$root" "$root/run" "$root/usr" "$root/usr/bin" "$root/usr/sbin" "$root/etc" "$root/etc/init.d"
chmod 1777 "$root/tmp"
python3 -B scripts/audit.py "$root" "$RX_REV" > "$1/audit.json"
"$2/build/bin/mkfs.ubifs" -m 4096 -e 258048 -c 375 -F -x zlib -r "$root" -o "$1/rootfs.ubifs"
