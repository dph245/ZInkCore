# ZInkCore 0.2.5

## ThinkNode M1 Companion

- Each page of an incoming direct message shows the date and time the M1
  received it. The display uses the UTC offset set with `set tz.offset`.
  Messages received before the device clock was set show `Time unavailable`.
- Common emoji such as 🙂, 😂, ❤️, 👍, 🔥 and 🫎 appear as monochrome symbols
  in message text. Unsupported characters appear as `?`.
- The on-screen hints match the buttons on the case. On Status, press
  **O** (Function Button) to refresh or **V** (Page Turn Button) to advance.
- The open GPS page refreshes after a confirmed fix and shows its satellite
  count, latitude, longitude and altitude.

## GPS and radio

- GPS time sync rejects invalid receiver dates and times, including
  February 29 in a non-leap year.
- ZephCore 1.18.3 updates the busy-channel transmit queue and SX126x receive
  duty-cycle handling. Repeaters suppress damaged copies of recently
  forwarded floods. A clock that runs fast now slows down until it matches
  the corrected time, keeping mesh timestamps moving forward.
- The new Forwarder role connects two networks using a board with two
  LoRa radios. See the [Forwarder guide](../docs/FORWARDER.md).

The ZephCore update also changes the `gps` CLI output and removes
`backoff.multiplier`. See the [ZephCore 1.18.3 release notes](RELEASE_NOTES_1.18.3-zephcore.md).

## Firmware files

| Board | Roles | Files per role |
| --- | --- | --- |
| ThinkNode M1 | Companion and Repeater | UF2 and DFU ZIP |
| SenseCAP T1000-E | Companion and Repeater | UF2 and DFU ZIP |
| Heltec WiFi LoRa 32 V3 | Companion and Repeater | MCUboot full image (`-merged.bin`) and app update (`-update.bin`) |
