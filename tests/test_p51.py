"""Synthetic PocketMonitor backups; never use real histories as fixtures."""
import hashlib
from pathlib import Path
import sqlite3
import struct
import sys
import tempfile
import unittest
from contextlib import closing

from cryptography.exceptions import InvalidTag
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import p51

PASSWORD = "Für Tests 🧪 123"
ANON = bytes.fromhex("88 cb 94 1c 00000000 88") + bytes(range(24)) + bytes(33)
PATH = bytes.fromhex("88 d3 95 20 00000000 87") + bytes(range(21)) + bytes(36)


def fixture(folder):
    dbfile = folder / "test.db"
    with closing(sqlite3.connect(dbfile)) as db, db:
        db.executescript("""
            PRAGMA user_version=11;
            CREATE TABLE companion(id TEXT PRIMARY KEY, name TEXT);
            INSERT INTO companion VALUES ('device01','Example A'), ('device02','Example B');
            CREATE TABLE rx(id INTEGER PRIMARY KEY, companion TEXT, session TEXT,
                            ordinal INTEGER, received_at INTEGER, code INTEGER, frame BLOB);
            CREATE TABLE message(body TEXT);
            INSERT INTO message VALUES ('never-export-this');
        """)
        db.executemany("INSERT INTO rx VALUES(?,?,?,?,?,?,?)", [
            (i, dev, "opaque-session", i, 1700000000000 + i, frame[0], frame)
            for i, (dev, frame) in enumerate([
                ("device01", ANON), ("device01", PATH), ("device01", PATH),
                ("device02", PATH), ("device02", b"\x05never-export-this"),
                ("device02", b"\x88")], 1)])
    prefs = b'{"padding":"' + b'x' * 70000 + b'"}'
    return b'\x01' + struct.pack(">I", len(prefs)) + prefs + dbfile.read_bytes()


def seal(data):
    header = b"PMBACKUP\x01" + bytes(range(24))
    cipher = AESGCM(hashlib.pbkdf2_hmac("sha256", PASSWORD.encode(), bytes(range(16)), 600000))
    result = bytearray(header)
    for i, offset in enumerate([*range(0, len(data), 65536), len(data)]):
        block = data[offset:offset+65536]
        meta = struct.pack(">II", i, len(block))
        result.extend(meta[4:] + cipher.encrypt(header[-8:] + meta[:4], block, header + meta))
    return bytes(result)


class P51(unittest.TestCase):
    def test_packets(self):
        self.assertEqual(p51.decode(ANON), (-13.25, -108, 63, "ANON_REQ", "transport_flood",
                                           136, "151617", "encrypted_too_short"))
        self.assertEqual(p51.decode(PATH), (-11.25, -107, 63, "PATH", "transport_flood",
                                           135, "121314", None))
        self.assertIsNone(p51.decode(ANON + bytes(18))[-1])
        self.assertEqual(p51.decode(PATH + b'x')[-1], "encrypted_alignment")
        self.assertEqual(p51.packet(b'\x01\xc0')[-1], "reserved_path_mode")
        self.assertEqual(p51.packet(b'\x01\x82')[-1], "invalid_path_length")
        self.assertIsNone(p51.packet(b'\x22\x01\xab' + bytes(20))[-2])
        self.assertEqual(p51.packet(b'\x26\x01\xab' + bytes(10))[-2:], (None, None))
        self.assertEqual(p51.packet(b'\x0d\x01\xab' + bytes(4))[-2:], ("ab", None))
        self.assertEqual(p51.packet(b'\x20\x00')[-1], "missing_path_length")

    def test_export(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            backup, out = root / "input", root / "out"
            original = seal(fixture(root))
            backup.write_bytes(original)
            report, names = p51.analyze(backup, PASSWORD, out)
            self.assertEqual(backup.read_bytes(), original)
            self.assertEqual(report["backup_sha256"], hashlib.sha256(original).hexdigest())
            self.assertEqual(len(names), 2)
            a, b = [report["devices"][p51.alias(dev)] for dev in ("device01", "device02")]
            self.assertEqual(a["findings"], {"encrypted_too_short": 1})
            self.assertEqual(a["snr_db"]["-11.25"], [2, 0])
            self.assertEqual([x["single_multi_byte_suffixes"] for x in (a, b)], [0, 1])
            self.assertEqual(b["findings"], {"short_notification": 1})
            self.assertEqual(set(p.name for p in out.iterdir()), {"rx.sqlite3", "report.json"})
            with closing(sqlite3.connect(out / "rx.sqlite3")) as db:
                self.assertEqual(db.execute("SELECT frame FROM rx ORDER BY id").fetchall(),
                                 [(ANON,), (PATH,), (PATH,), (PATH,), (b'\x88',)])
            for file in out.iterdir():
                data = file.read_bytes()
                for token in (b"never-export-this", b"Example A", b"device01", b"opaque-session"):
                    self.assertNotIn(token, data)
            with self.assertRaises(FileExistsError):
                p51.analyze(backup, PASSWORD, out)

    def test_reject_invalid_backups(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            backup, out = root / "input", root / "out"
            blob = seal(fixture(root))
            for data, pwd, failure in [
                (blob, "wrong", InvalidTag),
                (blob[:-1] + bytes([blob[-1] ^ 1]), PASSWORD, InvalidTag),
                (blob[:-20], PASSWORD, ValueError),
                (blob + b'x', PASSWORD, ValueError),
                (seal(b'\x02setup'), PASSWORD, ValueError),
                (seal(b'\x01\0\0\0\x02{}bad db'), PASSWORD, sqlite3.DatabaseError),
            ]:
                backup.write_bytes(data)
                with self.assertRaises(failure):
                    p51.analyze(backup, pwd, out)
                self.assertFalse(out.exists())


if __name__ == "__main__":
    unittest.main()
