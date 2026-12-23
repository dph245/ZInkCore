# ZInkCore 0.2.8-t3 – vier Testprofile vom 20. Dezember 2026

Lokales Testpaket `firmware/ZInkCore-0.2.8-t3-Testpaket-4-Profile.zip` mit SHA-256
`20dc2362a3040b02d45dbac21fcff04b6dad563c27e484080b88631c15f1843f`.
Nach dem Entpacken mit `sha256sum -c SHA256SUMS` prüfen. Die Binärdateien
liegen außerhalb von Git. Das frühere Dreierpaket enthält keinen Heltec Companion.

| Gerät und Rolle | Schnittstellen | Kontakte | Flash (B) | RAM bzw. DRAM belegt / frei (B) |
| --- | --- | ---: | ---: | ---: |
| ThinkNode M1 Companion | MeshCore BLE, BLE-KISS, USB-CDC, E-Paper | 350 | 531472 | 248472 / 13672 |
| T1000-E Companion | MeshCore BLE, BLE-KISS, USB-CDC | 350 | 413660 | 240280 / 21864 |
| Heltec V3 Companion | MeshCore BLE, BLE-KISS, CP2102 | 120 | 655700 | 315560 / 65112 |
| Heltec V3 Hybrid-Repeater | MeshCore, AX.25, WLAN, MQTT1, CP2102 | – | 957172 | 362624 / 18048 |

Alle Companions haben 40 Kanäle und 256 Offline-Nachrichten. Die Werte stammen
aus dem Anwendungslinker. Laufzeitspitzen und die vollständige Geräteabnahme bleiben offen.
Die [qualitative HF-Teilabnahme des Hybrid-Repeaters](ZINKCORE_4B2_HELTEC_V3.md#hf-befunde-vom-21-dezember-2026)
vom 21. Dezember bleibt ohne Versionszuordnung. Für die
[Verbindungstests vom 23. Dezember](ZINKCORE_4B2_HELTEC_V3.md#testkonfiguration-vom-23-dezember-2026)
meldete der Testdurchführende für WF1DIG und WF2DIG ZInkCore 0.2.8-t3+hybrid
vom 20.12.2026 auf ZephCore 1.19.1 nach. Die exakten Git-Commits und
Firmware-Hashes der installierten Images sind weiterhin nicht belegt.

## Auswahl und Abnahme

Identität, Kontakte und Einstellungen vorher sichern. Rollenwechsel können das
Dateisystem formatieren. Ältere Firmware kann migrierte Kontakte nicht lesen.

- **M1 und T1000-E** je nach Bootloader entweder UF2 oder das ungeöffnete
  BLE-OTA-ZIP für das jeweilige Board verwenden. M1 startet bei `0x26000` mit
  SoftDevice `0x00B6`, T1000-E bei `0x27000` mit `0x0123`. Anders als beim
  [4b.1-Test](ZINKCORE_4B1_M1.md) ist AX.25 auf beiden aktiv. Beim M1 zusätzlich
  Nearby, E-Paper-Aufwachen und Standby prüfen.
- **Heltec V3** nur für ESP32-S3 mit 8 MiB und passendem Layout. Pro Gerät
  genau eine Datei der gewünschten Rolle verwenden. Das Update an `0x10000`
  behält MCUboot. Das kombinierte Image an `0x0` enthält den Bootloader.
  Nur das kombinierte Companion-Image bringt den für KISS stillen MCUboot mit.
  Der ESP32-ROM kann zuvor Zeichen ausgeben.
- **Companions** in PocketMonitor `ver` und `get kiss.stats` prüfen. MeshCore-NUS
  und BLE-KISS parallel testen. USB startet mit KISS. Beim Heltec 115200 Baud,
  8N1 ohne Flusssteuerung. Im Leerlauf über die Companion-CLI
  `set ax25.uart wa8ded`, dann `get ax25.uart` und am Host `JHOST1`.
  Zurück mit `set ax25.uart kiss`. Siehe [4b.3](ZINKCORE_4B3_KISS.md).
- **Hybrid** zuerst den [Heimtest 4b.2](ZINKCORE_4B2_HELTEC_V3.md) auswerten.
  Zusätzlich [Remote Admin](CLI_commands.md#hybrid-ax25-remote-admin) prüfen.
  Bei inaktiven Paaren Modus abfragen, wechseln, lokal und remote vergleichen
  und zurückstellen. Auch bei aktivem Host die Statistik mit Präfix abrufen.
  UART-Umschaltung und Nutzdatenzugriff müssen remote gesperrt bleiben.
  Der Repeater kann bereits beim Booten senden.

## Build und Nachweise

Basis `ba80f03e` mit den zu diesem Teststand gehörenden Remote-CLI-Änderungen,
ZephCore 1.19.1, Zephyr `e642f1831c70a4596f5187e4c2b25f8e8e7cf5a4` mit Projektpatches,
SDK 1.0.1. In einer isolierten Kopie `ZEPHCORE_FIRMWARE_VERSION` in
`zephcore/CMakeLists.txt` auf `0.2.8-t3-zinkcore` setzen. Das Companion-Feld
in `CompanionMesh.cpp` umfasst 20 Byte inklusive Terminator. Die längere
Kennung `0.2.8-test3-zinkcore` scheiterte beim Kompilieren. Der reguläre
Quellstand meldet weiter 0.2.7. Die Versionsnummer allein identifiziert
weder das Profil noch die installierte MeshCore-Basis.

T1000-E und beide Heltec-Profile wie in den [CI-Builds](../.github/workflows/build.yml)
pristine bauen. Beide Heltec-Builds nutzen Sysbuild, der BLE-Companion benötigt
zusätzlich `mcuboot-quiet.conf`. Für den M1 folgendes Testfragment im Export
als `zephcore/boards/nrf52840/thinknode_m1/ax25_kiss.conf` speichern.

```ini
# BLE Companion with the existing AX.25 KISS GATT service and USB-CDC KISS.
CONFIG_ZEPHCORE_COMPANION_USB=n
CONFIG_ZEPHCORE_AX25_KISS=y
CONFIG_ZEPHCORE_AX25_KISS_BLE=y
CONFIG_CDC_ACM_SERIAL_INITIALIZE_AT_BOOT=y
CONFIG_CDC_ACM_SERIAL_PRODUCT_STRING="ZInkPacket ThinkNode M1 KISS"
CONFIG_UART_CONSOLE=n
CONFIG_SHELL=n
CONFIG_LOG=n
CONFIG_PRINTK=n
CONFIG_BOOT_BANNER=n
CONFIG_ZEPHCORE_LORA_RX_DUTY_CYCLE=n
```

```sh
west build --pristine=always -b thinknode_m1 -d build-m1-kiss zephcore -- -DEXTRA_CONF_FILE=boards/nrf52840/thinknode_m1/ax25_kiss.conf
```

Die Remote-Erweiterung betrifft den Hybrid. Arduino MeshCore
`26079dea`, `examples/simple_repeater/MyMesh.cpp`, delegiert an CommonCLI
und bietet dort keine entsprechende AX.25-Verwaltung. Die lokale Beschränkung
im Fork lag im Rufzeichen-Handler und in der Einbindung der Link-CLI nur
am seriellen Eingang. [ADR 0024](adr/0024-heltec-v3-hybrid-repeater.md)
beschreibt die Aufteilung. Im Vergleich bei gleicher Versionskennung stiegen
Flash um 176 B und statischer DRAM um 8 B.

Host regulär und mit ASan/UBSan je 444/444 einschließlich 18 LittleFS-Fällen.
LeakSanitizer scheiterte unter ptrace, der Sanitizer-Lauf erfolgte ohne Leckprüfung.
Die [CLI-Tests](../tests/unit/ax25_cli_tests.cpp) prüfen den Handler mit
simulierter Ein-/Ausgabe. Eine Funkverbindung oder vollständige Admin-Anmeldung
wird dabei nicht geprüft. UF2-Blöcke und DFU-Daten samt CRC16 wurden mit den
Anwendungen verglichen. Bei beiden Heltec-Profilen wurden MCUboot-Integrität,
Bootloader und Position sowie Bytegleichheit der eingebetteten Anwendung geprüft.

## SHA-256 der ausgelieferten Images

```text
029499c69d7b612a3b5c264757b280633ed14f656dc2734b0b4417b2aabda5e3  ZInkCore-0.2.8-t3-Heltec-V3-Companion-BLE-KISS-merged-0x0.bin
992a9f6a935ecfe2dd85aeb4926cac7aa8f114fb9ffce9905a8c7b9dd1c0d89e  ZInkCore-0.2.8-t3-Heltec-V3-Companion-BLE-KISS-update-0x10000.bin
f393704c90c7c7b823e5f2f60641b1fad368af6f64cd2e5c7b8ba10cab78fd0e  ZInkCore-0.2.8-t3-Heltec-V3-Hybrid-merged-0x0.bin
dce10c6cad51d7751e4d62c7aab8c4c339667f53a1b0c47fd6e8e566a919e45d  ZInkCore-0.2.8-t3-Heltec-V3-Hybrid-update-0x10000.bin
e4c55fb0244465ea6daba9db39eac8142990fce5d3b9a90c69683786bced37b2  ZInkCore-0.2.8-t3-M1-BLE-KISS-OTA.zip
c27fd1fa948291d6fb11895fc036ef2c27ccf56bc0dc315d9d780105a993f1a5  ZInkCore-0.2.8-t3-M1-BLE-KISS.uf2
2380873aeeabedb36827ecbe53041ac8cbdd77cf49ed39d36749dae98eecc443  ZInkCore-0.2.8-t3-T1000-E-BLE-KISS-OTA.zip
285205fca6bff9af3a7041772641c68ea718678503b8416d103d3e65d7b99686  ZInkCore-0.2.8-t3-T1000-E-BLE-KISS.uf2
```
