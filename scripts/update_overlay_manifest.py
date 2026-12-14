#!/usr/bin/env python3
"""Regenerate overlay manifests from staged Git blobs, preserving Unix modes.

Stage source changes first, run this script, then stage the three manifests.
Using blobs avoids Windows checkout newline/symlink differences.
"""
import hashlib
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent.parent


def git(*args):
    return subprocess.check_output(["git", "-C", str(root), *args])


files, sums, links = [], [], []
for entry in git("ls-files", "--stage", "-z", "overlay").split(b"\0"):
    if not entry:
        continue
    attr, path = entry.split(b"\t", 1)
    mode, oid, stage = attr.decode().split()
    if stage != "0":
        raise SystemExit("Resolve index conflicts before generating manifests")
    name = path.decode("utf-8").removeprefix("overlay/")
    data = git("cat-file", "blob", oid)
    if mode == "120000":
        links.append(f"{name}\t{data.decode('utf-8')}\n")
    else:
        files.append(f"{name}\t{len(data)}\t{mode[-3:]}\n")
        sums.append(f"{hashlib.sha256(data).hexdigest()}  ./{name}\n")
for name, rows in [("overlay-files.tsv", files), ("overlay.sha256", sums),
                   ("overlay-symlinks.tsv", links)]:
    (root / "meta" / name).write_bytes("".join(rows).encode("utf-8"))
print(f"Overlay: {len(files)} regular files, {len(links)} symlinks")
