#!/bin/sh
# Replay the release and optional patches without touching the current index or checkout.
set -eu
cd "$(dirname "$0")/.."
base=bf5d11a24b29222221d1467421c434b13264bd9d
(cd patches && sha256sum -c SHA256SUMS)
if ! git cat-file -e "$base^{tree}" 2>/dev/null; then
    echo "Missing Qt5 base $base. Fetch feature/mcore-t113i-512m-qt5 first." >&2
    exit 1
fi
work=$(mktemp -d)
trap 'rm -f -- "$work/index" "$work/index.lock"; rmdir -- "$work"' EXIT
export GIT_INDEX_FILE="$work/index"
git read-tree "$base"
compare_tree() {
    expected=$(awk -F '\t' -v n="$1" '$1==n {print $2}' patches/trees.tsv)
    actual=$(git write-tree)
    if [ "$actual" != "$expected" ]; then
        echo "Unexpected tree for $1: $actual (expected $expected)" >&2
        exit 1
    fi
    echo "$1 OK  $actual"
}
apply_one() {
    git apply --cached --check "patches/$1"
    git apply --cached "patches/$1"
    compare_tree "$1"
}
compare_tree base
while IFS= read -r patch; do
    apply_one "$patch"
done < patches/series
# The packaging commit changes only documentation, scripts for validation and patch files.
git diff --cached --exit-code 0c418a6 -- overlay/ meta/overlay-files.tsv meta/overlay.sha256 meta/overlay-symlinks.tsv scripts/projection_bridge.py scripts/test_projection.py
apply_one optional/0005-projection-1080p60.patch
