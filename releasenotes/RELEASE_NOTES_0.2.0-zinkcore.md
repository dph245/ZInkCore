# ZInkCore 0.2.0

The ThinkNode M1 Companion now has a **Nearby** page that shows the last hop of
received floods and directly heard repeater adverts. Known repeaters can show
their contact name. Unresolved hops show their hash, and one-byte hops always
carry a question mark. Press the page button once from Status to open Nearby.
Tap the action button to cycle between newest first, highest SNR and strongest
RSSI. The active sort determines whether each row shows reception age, SNR
or RSSI. For lists longer than nine entries, hold the action button for one
second and release to advance by a full page. Nearby collects receptions
only while its page is open.
Entries expire 30 seconds after their latest reception, including during radio
silence.
See the [ThinkNode M1 e-paper guide](../docs/THINKNODE_M1_EINK.md).

The large monochrome display font uses narrower, bold 8×16 characters.
Nearby can show more of each repeater name next to its measurement. The
font supports German umlauts and ß along with the other Latin letters
supported by the small font.

The display, BLE scan response and Device Information, USB descriptors, and
CLI now identify the firmware as ZInkCore. The MeshCore-compatible device
version field reports `0.2.0-zinkcore`. The CLI `ver` command also shows
the ZephCore 1.18.3 base.

SX126x boards, including the ThinkNode M1, now scan four LoRa symbols
instead of sixteen during channel activity detection. The shorter scan
leaves more of an incoming packet's preamble available for reception.
