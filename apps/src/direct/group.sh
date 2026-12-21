#!/bin/sh
# Foreground, temporary layer-2 link. The caller starts media separately.
set -eu
umask 077
cd "$(dirname "$0")"
base=$(pwd -P)
cfg=/etc/dskvm-raw-lab
supplicant=/usr/lib/dskvm-presence/presence-wpa
case $(uname -m) in
    aarch64) init=/etc/init.d/dskvm-presence; role=TX ;;
    armv7l) init=; supplicant=/usr/sbin/wpa_supplicant; role=RX ;;
    *) exit 2 ;;
esac
test "$(id -u)" = 0
ls -nd . | awk '$1=="drwx------" && $3=="0"{ok=1} END{exit !ok}'
active(){
    test -s group.pid && read -r p <group.pid &&
    case "$p" in ''|*[!0-9]*|0|1) return 1;; esac &&
    test "$(readlink "/proc/$p/cwd")" = "$base" &&
    tr '\000' ' ' <"/proc/$p/cmdline" | grep -Eq '(^|[ /])group\.sh run( |$)'
}
case ${1:-} in
    stop)
        test -e group.pid || exit 0
        active || exit 1
        kill "$p"
        for i in 1 2 3 4 5 6 7 8 9 10; do
            test -e group.pid || exit 0
            sleep 1
        done
        test ! -e group.pid
        exit ;;
    status)
        if active; then cat group.status
        elif test -s group.status && grep -q '^error ' group.status; then cat group.status
        else echo stopped; fi
        exit ;;
    run) ;;
    *) exit 2 ;;
esac
knob=/proc/sys/net/ipv6/conf/wlan0/disable_ipv6
safe(){
    test -s "$cfg/link.json" &&
    test ! -e /etc/dskvm/enabled && test ! -e /etc/dskvm/link.json &&
    test ! -e /overlay/dskvm/sta.conf && test ! -L /sys/class/net/wlan0/master &&
    { test ! -e "$knob" || test "$(cat "$knob")" = 1; } &&
    addr=$(ip addr show dev wlan0) && ! echo "$addr" | grep -Eq 'inet6? ' &&
    ! pidof dsrx dsplay hostapd ds-direct player58 ftx frx vtx vrx htx hrx >/dev/null 2>&1
}
state(){
    test "$last" != "$1" || return 0
    echo "$1 role=$role mhz=5805" >group.status.tmp
    mv -f group.status.tmp group.status
    last=$1
}
ctl(){ wpa_cli -p "$base/ctrl" -i "$iface" "$@" 2>/dev/null; }
test -x ./direct && test -x "$supplicant" || exit 1
! pidof wpa_supplicant >/dev/null 2>&1 || exit 1
! pidof dsmedia >/dev/null 2>&1 || exit 1
command -v wpa_cli >/dev/null
handoff=0
if pidof proof presence-wpa >/dev/null 2>&1; then
    test "$role" = TX && test -x "$init" && test -s /var/run/dskvm-presence/state &&
      pidof proof >/dev/null && pidof presence-wpa >/dev/null || exit 1
    handoff=1
fi
safe || exit 1
phy=$(cat /sys/class/net/wlan0/phy80211/name)
iw phy "$phy" info | grep '5805 MHz' | grep -E '161.*dBm' | grep -Eiv 'disabled|no IR|passive|radar' >/dev/null || exit 1
test ! -e wpa.conf && test ! -L wpa.conf && test ! -L ctrl || exit 1
mkdir -p ctrl
test ! -e ctrl/wlan0 && test ! -e ctrl/p2p-dev-wlan0 || exit 1
(set -C; echo $$ >group.pid) || exit 1
w=
last=
restart=0
phase=config
cleanup(){
    rc=$?
    trap - EXIT
    trap '' TERM INT HUP
    if test -n "$w"; then
        kill "$w" 2>/dev/null || :
        wait "$w" 2>/dev/null || :
        if safe; then ip link set dev wlan0 down 2>/dev/null || :; fi
        rm -f ctrl/wlan0 ctrl/p2p-dev-wlan0
    fi
    rm -f wpa.conf
    exec 9>&-
    if test "$restart" = 1; then
        trap - TERM INT HUP
        "$init" start >/dev/null 2>&1 || { phase=restore; rc=1; }
    fi
    if test "$rc" = 0; then state stopped; else state "error phase=$phase"; fi
    rm -f group.pid
    exit "$rc"
}
trap cleanup EXIT
trap 'exit 0' TERM INT HUP
state preparing
./direct config >/dev/null 2>&1
grep -qx "device_name=DsKVM-$role" wpa.conf
# Data address from the validated pair profile, not the P2P discovery MAC.
peer=$(sed -n 's/.*"peer":"\([0-9a-f:]*\)".*/\1/p' "$cfg/link.json")
test "${#peer}" = 17
phase=handoff
if test "$handoff" = 1; then
    restart=1
    "$init" stop >/dev/null 2>&1
fi
for i in 1 2 3 4 5 6 7 8; do
    pidof proof presence-wpa >/dev/null 2>&1 || break
    sleep 1
done
if command -v flock >/dev/null; then
    exec 9>>/var/run/dskvm-direct.lock
    for j in 1 2 3 4 5 6; do flock -n 9 && break; sleep 1; done
    flock -n 9
fi
! pidof proof presence-wpa >/dev/null 2>&1 || exit 1
test "$(cat /sys/class/net/wlan0/operstate)" = down
safe || exit 1
phase=supplicant
"$supplicant" -Dnl80211 -i wlan0 -c "$base/wpa.conf" </dev/null >/dev/null 2>&1 &
w=$!
iface=wlan0
for i in 1 2 3 4 5 6; do
    kill -0 "$w"
    if test -S ctrl/wlan0 && test "$(ctl ping)" = PONG; then break; fi
    sleep 1
done
test "$(ctl ping)" = PONG
phase=security
test "$(ctl get_network 0 proto)" = RSN
test "$(ctl get_network 0 key_mgmt)" = WPA-PSK
test "$(ctl get_network 0 pairwise)" = CCMP
if test "$role" = RX; then
    phase=group_add
    if test -S ctrl/p2p-dev-wlan0; then iface=p2p-dev-wlan0; fi
    for freq in 5745 5765 5785 5805; do
        iw phy "$phy" info | grep "$freq MHz" | grep dBm | grep -Eiv 'disabled|no IR|passive|radar|no 80MHz' >/dev/null || exit 1
    done
    test "$(ctl p2p_group_add persistent=0 freq=5805 vht max_oper_chwidth=80)" = OK ||
        test "$(ctl raw P2P_GROUP_ADD persistent=0 freq=5805 vht max_oper_chwidth=80)" = OK || exit 1
    iface=wlan0
fi
state connecting
pending=0
while kill -0 "$w" 2>/dev/null; do
    phase=isolation
    safe || exit 1
    for other in $(pidof wpa_supplicant presence-wpa 2>/dev/null || :); do
        test "$other" = "$w" || exit 1
    done
    phase=status
    s=$(ctl status)
    echo "$s" | grep -q '^wpa_state='
    if echo "$s" | grep -qx 'wpa_state=COMPLETED'; then
        phase=frequency
        echo "$s" | grep -qx 'freq=5805'
        phase=association
        if test "$role" = RX; then
            echo "$s" | grep -qx 'mode=P2P GO'
            if ctl sta "$peer" | grep -q '^flags=.*\[AUTHORIZED\]'; then
                state connected
            else
                state listening
            fi
        else
            echo "$s" | grep -qx "bssid=$peer"
            echo "$s" | grep -qx 'pairwise_cipher=CCMP'
            echo "$s" | grep -qx 'key_mgmt=WPA2-PSK'
            state connected
        fi
        pending=0
    else
        state connecting
        pending=$((pending+1))
        if test "$role" = RX && test "$pending" -gt 12; then exit 1; fi
    fi
    sleep 1
done
phase=exited
exit 1
