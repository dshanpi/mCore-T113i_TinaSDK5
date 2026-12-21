#!/bin/sh
# Install only this board's file. Never activate a radio or replace a pairing.
set +x
set -eu
umask 077
PATH=/usr/sbin:/usr/bin:/sbin:/bin
LC_ALL=C
export PATH LC_ALL
unset CDPATH
# Pass only fixed diagnostics to the caller. No profile data in argv or logs.
exec 3>&2 2>/dev/null
die() { echo "install-pair: $1" >&3; exit 1; }
test "$(id -u)" = 0 || die 'root required'
test "$#" = 1 || die 'expected one absolute path to the local profile'
case "$(uname -m)" in
    armv7l) role=rx ;;
    aarch64) role=tx ;;
    *) die 'unsupported board architecture' ;;
esac

# Walk down from / without following symlinks. A shared ancestor such as
# /tmp is acceptable only when root owns it and the sticky bit is set.
trusted_dir() {
    ls -ldn "$1" | awk '
        NR==1 && $3=="0" && substr($1,1,1)=="d" &&
        ((substr($1,6,1)!="w" && substr($1,9,1)!="w") ||
         substr($1,10,1) ~ /[tT]/) {ok=1}
        END {exit !(ok && NR==1)}'
}
private_dir() {
    ls -ldn "$1" | awk '
        NR==1 && $1=="drwx------" && $3=="0" {ok=1}
        END {exit !(ok && NR==1)}'
}
profile_file() {
    ls -ldn "$1" | awk '
        NR==1 && $1=="-rw-------" && $2==1 && $3=="0" && $5==134 {ok=1}
        END {exit !(ok && NR==1)}'
}

case "$1" in
    *//*|*/../*|*/./*|*/..|*/.|*/) die 'invalid source path' ;;
    /*) name=${1#/} ;;
    *) die 'absolute source path required' ;;
esac
cd /
while test "${name#*/}" != "$name"; do
    component=./${name%%/*}
    trusted_dir "$component" || die 'unsafe source path'
    cd -P "$component" || die 'unavailable source directory'
    name=${name#*/}
done
private_dir . || die 'source directory must be root-owned mode 0700'
profile_file "./$name" || die 'expected a single root-owned 0600 profile'

cfg=/etc/dskvm-raw-lab
trusted_dir /etc || die 'unsafe system directory'
if test ! -e "$cfg" && test ! -L "$cfg"; then
    mkdir "$cfg" || die 'cannot create private directory'
fi
private_dir "$cfg" || die 'destination directory must be root-owned mode 0700'
dest=$cfg/link.json
test ! -e "$dest" && test ! -L "$dest" || die 'pairing already exists'
stage=$cfg/.install-pair
mkdir "$stage" || die 'another or interrupted installation needs review'
cleanup() {
    rm -f "$stage/profile"
    rmdir "$stage"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
cat "./$name" >"$stage/profile" || die 'copy failed'
profile_file "$stage/profile" || die 'invalid staged profile'
test "$(wc -l <"$stage/profile")" -eq 1 || die 'invalid line ending'

# Validate the exact bytes consumed by pair.h, including field order, no
# extra whitespace, one final LF and a distinct unicast peer on wlan0.
awk -F '"' -v role="$role" '
    function mac(s) {
        return length(s)==17 && s!="00:00:00:00:00:00" &&
               s ~ /^[0-9a-f][02468ace]:[0-9a-f][0-9a-f]:[0-9a-f][0-9a-f]:[0-9a-f][0-9a-f]:[0-9a-f][0-9a-f]:[0-9a-f][0-9a-f]$/
    }
    NR==1 {own=tolower($0); next}
    NR==2 {
        peer=$12; key=$16
        expected="{\"interface\":\"wlan0\",\"mode\":\"" role "\",\"peer\":\"" peer "\",\"psk\":\"" key "\"}"
        ok=(NF==17 && length($0)==133 && $0==expected &&
            mac(own) && mac(peer) && own!=peer && length(key)==64 &&
            key ~ /^[0-9a-f]+$/ && key !~ /^0+$/)
    }
    END {exit !(NR==2 && ok)}
' /sys/class/net/wlan0/address "$stage/profile" ||
    die 'profile does not match this board or wlan0 is unavailable'

# link(2) creates a new name atomically and cannot replace an existing file.
ln "$stage/profile" "$dest" || die 'cannot publish new profile'
rm "$stage/profile" || die 'check interrupted installation'
profile_file "$dest" || die 'check installed profile permissions'
echo 'Local profile installed. Wireless pairing has not been verified.'
