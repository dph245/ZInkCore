"""Conservative flood grouping for P5.2d. Never export payload or hop hashes."""
from collections import defaultdict
from itertools import groupby

from p5rx import decode, payload_offset

WINDOW_MS = 10000
MIN_RUN = 10


def flood(frame):
    _, _, _, kind, route, tag, _, issue = decode(frame)
    if route not in ("flood", "transport_flood") or tag is None or kind == "TRACE":
        return None
    raw = frame[3:]
    pos = 5 if route == "transport_flood" else 1
    end = payload_offset(pos, tag)
    if tag >> 6 == 3 or end >= len(raw) or end - pos - 1 > 64:
        return None
    width = 1 + (tag >> 6)
    return (raw[:pos], width), raw[pos+1:end], raw[end:], issue


def origins(db, first, context, payload, flagged):
    # Compare an old payload against the aligned tail, never against arbitrary substrings.
    rows = db.execute("""SELECT id,received_ms,frame FROM rx WHERE device=? AND session=?
        AND received_ms>=? AND received_ms<? ORDER BY received_ms,id""",
        (first["device"], first["session"], first["received_ms"] - WINDOW_MS, first["received_ms"]))
    matches = []
    variants = {}
    for row in rows:
        old = flood(row["frame"])
        if not old or old[0] != context or old[3] or row["id"] in flagged:
            continue
        _, path, original, _ = old
        shift = len(payload) - len(original)
        if shift <= 0 or shift % context[1] or shift > 64:
            continue
        equal = [a == b for a, b in zip(original, payload[shift:], strict=True)]
        run = max((sum(group) for same, group in groupby(equal) if same), default=0)
        if run < MIN_RUN:
            continue
        exact = len(path) == shift
        matches.append(dict(rx_id=row["id"], age_ms=first["received_ms"] - row["received_ms"],
                            variant=variants.setdefault(original, len(variants) + 1),
                            shift_bytes=shift, rf_bytes=len(row["frame"]) - 3,
                            path_bytes=len(path), longest_run=run, payload_equal=sum(equal),
                            full_path_shift=exact,
                            body_equal=sum(equal) + sum(a == b for a, b in zip(path, payload[:shift]))
                            if exact else None))
    return matches


class FloodGroups:
    def __init__(self):
        self.by_payload = defaultdict(list)
        self.flagged = set()

    def add(self, row, kind):
        self.flagged.add(row["id"])
        parts = flood(row["frame"])
        if parts:
            context, path, payload, _ = parts
            key = row["device"], row["session"], kind, context, payload
            self.by_payload[key].append((row, path))

    def clusters(self, db, source, label):
        for (device, session, kind, context, payload), items in self.by_payload.items():
            items.sort(key=lambda item: (item[0]["received_ms"], item[0]["id"]))
            start = 0
            while start < len(items):
                first = items[start][0]
                end = start + 1
                while end < len(items) and items[end][0]["received_ms"] - first["received_ms"] <= WINDOW_MS:
                    end += 1
                batch = items[start:end]
                start = end
                if len(batch) < 2:
                    continue
                paths = {}
                members = []
                growth = []
                for row, path in batch:
                    ident = row["id"]
                    # Only a strictly earlier, nonempty prefix supports observed growth.
                    for length in range(len(path) - context[1], 0, -context[1]):
                        parent = paths.get(path[:length])
                        if parent and parent["received_ms"] < row["received_ms"]:
                            growth.append([parent["id"], ident])
                            break
                    paths.setdefault(path, row)
                    members.append(dict(rx_id=ident, path_id=paths[path]["id"],
                                        hops=len(path)//context[1], rf_bytes=len(row["frame"])-3))
                yield dict(source_id=source, device=label(device), session=label(session), kind=kind,
                           payload_bytes=len(payload), hash_bytes=context[1], paths=len(paths),
                           span_ms=batch[-1][0]["received_ms"] - first["received_ms"],
                           members=members, growth=growth,
                           candidates=origins(db, first, context, payload, self.flagged))


def summarize(clusters, count):
    growing = [c for c in clusters if c["growth"]]
    repeated = sum(len(c["members"]) for c in clusters)
    forwarded = sum(len(c["members"]) for c in growing)
    return dict(events=count, repeated_events=repeated, repeated_groups=len(clusters),
                growth_events=forwarded, growth_groups=len(growing),
                outside_growth=count-forwarded, cases=count-forwarded+len(growing))


def markdown(stats, clusters):
    lines = ["", "## P5.2e.1 – Wiederholte auffällige Floods", "",
             f"Auffällige Empfänge insgesamt {stats['events']}. Davon entfallen {stats['growth_events']} auf "
             "Gruppen mit beobachtetem Pfadwachstum. "
             f"Bei einmaliger Zählung dieser Gruppen bleiben {stats['cases']} Verdachtsfälle.",
             "Pfadwachstum und Ähnlichkeit sind Indizien. Fehlerort und Ursprung bleiben offen."]
    for c in clusters:
        lines += ["", f"### Quelle {c['source_id']} · {c['device']} · {c['session']} · {c['kind']}",
                  "", f"{c['payload_bytes']} Byte Nutzdaten, {c['paths']} Pfade in {c['span_ms']} ms.",
                  "Empfänge (Hops) " + ", ".join(f"{m['rx_id']} ({m['hops']})" for m in c["members"]),
                  "", "Beobachtete Pfadpräfixe " + (", ".join(f"{a} → {b}" for a, b in c["growth"]) or "keine")]
        if c["candidates"]:
            lines += ["", "| Frühere RX | Abstand ms | RF-Bytes | Alte Pfadbytes | Versatz | Längster Treffer | Gleiche Bytes inkl. Pfad |",
                      "|---|---:|---:|---:|---:|---:|---:|"]
            for r in c["candidates"]:
                score = f"{r['body_equal']} / {c['payload_bytes']}" if r["full_path_shift"] else "abweichende Pfadlänge"
                lines.append(f"| {r['rx_id']} | {r['age_ms']} | {r['rf_bytes']} | {r['path_bytes']} | "
                             f"{r['shift_bytes']} | {r['longest_run']} | {score} |")
        else:
            lines += ["", "Keine passenden früheren Empfänge."]
    return lines
