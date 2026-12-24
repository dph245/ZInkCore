"""Offline proxy fixtures only. No sockets or real captures."""
from contextlib import closing
import io
import json
from pathlib import Path
from queue import Queue, Full
import signal
import time
import sqlite3
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import p52f
import p5rx

FRAME = bytes.fromhex("88 d3 95 0d 01 ab 00 01 02 03")


def event(frame=FRAME, **changes):
    data = dict(direction="FROM_RADIO", packet_type_raw=136,
                payload_hex=frame.hex(), payload_len=len(frame))
    data.update(changes)
    return json.dumps(data).encode() + b"\n"


class Recorder(unittest.TestCase):
    def run_cli(self, out, data):
        return subprocess.run([sys.executable, "-B", str(ROOT / "scripts/p52f.py"),
                               "--device", "example", "--out", str(out), "--rxduty", "on"],
                              input=data, capture_output=True, timeout=10)

    def test_pipe_private_output_and_p51(self):
        secret = b"private-test-content"
        lines = (event(secret, packet_type_raw=7) + event(direction="TO_RADIO") +
                 event(decoded={"name": secret.decode()}) + event() + event(b"\x88"))
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "new"
            result = self.run_cli(out, lines)
            self.assertEqual(result.returncode, 0, result.stderr)
            path = out / "rx.sqlite3"
            self.assertEqual(path.stat().st_mode & 0o777, 0o600)
            self.assertEqual(out.stat().st_mode & 0o777, 0o700)
            before = path.read_bytes()
            for value in (secret, secret.hex().encode()):
                self.assertNotIn(value, before + result.stdout + result.stderr)
            self.assertNotEqual(self.run_cli(out, event()).returncode, 0)
            self.assertEqual(path.read_bytes(), before)
            with closing(sqlite3.connect(path)) as db:
                rows = db.execute("SELECT ordinal,frame,snr_db,rssi_dbm FROM rx ORDER BY id")
                self.assertEqual(rows.fetchall(), [(1, FRAME, -11.25, -107),
                                                   (2, FRAME, -11.25, -107), (3, b"\x88", None, None)])
                stats = p5rx.summarize(db)["example"]
                self.assertEqual(stats["findings"], {"short_notification": 1})
                self.assertEqual(stats["frames"], 3)
                self.assertEqual(db.execute("SELECT rxduty,reason FROM capture").fetchone(),
                                 ("on", "eof"))

    def test_reject_bad_envelopes_and_resume(self):
        data = (b"\xff\n[]\n{bad\n" + b"x" * 80000 + b"\n" + event(payload_len=2)
                + event(payload_hex="zz", payload_len=1) + event(b"\x89") +
                event(payload_hex=None) + event() + b'{"direction":')
        with closing(sqlite3.connect(":memory:")) as db:
            self.assertEqual(p52f.record(db, io.BytesIO(data), "a", "t", "off", 2), 1)
            self.assertEqual(db.execute("SELECT invalid,dropped FROM capture").fetchone(), (9, 0))
            self.assertEqual(db.execute("SELECT frame FROM rx").fetchall(), [(FRAME,)])

    def test_silence_uses_monotonic_time(self):
        with closing(sqlite3.connect(":memory:")) as db, patch.object(
                p52f.time, "monotonic_ns", side_effect=[0, 1000000, 2001000000]):
            self.assertEqual(p52f.record(db, io.BytesIO(event()*3), "a", "t", "on", 2), 0)
            self.assertEqual(db.execute("SELECT ordinal,elapsed_ms,dropped FROM gaps").fetchall(),
                             [(3, 2000, 0)])

    def test_overload_including_tail(self):
        class SlowQueue(Queue):
            def put_nowait(self, item):
                if item[0] in (2, 4):
                    raise Full
                super().put_nowait(item)
        with closing(sqlite3.connect(":memory:")) as db, patch.object(p52f, "Queue", SlowQueue):
            self.assertEqual(p52f.record(db, io.BytesIO(event()*4), "a", "t", "on", 300), 1)
            self.assertEqual(db.execute("SELECT ordinal FROM rx ORDER BY id").fetchall(), [(1,), (3,)])
            self.assertEqual(db.execute("SELECT ordinal,dropped FROM gaps").fetchall(), [(3, 1)])
            self.assertEqual(db.execute("SELECT dropped FROM capture").fetchone(), (2,))

    def test_no_rx_or_read_error(self):
        for error in (False, True):
            with closing(sqlite3.connect(":memory:")) as db:
                source = io.BytesIO()
                if error:
                    source.readline = unittest.mock.Mock(side_effect=OSError)
                self.assertEqual(p52f.record(db, source, "a", "t", "on", 300), 1)
                self.assertEqual(db.execute("SELECT reason FROM capture").fetchone(),
                                 ("read_error" if error else "eof",))

    def test_committed_while_pipe_open_then_interrupt(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "live"
            path = out / "rx.sqlite3"
            with subprocess.Popen([sys.executable, "-B", str(ROOT / "scripts/p52f.py"),
                                   "--device", "a", "--out", str(out)], stdin=subprocess.PIPE,
                                  stderr=subprocess.PIPE) as proc:
                proc.stdin.write(event())
                proc.stdin.flush()
                try:
                    deadline = time.monotonic() + 5
                    while time.monotonic() < deadline:
                        if path.exists():
                            with closing(sqlite3.connect(path)) as db:
                                if (db.execute("SELECT 1 FROM sqlite_master WHERE name='rx'").fetchone()
                                        and db.execute("SELECT count(*) FROM rx").fetchone() == (1,)):
                                    break
                        time.sleep(0.02)
                    else:
                        self.fail("Frame missing before EOF")
                    proc.send_signal(signal.SIGINT)
                    self.assertEqual(proc.wait(timeout=4), 1)
                    self.assertNotIn(b"Fatal", proc.stderr.read())
                finally:
                    if proc.poll() is None:
                        proc.kill()
            with closing(sqlite3.connect(path)) as db:
                self.assertEqual(db.execute("SELECT reason,ended_ms FROM capture").fetchone(),
                                 ("open", None))
                self.assertEqual(db.execute("PRAGMA quick_check").fetchone(), ("ok",))

    def test_multiple_transactions(self):
        with closing(sqlite3.connect(":memory:")) as db:
            self.assertEqual(p52f.record(db, io.BytesIO(event()*1500), "a", "t", "on", 300), 0)
            self.assertEqual(db.execute("SELECT count(*),max(ordinal) FROM rx").fetchone(),
                             (1500, 1500))


if __name__ == "__main__":
    unittest.main()
