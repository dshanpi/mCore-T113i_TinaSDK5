#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PACKAGE_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
TARGET=${1:-}
CHECKSUMS="$PACKAGE_DIR/meta/overlay.sha256"
SYMLINKS="$PACKAGE_DIR/meta/overlay-symlinks.tsv"

if [ -z "$TARGET" ]; then
	echo "用法: $0 /path/to/T113-tina5v1.2-sdk" >&2
	exit 2
fi

if [ ! -d "$TARGET/.repo" ] || [ ! -e "$TARGET/build.sh" ]; then
	echo "无效的 Tina SDK 目录: $TARGET" >&2
	exit 1
fi

if [ ! -s "$CHECKSUMS" ]; then
	echo "校验清单不存在或为空: $CHECKSUMS" >&2
	exit 1
fi

(cd "$TARGET" && sha256sum -c "$CHECKSUMS")

if [ -s "$SYMLINKS" ]; then
	while IFS="	" read -r path expected; do
		actual=$(readlink "$TARGET/$path" 2>/dev/null || true)
		if [ "$actual" != "$expected" ]; then
			echo "符号链接校验失败: $path -> $actual (应为 $expected)" >&2
			exit 1
		fi
	done < "$SYMLINKS"
fi

echo "overlay 校验通过。"
