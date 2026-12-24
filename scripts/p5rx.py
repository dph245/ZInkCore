"""Shared RX format for PocketMonitor exports and proxy captures."""
from datetime import datetime, timezone
import struct

TYPES = ("REQ", "RESPONSE", "TXT_MSG", "ACK", "ADVERT", "GRP_TXT", "GRP_DATA",
         "ANON_REQ", "PATH", "TRACE", "MULTIPART", "CONTROL", "12", "13", "14", "RAW_CUSTOM")
ROUTES = ("transport_flood", "flood", "direct", "transport_direct")


def payload_offset(tag_pos, tag):
    return tag_pos + 1 + (tag & 63) * (1 + (tag >> 6))


def packet(raw):
    """Return type, route, encoded path, flood suffix and structural finding."""
    if not raw:
        return None, None, None, None, "missing_header"
    h = raw[0]
    kind, route = TYPES[(h >> 2) & 15], ROUTES[h & 3]
    pos = 5 if (h & 3) in (0, 3) else 1
    if h >> 6:
        return kind, route, None, None, "unsupported_version"
    if len(raw) <= pos:
        return kind, route, None, None, "missing_path_length"
    tag = raw[pos]
    width, count = 1 + (tag >> 6), tag & 63
    start = pos + 1
    end = payload_offset(pos, tag)
    if width == 4:
        return kind, route, tag, None, "reserved_path_mode"
    if end - start > 64 or end > len(raw):
        return kind, route, tag, None, "invalid_path_length"
    last = None
    if count and (h & 3) < 2 and kind != "TRACE":
        last = raw[end-width:end].hex()
    size = len(raw) - end
    issue = None
    if not 1 <= size <= 184:
        issue = "invalid_payload_length"
    elif kind in ("REQ", "RESPONSE", "TXT_MSG", "PATH", "ANON_REQ", "GRP_TXT", "GRP_DATA"):
        overhead = 35 if kind == "ANON_REQ" else 3 if kind.startswith("GRP_") else 4
        if size < overhead + 16:
            issue = "encrypted_too_short"
        elif (size - overhead) % 16:
            issue = "encrypted_alignment"
    elif kind == "ACK" and size < 4:
        issue = "short_ack"
    elif kind == "ADVERT" and not 100 <= size <= 132:
        issue = "advert_length"
    elif kind == "TRACE":
        if (h & 3) < 2 or tag >= 64 or size < 9:
            issue = "trace_header"
        else:
            step = 1 << (raw[end+8] & 3)
            if (size - 9) % step or count > (size - 9) // step:
                issue = "trace_path"
    return kind, route, tag, last, issue


def decode(frame):
    if not isinstance(frame, bytes) or frame[:1] != b'\x88':
        raise ValueError("RX-Code und Frame widersprechen sich.")
    if len(frame) < 3:
        return (None,) * 7 + ("short_notification",)
    snr, rssi = struct.unpack("bb", frame[1:3])
    return (snr / 4, rssi, len(frame) - 3, *packet(frame[3:]))


def create_schema(out):
    out.execute("""CREATE TABLE rx(
        id INTEGER PRIMARY KEY, device TEXT NOT NULL, session TEXT NOT NULL,
        ordinal INTEGER NOT NULL, received_ms INTEGER NOT NULL, frame BLOB NOT NULL,
        snr_db REAL, rssi_dbm INTEGER, rf_bytes INTEGER, kind TEXT, route TEXT,
        path_tag INTEGER, last_hop TEXT, finding TEXT)""")
    out.execute("CREATE INDEX rx_time ON rx(device,received_ms)")
    out.execute("CREATE INDEX rx_hop ON rx(device,last_hop)")
    out.execute("""CREATE VIEW single_hops AS
        SELECT device,last_hop,min(id) AS rx_id FROM rx
        WHERE length(last_hop)>2 AND finding IS NULL
        GROUP BY device,last_hop HAVING count(*)=1""")


def summarize(db):
    result = {}
    for dev, count, sessions, first, last in db.execute("""
            SELECT device,count(*),count(DISTINCT session),min(received_ms),max(received_ms)
            FROM rx GROUP BY device"""):
        def counts(column):
            return dict(db.execute(f"""SELECT {column},count(*) FROM rx
                WHERE device=? AND {column} IS NOT NULL GROUP BY {column}""", (dev,)))
        def utc(ms):
            return datetime.fromtimestamp(ms / 1000, timezone.utc).isoformat(timespec="milliseconds")
        stats = {"frames": count, "sessions": sessions, "first_utc": utc(first),
                 "last_utc": utc(last), "findings": counts("finding"),
                 "types": counts("kind"), "lengths": counts("rf_bytes")}
        for column in ("snr_db", "rssi_dbm"):
            # Preserve the denominator, including frames without a finding.
            stats[column] = {str(v): [n, k] for v, n, k in db.execute(f"""
                SELECT {column},count(*),sum(finding IS NOT NULL) FROM rx
                WHERE device=? AND {column} IS NOT NULL GROUP BY {column}""", (dev,))}
        stats["single_multi_byte_suffixes"] = db.execute("""
            SELECT count(*) FROM single_hops WHERE device=?""", (dev,)).fetchone()[0]
        result[dev] = stats
    return result
