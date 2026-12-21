#!/usr/bin/env bash
# Run on Linux with bubblewrap, user namespaces, Python 3 and qemu-arm-static.
# No binfmt installation, host networking, device access or writable image mount.
set -euo pipefail
export LC_ALL=C
ulimit -c 0
fail() { printf 'smoke: %s\n' "$*" >&2; exit 1; }
[[ $# == 2 ]] || fail "usage: bash tests/smoke.sh OUTPUT_DIR PATH_TO_QEMU_ARM_STATIC"
root=$(realpath -e -- "$1/rootfs")
qemu=$(realpath -e -- "$2")
[[ $root != / && -x $qemu && -f $qemu ]] || fail "invalid rootfs or static emulator"
for dir in dev proc sys tmp run; do
    [[ -d $root/$dir && ! -L $root/$dir ]] || fail "missing real rootfs/$dir directory"
done
app=/usr/lib/kvm-display
demo=$root/usr/share/dskvm/demo.dsav
[[ -s $demo && -f $demo && $(realpath -e -- "$demo") == "$demo" ]] || fail "missing local demo"
exec </dev/null

# Each invocation gets fresh scratch space. Do not fall back to qemu -L, which
# can resolve missing guest paths on the host and would share its interfaces.
arm() {
    env -i PATH=/usr/bin:/bin LC_ALL=C timeout -k 2s 25s bwrap \
        --unshare-user --uid 0 --gid 0 --unshare-net --unshare-ipc --unshare-pid --unshare-uts \
        --die-with-parent --new-session --cap-drop ALL --ro-bind "$root" / \
        --tmpfs /dev --tmpfs /proc --tmpfs /sys --tmpfs /run --tmpfs /tmp \
        --ro-bind "$qemu" /tmp/qemu-arm-static --chdir /tmp -- \
        /tmp/qemu-arm-static -cpu cortex-a7 -E LD_BIND_NOW=1 "$@"
}

# Match both status and reason. A loader error, signal or timeout must fail the test.
reject() {
    local expected=$1 reason=$2 status=0 log name=$3
    shift 2
    if [[ $name == /bin/sh ]]; then name=$5; fi
    log=$(arm "$@" 2>&1) || status=$?
    if [[ $status != "$expected" || $log != *"$reason"* || ( -z $reason && -n $log ) ]]; then
        printf '%s\n' "$log" >&2
        fail "$name exited $status, expected $expected ($reason)"
    fi
    printf 'PASS  %s rejected (exit %s)\n' "$name" "$status"
}

arm /bin/sh -c 'test ! -e /dev/fb0 && test ! -e /sys/class/net && test ! -e /proc/self'
for file in "$app"/{d81,direct,rf80,dsmedia,osd80,deprobe,checkstrip} \
            /usr/bin/dspanel /usr/sbin/{wpa_supplicant,wpa_cli}; do
    [[ -x $root$file ]] || fail "missing executable $file"
    arm /lib/ld-linux.so.3 --list "$file" >/dev/null || fail "dynamic dependencies for $file"
done
for file in "$app"/{group,run,signal,install-pair}.sh /usr/bin/kvm-display; do
    [[ -s $root$file ]] || fail "missing script $file"
    arm /bin/sh -n "$file" || fail "invalid shell syntax in $file"
done
echo 'PASS  ARM dynamic dependencies and target shell syntax'

# Without binfmt_misc a guest shell cannot exec another ARM program directly.
# These initial checks call only the image's id applet and shell builtins.
cli=(/bin/sh -c '
    id() { /tmp/qemu-arm-static -cpu cortex-a7 /usr/bin/id "$@"; }
    script=$1
    shift
    . "$script"
' --)
[[ $(arm "${cli[@]}" /usr/bin/kvm-display status) == UNPAIRED ]] || fail 'unexpected pairing status'
reject 1 'Receiver not paired' "${cli[@]}" /usr/bin/kvm-display run
reject 1 'expected one absolute path' "${cli[@]}" "$app/install-pair.sh"

for tool in wpa_supplicant wpa_cli; do
    version=$(arm "/usr/sbin/$tool" -v)
    [[ $version == "$tool v"* ]] || fail "no version from $tool"
    printf 'PASS  %s\n' "${version%%$'\n'*}"
done
reject 255 "Failed to initialize driver 'nl80211'" /usr/sbin/wpa_supplicant -i wlan0 -Dnl80211 -C /tmp/ctrl
reject 2 'private pair file required' "$app/d81" rx
reject 2 'private pair file required' "$app/direct" rx
reject 2 'private pair file required' "$app/rf80"
reject 1 '/sys/class/disp/disp/attr/sys' "$app/deprobe" 1
# checkstrip exits silently if the private capture directory is absent.
reject 2 '' "$app/checkstrip"

media=$(arm "$app/dsmedia" --test <"$demo" 2>&1) || fail "$media"
if [[ $media == *"dlopen 'libawwmv3.so' fail"* ]]; then
    echo 'NOTE  CedarX references optional WMV3 plugin absent from the runtime'
fi
[[ $media == *'register h264 decoder success!'* ]] || fail "H.264 plugin did not register: $media"
[[ $media == *'DSAV dry=1 video=120 idr=4 audio_decoded=100 pcm_written=0 gaps=0 skipped=0 audio_errors=0 '* ]] \
    || fail "unexpected dry-run counters: $media"
echo 'PASS  H.264 plugin registered, 120 video records (4 IDR), 100 Opus records decoded'
head -c 24 "$demo" | reject 1 'truncated or idle DSAV stream' "$app/dsmedia" --test

check_ppm() {
    python3 -IB -c '
import hashlib, sys
name, height = sys.argv[1], int(sys.argv[2])
header = ("P6\n1024 %d\n255\n" % height).encode()
data = sys.stdin.buffer.read(len(header) + 1024 * height * 3 + 1)
pixels = data[len(header):]
if not data.startswith(header) or len(pixels) != 1024 * height * 3:
    sys.exit("bad PPM header or length for " + name)
if len(set(pixels[::3])) < 8:
    sys.exit("insufficient contrast in " + name)
print("PASS  %s 1024x%d sha256=%s" % (name, height, hashlib.sha256(data).hexdigest()))
' "$@"
}
arm /usr/bin/dspanel idle --ppm | check_ppm dspanel 768
arm "$app/osd80" --ppm | check_ppm osd80 96
echo 'PASS  isolated ARM user-mode smoke test. Radio, hardware decode, LCD and speakers require the board.'
