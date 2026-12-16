# ZephCore 1.19.1 – Buildvergleich vom 16. Dezember 2026

Ausgangsstand `f003fbab` mit Zephyr `add26c03d61f` gegen den lokalen
Integrationsstand ab `28741f1` mit den Speicheränderungen aus Meilenstein 3
und Zephyr `e642f1831c70`. Getrennte west-Workspaces unter
`build-tests/m3/{old,new}`, gepinnte Module und geprüfte Espressif-Blobs,
west 1.5.0, Zephyr SDK 1.0.1. Die Vergleichsbuilds verwenden frische
Buildverzeichnisse (`--pristine=always`), ESP32 zusätzlich `--sysbuild`.

## Linkerwerte

Alle Angaben in Byte. Flash bezeichnet das Segment FLASH der Anwendung,
RAM bei nRF52840 das Segment RAM, bei S3 dram0_0_seg und bei C6 sram0_0_seg.
Die letzte Spalte zeigt den verbleibenden Platz im jeweiligen Segment.
Beim S3 überlappt IRAM mit DRAM. Der RTC-Speicher ist separat ausgewiesen.
Bootloader, Dateisystem und Laufzeitspitzen sind in diesen Angaben nicht enthalten.

| Profil | Kontakte | Flash alt | Flash neu | Δ Flash | RAM alt | RAM neu | Δ RAM | Frei neu |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M1 Companion | 350 | 507212 | 509376 | 2164 | 226784 | 226848 | 64 | 35296 |
| M1 Repeater | – | 303488 | 307620 | 4132 | 92252 | 94492 | 2240 | 167652 |
| M1 Room Server | – | 297356 | 297964 | 608 | 91804 | 91932 | 128 | 170212 |
| T1000-E Companion | 350 | 389348 | 391528 | 2180 | 218592 | 218656 | 64 | 43488 |
| T1000-E BLE/USB-KISS | 350 | 410636 | 412832 | 2196 | 240280 | 240280 | 0 | 21864 |
| T-Echo Companion | 350 | 435908 | 438072 | 2164 | 221856 | 221856 | 0 | 40288 |
| Heltec V3 Hybrid | – | 956804 | 956996 | 192 | 377928 | 362616 | -15312 | 18056 |
| Heltec V3 WLAN | 120 | 879604 | 879668 | 64 | 328744 | 330240 | 1496 | 50432 |
| Heltec V3 BLE | 120 | 654404 | 654436 | 32 | 292960 | 294376 | 1416 | 86296 |
| Heltec V3 BLE/UART-KISS | 120 | 655668 | 655700 | 32 | 314160 | 315560 | 1400 | 65112 |
| Heltec V3 TCP-KISS | 120 | 882340 | 882404 | 64 | 362160 | 363656 | 1496 | 17016 |
| Wireless Tracker | 110 | 1026676 | 1026756 | 80 | 380096 | 378072 | -2024 | 2600 |
| XIAO ESP32-C6 | 280 | 1221588 | 1221636 | 48 | 490816 | 485424 | -5392 | 5600 |
| T-LoRa C6 | 280 | 1221476 | 1221524 | 48 | 490288 | 484896 | -5392 | 6128 |
| RAK4631 Sensor | – | – | 390168 | – | – | 105620 | – | 156524 |
| RAK4631 Repeater + Radiacode | – | – | 385328 | – | – | 110484 | – | 151660 |

## Speichergrenzen

- Der erste Link mit 1.19.1 überschritt das Limit beim Wireless Tracker um
  856 B, beim XIAO C6 um 1184 B und beim T-LoRa C6 um 656 B. Der neue
  SPI-Treiber enthält zusätzliche IRAM-Routinen für Bitstreams. Beim Tracker
  entfallen auf spi_esp32_spim.c.obj in den gemeinsamen RAM-Bereichen der
  pre0-Map 1352 B mehr. Die Compileroption -Oz beseitigte den Überlauf
  bei Tracker und XIAO nicht.
- Beim Tracker nutzt die temporäre Zeichenliste jetzt 3456 B im RTC Slow RAM
  ab 0x50000034. Dessen Belegung steigt von 52 auf 3508 von 8192 B.
  Das ist eine Verlagerung. Über beide Segmente zusammen steigt die Belegung
  um 1432 B. Die Uhrdaten bleiben bei 0x5000002c und 0x50000030.
  Die 72 Operationen, die Textlänge und der Ausgabepuffer bleiben erhalten.
  RTC-RAM kann zuletzt dargestellten Text nach einem Neustart enthalten.
  Der Zähler liegt im normalen BSS und startet bei null.
- Auf beiden C6 verschiebt Zephyrs Option ESP32_WIFI_EXTRA_IRAM_OPT=n
  zusätzliche WLAN-Routinen ins Flash. Die XIAO-Map zeigt für den ersten
  belegten Abschnitt .wifiextrairam den Wechsel von 0x40819272 nach
  0x4200667a. Der WLAN-Durchsatz kann sinken. Die Voreinstellung gilt für
  WLAN-Companions mit Bluetooth ohne PSRAM. Auf dem S3 war sie bereits aus.
  Heap, Stackgrößen, Pufferzahlen und Queuegrößen wurden für alle drei
  Profile anhand der generierten Konfigurationen verglichen.
- Beim Hybrid steigt die DRAM-Reserve von 2744 auf 18056 B. Im ELF bleiben
  ein MQTT-Thread mit 12288 B Stack und eine Queue mit 3084 B. Der Vergleich
  enthält sowohl das Update als auch die Umstellung auf mqtt1 aus 2a.

## Profile und Prüfgrenzen

Board-Standard für die reinen Companions. Heltec V3 verwendet standardmäßig
WLAN. Der reine BLE-Vergleich verwendet zusätzlich no_wifi_companion.conf,
BT=y, WIFI=n und NETWORKING=n als lokale Prüfeinstellung. Die KISS-Profile
verwenden die jeweiligen ax25_kiss.conf bzw. ax25_kiss_tcp.conf.
Heltec BLE-KISS ergänzt no_wifi_companion.conf und die MCUboot-Fragmente
mcuboot.conf und mcuboot-quiet.conf. M1 verwendet repeater.conf bzw.
room_server.conf, der Hybrid repeater.conf, repeater_uplink.conf und
hybrid_repeater.conf. RAK4631 verwendet sensor.conf bzw. repeater.conf
mit radiacode.conf. Diese zwei Prüfbuilds haben keinen Altvergleich.

Für Sysbuild-Vergleiche die Fragmente immer beim frischen Aufbau mitgeben.
Eine zusätzliche inkrementelle Neukonfiguration ohne erneute Profilangaben
klassifizierte den Hybrid als Companion und änderte bei den BLE-Profilen
die Speicherbelegung. Die vollständigen frischen Builds sind maßgeblich.

Die generierten Konfigurationen erhalten die Kontaktgrenzen und 256
Offline-Nachrichten in allen elf Companion-Profilen. Die ELF-Prüfung umfasst
Chunk-Speicherung, M1 Nearby, die Trennung von MeshCore und AX.25, die
jeweiligen KISS-Transporte, WA8DED bei seriellen Profilen, beide Filter,
Twin Guard sowie Sensor- und Radiacode-Symbole. UF2-Blockfolge, Adressen
und Nutzdaten wurden gegen die BIN-Dateien geprüft, bei ESP32 der
MCUboot-Header der signierten Anwendung. Keine kryptografische Abnahme.

Je 430/430 Hostfälle regulär und mit Sanitizern, 48 Board-Manifeste ohne
Fehler. Die Builds enthalten bestehende Warnungen, unter anderem zu
SETTINGS_FILE_PATH und zur möglichen Textkürzung in eink_nearby.c.
Keine Geräte-, Funk-, Panel-, Standby-, Durchsatz- oder Brokerprüfung.
Vor späteren Gerätetests Kontakte exportieren. Die ältere Firmware liest
das neue Chunk-Format nicht.
