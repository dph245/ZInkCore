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

The large display font now renders German umlauts and ß in node and repeater
names, along with the other Latin letters supported by the small font.

The display, BLE scan response and Device Information, USB descriptors, and
CLI now identify the firmware as ZInkCore. The MeshCore-compatible device
version field reports `0.2.0-zinkcore`. The CLI `ver` command also shows
the ZephCore 1.18.3 base.
