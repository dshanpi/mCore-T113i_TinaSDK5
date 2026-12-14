#!/bin/sh
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
target=${1:?target root filesystem required}
"${HOST_DIR:?}/bin/arm-linux-gnueabi-gcc" -O2 -s -Wall -Wextra -Werror \
    "$here/m238-fb-bars.c" -o "$target/usr/bin/m238-fb-bars"
"${HOST_DIR}/bin/arm-linux-gnueabi-g++" -std=c++11 -O2 -s -Wall -Wextra -Werror \
    "$here/projection.cpp" -o "$target/usr/bin/m238-projection" \
    -lsdk_player -lsdk_base -lasound -pthread
