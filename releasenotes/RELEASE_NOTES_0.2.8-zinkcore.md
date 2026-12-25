# ZInkCore 0.2.8 (unreleased)

Standard ZInkCore images use MeshCore. ZInkPacket profiles enable the
AX.25 radio path from the same source tree.

## T1000-E charging indicator

The red LED fades while charging and stays on when full. A fast blink means
external power is present with neither charge status asserted. Charging itself is unchanged.

On the Companion, a direct message received while disconnected adds a red
double flash two seconds after each green heartbeat until the app drains
the queue. A new green message flash restarts the two-second interval. At full
charge the flashes become dark gaps. Fast status blinking takes priority.
Use `set leds.hb hb` or `set leds.hb off` to suppress the reminder and keep
the charging indication. `set leds off` suppresses both.

## MeshCore flood forwarding

- Relays now skip encrypted v1 floods with missing or incomplete data blocks,
  including transport floods. Direct routing and raw reception logs are unchanged.

## USB power management

- On controllers with VBUS detection, USB CDC follows cable power. This releases the USB
  clock request on battery, including on the T1000-E Companion USB-KISS profile.
  After a USB disable error, reconnecting the cable now triggers a fresh enable attempt
  on the first plug-in.
  A powered cable can keep USB active even without an enumerating host.

## Radio recovery (t5)

- SX126x, LR11xx and LR20xx verify standby when leaving duty-cycled reception. LR11xx uses a short first wake attempt and keeps the t4 sampler and bounded recovery.
- If a native radio reports neither TX completion nor timeout, the driver ends the operation and checks for a pending TX_DONE before reporting failure. MeshCore and AX.25 keep their existing queue and airtime rules. No automatic TX retry was added.
- RX duty cycling remains off by default. Existing settings are preserved.

## Packet RSSI selection (t6)

- SX126x and LR11xx users can compare packet-average RSSI with the LoRa signal estimate after despreading. Use the local CLI commands `get radio.rssi`, `set radio.rssi signal` and `set radio.rssi packet`. The selection persists across restarts. New installations and upgrades without a stored selection default to `signal`. A saved `packet` setting remains in effect. The noise floor is unchanged.
- On SX126x, an unsuccessful packet status read now ends reception of that packet with an error so cached measurements cannot be reported for a different packet.

## LR11xx RX duty cycle (t4)

- The RSSI sampler allows the receiver to settle after leaving duty cycling. This restores noise-floor measurements and adaptive CAD probes on the T1000-E.
- A BUSY timeout during duty-cycle sampling or IRQ processing triggers a bounded recovery. A single timeout can still delay a Companion command by several seconds. The RX duty-cycle default and LBT policy are unchanged.

## ZephCore 1.19.1 integration

- Companions migrate contacts to block-sized files on first boot. Export contacts before upgrading.
  Older firmware cannot read these files. Saving contacts after a downgrade can replace the migrated list.
  Existing contact limits are unchanged. Adverts without a node type no longer occupy contact slots.
- Contact cleanup now finds leftover files after an interrupted list reduction.
  Restarting migration after a downgrade no longer appends old contacts from
  files beyond a gap in the numbering.
- Wireless Tracker keeps 110 contacts and uses RTC memory for temporary display
  operations. Display text may remain in RAM after a warm reset. XIAO ESP32-C6
  and T-LoRa C6 keep 280 contacts each. Some Wi-Fi code runs from flash on
  these C6 boards, which may lower throughput. All three keep Wi-Fi and BLE.
- Repeaters and forwarders keep manual `filter` commands and full-payload twin detection.
  `backoff` shows unanswered requests. Automatic refusals are off until `backoff on`.
  `backoff clear` only clears learned pairs.
- Sensor and Radiacode remain optional source builds. Standard images do not advertise a ZephCore version tag.

## ZInkPacket Companion

- ZInkPacket Heltec KISS profiles can establish and release up to eight
  simultaneous modulo-8 AX.25 links from the local Companion CLI. Transparent KISS is
  the default at boot. [Commands and test results](../docs/ZINKPACKET_SPRINT_8.md)
- The ZInkPacket AX.25 link can send and receive binary data from the
  local CLI with RR/RNR/REJ flow control.
  [Commands and hardware results](../docs/ZINKPACKET_SPRINT_9.md)
- The ZInkPacket Heltec BLE profile can switch the USB-UART between
  transparent KISS and eight-channel WA8DED. The Companion is available
  over BLE. [WA8DED commands and XPacket setup](../docs/ZINKPACKET_SPRINT_10.md)
  WA8DED applies XPacket's post-connect MAXFRAME request to the selected link.
  The first WA8DED `D` drains accepted host data before disconnecting.
  A second `D` during the drain forces the disconnect.
  Incoming data remain available through `G` after local or remote DISC
  until the channel starts a new link.
  `M UISC` enables the WA8DED monitor. Channel 0 shows AX.25 receive and
  transmit frames, including VIA paths, sequence numbers and payloads.
  [Sprint 21](../docs/ZINKPACKET_SPRINT_21.md)
  WA8DED supports connect text through `U`, the extended pending-channel
  poll on channel 255 and free packet-pool reporting through `@B`.
  [Sprint 22](../docs/ZINKPACKET_SPRINT_22.md)

- AX.25 waits for on-air UA completion before reporting an incoming
  connection. The reply deadline only cancels queued UA frames. Stations
  recover from late setup UA frames with DM. WA8DED reports status 13
  if local receive backpressure and an open REJ coincide.

## Radio

- ZInkPacket Companion AX.25 profiles can select intelligent digipeating
  with `set ax25.digi.mode intelligent`. Up to eight segmented link
  pairs can carry I frames in both directions. Each pair has its own
  flow control and disconnects independently. Additional connects are
  refused at capacity. Transparent digipeating is the boot default.
  A terminal data error releases both segments of the affected pair and
  frees their buffers. [Sprint 19](../docs/ZINKPACKET_SPRINT_19.md)
  A reset with buffered data is refused and both segments close. A reset
  after delivery rebuilds both segments. [Review-Fix A](../docs/ZINKPACKET_REVIEW_FIX_A.md)
  Setup replies can wait through shared radio pauses within the AX.25
  retry window. [Review-Fix B](../docs/ZINKPACKET_REVIEW_FIX_B.md)
  AX.25 T3 keeps responsive idle endpoints and intelligent relay segments
  connected. Set endpoint T3 with WA8DED `@T3` and relay T3 with
  `ax25.digi.idle`. Unanswered polls enter T1/N2 recovery.
  [Sprint 23](../docs/ZINKPACKET_SPRINT_23.md)

- AX.25 transmit windows support 1–7 I frames per link segment with
  cumulative acknowledgements. WA8DED `O` configures endpoint channels
  and `ax25.digi.maxframe` configures intelligent relay segments.
  The boot default is 1. [Sprint 24](../docs/ZINKPACKET_SPRINT_24.md)

- AX.25 shares a dedicated pool of 48 TX entries across endpoint and
  relay segments. Each segment has one guaranteed entry. The remaining
  entries are shared under each link's MAXFRAME limit.
  [Sprint 27](../docs/ZINKPACKET_SPRINT_27.md)

- Intelligent AX.25 relays acknowledge incoming DISC locally and finish
  sending already accepted data before releasing the next segment.
  Explicit VIA paths can combine intelligent and transparent relays.
  [Sprint 29](../docs/ZINKPACKET_SPRINT_29.md)

- Endpoints and intelligent relays report RTT, acknowledged I frames
  and retransmissions per segment. Data T1 and MAXFRAME adaptation
  can be enabled independently. Both are off at boot.
  [Sprint 30](../docs/ZINKPACKET_SPRINT_30.md)

- Accepted AX.25 I frames survive local queue pressure during airtime
  holds. Additional TX entries rotate among waiting intelligent relay
  segments. [Review fixes](../docs/ZINKPACKET_REVIEW_FIX_21_30.md)

- `set radio.txband` configures one regional TX band and airtime limit per
  radio for MeshCore and AX.25. AX.25 is available on radio presets supported
  by the hardware. The optional TX band is off by default.
- `set ax25.digi CALL[-SSID]` optionally enables AX.25 I/S/U digipeating for
  the first unused address of an explicit VIA path. Repeats share
  the existing CAD and airtime budget. The default is off.
- The modulo-8 link and WA8DED host mode accept explicit VIA callsigns
  on connect and use the reversed path for incoming connections.

## ZInkPacket Heltec V3 Hybrid

The separate Heltec V3 Hybrid image adds one MQTT uplink (`mqtt1`) to a MeshCore
repeater with AX.25 transparent and intelligent digipeating. The node reports packet and status
messages on the OnAir-compatible observer topics. The CP2102 port starts in the local CLI for
MeshCore identity, radio, Wi-Fi and the broker. MeshCore Remote Admin also supports MQTT status
and configuration of Wi-Fi and the broker. Admins can query AX.25 links and statistics,
change the relay callsign and mode, and tune idle, MAXFRAME and adaptation over the mesh.
UART switching and payload access stay local. `start ax25` hands the port to KISS or WA8DED.
Press RST or power-cycle the board to restore the USB-UART CLI without a network connection.
Existing `mqtt1` settings remain valid. Move any needed `mqtt2` configuration to an external
multiplexer before upgrading. The next preference save removes `mqtt2`.
See the [profile guide](../docs/HELTEC_V3_HYBRID.md).

## ZInkPacket T1000-E companion profile

The optional `boards/nrf52840/t1000_e/ax25_kiss.conf` build profile adds the
Heltec V3 BLE KISS service alongside MeshCore BLE NUS and USB-CDC KISS.
RX duty cycling defaults to off. On a device with saved settings, check
`get rxduty` and use `set rxduty off` followed by a reboot if needed.

The `t1000_e/nrf52840` image built from `df146cc` with Zephyr
`add26c03d61f` and Zephyr SDK 1.0.1 uses 408,824 bytes of flash and
239,768 bytes of static RAM, leaving 22,376 bytes of RAM outside the
linked image. Compared with the same profile with BLE KISS disabled, the
increase is 6,928 bytes of flash and 3,712 bytes of RAM, including WA8DED
enabled by the existing Kconfig defaults.

PocketMonitor 0.4.0 matches the linked service and characteristic UUIDs,
authenticated writes, notifications and subscription descriptor. The
T1000-E BLE KISS connection, reconnect and runtime stack usage still
require an on-device test. The identical UF2 was previously exercised
over USB-CDC KISS on the T1000-E.
