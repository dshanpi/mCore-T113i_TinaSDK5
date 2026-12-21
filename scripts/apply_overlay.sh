#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PACKAGE_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
TARGET=${1:-}

if [ -z "$TARGET" ]; then
	echo "用法: $0 /path/to/T113-tina5v1.2-sdk" >&2
	exit 2
fi

if [ ! -d "$TARGET/.repo" ] || [ ! -e "$TARGET/build.sh" ]; then
	echo "无效的 Tina SDK 目录: $TARGET" >&2
	exit 1
fi

echo "[1/2] 覆盖 mCore-T113i 差异文件到: $TARGET"
(cd "$PACKAGE_DIR/overlay" && tar -cpf - .) | (cd "$TARGET" && tar -xpf -)

echo "[2/2] 校验覆盖结果"
"$SCRIPT_DIR/verify_overlay.sh" "$TARGET"

echo "完成。未删除目标 SDK 中的任何文件。"
