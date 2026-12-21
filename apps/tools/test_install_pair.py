"""Linux with static BusyBox: unshare -Ur python3 -B test_install_pair.py -v"""
import json
import os
from pathlib import Path
import secrets
import shutil
import subprocess
import sys
import tempfile
import unittest

from rawpair import profiles


def random_mac():
    return (b"\x02" + secrets.token_bytes(5)).hex(":")


def serialize(row):
    return (json.dumps(row, separators=(",", ":")) + "\n").encode("ascii")


@unittest.skipUnless(sys.platform.startswith("linux") and os.geteuid() == 0
                     and shutil.which("busybox"), "requires unshare -Ur and static BusyBox")
class InstallPairTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.cfg = self.root / "etc/dskvm-raw-lab"
        self.dst = self.cfg / "link.json"
        self.src = self.root / "tmp/import/profile.json"
        self.addr = self.root / "sys/class/net/wlan0/address"
        self.uname = self.root / "bin/uname"
        self.script = "/usr/lib/kvm-display/install-pair.sh"
        for name in ("bin", "etc", "dev", "tmp/import", "sys/class/net/wlan0",
                     "usr/lib/kvm-display"):
            (self.root / name).mkdir(parents=True, exist_ok=True)
        (self.root / "tmp").chmod(0o1777)
        self.src.parent.chmod(0o700)
        (self.root / "dev/null").touch(mode=0o600)
        # BusyBox ash can dispatch uname internally even before PATH. Force
        # only that call to use our synthetic uname inside this test root.
        script = Path(__file__).with_name("install-pair.sh").read_bytes()
        self.assertEqual(script.count(b"$(uname -m)"), 1)
        (self.root / self.script.lstrip("/")).write_bytes(
            script.replace(b"$(uname -m)", b"$(/bin/uname -m)"))
        bindir = self.root / "bin"
        shutil.copy(shutil.which("busybox"), bindir / "busybox")
        for app in "sh awk ls id cat mkdir ln wc rm rmdir".split():
            (bindir / app).symlink_to("busybox")
        code = f"{secrets.randbelow(10000000):07d}"
        self.tx, self.rx = random_mac(), random_mac()
        self.rows = profiles(self.tx, self.rx, code, code)
        self.source = "/tmp/import/profile.json"
        self.board("armv7l", self.rx)
        self.src.touch(mode=0o600)
        self.src.write_bytes(serialize(self.rows[1]))

    def board(self, arch, address):
        self.uname.write_text("#!/bin/sh\necho " + arch + "\n", encoding="ascii")
        self.uname.chmod(0o700)
        self.addr.write_text(address + "\n", encoding="ascii")

    def launch(self, source=None):
        # No test override in production. The real paths resolve inside a new
        # chroot with simulated sysfs, test binaries and no network services.
        def isolate():
            os.chroot(self.root)
            os.chdir("/")

        return subprocess.Popen(["/bin/sh", self.script, source or self.source],
                                preexec_fn=isolate, env={}, stdin=subprocess.DEVNULL,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

    def result(self, child):
        output = child.communicate(timeout=10)[0]
        for text in (self.rows[0]["psk"], self.rx, self.tx):
            self.assertFalse(text.encode("ascii") in output)
        return child.returncode == 0

    def reject(self, source=None):
        self.assertFalse(self.result(self.launch(source)))
        self.assertFalse(self.dst.exists())
        self.assertFalse((self.cfg / ".install-pair").exists())

    def check_install(self):
        self.assertTrue(self.result(self.launch()))
        self.assertTrue(self.dst.read_bytes() == self.src.read_bytes())
        self.assertEqual(self.dst.stat().st_nlink, 1)
        self.assertEqual(self.dst.stat().st_uid, 0)
        self.assertEqual(self.dst.stat().st_mode & 0o7777, 0o600)
        self.assertEqual(self.cfg.stat().st_mode & 0o7777, 0o700)
        self.assertEqual(list(self.cfg.iterdir()), [self.dst])

    def test_receiver_no_replace(self):
        self.check_install()
        self.src.write_bytes(serialize(dict(self.rows[1], psk=secrets.token_hex(32))))
        self.assertFalse(self.result(self.launch()))
        self.assertTrue(self.dst.read_bytes() == serialize(self.rows[1]))

    def test_transmitter(self):
        self.board("aarch64", self.tx)
        self.reject()
        self.src.write_bytes(serialize(self.rows[0]))
        self.check_install()

    def test_bad_role_and_content(self):
        row = self.rows[1]
        good = serialize(row)
        for invalid in (
                serialize(dict(row, mode="tx")), serialize(dict(row, interface="wlan1")),
                serialize(dict(row, peer=self.rx)), serialize(dict(row, peer="00:" * 5 + "00")),
                serialize(dict(row, peer="03" + self.tx[2:])),
                serialize(dict(row, psk="0"*64)), serialize(dict(row, psk="z"*64)),
                good[:-1], good + b"\n", good[:-1] + b"\0", good[:-2] + b"\0\n",
                good.replace(b'"peer"', b'"PEER"'), json.dumps(row).encode() + b"\n"):
            self.src.write_bytes(invalid)
            self.reject()
        self.src.write_bytes(good)
        self.board("x86_64", self.rx)
        self.reject()
        self.board("armv7l", self.rx)
        self.addr.unlink()
        self.reject()

    def test_invalid_source(self):
        self.reject("tmp/import/profile.json")
        self.reject("/tmp/import/../import/profile.json")
        self.src.parent.chmod(0o755)
        self.reject()
        self.src.parent.chmod(0o700)
        self.src.chmod(0o644)
        self.reject()
        self.src.chmod(0o600)
        (self.root / "tmp/symlink").symlink_to("import")
        self.reject("/tmp/symlink/profile.json")
        self.src.with_name("other").symlink_to(self.src.name)
        self.reject("/tmp/import/other")
        os.link(self.src, self.src.with_name("duplicate"))
        self.reject()

    def test_bad_destination(self):
        self.cfg.symlink_to("/tmp/import")
        self.reject()
        self.cfg.unlink()
        self.cfg.mkdir(mode=0o755)
        self.cfg.chmod(0o755)
        self.reject()
        self.cfg.chmod(0o700)
        self.dst.symlink_to("/tmp/missing")
        self.reject()
        self.assertTrue(self.dst.is_symlink())
        self.assertFalse((self.root / "tmp/missing").exists())

    def test_concurrent_creation(self):
        self.cfg.mkdir(mode=0o700)
        children = [self.launch() for _ in range(4)]
        self.assertEqual(sum(self.result(child) for child in children), 1)
        self.assertTrue(self.dst.read_bytes() == self.src.read_bytes())
        self.assertEqual(list(self.cfg.iterdir()), [self.dst])


if __name__ == "__main__":
    unittest.main()
