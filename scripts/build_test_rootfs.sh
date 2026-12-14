#!/bin/bash
# Build a certificate-free TEST PLUS diagnostic rootfs from a clean SDK root.
set -euo pipefail
base=$(realpath "${1:?clean SDK rootfs required}")
out=$(realpath -m "${2:?new output directory required}")
wireless=$(realpath "${3:?compiled wireless output required}")
repo=$(cd "$(dirname "$0")/.." && pwd)
app="$repo/overlay/buildroot/buildroot-201902/board/m238hvn03-lvds"
: "${HOST_DIR:?SDK host toolchain required}" "${MKFS_UBIFS:?mkfs.ubifs path required}"
variant=${T113_TEST_VARIANT:-R5-TEST}
case "$variant" in R5-TEST|R6-DEMO) ;; *) echo "Unsupported test profile" >&2; exit 1;; esac
test "$(id -u)" = 0 || { echo "Run in an isolated root build context" >&2; exit 1; }
test -f "$base/bin/busybox"
test ! -e "$out" || { echo "Output must be a new directory" >&2; exit 1; }
case "$out/" in "$base/"*) echo "Output overlaps the base" >&2; exit 1;; esac
mkdir -p "$out/rootfs"
root="$out/rootfs"
cp -a "$base/." "$root/"
# Refuse a device dump rather than accidentally publishing its identities.
for private in etc/t113-mfi etc/t113-pairing var/lib/bluetooth root/.ssh; do
    test ! -e "$root/$private" || { echo "Private path in base: $private" >&2; exit 1; }
done
for state in root/.ash_history root/.bash_history run/t113-wireless; do
    test ! -e "$root/$state" || { echo "Runtime state in base: $state" >&2; exit 1; }
done
cp -a "$app/rootfs-overlay/." "$root/"
T113_WIRELESS_BUILD="$wireless" sh "$app/post-build.sh" "$root"
install -m 0755 "$wireless/m3_test" "$root/usr/bin/t113-protocol-selftest"
install -d "$root/usr/share/t113-test"
python3 - "$root/usr/share/t113-test/channels.wav" <<'PY'
import math, struct, sys, wave
rate=48000
with wave.open(sys.argv[1], 'wb') as out:
    out.setparams((2, 2, rate, 0, 'NONE', ''))
    samples=bytearray()
    for i in range(rate*3):
        channel=0 if i<rate*1.5 else 1
        local=i%(rate*3//2)
        envelope=min(1, local/2400, (rate*3//2-1-local)/2400)
        tone=int(2000*envelope*math.sin(2*math.pi*(440 if channel==0 else 660)*i/rate))
        samples.extend(struct.pack('<hh',tone if channel==0 else 0,tone if channel==1 else 0))
    out.writeframes(samples)
PY
if [ "$variant" = R6-DEMO ]; then
    # The supplied clean root must not silently retain a previous test opt-in.
    test ! -e "$root/etc/t113-test-mode" || { echo "Demo base still enables test ADB" >&2; exit 1; }
    touch "$root/etc/t113-demo-mode"
    autostart='HDMI CarPlay page, analog audio route, 5 GHz AP; ADB disabled by default'
else
    touch "$root/etc/t113-test-mode"
    autostart='HDMI Qt, analog audio route, 5 GHz AP, USB ADB'
fi
cat > "$root/etc/t113-test-release" <<EOF
T113i TEST PLUS HDMI / Wireless CarPlay $variant
Build date: 2026-12-14
Source: ${T113_SOURCE_REVISION:-99c6bec + R5 diagnostic profile}
Target: 512 MiB DRAM / W25N02KV 256 MiB SPI NAND / LT9611
Auto-start: $autostart
Product identity: excluded; provision separately on the local device
EOF
chown -R root:root "$root"
chmod 0755 "$root/etc/init.d/S47testplus-audio" "$root/etc/init.d/S98test-mode" "$root/usr/bin/t113-test"
"$MKFS_UBIFS" -m 4096 -e 258048 -c 375 -F -x zlib -r "$root" -o "$out/rootfs.ubifs"
# Root partition is 380 logical eraseblocks; keep five for filesystem overhead.
test "$(stat -c%s "$out/rootfs.ubifs")" -lt $((375*258048))
sha256sum "$out/rootfs.ubifs"
echo "TEST_ROOTFS_OK"
