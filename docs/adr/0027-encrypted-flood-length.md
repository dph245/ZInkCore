# ADR 0027 — Check encrypted v1 payload lengths before relaying floods

Status: accepted (P5.2e.3, 2026-12-24)

## Context

Six receptions in one T1000-E capture shared a 29-byte REQ payload on six
paths with growing prefixes. A v1 REQ needs four prefix bytes followed by
whole 16-byte blocks. The data support a shared malformed flood. They do
not establish which node introduced the error or how it happened.

Arduino MeshCore 26079dea (src/Mesh.cpp, onRecvPacket and routeRecvPacket)
and ZephCore 5af043e9 accept a nonempty encrypted body for forwarding.
The senders in Mesh.cpp and Utils.cpp emit whole blocks. Local decryption
already rejects incomplete blocks in ZInkCore. A relay normally has no
reason to decrypt a transit packet.

## Decision

For flood and transport flood, check the v1 length in Mesh::routeRecvPacket
before calling the role's allowPacketForward. Require one or more complete
blocks after the hashes, optional public key and MAC. The prefix is four bytes
for REQ, RESPONSE, TXT_MSG and PATH, three for GRP_TXT and GRP_DATA, and
35 for ANON_REQ. The hop hash width does not change this prefix.

## Consequences

The check prevents these malformed payloads from entering relay policy,
path extension and retransmission. Alternative senders using nonstandard
lengths under the same v1 types will lose flood relay service. Aligned
corruption can still pass. This decision adds no payload authentication.

Keep direct transit, other payload types, raw capture, RX accounting and
local handling unchanged. Earlier state changes including seen entries,
twin reception tracking and reply tracking remain in place. A dispatcher
rejection would also change RX statistics. A repeater-only check would
miss forwarding companions.

## Verification

With the same host tests against b3c55838, UNIT-CHAT-014 and UNIT-CHAT-015
queued the malformed 29- and 5-byte flood REQs respectively (469/471).
The new check passes 471/471 normally and with ASan, UBSan and LeakSanitizer.
UNIT-CHAT-016 and UNIT-CHAT-017 pass on both revisions. The simulated radio
checks the raw log, RX counts, role decision and retransmit queue boundary.

For later hardware validation, compare identical bench configurations with
and without the change on an isolated test network. Observe RX logs and
outbound packets for 20-, 29- and 36-byte REQs on both flood routes, with
fresh payloads and forwarding otherwise allowed. Only the 29-byte case
should change. No device or RF validation was performed for this decision.
