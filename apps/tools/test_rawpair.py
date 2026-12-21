import secrets
import unittest

from rawpair import profiles


class RawPairTest(unittest.TestCase):
    def test_profiles(self):
        tx, rx = "02:00:00:00:00:01", "02:00:00:00:00:02"
        code = f"{secrets.randbelow(10000000):07d}"
        a, b = profiles(tx, rx, code, code)
        self.assertEqual((a["mode"], b["mode"], a["peer"], b["peer"]), ("tx", "rx", rx, tx))
        self.assertEqual(set(a), {"mode", "peer", "interface", "psk"})
        self.assertEqual(a["interface"], "wlan0")
        self.assertEqual(a["psk"], b["psk"])
        self.assertEqual(len(bytes.fromhex(a["psk"])), 32)
        self.assertNotEqual(a["psk"], profiles(tx, rx, code, code)[0]["psk"])
        for other in [code[:-1], code + "0", "a" * 7, f"{(int(code)+1)%10000000:07d}"]:
            with self.assertRaises(ValueError):
                profiles(tx, rx, code, other)
        with self.assertRaises(ValueError):
            profiles(tx, tx, code, code)


if __name__ == "__main__":
    unittest.main()
