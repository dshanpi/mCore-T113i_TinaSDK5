#!/usr/bin/env python3
"""Read-only SHA256SUMS verification, including unlisted files and links.

Usage: python3 verify_release.py [delivery-directory]
Manifest paths use '/' separators. Output contains status and paths only.
"""
import argparse
import hashlib
import os
from pathlib import Path, PurePosixPath, PureWindowsPath
import re
import stat
import sys


MANIFEST = "SHA256SUMS"
LINE = re.compile(r"([0-9a-fA-F]{64})  (.+)")


def linked(info):
    return stat.S_ISLNK(info.st_mode) or bool(
        getattr(info, "st_file_attributes", 0)
        & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0)
    )


def key(name):
    return os.path.normcase(name)


def safe_path(name):
    parts = name.split("/")
    return (
        not PurePosixPath(name).is_absolute()
        and not PureWindowsPath(name).drive
        and "\\" not in name
        and ":" not in name
        and not any(part in {"", ".", ".."} for part in parts)
        and not any(ord(char) < 32 or ord(char) == 127 for char in name)
        and key(name) != key(MANIFEST)
    )


def verify(root):
    failures = 0

    def report(ok, name):
        nonlocal failures
        # repr escapes control characters in untrusted filenames.
        display = name if all(32 <= ord(c) != 127 for c in name) else repr(name)
        print(("PASS " if ok else "FAIL ") + display)
        failures += not ok

    try:
        info = root.lstat()
        if linked(info) or not stat.S_ISDIR(info.st_mode):
            report(False, ".")
            return 1
        manifest = root / MANIFEST
        info = manifest.lstat()
        if linked(info) or not stat.S_ISREG(info.st_mode):
            report(False, MANIFEST)
            return 1
        lines = manifest.read_text(encoding="utf-8-sig").splitlines()
    except (OSError, UnicodeError):
        report(False, MANIFEST)
        return 1

    expected = {}
    for number, line in enumerate(lines, 1):
        match = LINE.fullmatch(line)
        if not match or not safe_path(match[2]) or key(match[2]) in expected:
            report(False, f"{MANIFEST}:{number}")
            continue
        expected[key(match[2])] = (match[2], match[1].lower())
    if not expected:
        report(False, MANIFEST)

    files = {}
    pending = [(root, "")]
    while pending:
        directory, prefix = pending.pop()
        try:
            with os.scandir(directory) as entries:
                for entry in entries:
                    name = prefix + entry.name
                    try:
                        info = entry.stat(follow_symlinks=False)
                    except OSError:
                        report(False, name)
                        continue
                    if linked(info):
                        report(False, name)
                    elif stat.S_ISDIR(info.st_mode):
                        pending.append((Path(entry.path), name + "/"))
                    elif stat.S_ISREG(info.st_mode):
                        if name != MANIFEST:
                            files[key(name)] = (name, Path(entry.path))
                    else:
                        report(False, name)
        except OSError:
            report(False, prefix or ".")

    for normalized in sorted(expected.keys() | files.keys()):
        if normalized not in expected:
            report(False, files[normalized][0])
            continue
        name, wanted = expected[normalized]
        if normalized not in files:
            report(False, name)
            continue
        try:
            path = files[normalized][1]
            # Recheck immediately before reading; never intentionally follow a link.
            info = path.lstat()
            if linked(info) or not stat.S_ISREG(info.st_mode):
                report(False, name)
                continue
            digest = hashlib.sha256()
            with path.open("rb") as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                    digest.update(chunk)
            report(digest.hexdigest() == wanted, name)
        except OSError:
            report(False, name)
    report(failures == 0, MANIFEST)
    return int(failures != 0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", type=Path, default=Path.cwd())
    sys.exit(verify(parser.parse_args().directory))
