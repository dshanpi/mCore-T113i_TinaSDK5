#!/bin/bash
# Clean D320 CarPlay staging only. No device access or identity provisioning.
set -euo pipefail
if [ "$#" -ne 2 ]; then
    echo "Usage: MKFS_UBIFS=... KERNEL_OUT=... DRIVE_BINARY=... RECEIVER_BINARY=... DISCOVER_BINARY=... bash $0 CLEAN_R6_TAR NEW_OUTPUT_DIR" >&2
    exit 2
fi
fail() { echo "ERROR: $*" >&2; exit 1; }
: "${MKFS_UBIFS:?mkfs.ubifs required}" "${KERNEL_OUT:?matching kernel output required}"
: "${DRIVE_BINARY:?D320 Qt launcher binary required}" "${RECEIVER_BINARY:?D320 receiver binary required}"
: "${DISCOVER_BINARY:?matching discovery binary required; seed fallback is forbidden}"
test "$(id -u)" = 0 || fail 'Root privileges required to restore file ownership'
for tool in python3 depmod readelf sha256sum realpath tar install; do
    command -v "$tool" >/dev/null || fail "Missing host tool: $tool"
done
archive=$(realpath -e "$1")
out=$(realpath -m "$2")
kout=$(realpath -e "$KERNEL_OUT")
drive=$(realpath -e "$DRIVE_BINARY")
receiver=$(realpath -e "$RECEIVER_BINARY")
discover=$(realpath -e "$DISCOVER_BINARY")
module_strip=${MODULE_STRIP:-}
if [ -n "$module_strip" ]; then
    module_strip=$(command -v "$module_strip") || fail 'MODULE_STRIP must name an executable cross-strip tool'
fi
runtime_lib_dir=${RUNTIME_LIB_DIR:-}
if [ -n "$runtime_lib_dir" ]; then
    runtime_lib_dir=$(realpath -e "$runtime_lib_dir")
    test -d "$runtime_lib_dir" || fail 'RUNTIME_LIB_DIR must be a directory'
fi
test ! -e "$out" && test ! -L "$out" || fail 'Use a new output directory'
test -x "$MKFS_UBIFS" || fail 'mkfs.ubifs is not executable'
seed_sha=82dd30fc998c416febc99079bcb48683e3d42d9e58b376571ebea53812046db6
printf '%s  %s\n' "$seed_sha" "$archive" | sha256sum -c -
for input in include/config/kernel.release modules.order modules.builtin modules.builtin.modinfo .config; do
    test -f "$kout/$input" || fail "Missing matching kernel artifact: $input"
done
release=$(cat "$kout/include/config/kernel.release")
case "$release" in ''|*[!0-9A-Za-z._+-]*) fail 'Invalid kernel release' ;; esac

# Reject non-ARM application inputs before creating a staging directory.
python3 - "$drive" "$receiver" "$discover" <<'PY'
from pathlib import Path
import struct
import sys
for name in sys.argv[1:]:
    data = Path(name).read_bytes()[:20]
    if len(data) != 20 or data[:6] != b'\x7fELF\x01\x01' or struct.unpack_from('<H', data, 18)[0] != 40:
        raise SystemExit('Expected an ARM32 little-endian ELF application: ' + name)
PY

mkdir -p "$(dirname "$out")"
mkdir "$out"
mkdir "$out/rootfs"
root="$out/rootfs"
tar --numeric-owner -xpf "$archive" -C "$root"
test -x "$root/bin/busybox" || fail 'Seed lacks BusyBox'
for forbidden in etc/t113-mfi etc/t113-pairing var/lib/bluetooth root/.ssh root/.ash_history root/.bash_history; do
    test ! -e "$root/$forbidden" && test ! -L "$root/$forbidden" || fail "Private runtime state found: $forbidden"
done

# Keep these seed services intact: radio, VE, analog audio, AP and Qt launcher.
for service in S35aic8800 S25cedar_dev S47testplus-audio S98test-mode S99m238lvds; do
    test -x "$root/etc/init.d/$service" || fail "Missing R6 service: $service"
done
test -f "$root/etc/t113-demo-mode" || fail 'Seed lacks the CarPlay demo opt-in marker'
rm -f -- "$root/etc/init.d/S32lt9611" "$root/etc/init.d/S99d320-test" \
    "$root/usr/bin/d320-fb-test" "$root/etc/t113-test-mode"
test ! -e "$root/etc/init.d/S32lt9611" && test ! -L "$root/etc/init.d/S32lt9611"
test ! -e "$root/etc/init.d/S99d320-test" && test ! -L "$root/etc/init.d/S99d320-test"

# R6's modules are 5.4.61+, while the isolated D320 kernel is 5.4.61.
# Replace the complete module set, including dependency metadata. Keep flat
# paths because the preserved S35aic8800 first uses /lib/modules/$release/*.ko.
python3 - "$root" "$kout" "$release" "$out" "$module_strip" <<'PY'
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

root, kout, release, out = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4])
strip = sys.argv[5]
def module_vermagic(path):
    # Host kmod may resolve md5/sha1_generic as HOST built-ins even when passed
    # an explicit foreign .ko path. Read this ARM ELF's own .modinfo instead.
    with path.open('rb') as stream:
        header = stream.read(20)
    if len(header) != 20 or header[:6] != b'\x7fELF\x01\x01' or struct.unpack_from('<H', header, 18)[0] != 40:
        raise SystemExit('Expected an ARM32 little-endian module: ' + str(path))
    info = subprocess.check_output(['readelf', '-W', '-p', '.modinfo', str(path)],
                                   text=True, env=dict(os.environ, LC_ALL='C'))
    values = re.findall(r'^\s*\[\s*[0-9a-fA-F]+\]\s+vermagic=(.*)$', info, re.MULTILINE)
    if len(values) != 1 or not values[0].strip():
        raise SystemExit('Module has missing or ambiguous ELF vermagic: ' + str(path))
    return values[0].strip()

modules = []
names = set()
for line in (kout / 'modules.order').read_text().splitlines():
    relative = Path(line.strip())
    source = (kout / relative).resolve()
    if relative.is_absolute() or '..' in relative.parts or kout not in source.parents:
        raise SystemExit('Unsafe module path in modules.order')
    if source.suffix != '.ko' or not source.is_file() or source.name in names:
        raise SystemExit('Missing module or duplicate flat filename: ' + str(relative))
    vermagic = module_vermagic(source)
    if vermagic.split()[0] != release:
        raise SystemExit('Module vermagic does not match kernel.release: ' + str(relative))
    names.add(source.name)
    modules.append((source, vermagic))
required = {'aic8800_bsp.ko', 'aic8800_fdrv.ko', 'aic8800_btlpm.ko'}
if not required <= names:
    raise SystemExit('Matching AIC modules are required for the CarPlay profile')
target = root / 'lib/modules'
if target.resolve() != target or target.is_symlink():
    raise SystemExit('Unexpected module directory symlink in seed')
if target.exists():
    shutil.rmtree(target)
target = target / release
target.mkdir(parents=True)
report = {'kernel_release': release, 'strip_debug': bool(strip), 'modules': {}}
for source, vermagic in modules:
    installed = target / source.name
    shutil.copyfile(source, installed)
    installed.chmod(0o644)
    if strip:
        subprocess.run([strip, '--strip-debug', str(installed)], check=True)
        if module_vermagic(installed) != vermagic:
            raise SystemExit('Module vermagic changed after stripping: ' + source.name)
    report['modules'][source.name] = {
        'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
        'installed_sha256': hashlib.sha256(installed.read_bytes()).hexdigest(),
        'source_bytes': source.stat().st_size, 'installed_bytes': installed.stat().st_size,
        'vermagic': vermagic}
for name in ('modules.builtin', 'modules.builtin.modinfo'):
    shutil.copyfile(kout / name, target / name)
(target / 'modules.order').write_text(''.join(source.name + '\n' for source, _ in modules))
(out / 'module-install.json').write_text(json.dumps(report, indent=2) + '\n')
PY
depmod -b "$root" -a "$release"

# build.sh ships these libraries next to t113-wireless in runtime-lib/.
# Without an explicit override, require that exact pair to match the seed.
# With RUNTIME_LIB_DIR, install the caller-selected pair and record its hashes.
python3 - "$root" "$receiver" "$runtime_lib_dir" "$out" <<'PY'
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

root, receiver, override, out = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4])
source_dir = Path(override) if override else receiver.parent / 'runtime-lib'
env = dict(os.environ, LC_ALL='C')
def dynamic(path):
    return subprocess.check_output(['readelf', '-d', str(path)], text=True, env=env)
needed = set(re.findall(r'Shared library: \[([^\]]+)\]', dynamic(receiver)))
libraries = ('libfaad.so.2', 'libopus.so.0')
if not set(libraries) <= needed:
    raise SystemExit('Receiver must declare both faad/opus shared dependencies for this profile')
report = {'mode': 'explicit_runtime_lib_dir' if override else 'matched_seed', 'libraries': {}}
pending = []
for name in libraries:
    source, installed = source_dir / name, root / 'usr/lib' / name
    if not source.is_file():
        raise SystemExit('Missing receiver build runtime library: ' + str(source) + '; set RUNTIME_LIB_DIR to its paired runtime-lib directory')
    data = source.read_bytes()
    if len(data) < 20 or data[:6] != b'\x7fELF\x01\x01' or struct.unpack_from('<H', data, 18)[0] != 40:
        raise SystemExit('Runtime library is not ARM32 little-endian ELF: ' + name)
    if re.findall(r'Library soname: \[([^\]]+)\]', dynamic(source)) != [name]:
        raise SystemExit('Unexpected runtime library SONAME: ' + name)
    source_sha = hashlib.sha256(data).hexdigest()
    seed_sha = hashlib.sha256(installed.read_bytes()).hexdigest()
    if not override and source_sha != seed_sha:
        raise SystemExit('Receiver library differs from seed: ' + name + '; explicitly set RUNTIME_LIB_DIR to install the new build pair')
    pending.append((name, source, installed, source_sha, seed_sha))
for name, source, installed, source_sha, seed_sha in pending:
    if override:
        if installed.is_symlink():
            installed.unlink()
        shutil.copyfile(source, installed)
        installed.chmod(0o644)
    report['libraries'][name] = {'source_sha256': source_sha, 'seed_sha256': seed_sha,
                                'installed_sha256': hashlib.sha256(installed.read_bytes()).hexdigest()}
(out / 'runtime-libraries.json').write_text(json.dumps(report, indent=2) + '\n')
PY
# Install all three explicit applications as one recorded set. In particular,
# discovery must be rebuilt alongside the receiver; never retain R6's service.
python3 - "$root" "$drive" "$receiver" "$discover" "$out" <<'PY'
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

root, drive, receiver, discover, out = map(Path, sys.argv[1:])
sources = {'m238-drive': drive, 't113-wireless': receiver, 't113-discover': discover}
env = dict(os.environ, LC_ALL='C')
needed = re.findall(r'Shared library: \[([^\]]+)\]',
                    subprocess.check_output(['readelf', '-d', str(discover)], text=True, env=env))
if 'libdbus-1.so.3' not in needed:
    raise SystemExit('Discovery must declare its libdbus-1.so.3 dependency')
if not any((root / directory / 'libdbus-1.so.3').is_file() for directory in ('lib', 'usr/lib')):
    raise SystemExit('Seed lacks the discovery libdbus-1.so.3 runtime')

report = {'mode': 'explicit_application_inputs', 'applications': {}}
pending = []
for name, source in sources.items():
    installed = root / 'usr/bin' / name
    if installed.is_symlink() or not installed.is_file():
        raise SystemExit('Expected a regular seed application: ' + str(installed))
    source_sha = hashlib.sha256(source.read_bytes()).hexdigest()
    seed_sha = hashlib.sha256(installed.read_bytes()).hexdigest()
    if name == 't113-discover' and source_sha == seed_sha:
        raise SystemExit('DISCOVER_BINARY is the unchanged R6 seed service; build the matching discovery source')
    pending.append((name, source, installed, source_sha, seed_sha))
for name, source, installed, source_sha, seed_sha in pending:
    shutil.copyfile(source, installed)
    installed.chmod(0o755)
    installed_sha = hashlib.sha256(installed.read_bytes()).hexdigest()
    if installed_sha != source_sha:
        raise SystemExit('Application changed during installation: ' + name)
    report['applications'][name] = {
        'source_sha256': source_sha, 'seed_sha256': seed_sha,
        'installed_sha256': installed_sha, 'installed_bytes': installed.stat().st_size}
(out / 'application-install.json').write_text(json.dumps(report, indent=2) + '\n')
PY
printf '%s\n' t113i-d320-carplay > "$root/etc/hostname"
# Change stale descriptive text only; preserve the launcher's startup logic.
sed -i 's/TEST PLUS HDMI framebuffer/TEST PLUS D320 DSI framebuffer/; s/Dshan Drive on HDMI fb0/Dshan Drive on D320 DSI fb0/' \
    "$root/etc/init.d/S99m238lvds"
cat > "$root/etc/t113-test-release" <<EOF
T113i TEST PLUS V1.1 / D320FPC2403 CarPlay demo ${T113_RELEASE_NAME:-development snapshot}
Target: 512 MiB DRAM / W25N02KV 256 MiB SPI NAND
Display: native 1024x768 DSI 4 lane RGB888; ${T113_DISPLAY_TIMING:-see matching kernel DTB and build manifest}
Touch: GT9xx on TWI2 at 0x5d, PB10 interrupt, PE17 reset
Panel reset: PD19; backlight: PB11/PWM2
Kernel modules: $release, installed from the matching kernel build
Source: ${T113_SOURCE_REVISION:-development snapshot, see build manifest}
Startup: Wi-Fi/Bluetooth, analog audio, AP and Qt CarPlay launcher; UART0 115200 8N1
No device identities or pairing state included; provision separately on the test device.
EOF
chown root:root "$root/usr/bin/m238-drive" "$root/usr/bin/t113-wireless" "$root/usr/bin/t113-discover" \
    "$root/etc/hostname" "$root/etc/t113-test-release" "$root/etc/init.d/S99m238lvds"
(
    cd "$root"
    sha256sum usr/bin/m238-drive usr/bin/t113-wireless usr/bin/t113-discover usr/lib/libfaad.so.2 usr/lib/libopus.so.0 \
        etc/init.d/S35aic8800 etc/init.d/S25cedar_dev etc/init.d/S47testplus-audio \
        etc/init.d/S98test-mode etc/init.d/S99m238lvds etc/t113-demo-mode
) > "$out/rootfs-input-SHA256SUMS"
"$MKFS_UBIFS" -m 4096 -e 258048 -c 375 -F -x zlib -r "$root" -o "$out/rootfs.ubifs"
test "$(stat -c%s "$out/rootfs.ubifs")" -lt $((375*258048)) || fail 'UBIFS exceeds the R6 rootfs volume'
sha256sum "$out/rootfs.ubifs"
printf '%s\n' 'Clean D320 CarPlay rootfs created; no identities restored and no hardware accessed.'
