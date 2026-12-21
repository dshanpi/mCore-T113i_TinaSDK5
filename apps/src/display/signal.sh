#!/bin/sh
set -eu
umask 077
case "$(uname -m)" in
  armv7l) sub=all_sta; field=signal ;;
  aarch64) sub=signal_poll; field=RSSI ;;
  *) exit 1 ;;
esac
while test -s group.pid && test -S ctrl/wlan0; do
    t=$(cut -d. -f1 /proc/uptime)
    val=$(wpa_cli -p "$PWD/ctrl" -i wlan0 "$sub" 2>/dev/null | awk -F= -v f="$field" '$1==f && $2~/^-[0-9]+$/ {print $2; exit}')
    printf '%s %s\n' "$t" "${val:-0}" >d80.signal.tmp
    mv -f d80.signal.tmp d80.signal
    sleep 1
done
