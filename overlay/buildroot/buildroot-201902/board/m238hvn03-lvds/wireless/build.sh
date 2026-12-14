#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Build against a disposable copy of AllPlay 9086b0d52c22e3cde3ff8e80872d9fba4590fb71.
set -eu
src=$(realpath "$1")
out=$(realpath -m "$2")
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$out"
cp "$here/../projection-output.h" "$out/"
cd "$out"
cp -pr "$src"/{core,platform,host,tools} .
# GCC 7 does not ship C++17 filesystem. Only these two translation units use it.
sed -i 's|<filesystem>|"tinyfs.h"|;s/std::filesystem/tinyfs/g' core/platform/{pairing_store,device_identity}.cpp
# inet_pton into the last 4 bytes alone would bind ::c0a8:3501 instead of a mapped IPv4.
sed -i '/std::string host = bindAddr;/a\            if (host.find(":")==std::string::npos) host="::ffff:"+host;' platform/posix/net_posix.cpp
# Fail closed before sending an empty certificate in diagnostic mode.
sed -i '/log("iAP2 rx=0xaa00 certificate requested");/a\        if (!mfi_) { error_="MFi identity required"; return; }
s/0xAA01 will send an empty certificate.*test only)/stop on certificate request/' core/projection/carplay/iap2/wireless_client.cpp
grep -q 'MFi identity required' core/projection/carplay/iap2/wireless_client.cpp
sys="$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/usr"
export CXX="$HOST_DIR/bin/arm-linux-gnueabi-g++"
export FLAGS="-std=gnu++17 -Wno-psabi -Os -ffunction-sections -fdata-sections -pthread -I. -Icore -Icore/projection/carplay -Iplatform -Ihost -I$here -I$sys/include/dbus-1.0 -I$sys/lib/dbus-1.0/include"
mkdir -p obj
"$HOST_DIR/bin/arm-linux-gnueabi-gcc" -Os -s "$here/linktest.c" -o linktest
files=(core/{common,bplist,platform,crypto,port}/*.cpp core/projection/carplay/{airplay,bt,mfi,iap2}/*.cpp platform/posix/{bt_bluez,net_posix}.cpp host/bt_task.cpp)
printf '%s\n' "${files[@]}" | xargs -P4 -n1 bash -ec 'o=obj/${1//\//_}.o; "$CXX" $FLAGS -c "$1" -o "$o"' _
"$HOST_DIR/bin/arm-linux-gnueabi-ar" rcs libwireless.a obj/*.o
link() {
    "$CXX" $FLAGS -Wl,--gc-sections -s "$@" libwireless.a -lcrypto -lbluetooth -ldbus-1 -latomic
}
link "$here/iap-check.cpp" -o iap-check
link tools/m3_test.cpp -o m3_test
link tools/fake_phone.cpp -o test_sender
link "$here/receiver.cpp" "$here/mdns.cpp" -o t113-wireless -lsdk_player -lsdk_base -lasound
