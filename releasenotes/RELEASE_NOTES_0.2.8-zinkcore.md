# ZInkCore 0.2.8 · MeshCore Companion

> **ACHTUNG – Vor dem Update unbedingt alle Daten sichern!**
> Beim Wechsel von 0.2.7 auf 0.2.8 wurde der Verlust der Kontakte beobachtet.
> Exportiere insbesondere Kontakte, Identität und Kanäle. Prüfe die Sicherung
> außerhalb des Geräts vor dem Flashen per UF2 oder BLE-OTA.

> **WARNING – Back up all data before updating!**
> Contacts have been lost during upgrades from 0.2.7 to 0.2.8.
> Export contacts, identity and channels and verify the backup off-device
> before installing either the UF2 or the BLE OTA package.

This release covers the Elecrow ThinkNode M1 and Seeed SenseCAP T1000-E
as MeshCore Companions only. Use the file for your device and update method.
After reconnecting, check the contact list and restore missing data from backup.
Keep your backup secure. It may contain private keys.

## T1000-E charging indicator

The red LED fades while charging and stays on when full. A fast blink means
external power is present with neither charge status asserted. Charging itself is unchanged.

On the Companion, a direct message received while disconnected adds a red
double flash two seconds after each green heartbeat until the app drains
the queue. A new green message flash restarts the two-second interval. At full
charge the flashes become dark gaps. Fast status blinking takes priority.
Use `set leds.hb hb` or `set leds.hb off` to suppress the reminder and keep
the charging indication. `set leds off` suppresses both.

## USB power management

- On controllers with VBUS detection, USB CDC follows cable power. This releases the USB
  clock request on battery.
  After a USB disable error, reconnecting the cable now triggers a fresh enable attempt
  on the first plug-in.
  A powered cable can keep USB active even without an enumerating host.

## Radio recovery

- SX126x and LR11xx verify standby when leaving duty-cycled reception. LR11xx uses a short first wake attempt and keeps the RSSI sampler and bounded recovery.
- If a native radio reports neither TX completion nor timeout, the driver ends the operation and checks for a pending TX_DONE before reporting failure. MeshCore keeps its existing queue and airtime rules. No automatic TX retry was added.
- RX duty cycling remains off by default. Existing settings are preserved.

## Packet RSSI selection

- SX126x and LR11xx users can compare packet-average RSSI with the LoRa signal estimate after despreading. Use the local CLI commands `get radio.rssi`, `set radio.rssi signal` and `set radio.rssi packet`. The selection persists across restarts. New installations and upgrades without a stored selection default to `signal`. A saved `packet` setting remains in effect. The noise floor is unchanged.
- On SX126x, an unsuccessful packet status read now ends reception of that packet with an error so cached measurements cannot be reported for a different packet.

## LR11xx RX duty cycle

- The RSSI sampler allows the receiver to settle after leaving duty cycling. This restores noise-floor measurements and adaptive CAD probes on the T1000-E.
- A BUSY timeout during duty-cycle sampling or IRQ processing triggers a bounded recovery. A single timeout can still delay a Companion command by several seconds. The RX duty-cycle default and LBT policy are unchanged.

## ZephCore 1.19.1 integration

- Companions attempt to migrate contacts to block-sized files on first boot. Export contacts before upgrading.
  Older firmware cannot read these files. Saving contacts after a downgrade can replace the migrated list.
  Existing contact limits are unchanged. Adverts without a node type no longer occupy contact slots.
- Contact cleanup now finds leftover files after an interrupted list reduction.
  Restarting migration after a downgrade no longer appends old contacts from
  files beyond a gap in the numbering.

- The optional `set radio.txband` command configures a transmit band and airtime limit. It is off by default.
