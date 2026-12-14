#!/usr/bin/env python3
"""Audit the Git index, reporting paths only (never secret contents)."""
import re
import subprocess
import sys
from pathlib import PurePosixPath


def git(*args):
    return subprocess.check_output(["git", *args])


blocked_ext = {".pk8", ".p7b", ".der", ".pem", ".key", ".p12", ".pfx", ".apk", ".img", ".log"}
blocked_dirs = {"t113-mfi", "t113-pairing", "t113-pair", "private", "backups"}
patterns = [
    re.compile(rb"-----BEGIN (?:[A-Z0-9 ]*PRIVATE KEY|CERTIFICATE)-----"),
    re.compile(rb"(?i)Authorization\s*:\s*Bearer\s+[A-Za-z0-9._~+/-]{24,}"),
    re.compile(rb"\bgh[pousr]_[A-Za-z0-9]{30,}\b"),
    re.compile(rb"\bgithub_pat_[A-Za-z0-9_]{30,}\b"),
]
failures = []
entries = git("ls-files", "--stage", "-z").split(b"\0")
count = 0
for entry in entries:
    if not entry:
        continue
    attr, rawpath = entry.split(b"\t", 1)
    mode, oid, stage = attr.split()
    name = rawpath.decode("utf-8")
    path = PurePosixPath(name)
    if stage != b"0":
        failures.append((name, "unmerged index"))
        continue
    if (path.suffix.lower() in blocked_ext or blocked_dirs.intersection(path.parts)
            or path.name in {"ap.conf", "hostapd.conf", ".env"}
            or path.name.startswith(".env.")):
        failures.append((name, "private/runtime filename"))
    data = git("cat-file", "blob", oid.decode())
    if any(pattern.search(data) for pattern in patterns):
        failures.append((name, "credential marker"))
    count += 1
for name, reason in failures:
    print(f"BLOCKED {name}: {reason}")
print(f"Public index audit: {count} files, {len(failures)} findings")
sys.exit(bool(failures))
