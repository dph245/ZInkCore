# Meilenstein 4b.3 – MeshCore Companion mit AX.25

16. Dezember 2026 · ZInkCore 0.2.8-test · ZephCore 1.19.1 · Hardwareabnahme offen

Alle drei Images melden die Version `0.2.8-test-zinkcore`. Den Dateinamen und
die Prüfsumme festhalten, da auch die reinen MeshCore-Images aus 4b.1 diese
Version tragen. Ein lokales `get kiss.stats` prüft die KISS-Funktion.

| Ordner | MeshCore | AX.25 | Kontakte |
| --- | --- | --- | ---: |
| T1000-E-BLE-USB-KISS | BLE | BLE-KISS und USB-CDC, wahlweise WA8DED am USB-Port | 350 |
| Heltec-V3-BLE-UART-KISS | BLE | BLE-KISS und CP2102-UART, wahlweise WA8DED am UART | 120 |
| Heltec-V3-WLAN-TCP-KISS | TCP 5000 | TCP-KISS 8001, USB-UART zur WLAN-Einrichtung | 120 |

Pro Profil 40 Kanäle, 256 Offline-Nachrichten, 8 lokale AX.25-Links,
8 segmentierte Digi-Paare und 48 AX.25-TX-Poolplätze. Auf dem Heltec
bleiben BLE und WLAN getrennte Companion-Profile. Der WLAN-Build hat
keinen WA8DED-Hostport. Die Hardware ist Heltec WiFi LoRa 32 V3, ESP32-S3
mit 8 MiB. Das Hybrid-Repeater-Image aus 4b.2 gehört zu einer anderen Rolle.

## Auswahl vor dem Update

1. Identität, Kontakte und Einstellungen privat sichern und den Export prüfen.
   Ein Wechsel zwischen Repeater und Companion kann den Speicher formatieren.
   Alte Firmware kann das neue Kontaktformat nicht lesen. Kein ungesichertes
   Downgrade. Für den Test möglichst ein bestehendes Companion-Gerät verwenden.
2. Gesamtpaket entpacken und im entpackten Verzeichnis unter Linux
   `sha256sum -c SHA256SUMS` aufrufen. Nur eine zum Profil passende Datei wählen.
3. T1000-E mit passendem Adafruit-Bootloader und SoftDevice 0x0123.
   Entweder UF2 im USB-Bootloader verwenden oder das innere BLE-OTA.zip
   ungeöffnet an den DFU-Client übergeben. Bei kompatibler laufender
   Firmware startet `start ota` den BLE-DFU-Modus.
4. Heltec mit passendem MCUboot und identischem Layout. Für ein bestehendes
   passendes Profil das **update-0x10000.bin** an 0x10000 verwenden.
   **merged-0x0.bin** enthält Bootloader und Anwendung und gehört an 0x0.
   Nur das kombinierte Image bringt beim Wechsel zum BLE-Profil auch
   den für binäres KISS stillen MCUboot mit. Ein App-Update behält den
   bisherigen Bootloader und dessen mögliche UART-Ausgaben. Kein Vollerase
   erforderlich. Vorher Port, MAC, vollständige Sicherung und Partitionslayout
   prüfen. Slot 1 beginnt bei 0x3d6000, NVS bei 0x79c000, LittleFS bei
   0x7a0000. Das angeschlossene Gerät wurde nicht überprüft.

## Testablauf und Kriterien

- Nach Start und Neustart Version, öffentlichen Schlüssel, Kontakte, Kanäle,
  Funkparameter und Einstellungen mit dem Ausgangsstand vergleichen.
  Bei Abweichungen vor weiteren Schreibvorgängen stoppen. Keine privaten
  Schlüssel, Passwörter oder unbereinigten Terminalprotokolle weitergeben.
- BLE-Profile mit PocketMonitor verbinden. MeshCore-NUS und KISS-GATT
  getrennt entdecken und abonnieren. Nach Reconnect erneut abonnieren.
  Einen gültigen AX.25-Empfang am seriellen Port und am BLE-KISS-Client
  vergleichen. `get kiss.stats` und `get kiss.ble.stats` über die lokale
  MeshCore-CLI vor und nach dem Test erfassen. T1000-E verwendet hier USB
  für KISS. Eine gespeicherte RX-Duty-Cycle-Einstellung bleibt wirksam.
- Serielle KISS-Ports starten mit KISS Port 0 Data. Heltec mit 115200 Baud,
  8N1, ohne Flusssteuerung. WA8DED separat bei ruhendem UART, ohne aktive
  Links und ohne ausstehende TX-Aufträge testen. In der lokalen Companion-CLI
  `set ax25.uart wa8ded` wählen, mit `get ax25.uart` prüfen und im Host
  JHOST1 verwenden. Kanal 1 und 8, Connect, Daten und Disconnect prüfen.
  Im Leerlauf über `set ax25.uart kiss` zurückwechseln. Nach Reset gilt
  wieder KISS. Die UART-Übergabe des Hybrid-Repeaters ist hier nicht nötig.
- Heltec WLAN per USB-UART mit 115200 Baud, 8N1 einrichten. Terminalmitschnitt
  wegen Befehlsecho deaktivieren. `set wifi.ssid <SSID>`, `set wifi.pwd <Wert>`,
  `set wifi.enabled 1`, `reboot`, danach `get wifi.status` und `get wifi.ip`.
  Nur in einem vertrauenswürdigen Netz betreiben. Beide TCP-Dienste sind
  unverschlüsselt. TCP 5000 und 8001 parallel prüfen. Jeden Client einzeln
  trennen und erneut verbinden. Der jeweils andere Dienst soll weiterlaufen.
- Mit geeigneter Antenne, zulässigen Funkparametern und bekannter Gegenstelle
  eine bestätigte MeshCore-DM und AX.25-Daten übertragen. KISS-Escapes,
  Wiederanlauf nach Verbindungsabbruch und gemeinsame Airtime prüfen.
  Funkmitschnitt und App-Anzeige getrennt beurteilen. Ergebnis, Zeitpunkt,
  Gegenstelle und Profil dokumentieren. Nicht geprüfte Punkte offen lassen.

## Buildnachweis

Integrationsbranch `codex/zephcore-1191-integration`, Quellstand `2d3b77b`.
Nur im isolierten Buildexport wurde die Versionskennung auf 0.2.8-test-zinkcore
gesetzt. Zephyr e642f1831c70, SDK 1.0.1. Frische Builds nach den drei
KISS-Profilen der CI, ESP32 mit Sysbuild. Aktive Kconfig-Werte gegenüber
4a.1 unverändert bis auf die Versionskennung bei BLE. ELF-Symbole für
MeshCore, Kontaktmigration, AX.25 und die jeweiligen Transporte geprüft.

| Profil | FLASH in Byte | RAM bzw. DRAM belegt | Frei im Linkersegment |
| --- | ---: | ---: | ---: |
| T1000-E | 413664 | 240280 | 21864 |
| Heltec V3 BLE | 655700 | 315560 | 65112 |
| Heltec V3 WLAN | 882388 | 363656 | 17016 |

Hosttests regulär und mit Sanitizern je 442/442, 48 Board-Manifeste fehlerfrei.
T1000-E UF2 ab 0x27000 und DFU-Daten inklusive CRC16 gegen das Build-Binary
geprüft. Beide ESP32-S3-Images auf Bootloader-Prüfsumme, Position und
Bytegleichheit der Anwendung sowie MCUboot-SHA-256 geprüft. Keine
Herausgebersignatur. Keine Aussage zu Laufzeitspitzen oder realem Funkbetrieb.

### SHA-256

```
a8c54e59d338654c6ff1f57fb7eae2ed0ce330a1ed2e93b3b43003fa6af5c162  Heltec-V3-BLE-UART-KISS/ZInkCore-0.2.8-test-Heltec-V3-BLE-UART-KISS-merged-0x0.bin
8e1a6d443dd4c1b88da50d6095764a234cc168402cf0a30ac40b0e3dc69a44b1  Heltec-V3-BLE-UART-KISS/ZInkCore-0.2.8-test-Heltec-V3-BLE-UART-KISS-update-0x10000.bin
b113cbb94604bbae2e1028fc84be84a0972344bd09e7146f48a207224a7dbbf8  Heltec-V3-WLAN-TCP-KISS/ZInkCore-0.2.8-test-Heltec-V3-WLAN-TCP-KISS-merged-0x0.bin
94c4e5d5e6ec0b0d9531f07fd5a169992d4dfa19bfc9c705ccd6b3173da09044  Heltec-V3-WLAN-TCP-KISS/ZInkCore-0.2.8-test-Heltec-V3-WLAN-TCP-KISS-update-0x10000.bin
a1242290454a4705ef7b7f5456736fd84af0f7758b295262612bea60ee38375c  T1000-E-BLE-USB-KISS/ZInkCore-0.2.8-test-T1000-E-BLE-USB-KISS-BLE-OTA.zip
d5283e84d1848e6ad0174f867f48ee4adbc9bf30b0f8c29294925bcb2c1cb764  T1000-E-BLE-USB-KISS/ZInkCore-0.2.8-test-T1000-E-BLE-USB-KISS-USB.uf2
```
