# ZInkCore 0.2.1

This version brings in ZephCore dev through `eb84ba2` with the updated
Zephyr base. The ThinkNode M1 Companion retains the Nearby Last Heard
page and the bold 8×16 font.

- SX126x channel activity detection scans four LoRa symbols at the
  default setting. The radio check leaves more of an incoming preamble
  available for reception.
- The E-Paper controller enters deep sleep when the display turns off
  and wakes for the next draw.
