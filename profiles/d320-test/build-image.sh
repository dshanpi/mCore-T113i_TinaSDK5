#!/bin/bash
# Isolated D320 candidate build. Never writes to the source SDK or a device.
set -euo pipefail

if [ "$#" -ne 4 ]; then
    echo "Usage: bash $0 SDK NEW_BUILD_DIR BASE_R6_IMG CLEAN_ROOTFS_TAR" >&2
    exit 2
fi
fail() { echo "ERROR: $*" >&2; exit 1; }
for tool in realpath git tar python3 make gcc sha256sum nproc tee; do
    command -v "$tool" >/dev/null || fail "Missing host tool: $tool"
done
sdk=$(realpath -e "$1")
work=$(realpath -m "$2")
base=$(realpath -e "$3")
seed=$(realpath -e "$4")
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(cd "$here/../.." && pwd -P)
test -d "$sdk" || fail 'SDK must be a directory'
test -f "$base" && test -f "$seed" || fail 'Image and rootfs seed must be files'
test ! -e "$work" && test ! -L "$work" || fail 'Build directory must not exist'
case "$work/" in
    "$sdk/"*|"$repo/"*) fail 'Build directory must be outside the SDK and source checkout' ;;
esac

kernel_base=b48025609328be3d67e112bdb630ef7128ddfec0
base_sha=2f3d07d7ccc882d3dc64ff09e4f46655ef004eb4cd199e99ddc1182643d1d169
seed_sha=82dd30fc998c416febc99079bcb48683e3d42d9e58b376571ebea53812046db6
printf '%s  %s\n' "$base_sha" "$base" "$seed_sha" "$seed" | sha256sum -c -
git -C "$sdk/kernel/linux-5.4" cat-file -e "$kernel_base^{commit}"

kernel_cross="$sdk/out/toolchain/gcc-linaro-5.3.1-2016.05-x86_64_arm-linux-gnueabi/bin/arm-linux-gnueabi-"
app_cc="$sdk/out/t113_i/dshanpi_mcorew/buildroot/buildroot/host/bin/arm-linux-gnueabi-gcc"
mkfs="$sdk/build/bin/mkfs.ubifs"
packtools="$sdk/tools/pack/pctools/linux"
for executable in "${kernel_cross}gcc" "$app_cc" "$mkfs" \
    "$packtools/eDragonEx/dragon" "$packtools/openssl/dragonsecboot"; do
    test -x "$executable" || fail "Missing executable: $executable"
done
for input in "$packtools/android/mkbootimg" "$here/pack-image.py" \
    "$here/build-rootfs.sh" "$here/d320-fb-test.c" "$here/S99d320-test" \
    "$repo/meta/source-manifest.xml" \
    "$repo/overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts" \
    "$repo/overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/config-5.4"; do
    test -f "$input" || fail "Missing build input: $input"
done
jobs=${JOBS:-$(nproc)}
case "$jobs" in ''|*[!0-9]*) fail 'JOBS must be a positive integer' ;; esac
test "$jobs" -gt 0 || fail 'JOBS must be a positive integer'
if [ "$(id -u)" -ne 0 ]; then
    command -v sudo >/dev/null || fail 'sudo is required only for rootfs ownership restoration'
fi

# mkdir (without -p on the final component) rejects an existing build directory.
mkdir -p "$(dirname "$work")"
mkdir "$work"
mkdir "$work/kernel" "$work/kernel-out" "$work/artifacts" "$work/inputs"
cp -a "$repo/overlay" "$work/overlay"
cp -a "$here" "$work/profile"
cp "$repo/meta/source-manifest.xml" "$work/inputs/source-manifest.xml"
cp "$base" "$work/inputs/base-r6.img"
cp "$seed" "$work/inputs/clean-rootfs.tar"
printf '%s  %s\n' "$base_sha" "$work/inputs/base-r6.img" \
    "$seed_sha" "$work/inputs/clean-rootfs.tar" | sha256sum -c -

revision='source snapshot; no Git metadata'
if [ "$(git -C "$repo" rev-parse --show-toplevel 2>/dev/null || true)" = "$repo" ]; then
    revision=$(git -C "$repo" rev-parse HEAD)
    git -C "$repo" status --porcelain --untracked-files=all -- overlay profiles/d320-test \
        > "$work/artifacts/source-status.txt"
    if [ -s "$work/artifacts/source-status.txt" ]; then
        revision="$revision + uncommitted snapshot; see source-snapshot.json"
    fi
else
    printf '%s\n' 'No checkout Git metadata; exact files recorded in source-snapshot.json.' \
        > "$work/artifacts/source-status.txt"
fi
python3 - "$work" "$revision" "$kernel_base" <<'PY'
import hashlib
import json
import os
from pathlib import Path
import sys

work = Path(sys.argv[1])
files = {}
for directory in ('overlay', 'profile'):
    for path in sorted((work / directory).rglob('*')):
        if path.is_symlink():
            files[str(path.relative_to(work))] = {'symlink': os.readlink(path)}
        elif path.is_file():
            files[str(path.relative_to(work))] = {'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
manifest = {'source_revision': sys.argv[2], 'kernel_base_commit': sys.argv[3], 'files': files}
(work / 'artifacts/source-snapshot.json').write_text(json.dumps(manifest, indent=2) + '\n')
PY

git -C "$sdk/kernel/linux-5.4" archive "$kernel_base" | tar -xf - -C "$work/kernel"
cp -a "$work/overlay/kernel/linux-5.4/." "$work/kernel/"
board="$work/overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4"
cp "$board/config-5.4" "$work/kernel-out/.config"
kmake() {
    make -C "$work/kernel" O="$work/kernel-out" ARCH=arm \
        CROSS_COMPILE="$kernel_cross" "$@"
}
kmake olddefconfig 2>&1 | tee "$work/artifacts/config.log"
kmake -j"$jobs" zImage modules 2>&1 | tee "$work/artifacts/kernel.log"
cp "$work/kernel-out/arch/arm/boot/zImage" "$work/artifacts/zImage"
cp "$work/kernel-out/.config" "$work/artifacts/kernel.config"

gcc -E -nostdinc -I"$work/kernel/arch/arm/boot/dts" \
    -I"$work/kernel/scripts/dtc/include-prefixes" -undef -D__DTS__ \
    -x assembler-with-cpp "$board/board.dts" > "$work/artifacts/board.preprocessed.dts"
"$work/kernel-out/scripts/dtc/dtc" -@ -p 2048 -O dtb \
    -o "$work/artifacts/sunxi.dtb" -b 0 \
    -i "$work/kernel/arch/arm/boot/dts" -i "$work/kernel/scripts/dtc/include-prefixes" \
    "$work/artifacts/board.preprocessed.dts" 2>&1 | tee "$work/artifacts/dtc.log"

build_rootfs() {
    if [ "$(id -u)" = 0 ]; then
        env CC="$app_cc" MKFS_UBIFS="$mkfs" T113_SOURCE_REVISION="$revision" \
            bash "$work/profile/build-rootfs.sh" "$work/inputs/clean-rootfs.tar" "$work/rootfs-build"
    else
        sudo env CC="$app_cc" MKFS_UBIFS="$mkfs" T113_SOURCE_REVISION="$revision" \
            bash "$work/profile/build-rootfs.sh" "$work/inputs/clean-rootfs.tar" "$work/rootfs-build"
    fi
}
build_rootfs 2>&1 | tee "$work/artifacts/rootfs.log"
cp "$work/rootfs-build/rootfs/usr/bin/d320-fb-test" "$work/artifacts/d320-fb-test"
python3 "$work/profile/pack-image.py" --base-image "$work/inputs/base-r6.img" \
    --sdk "$sdk" --output-dir "$work/pack-d320-r1" \
    --image-name T113i_TEST_PLUS_D320_MIPI_R1.img \
    --kernel "$work/artifacts/zImage" \
    --kernel-dtb "$work/artifacts/sunxi.dtb" --uboot-dtb "$work/artifacts/sunxi.dtb" \
    --rootfs "$work/rootfs-build/rootfs.ubifs" --vmlinux "$work/kernel-out/vmlinux" \
    2>&1 | tee "$work/artifacts/pack.log"
(
    cd "$work"
    sha256sum inputs/base-r6.img inputs/clean-rootfs.tar inputs/source-manifest.xml \
        artifacts/source-snapshot.json artifacts/zImage artifacts/sunxi.dtb \
        artifacts/kernel.config artifacts/d320-fb-test rootfs-build/rootfs.ubifs \
        kernel-out/vmlinux pack-d320-r1/T113i_TEST_PLUS_D320_MIPI_R1.img \
        > artifacts/BUILD-SHA256SUMS
)
printf '\nBuild completed: %s\n' "$work/pack-d320-r1/T113i_TEST_PLUS_D320_MIPI_R1.img"
printf '%s\n' 'No device was accessed. Flashing, boot, display and touch validation are separate.'
