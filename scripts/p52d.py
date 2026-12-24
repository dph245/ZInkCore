#!/usr/bin/env python3
"""Offline-Analyse abgeschlossener P5.1- und P5.2f-Datenbanken."""
import argparse
from collections import Counter, defaultdict
from contextlib import closing, ExitStack
import csv
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import sqlite3
import tempfile

from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey

import p52e
from p5rx import decode, payload_offset

PROFILE = "sf8-bw62.5-cr48-explicit-crc-ldro-off"
METRICS = ("rx", "structural", "checked", "valid", "invalid", "findings",
           "unique", "ambiguous", "missing", "diff_bytes", "uniform_blocks")


def band(snr):
    if snr is None:
        return "?"
    if snr >= 0:
        return "A"
    if snr >= -5:
        return "B"
    if snr >= -10:
        return "C"
    return "D" if snr > -12 else "E"


def verified(payload):
    try:
        key = Ed25519PublicKey.from_public_bytes(payload[:32])
        key.verify(payload[36:100], payload[:36] + payload[100:])
        return True
    except InvalidSignature:
        return False


def differences(payload, reference, offset, profile):
    rows = []
    blocks = defaultdict(list)
    for i, (a, b) in enumerate(zip(payload, reference, strict=True)):
        xor = a ^ b
        if not xor:
            continue
        rf = i + offset
        locations = []
        for half in range(2):
            nibble = (xor >> (4 * half)) & 15
            location = ""
            if profile and nibble:
                # One RF nibble in the explicit header block, then eight per block.
                block, slot = divmod(2 * rf + half - 1, 8)
                location = f"{block}/{slot}"
                blocks[block].append(nibble)
            locations.append(location)
        rows.append((i, rf, f"{xor:02x}", xor & 15, xor >> 4, *locations))
    uniform = {b: values[0] for b, values in blocks.items()
               if len(values) == 8 and len(set(values)) == 1}
    return rows, uniform


class Stats:
    def __init__(self):
        self.counts = Counter(dict.fromkeys(METRICS, 0))
        self.valid = set()
        self.all_ads = set()
        self.patterns = Counter()

    def add(self, values, digest, pattern):
        self.counts.update(values)
        if digest:
            self.all_ads.add(digest)
            if values["valid"]:
                self.valid.add(digest)
        if pattern:
            self.patterns[pattern] += 1

    def result(self):
        return dict(self.counts, distinct_checked=len(self.all_ads), distinct_valid=len(self.valid),
                    patterns=dict(self.patterns))


def fingerprint(path):
    if any(Path(str(path) + suffix).exists() for suffix in ("-wal", "-shm", "-journal")):
        raise ValueError("Nur abgeschlossene Datenbanken ohne SQLite-Begleitdateien verwenden.")
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def label(value):
    if re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9._-]{0,47}", value):
        return value
    return hashlib.sha256(value.encode()).hexdigest()[:16]


def inspect_source(db):
    db.execute("PRAGMA trusted_schema=OFF")
    db.execute("PRAGMA temp_store=MEMORY")
    if db.execute("PRAGMA quick_check(1)").fetchone()[0] != "ok":
        raise ValueError("SQLite-Integritätsprüfung fehlgeschlagen.")
    tables = {r[0] for r in db.execute("SELECT name FROM sqlite_master WHERE type='table'")}
    if "rx" not in tables:
        raise ValueError("RX-Tabelle fehlt.")
    if not {"rf_bytes", "finding", "ordinal"} <= {r[1] for r in db.execute("PRAGMA table_info(rx)")}:
        raise ValueError("P5-RX-Schema fehlt.")
    if "capture" not in tables:
        return {"source": "P5.1", "firmware": "unknown", "rxduty": "unknown"}
    capture, = db.execute("SELECT * FROM capture")
    if db.execute("SELECT 1 FROM rx WHERE device!=? OR session!=? LIMIT 1",
                  (capture["device"], capture["session"])).fetchone():
        raise ValueError("Inkonsistente Recorder-Sitzung.")
    meta = {k: capture[k] for k in ("started_ms", "ended_ms", "invalid", "dropped", "idle_s")}
    meta.update({k: label(capture[k]) for k in ("device", "session", "firmware", "rxduty", "reason")})
    meta["gaps"] = db.execute("SELECT count(*) FROM gaps").fetchone()[0]
    meta["incomplete"] = bool(meta["reason"] != "eof" or meta["ended_ms"] is None
                              or meta["invalid"] or meta["dropped"])
    return dict(meta, source="P5.2f")


def events(db):
    for row in db.execute("SELECT id,device,session,received_ms,frame FROM rx ORDER BY id"):
        if type(row["received_ms"]) is not int or type(row["id"]) is not int:
            raise ValueError("Ungültige RX-Metadaten.")
        frame = row["frame"]
        snr, _, size, kind, _, tag, _, issue = decode(frame)
        payload = None
        offset = None
        if kind == "ADVERT" and not issue:
            offset = payload_offset(5 if (frame[3] & 3) in (0, 3) else 1, tag)
            payload = frame[3 + offset:]
        yield row, snr, size, kind, issue, payload, offset


def key_for(row, payload):
    return row["device"], row["session"], payload[32:36], len(payload)


def analyze_source(db, number, profile, findings, comparisons, total, groups, cells):
    # Keep only verified candidates. A second pass also sees later references.
    floods = p52e.FloodGroups()
    refs = defaultdict(list)
    valid = set()
    for row, _, _, _, _, payload, _ in events(db):
        if payload and verified(payload):
            valid.add(row["id"])
            refs[key_for(row, payload)].append((row["received_ms"], row["id"], payload))
    for row, snr, size, kind, issue, payload, offset in events(db):
        device, session = label(row["device"]), label(row["session"])
        group = (number, device, session)
        rxid = row["id"]
        prefix = (*group, rxid)
        mod = size % 4 if size is not None else "?"
        values = Counter(rx=1)
        digest = pattern = None
        status = status_blocks = ""
        candidates = {}
        if issue:
            values["structural"] = 1
        if payload:
            digest = hashlib.sha256(payload).digest()
            values["checked"] = 1
            if rxid in valid:
                values["valid"] = 1
            else:
                issue = "invalid_signature"
                values["invalid"] = 1
                for ms, rid, data in refs[key_for(row, payload)]:
                    if abs(ms - row["received_ms"]) <= 10000:
                        candidates.setdefault(data, []).append(rid)
                status = ("missing" if not candidates else
                          "unique" if len(candidates) == 1 else "ambiguous")
                values[status] = 1
                if status == "unique":
                    reference, ids = next(iter(candidates.items()))
                    diffs, blocks = differences(payload, reference, offset, profile)
                    values["diff_bytes"] = len(diffs)
                    values["uniform_blocks"] = len(blocks)
                    pattern = ",".join(f"{d[1]-diffs[0][1]}={d[2]}" for d in diffs)
                    for diff in diffs:
                        comparisons.writerow((*prefix, " ".join(map(str, ids)), *diff))
                    if blocks:
                        status_blocks = " ".join(f"{b}={v:x}" for b, v in blocks.items())
        if issue:
            values["findings"] = 1
            floods.add(row, kind)
            findings.writerow((*prefix, row["received_ms"], kind, size, mod, snr, issue,
                               status, len(candidates), values["diff_bytes"], values["uniform_blocks"], status_blocks))
        for stats in (total, groups[number, device, "*"], groups[group],
                      cells[(*group, size, mod, snr, band(snr))],
                      cells[(number, device, "*", "*", mod, "*", band(snr))]):
            stats.add(values, digest, pattern)
    return floods.clusters(db, number, label)


def writer(stack, folder, name, columns):
    out = stack.enter_context((folder / name).open("w", newline="", encoding="utf-8"))
    csv_out = csv.writer(out)
    csv_out.writerow(["source_id", "device", "session", *columns.split()])
    return csv_out


def report(folder, paths, profile):
    total = Stats()
    sources = {}
    clusters = []
    groups, cells = defaultdict(Stats), defaultdict(Stats)
    with ExitStack() as stack:
        findings = writer(stack, folder, "findings.csv",
                          "rx_id received_ms kind rf_bytes mod4 snr_db finding match variants diff_bytes uniform_blocks block_nibbles")
        comparisons = writer(stack, folder, "comparisons.csv",
                             "rx_id references payload_offset rf_offset xor low high low_block_slot high_block_slot")
        columns = tuple(Stats().result())
        lengths = writer(stack, folder, "length_snr.csv",
                         "rf_bytes mod4 snr_db band " + " ".join(columns))
        seen = set()
        for number, path in enumerate(paths, 1):
            path = path.expanduser().resolve(strict=True)
            digest = fingerprint(path)
            if digest in seen:
                raise ValueError("Doppelte Datenbank.")
            seen.add(digest)
            with closing(sqlite3.connect(path.as_uri() + "?mode=ro&immutable=1", uri=True)) as db:
                db.row_factory = sqlite3.Row
                sources[number] = dict(inspect_source(db), sha256=digest)
                clusters.extend(analyze_source(db, number, profile, findings, comparisons, total, groups, cells))
            if digest != fingerprint(path):
                raise ValueError("Datenbank während der Analyse verändert.")
        for key, stats in cells.items():
            data = stats.result()
            lengths.writerow((*key, *(json.dumps(data[k]) if k == "patterns" else data[k]
                                     for k in columns)))
    result = dict(profile=profile, sources=sources, total=total.result(),
                  groups=[dict(source_id=n, device=d, session=s, **stats.result())
                          for (n, d, s), stats in groups.items()])
    result["floods"] = dict(p52e.summarize(clusters, total.counts["findings"]), clusters=clusters)
    by_mod = defaultdict(Counter)
    for (n, device, session, _, mod, _, _), cell in cells.items():
        by_mod[n, device, session][str(mod)] += cell.counts["findings"]
    for group in result["groups"]:
        selected = [c for c in clusters if c["source_id"] == group["source_id"]
                    and c["device"] == group["device"] and group["session"] in ("*", c["session"])]
        group["floods"] = p52e.summarize(selected, group["findings"])
        outside = by_mod[group["source_id"], group["device"], group["session"]]
        for c in selected:
            if c["growth"]:
                outside.subtract(str(m["rf_bytes"] % 4) for m in c["members"])
        group["floods"]["outside_by_mod4"] = dict(outside)
    (folder / "summary.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    lines = ["# P5.2d – Empfangsanalyse", "", f"PHY-Profil {profile or 'nicht angegeben'}", "",
             "Die Zählung umfasst aufgezeichnete Empfänge. Überlappende Quellen können dieselben Empfänge enthalten.",
             "Eine ungültige Signatur belegt keine bestimmte Fehlerursache.", ""]
    for n, meta in sources.items():
        lines.append(f"- Quelle {n} · {meta['source']} · Firmware {meta['firmware']} · RX-Duty {meta['rxduty']}")
        if "reason" in meta:
            lines.append(f"  - {meta['reason']} · {meta['invalid']} ungültige Zeilen · "
                         f"{meta['dropped']} verworfen · {meta['gaps']} Lückeneinträge"
                         + (" · **unvollständig**" if meta["incomplete"] else ""))
    lines += ["", "| Quelle / Gerät | RX | Struktur | ADVERT geprüft | ungültig | Auffällig |",
              "|---|---:|---:|---:|---:|---:|"]
    for name, stats in [(f"{n} / {d}", v) for (n, d, s), v in groups.items() if s == "*"] + [("Gesamt", total)]:
        c = stats.counts
        lines.append(f"| {name} | {c['rx']} | {c['structural']} | {c['checked']} | {c['invalid']} | {c['findings']} |")
    c = total.counts
    lines += ["", f"Referenzen für ungültige ADVERTs · {c['unique']} eindeutig, "
              f"{c['ambiguous']} mehrdeutig, {c['missing']} ohne Treffer.",
              f"Abweichende Bytes gesamt · {c['diff_bytes']}.",
              f"Unterschiedliche gültige ADVERT-Nutzdaten · {len(total.valid)}."]
    if profile:
        lines.append(f"Vollständige Blöcke mit identischem XOR-Nibble · {c['uniform_blocks']}.")
    lines += ["", "## RF-Länge und schwache Signale", "",
              "Die letzte Spalte zählt alle Auffälligkeiten unter den Empfängen mit SNR ≤ −12 dB.", "",
              "| Quelle / Gerät | Länge | RX | Struktur | Ungültig / geprüft | Auffällig / RX bei ≤ −12 dB |",
              "|---|---|---:|---:|---:|---:|"]
    for n, device, session in groups:
        if session != "*":
            continue
        for mod in range(4):
            buckets = {b: cells[n, device, "*", "*", mod, "*", b].counts for b in "ABCDE"}
            counts = sum(buckets.values(), Counter())
            weak = buckets["E"]
            lines.append(f"| {n} / {device} | 4n+{mod} | {counts['rx']} | {counts['structural']} | "
                         f"{counts['invalid']} / {counts['checked']} | {weak['findings']} / {weak['rx']} |")
    lines.extend(p52e.markdown(result["floods"], clusters))
    for group in result["groups"]:
        stats = group["floods"]
        if group["session"] == "*" and stats["growth_groups"]:
            lines += ["", f"Quelle {group['source_id']} · {group['device']} · "
                      f"{stats['events']} auffällige RX, {stats['cases']} Verdachtsfälle. "
                      f"Außerhalb der Gruppen mit Pfadwachstum liegen {stats['outside_growth']} RX, "
                      f"davon {stats['outside_by_mod4'].get('3', 0)} mit Länge 4n+3."]
    (folder / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return result


def analyze(paths, target, profile=None):
    if profile not in (None, PROFILE) or not paths:
        raise ValueError("Quelle oder Profil prüfen.")
    target = target.expanduser().resolve()
    if target.is_relative_to(Path(__file__).resolve().parents[1]) or target.exists():
        raise ValueError("Neues Ziel außerhalb des Projekts wählen.")
    target.parent.mkdir(parents=True, mode=0o700, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as tmp:
        result = report(Path(tmp), paths, profile)
        target.mkdir(mode=0o700)
        for file in Path(tmp).iterdir():
            file.chmod(0o600)
            file.rename(target / file.name)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sources", nargs="+", type=Path)
    parser.add_argument("--profile", choices=[PROFILE])
    parser.add_argument("--out", type=Path, default=Path.home() / "P5.2d" / datetime.now().strftime("%Y%m%d-%H%M%S"))
    args = parser.parse_args()
    os.umask(0o077)
    try:
        summary = analyze(args.sources, args.out, args.profile)
    except (ValueError, sqlite3.Error, OSError, TypeError, IndexError):
        parser.exit(1, "Analyse fehlgeschlagen. Quellen, Schema und neues Ziel prüfen.\n")
    print(f"{summary['total']['rx']} RX, {summary['total']['findings']} Auffälligkeiten · {args.out}")
