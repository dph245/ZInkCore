"""Synthetic signed advertisements and P5 database fixtures."""
from contextlib import closing
import csv
import io
import json
from pathlib import Path
import sqlite3
import sys
import tempfile
import unittest

from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import p52d
import p52f
import p5rx


def advert(app=b"private-marker", stamp=10):
    key = Ed25519PrivateKey.generate()
    pub = key.public_key().public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)
    prefix = pub + stamp.to_bytes(4, "little")
    return prefix + key.sign(prefix + app) + app


def frame(payload, path=b"", transport=False, snr=-12):
    header = b"\x10abcd" if transport else b"\x11"
    return bytes([136, int(snr*4) & 255, 139]) + header + bytes([len(path)]) + path + payload


def changed(data, index):
    buf = bytearray(data)
    buf[index] ^= 1
    return bytes(buf)


class Analysis(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.path = self.root / "rx.sqlite3"
        self.out = self.root / "analysis"
        self.ad = advert()

    def fixture(self, rows, path=None):
        with closing(sqlite3.connect(path or self.path)) as db, db:
            p5rx.create_schema(db)
            for i, (f, ms, session, device) in enumerate(rows, 1):
                db.execute("INSERT INTO rx VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                           (i, device, session, i, ms, f, *p5rx.decode(f)))

    def csv(self, name):
        with (self.out / name).open() as source:
            return list(csv.DictReader(source))

    def test_reference_path_key_privacy_and_read_only(self):
        a = self.ad
        self.fixture([(frame(a), 0, "s", "d"),
                      (frame(changed(a, 2), b"xyz", True), 10000, "s", "d"),
                      (frame(a, b"x"), 20000, "s", "d")])
        before = self.path.read_bytes()
        result = p52d.analyze([self.path], self.out)
        self.assertEqual(self.path.read_bytes(), before)
        stats = result["total"]
        self.assertEqual((stats["valid"], stats["distinct_valid"], stats["unique"]), (2, 1, 1))
        diff, = self.csv("comparisons.csv")
        self.assertEqual((diff["references"], diff["payload_offset"], diff["rf_offset"],
                          diff["xor"], diff["low_block_slot"]), ("1 3", "2", "11", "01", ""))
        self.assertEqual(len(list(self.out.iterdir())), 5)
        for file in self.out.iterdir():
            for secret in (b"private-marker", a[:32].hex().encode(), frame(a).hex().encode()):
                self.assertNotIn(secret, file.read_bytes())
        with self.assertRaises(ValueError):
            p52d.analyze([self.path], self.out)

    def test_ambiguous_and_missing(self):
        a = self.ad
        self.fixture([(frame(changed(a, 36)), 0, "s", "d"),
                      (frame(a), 1, "s", "d"), (frame(advert()), 2, "s", "d"),
                      (frame(changed(a, 100)), 10003, "s", "d"),
                      (frame(a), 10003, "other", "d"), (frame(a), 10003, "s", "other"),
                      (frame(advert(stamp=11)), 10003, "s", "d"),
                      (frame(advert(b"longer-app-marker")), 10003, "s", "d")])
        stats = p52d.analyze([self.path], self.out)["total"]
        self.assertEqual((stats["ambiguous"], stats["missing"], stats["invalid"]), (1, 1, 2))
        self.assertEqual(self.csv("comparisons.csv"), [])

    def test_separate_sources_and_duplicate(self):
        other = self.root / "other.db"
        self.fixture([(frame(self.ad), 0, "s", "d")])
        self.fixture([(frame(changed(self.ad, 110)), 0, "s", "d")], other)
        with self.assertRaises(ValueError):
            p52d.analyze([self.path]*2, self.out)
        self.assertFalse(self.out.exists())
        result = p52d.analyze([self.path, other], self.out)
        self.assertEqual(result["total"]["missing"], 1)
        self.assertEqual(len(result["sources"]), 2)

    def test_bands_modulo_and_structural(self):
        snrs = [0, -0.25, -5, -5.25, -10, -10.25, -11.75, -12, -32]
        self.assertEqual("".join(map(p52d.band, snrs)), "ABBCCDDEE")
        self.fixture([(frame(self.ad, bytes(i), snr=s), i, "s", "d") for i, s in enumerate(snrs)]
                     + [(frame(self.ad[:98]), 10, "s", "d"), (b"\x88", 11, "s", "d")])
        stats = p52d.analyze([self.path], self.out)["total"]
        self.assertEqual((stats["structural"], stats["checked"], stats["rx"]), (2, 9, 11))
        rows = [r for r in self.csv("length_snr.csv") if r["session"] == "s"]
        self.assertEqual({r["mod4"] for r in rows}, set("0123?"))
        self.assertEqual(sum(int(r["rx"]) for r in rows), 11)
        self.assertIn("-11.75", {r["snr_db"] for r in rows})

    def test_block_alignment_and_repetition(self):
        mask = bytes.fromhex("5055555505")
        rows, blocks = p52d.differences(mask, bytes(5), 88, p52d.PROFILE)
        self.assertEqual(blocks, {22: 5})
        self.assertEqual(rows[0], (0, 88, "50", 0, 5, "", "22/0"))
        self.assertEqual(rows[-1][-2:], ("22/7", ""))
        self.assertFalse(p52d.differences(mask, bytes(5), 89, p52d.PROFILE)[1])
        self.assertFalse(p52d.differences(mask, bytes(5), 88, None)[1])
        bad = bytearray(self.ad)
        for i, value in enumerate(mask):
            bad[86+i] ^= value
        self.fixture([(frame(a), 0, "s", "d") for a in (self.ad, bad, bad)])
        stats = p52d.analyze([self.path], self.out, p52d.PROFILE)["total"]
        self.assertEqual((stats["uniform_blocks"], stats["diff_bytes"]), (2, 10))
        self.assertEqual(list(stats["patterns"].values()), [2])
        self.assertEqual(self.csv("findings.csv")[0]["block_nibbles"], "22=5")

    def test_recorder_quality(self):
        f = frame(self.ad)
        data = json.dumps(dict(direction="FROM_RADIO", packet_type_raw=136,
                               payload_len=len(f), payload_hex=f.hex())).encode()
        with closing(sqlite3.connect(self.path)) as db, db:
            p52f.record(db, io.BytesIO(data), "d", "t6", "on", 300)
            db.execute("UPDATE capture SET reason='open',ended_ms=NULL,dropped=2")
        meta = p52d.analyze([self.path], self.out)["sources"][1]
        self.assertTrue(meta["incomplete"])
        self.assertEqual((meta["firmware"], meta["rxduty"], meta["dropped"]), ("t6", "on", 2))

    def test_sidecar(self):
        self.fixture([])
        Path(str(self.path) + "-wal").touch()
        with self.assertRaises(ValueError):
            p52d.analyze([self.path], self.out)
        self.assertFalse(self.out.exists())


if __name__ == "__main__":
    unittest.main()
