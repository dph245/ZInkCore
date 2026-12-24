#!/usr/bin/env python3
"""MeshCore Proxy 0.7.0 – lokale RX-Aufzeichnung aus JSON-Zeilen auf stdin."""
import argparse
from binascii import unhexlify, Error as HexError
from contextlib import closing
import json
import os
from pathlib import Path
from queue import Empty, Full, Queue
import secrets
import sqlite3
import sys
import threading
import time

from p5rx import create_schema, decode

MAX_LINE = 65536


def now():
    return time.time_ns() // 1_000_000


def frame_from(line):
    event = json.loads(line.decode("utf-8"))
    if not isinstance(event, dict):
        raise ValueError
    if event.get("direction") != "FROM_RADIO" or event.get("packet_type_raw") != 136:
        return None
    size = event.get("payload_len")
    data = event.get("payload_hex")
    if (type(event["packet_type_raw"]) is not int or type(size) is not int
            or not isinstance(data, str) or not 1 <= size <= 65535 or len(data) != 2 * size):
        raise ValueError
    frame = unhexlify(data)
    if frame[0] != 136:
        raise ValueError
    return frame


def read_stream(source, pending):
    """Read independently of SQLite. Only validated RX bytes enter the queue."""
    ordinal = invalid = dropped = 0
    reason = "eof"
    try:
        while True:
            line = source.readline(MAX_LINE + 1)
            if not line:
                break
            stamp = now(), time.monotonic_ns()
            try:
                if len(line) > MAX_LINE:
                    while line and not line.endswith(b"\n"):
                        line = source.readline(MAX_LINE + 1)
                    raise ValueError
                frame = frame_from(line)
            except (ValueError, HexError, RecursionError):
                if not invalid:
                    print("Ungültige Eingabe. JSON und verbose prüfen.", file=sys.stderr)
                invalid += 1
                continue
            if frame is None:
                continue
            ordinal += 1
            try:
                pending.put_nowait((ordinal, stamp, frame, invalid, dropped))
            except Full:
                if not dropped:
                    print("RX-Puffer voll. Messung unvollständig.", file=sys.stderr)
                dropped += 1
    except OSError:
        reason = "read_error"
    pending.put((reason, invalid, dropped))


def record(db, source, device, firmware, duty, idle_s):
    session = secrets.token_hex(8)
    create_schema(db)
    db.execute("""CREATE TABLE capture(session TEXT PRIMARY KEY, device TEXT, firmware TEXT,
        rxduty TEXT, idle_s INTEGER, started_ms INTEGER, ended_ms INTEGER,
        reason TEXT, invalid INTEGER, dropped INTEGER)""")
    db.execute("""CREATE TABLE gaps(ordinal INTEGER PRIMARY KEY, previous_ms INTEGER,
        received_ms INTEGER, elapsed_ms INTEGER, dropped INTEGER)""")
    db.execute("INSERT INTO capture VALUES(?,?,?,?,?,?,NULL,'open',0,0)",
               (session, device, firmware, duty, idle_s, now()))
    db.commit()
    pending = Queue(maxsize=2048)
    reader = threading.Thread(target=read_stream, args=(source, pending), daemon=True)
    reader.start()
    previous = None
    count = last_drop = 0
    done = None
    while done is None:
        try:
            item = pending.get(timeout=0.25)
        except Empty:
            continue
        with db:
            for index in range(128):
                if index:
                    try:
                        item = pending.get_nowait()
                    except Empty:
                        break
                if len(item) == 3:
                    done, invalid, dropped = item
                    db.execute("UPDATE capture SET ended_ms=?,reason=?", (now(), done))
                    break
                ordinal, (ms, tick), frame, invalid, dropped = item
                if previous:
                    elapsed = (tick - previous[1]) // 1_000_000
                    if elapsed >= idle_s * 1000 or dropped > last_drop:
                        db.execute("INSERT INTO gaps VALUES(?,?,?,?,?)",
                                   (ordinal, previous[0], ms, elapsed, dropped - last_drop))
                previous = ms, tick
                last_drop = dropped
                db.execute("INSERT INTO rx VALUES(NULL,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                           (device, session, ordinal, ms, frame, *decode(frame)))
                count += 1
            db.execute("UPDATE capture SET invalid=?,dropped=?", (invalid, dropped))
    reader.join()
    print(f"{count} RX, {invalid} ungültige Zeilen, {dropped} verworfen, {done}")
    return int(bool(invalid or dropped or done == "read_error" or not count))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="Neues privates Verzeichnis")
    parser.add_argument("--device", required=True, help="Pseudonym, z. B. P5.1-Kürzel")
    parser.add_argument("--firmware", default="unknown")
    parser.add_argument("--rxduty", choices=("on", "off", "unknown"), default="unknown")
    parser.add_argument("--idle-s", type=int, default=300)
    args = parser.parse_args()
    target = args.out.expanduser().resolve()
    if target.is_relative_to(Path(__file__).resolve().parents[1]) or args.idle_s <= 0:
        parser.error("Neues Ziel außerhalb des Projekts und positive Pausendauer wählen.")
    os.umask(0o077)
    try:
        target.mkdir(mode=0o700, parents=True, exist_ok=False)
        with closing(sqlite3.connect(target / "rx.sqlite3")) as db:
            # A blocked daemon reader must not hold Python's stdin lock at shutdown.
            source = os.fdopen(os.dup(sys.stdin.fileno()), "rb")
            result = record(db, source, args.device, args.firmware, args.rxduty, args.idle_s)
            source.close()
            return result
    except FileExistsError:
        sys.exit("Ziel existiert bereits.")
    except (OSError, sqlite3.Error, OverflowError):
        sys.exit("Aufzeichnung fehlgeschlagen. Ziel und Speicherplatz prüfen.")
    except KeyboardInterrupt:
        sys.exit("Abgebrochen. Nur abgeschlossene Transaktionen sind gesichert.")


if __name__ == "__main__":
    sys.exit(main())
