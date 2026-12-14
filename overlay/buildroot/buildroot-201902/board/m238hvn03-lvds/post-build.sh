#!/bin/sh
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
target=$(CDPATH= cd -- "${1:?target root filesystem required}" && pwd)
"${HOST_DIR:?}/bin/arm-linux-gnueabi-gcc" -O2 -s -Wall -Wextra -Werror \
    "$here/m238-fb-bars.c" -o "$target/usr/bin/m238-fb-bars"
"${HOST_DIR}/bin/arm-linux-gnueabi-gcc" -std=c99 -O2 -s -Wall -Wextra -Werror \
    "$here/t113-timeout.c" -o "$target/usr/bin/t113-timeout"
"${HOST_DIR}/bin/arm-linux-gnueabi-g++" -std=c++11 -O2 -s -Wall -Wextra -Werror \
    "$here/projection.cpp" -o "$target/usr/bin/m238-projection" \
    -lsdk_player -lsdk_base -lasound -pthread
qt="$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/usr/include/qt5"
cd "$here/cockpit"
"$HOST_DIR/bin/arm-linux-gnueabi-g++" -std=c++14 -fPIC -O2 -s -Wall -Wextra -Werror \
    -isystem "$qt" drive.cpp -o "$target/usr/bin/m238-drive" \
    -lQt5Widgets -lQt5Network -lQt5Gui -lQt5Core -pthread
install -d "$target/usr/share/m238-drive"
for f in alpine.png DriveSC.ttf Clock.ttf OFL.txt; do
    install -m 0644 "$here/cockpit/$f" "$target/usr/share/m238-drive/$f"
done

"$HOST_DIR/bin/arm-linux-gnueabi-gcc" -O2 -s -Wall -Wextra -Werror \
    "$here/lt9611ctl.c" -o "$target/usr/bin/lt9611ctl"
sys="$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/usr"
# The vendor SDK ships this ABI in its toolchain sysroot but a devtmpfs-only
# rootfs omits the runtime library. Qt input discovery/dhcpcd dlopen it.
udev="$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/lib/libudev.so.1"
test -r "$udev" || { echo "SDK libudev.so.1 runtime is missing" >&2; exit 1; }
install -m 0644 "$(readlink -f "$udev")" "$target/usr/lib/libudev.so.1"
"$HOST_DIR/bin/arm-linux-gnueabi-gcc" -Os -Wall -Werror -s "$here/wireless/discover.c" \
    -I"$sys/include/dbus-1.0" -I"$sys/lib/dbus-1.0/include" -ldbus-1 -o "$target/usr/bin/t113-discover"

# Optional, separately built pinned AllPlay receiver. No product identities are
# installed by this hook. Without this variable the base GUI build is unchanged.
if [ -n "${T113_WIRELESS_BUILD:-}" ]; then
    sh "$here/wireless/install.sh" "$T113_WIRELESS_BUILD" "$target"
fi
