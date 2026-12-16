#!/bin/bash
# Build only in a new staging directory, using the archived clean R6 rootfs.
set -euo pipefail
archive=$(realpath "${1:?clean rootfs tar required}")
out=$(realpath -m "${2:?new output directory required}")
here=$(cd "$(dirname "$0")" && pwd)
: "${CC:?ARM compiler required}" "${MKFS_UBIFS:?mkfs.ubifs required}"
test "$(id -u)" = 0 || { echo 'Root privileges required to restore file ownership'; exit 1; }
test ! -e "$out" || { echo 'Use a new output directory'; exit 1; }
mkdir -p "$out/rootfs"
root="$out/rootfs"
tar --numeric-owner -xpf "$archive" -C "$root"
test -x "$root/bin/busybox"
for forbidden in etc/t113-mfi etc/t113-pairing var/lib/bluetooth root/.ssh root/.ash_history root/.bash_history; do
    test ! -e "$root/$forbidden" || { echo "Private runtime state found: $forbidden"; exit 1; }
done
# The test image uses native DSI and a framebuffer touch diagnostic program.
rm -f "$root/etc/init.d/S32lt9611" "$root/etc/init.d/S98test-mode" \
      "$root/etc/init.d/S99m238lvds" "$root/etc/t113-test-mode" \
      "$root/etc/t113-demo-mode"
# Radio and media initialization is not needed for the panel test profile.
rm -f "$root/etc/init.d/S35aic8800" "$root/etc/init.d/S25cedar_dev" \
      "$root/etc/init.d/S47testplus-audio"
"$CC" -O2 -Wall -Wextra -Werror -std=gnu99 "$here/d320-fb-test.c" -o "$root/usr/bin/d320-fb-test"
install -m 0755 "$here/S99d320-test" "$root/etc/init.d/S99d320-test"
printf '%s\n' t113i-d320-test > "$root/etc/hostname"
cat >"$root/etc/t113-test-release" <<EOF
T113i TEST PLUS V1.1 / D320FPC2403 display and touch test R1
Target: 512 MiB DRAM / W25N02KV 256 MiB SPI NAND
Display: native 1024x768 DSI 4 lane RGB888, timing defined by the matching kernel DTB
Touch: GT9xx on TWI2 at 0x5d, PB10 interrupt, PE17 reset
Panel reset: PD19; backlight: PB11/PWM2
Source: ${T113_SOURCE_REVISION:-development snapshot, see build manifest}
Startup: framebuffer patterns and real touch events; UART0 115200 8N1
No device identities or pairing state included.
EOF
chown root:root "$root/usr/bin/d320-fb-test" "$root/etc/init.d/S99d320-test" \
                "$root/etc/hostname" "$root/etc/t113-test-release"
"$MKFS_UBIFS" -m 4096 -e 258048 -c 375 -F -x zlib -r "$root" -o "$out/rootfs.ubifs"
test "$(stat -c%s "$out/rootfs.ubifs")" -lt $((375*258048))
sha256sum "$out/rootfs.ubifs" "$root/usr/bin/d320-fb-test"
