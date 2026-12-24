"""Synthetic flood histories only."""
from contextlib import closing
from pathlib import Path
import sqlite3
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import p52d
import p5rx

GOOD = b"private-test-payload"
BAD = b"abc" + GOOD


def item(ms, path, body=BAD, session="s", device="d", width=1, header=b"\x01"):
    assert len(path) % width == 0
    tag = ((width - 1) << 6) | (len(path) // width)
    frame = b"\x88\xf0\x88" + header + bytes([tag]) + path + body
    return ms, frame, session, device


class FloodTests(unittest.TestCase):
    def analyze(self, *sources):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        paths = []
        for n, rows in enumerate(sources):
            paths.append(root / f"{n}.db")
            with closing(sqlite3.connect(paths[-1])) as db, db:
                p5rx.create_schema(db)
                for i, (ms, frame, session, device) in enumerate(rows, 1):
                    db.execute("INSERT INTO rx VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                               (i, device, session, i, ms, frame, *p5rx.decode(frame)))
        result = p52d.analyze(paths, root / "out")
        for path in (root / "out").iterdir():
            data = path.read_bytes()
            for secret in (GOOD, GOOD.hex().encode(), b"private-test", b"secretpath"):
                self.assertNotIn(secret, data)
        return result

    def test_growth_branch_and_origins(self):
        rows = [item(0, b"abc", GOOD), item(1, b"abcd", GOOD),
                item(10000, b"secretpath"), item(10100, b"secretpathX"),
                item(10200, b"secretpathY"), item(10300, b"secretpathY")]
        result = self.analyze(rows)
        f = result["floods"]
        self.assertEqual((result["total"]["rx"], f["events"], f["cases"]), (6, 4, 1))
        c, = f["clusters"]
        self.assertEqual(c["growth"], [[3, 4], [3, 5], [3, 6]])
        self.assertEqual(c["paths"], 3)
        a, b = c["candidates"]
        self.assertEqual((a["age_ms"], a["shift_bytes"], a["body_equal"]), (10000, 3, 23))
        self.assertIsNone(b["body_equal"])
        self.assertEqual(a["variant"], b["variant"])
        self.assertTrue(all(g["floods"]["cases"] == 1 for g in result["groups"]))

    def test_only_strict_earlier_prefix(self):
        for first, last, ms in [(b"", b"x", 1), (b"x", b"x", 1), (b"x", b"yz", 1),
                                (b"x", b"xy", 0), (b"xy", b"x", 1)]:
            with self.subTest(first=first, last=last, ms=ms):
                f = self.analyze([item(0, first), item(ms, last)])["floods"]
                self.assertEqual((f["repeated_groups"], f["growth_groups"], f["cases"]), (1, 0, 2))

    def test_anchored_time_sorted_by_receipt(self):
        f = self.analyze([item(10000, b"xy"), item(0, b"x"), item(10001, b"xyz")])["floods"]
        self.assertEqual(f["clusters"][0]["growth"], [[2, 1]])
        self.assertEqual((f["outside_growth"], f["cases"]), (1, 2))

    def test_isolation_and_flood_only(self):
        rows = [item(0, b"x"), item(1, b"xy", device="b"), item(1, b"xy", session="t"),
                item(1, b"xy", header=b"\x05"), item(2, b"xy", BAD+b"!"),
                item(3, b"xy", width=2), item(4, b"xy", header=b"\x02"),
                item(5, b"xyz", header=b"\x02"), item(6, b"x", header=b"\x00abcd"),
                item(7, b"xy", header=b"\x00abce")]
        f = self.analyze(rows, [item(8, b"xy")])["floods"]
        self.assertEqual((f["events"], f["repeated_groups"]), (11, 0))

    def test_multi_byte_hops_and_transport(self):
        for width in (2, 3):
            path = bytes(range(width))
            rows = [item(i, path*i, width=width, header=b"\x00abcd") for i in (1, 3)]
            c, = self.analyze(rows)["floods"]["clusters"]
            self.assertEqual(c["growth"], [[1, 2]])
            self.assertEqual([m["hops"] for m in c["members"]], [1, 3])

    def test_origin_boundaries_and_ambiguity(self):
        rows = [item(-10001, b"abc", GOOD), item(0, b"abc", GOOD),
                item(-10, b"abc", GOOD, session="other"), item(-9, b"abc", GOOD, device="other"),
                item(-8, b"abc", GOOD[:9]+bytes(11)), item(-7, b"abc", GOOD[:10]+bytes(10)),
                item(-6, b"abc", GOOD), item(0, b"x"), item(1, b"xy"), item(2, b"abc", GOOD)]
        c, = self.analyze(rows)["floods"]["clusters"]
        self.assertEqual([(r["rx_id"], r["longest_run"], r["variant"]) for r in c["candidates"]],
                         [(6, 10, 1), (7, 20, 2)])


if __name__ == "__main__":
    unittest.main()
