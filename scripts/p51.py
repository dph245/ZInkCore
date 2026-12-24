#!/usr/bin/env python3
"""Lokale RX-Auswertung für App-Sicherungen aus PocketMonitor 0.4.15."""
import argparse
from contextlib import closing
from datetime import datetime
import getpass
import hashlib
import json
import os
from pathlib import Path
import sqlite3
import struct
import sys
import tempfile
import warnings

from cryptography.exceptions import InvalidTag
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

from p5rx import create_schema, decode, packet, summarize

MAGIC = b"PMBACKUP\x01"
BLOCK = 65536
LIMIT = 16 * 1024**3


def snapshot(source, password, dest):
    """Authenticate PMBACKUP v1, skip preferences, stream SQLite into private scratch."""
    digest = hashlib.sha256()

    def read(n):
        data = source.read(n)
        if len(data) != n:
            raise ValueError("Sicherung abgeschnitten.")
        digest.update(data)
        return data

    header = read(len(MAGIC) + 24)
    if not header.startswith(MAGIC):
        raise ValueError("Kein PocketMonitor-Backup v1.")
    key = hashlib.pbkdf2_hmac("sha256", password.encode(), header[-24:-8], 600000, 32)
    aes = AESGCM(key)
    total = 0
    prefix = bytearray()
    skip = 0
    for index in range(LIMIT // BLOCK + 2):
        size = int.from_bytes(read(4), "big")
        total += size
        if size > BLOCK or total > LIMIT:
            raise ValueError("Ungültige Block- oder Dateigröße.")
        aad = struct.pack(">II", index, size)
        data = aes.decrypt(header[-8:] + aad[:4], read(size + 16), header + aad)
        if not size:
            if source.read(1) or len(prefix) != 5 or skip or not dest.tell():
                raise ValueError("Ungültiges Ende der App-Sicherung.")
            return digest.hexdigest()
        if len(prefix) < 5:
            n = 5 - len(prefix)
            prefix.extend(data[:n])
            data = data[n:]
            if len(prefix) < 5:
                continue
            if prefix[0] != 1:
                raise ValueError("Bitte „App-Daten sichern“ verwenden, kein Companion-Setup.")
            skip = int.from_bytes(prefix[1:], "big")
            if not 1 <= skip <= 8 * 1024**2:
                raise ValueError("Ungültige Länge der Einstellungen.")
        n = min(skip, len(data))
        skip -= n
        dest.write(data[n:])
    raise ValueError("Zu viele Blöcke.")


def alias(value):
    return hashlib.sha256(value.encode()).hexdigest()[:16]


def export(db, out):
    db.execute("PRAGMA trusted_schema=OFF")
    db.execute("PRAGMA query_only=ON")
    db.execute("PRAGMA temp_store=MEMORY")
    version = db.execute("PRAGMA user_version").fetchone()[0]
    if version not in (10, 11):
        raise ValueError("Unbekannte PocketMonitor-Datenbankversion.")
    if db.execute("PRAGMA quick_check(1)").fetchone() != ("ok",):
        raise ValueError("SQLite-Integritätsprüfung fehlgeschlagen.")
    if db.execute("SELECT type FROM sqlite_master WHERE name='rx'").fetchone() != ("table",):
        raise ValueError("RX-Tabelle fehlt.")
    create_schema(out)
    rows = db.execute("""SELECT id, companion, session, ordinal, received_at, frame
                         FROM rx WHERE code=136 ORDER BY id""")
    with out:
        out.executemany("INSERT INTO rx VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                        ((i, alias(dev), alias(session), seq, ts, frame, *decode(frame))
                         for i, dev, session, seq, ts, frame in rows))
    return version


def analyze(backup, password, target):
    target = target.expanduser().absolute()
    if target.resolve().is_relative_to(Path(__file__).resolve().parents[1]):
        raise ValueError("Ausgabe außerhalb des Repositories wählen.")
    target.mkdir(mode=0o700, parents=True, exist_ok=False)
    try:
        with tempfile.TemporaryDirectory(dir=target) as tmp:
            snap = Path(tmp) / "snapshot.db"
            with backup.open("rb") as source, snap.open("xb") as dest:
                digest = snapshot(source, password, dest)
            with closing(sqlite3.connect(snap.as_uri() + "?mode=ro&immutable=1", uri=True)) as db:
                snap.unlink()  # Linux keeps the read-only descriptor until close.
                with closing(sqlite3.connect(target / "rx.sqlite3")) as out:
                    version = export(db, out)
                    report = {"backup_sha256": digest, "schema": version, "devices": summarize(out)}
                    names = {alias(dev): name for dev, name in db.execute("SELECT id,name FROM companion")}
        # Publish the summary only after successful verification and database close.
        (target / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        return report, names
    except BaseException:
        for name in ("rx.sqlite3", "rx.sqlite3-journal", "report.json"):
            (target / name).unlink(missing_ok=True)
        target.rmdir()
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("backup", type=Path)
    parser.add_argument("--out", type=Path, help="Neues Verzeichnis außerhalb des Repositories")
    args = parser.parse_args()
    os.umask(0o077)
    target = args.out or Path.home() / "P5.1" / datetime.now().strftime("%Y%m%d-%H%M%S")
    try:
        if not args.backup.is_file():
            raise ValueError("Sicherungsdatei nicht gefunden.")
        with warnings.catch_warnings():
            warnings.simplefilter("error", getpass.GetPassWarning)
            password = getpass.getpass("Sicherungspasswort (verdeckt): ")
        print("Prüfe Sicherung und extrahiere Funkempfänge …", flush=True)
        report, names = analyze(args.backup, password, target)
        del password
    except InvalidTag:
        sys.exit("Authentifizierung fehlgeschlagen. Passwort oder Datei prüfen.")
    except FileExistsError:
        sys.exit("Ziel existiert bereits. Bitte ein neues Verzeichnis wählen.")
    except (getpass.GetPassWarning, EOFError):
        sys.exit("Für die verdeckte Eingabe bitte ein interaktives Terminal verwenden.")
    except KeyboardInterrupt:
        sys.exit("Import abgebrochen.")
    except (OSError, sqlite3.Error, ValueError, OverflowError) as error:
        sys.exit(f"Import fehlgeschlagen: {error}")
    for dev, item in report["devices"].items():
        print(f"{dev} {names.get(dev, '?')!r}  {item['frames']} RX, "
              f"{sum(item['findings'].values())} Prüfhinweise")
    if not report["devices"]:
        print("Keine 0x88-Empfänge enthalten.")
    print(f"Lokale Auswertung: {target.resolve()}")


if __name__ == "__main__":
    main()
