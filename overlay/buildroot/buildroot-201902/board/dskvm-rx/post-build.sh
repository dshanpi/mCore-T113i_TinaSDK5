#!/bin/sh
# Also used for an SDK Buildroot staging tree after building the dedicated applications.
set -eu
root=$(realpath "$1")
test "$root" != / && test -x "$root/bin/busybox"
: "${RX_SRC:?directory containing apps/ and tests/}" "${RX_BIN:?compiled receiver directory}" "${RX_REV:?source commit required}"
base=$(cd "$(dirname "$0")" && pwd)
cp -a "$base/rootfs-overlay/." "$root/"
for file in S41dhcpcd S50dropbear S80dnsmasq S90hostapd S98test-mode S99m238lvds S32lt9611; do
    test ! -e "$root/etc/init.d/$file" || { echo "Conflicting startup: $file"; exit 1; }
done
chmod 755 "$root/etc/init.d/"S* "$root/usr/bin/kvm-display"
install -d -m 700 "$root/etc/dskvm-raw-lab" "$root/usr/lib/kvm-display"
install -d "$root/usr/share/dskvm"
install -m755 "$RX_BIN/dspanel" "$root/usr/bin/"
for f in d81 direct rf80 dsmedia deprobe checkstrip osd80 signal.sh group.sh run.sh; do
    install -m755 "$RX_BIN/rx/$f" "$root/usr/lib/kvm-display/"
done
install -m755 "$RX_SRC/apps/tools/install-pair.sh" "$root/usr/lib/kvm-display/"
install -m755 "$RX_SRC/inputs/wpa/wpa_supplicant" "$RX_SRC/inputs/wpa/wpa_cli" "$root/usr/sbin/"
install -m644 "$RX_SRC/inputs/wpa/COPYING" "$root/usr/share/dskvm/WPA-COPYING"
install -m644 "$RX_SRC/tests/demo.dsav" "$root/usr/share/dskvm/"
echo kvm-display > "$root/etc/hostname"
printf '127.0.0.1 localhost\n127.0.1.1 kvm-display\n' > "$root/etc/hosts"
echo "T113i D320 KVM Display R2 / $RX_REV" > "$root/etc/dskvm-release"
echo "AIC8800D80 SDIO / WPA2-CCMP / P2P GO / 5805 MHz / wpa_supplicant 2.7" >> "$root/etc/dskvm-release"
echo "KVM Display R2  |  D320 1024x768  |  Run kvm-display inspect" > "$root/etc/issue"
(cd "$root" && sha256sum lib/modules/*/aic*.ko lib/firmware/aic8800d80/* > usr/share/dskvm/radio.sha256)
