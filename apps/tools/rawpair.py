"""One-time wired enrollment of an isolated DsKVM RawData test pair."""
import argparse
import getpass
import hashlib
import hmac
import json
import os
from pathlib import Path
import re
import secrets

from pair import mac


def profiles(tx, rx, tx_code, rx_code):
    """Use a fresh offline enrollment secret. Never derive a PSK from a PIN alone."""
    tx, rx = mac(tx), mac(rx)
    if tx == rx:
        raise ValueError("two different modules required")
    if not all(re.fullmatch(r"[0-9]{7}", c) for c in (tx_code, rx_code)):
        raise ValueError("expected a seven-digit lab code")
    if not hmac.compare_digest(tx_code, rx_code):
        raise ValueError("codes do not match")
    seed = secrets.token_bytes(32)
    context = f"DsKVM/DSR1/enroll/v1/{tx}/{rx}/".encode("ascii")

    def endpoint(mode, peer, code):
        key = hmac.new(seed, context + code.encode("ascii"), hashlib.sha256).hexdigest()
        return dict(interface="wlan0", mode=mode, peer=peer, psk=key)

    return endpoint("tx", rx, tx_code), endpoint("rx", tx, rx_code)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("tx_mac", type=mac)
    parser.add_argument("rx_mac", type=mac)
    args = parser.parse_args()
    target = args.directory.resolve()
    if os.name != "posix" or not target.parent.is_dir() or any((p / ".git").exists() for p in target.parents):
        parser.error("use a private POSIX directory outside Git")
    if not os.isatty(0):
        parser.error("enter the lab code interactively on a trusted terminal")
    rows = profiles(args.tx_mac, args.rx_mac, getpass.getpass("TX code: "), getpass.getpass("RX code: "))
    target.mkdir(mode=0o700)
    written = []
    try:
        for row in rows:
            path = target / (row["mode"] + ".json")
            fd = os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
            written.append(path)
            with os.fdopen(fd, "w", encoding="ascii") as f:
                json.dump(row, f, separators=(",", ":"))
                f.write("\n")
                f.flush()
                os.fsync(f.fileno())
    except BaseException:
        for path in written:
            path.unlink()
        target.rmdir()
        raise
    print("Created one private lab pair. Never put these files into a release.")


if __name__ == "__main__":
    main()
