# 4b.2 – Heltec WiFi LoRa 32 V3 Hybrid-Repeater

Teststand 16. Dezember 2026, ESP32-S3 mit 8 MiB und SX1262. HF-Teilabnahme am 21. Dezember 2026.
MeshCore-Repeater mit AX.25, MQTT und USB-UART. Kein Companion.
Quellstand `e7150a3` auf `codex/zephcore-1191-integration`. Im Buildexport
wurde nur die Basiskennung auf `0.2.8-test-zinkcore` gesetzt. Beide Varianten
melden bei `ver` ZInkCore 0.2.8-test+hybrid auf ZephCore 1.19.1.
Die Diagnosevariante ist an `get mem 0` erkennbar.

## Datei auswählen

| Dateiende | Startadresse | Verwendung |
| --- | --- | --- |
| `Hybrid-update-0x10000.bin` | `0x10000` | Reguläres Update eines kompatiblen Hybrid mit passendem MCUboot |
| `Hybrid-merged-0x0.bin` | `0x0` | MCUboot und reguläre Anwendung für die Ersteinrichtung |
| `Hybrid-diagnose-update-0x10000.bin` | `0x10000` | Optionale Messung auf dem kompatiblen Hybrid mit vorhandenem MCUboot |

Nur eine Datei pro Schritt verwenden. Ein Update enthält keinen Bootloader.
Die Dateien sind keine vollständigen Flash-Sicherungen. Kein pauschales Löschen.
Vor dem Schreiben Board, Port, Bootloader und Layout prüfen. Bei mehreren
CP2102 den physischen Port und die MAC abgleichen. Vorher vollständige
Sicherung privat aufbewahren und prüfen. Identität und Einstellungen zusätzlich
sichern. Ein Rollenwechsel vom Companion kann das Dateisystem formatieren.
Der Repeater kann bereits beim Start einen Advert senden. Nur unter geeigneten
Testbedingungen mit passender Antenne und zulässigem Funkprofil starten.

Erwartete Partitionen laut generiertem Devicetree: MCUboot 0x0, Anwendung
0x10000, zweiter Slot 0x3d6000, NVS 0x79c000, LittleFS 0x7a0000. Die drei
Dateien enden vor dem zweiten Slot. Das konkrete Gerät wurde nicht ausgelesen.
Bei abweichendem Layout das Update nicht verwenden. Die Prüfsummen in SHA256SUMS
gelten für die Dateien im Paket. Im Paketverzeichnis unter Linux mit
`sha256sum -c SHA256SUMS` prüfen.

Beispiel für das reguläre Update nach Prüfung des vorhandenen Geräts.
PORT ist durch den tatsächlichen Gerätepfad zu ersetzen.

```sh
python3 -m esptool --chip esp32s3 --port PORT write-flash 0x10000 ZInkCore-0.2.8-test-Heltec-V3-Hybrid-update-0x10000.bin
```

## HF-Befunde vom 21. Dezember 2026

Laut Betreiberbeobachtung liefen zwei Heltec V3 Hybrid-Repeater mit MeshCore
und AX.25 gleichzeitig im realen Funknetz. Während des Tests lief regulärer
MeshCore-Netzverkehr. Die genaue Firmwareversion und der Digi-Modus der
beiden Geräte wurden für diesen Bericht nicht angegeben.

Die folgenden drei Prüfpunkte sind im beobachteten Umfang **praktisch
hardwarevalidiert (qualitativ)** und in Folgeaudits als solche zu führen.

| Prüfpunkt | Beobachtung |
| --- | --- |
| AX.25-Digipeating über zwei Zwischenstationen | Beide Digipeater leiteten den Frame weiter. Beobachtete Ausgabe im Wortlaut `WF1TST to WF4TST via WF1DIG WF2DIG* ctl SABM+` |
| Protokollübergreifendes TX-Scheduling | Bei laufendem MeshCore-Verkehr warteten AX.25-Sendeaufträge. Der Radio Scheduler platzierte die AX.25-Sendungen zwischen MeshCore-Sendungen. |
| RX-Protokolltrennung | In den beobachteten MeshCore-Observern erschien kein AX.25-Frame als fehlinterpretiertes MeshCore-Paket. Insbesondere waren keine durch AX.25 verursachten verstümmelten RAW-DIRECT-Frames zu sehen. |

**Offener Umfang für Schritt 5 und die weitere Abnahme**

- Quantitative Messungen zu Wartezeiten, CAD, Wiederholungen und gemeinsamer
  Airtime sowie der Abgleich mit einer unabhängigen Funkaufzeichnung stehen aus.
- Langzeittests stehen aus. Die RX-Beobachtung gilt für die beteiligten
  Observer während des beobachteten Verkehrs.
- Vollständige AX.25-Verbindungstests mit Aufbau, Datenaustausch und Abbau
  sowie die getrennte Prüfung beider Digi-Modi bleiben offen. Der beobachtete
  SABM+-Frame belegt die Weiterleitung des Verbindungswunsches.

Die übrigen Abnahmeschritte bleiben separat zu bewerten. Aus diesen
Beobachtungen folgt keine Produktivfreigabe.

## Abnahmeprotokoll

1. **Ausgangsstand.** Vorher Version, öffentlichen Schlüssel, Name, Funkprofil,
   TX-Band, Filter, Digi-Modus und MQTT-Status dokumentieren. Private Schlüssel,
   Passwörter und Flash-Sicherungen gehören nicht ins Protokoll. Falls bisher
   nur mqtt2 aktiv war, dessen Einstellungen vorher sichern. Der neue Stand
   nutzt nur mqtt1 und lässt mqtt2 beim nächsten Speichern weg.
2. **Start.** CP2102 mit 115200 Baud, 8N1, ohne Flusssteuerung, CR oder LF.
   `ver`, `get public.key`, `get radio`, `get tx`, `get radio.txband`,
   `get ax25.digi`, `get ax25.digi.mode` und `get mqtt.status` mit dem
   Ausgangsstand vergleichen. Nach Neustart wiederholen. Bei unerwarteter
   Identität oder fehlenden Einstellungen vor weiteren Änderungen stoppen.
3. **VPS-Multiplexer.** mqtt1 auf den eigenen Broker richten. Client-ID mit
   Endung -1, WLAN, slot1 und drops1 kontrollieren. Auf dem VPS unter
   `meshcore/{IATA}/{PUBLIC_KEY}/` den retained Status, packets und bei
   aktiviertem RAW auch raw mit dem Empfangsprotokoll vergleichen. Weiterleitung
   an die Zielbroker separat prüfen. WLAN und Broker einzeln unterbrechen,
   Rückkehr und neue Pakete ohne Reset prüfen. QoS 0, kein Offline-Archiv.
   TLS prüft in diesem Profil das Serverzertifikat nicht.
4. **MeshCore.** Mit Gegenstelle eindeutige Testnachrichten und ACK über den
   Repeater prüfen. Manuelle Regeln, Twin Guard und `backoff status` getrennt
   kontrollieren. Ohne explizite Aktivierung soll der automatische Filter
   nur lernen. Remote-Admin mit lokalem CLI-Ergebnis vergleichen.
5. **AX.25.** Transparentes und intelligentes Digipeating getrennt prüfen.
   `get ax25.digi.links` vor und nach den Verbindungen erfassen. Unter
   gleichzeitigem MeshCore-Verkehr CAD, Wiederholungen, TX-Reihenfolge und
   gemeinsame Airtime anhand einer unabhängigen Funkaufzeichnung vergleichen.
6. **Hostmodi.** KISS mit ax25.local off und `set ax25.uart kiss`, WA8DED
   separat mit `set ax25.uart wa8ded` und anschließendem JHOST1 im Host.
   Jeweils zuerst `start ax25` und die Bestätigung abwarten. WA8DED-Kanäle
   1 bis 4, Ablehnung von 5 und Extended Poll prüfen. Nach jedem Modus Host
   schließen, RST drücken und CLI auch ohne WLAN prüfen.
7. **Messung.** Optional Diagnose-Update verwenden. Vor und nach Last
   `get mem 0`, `get mem 1` usw. bis `end` ohne zwischenzeitlichen Reset
   aufzeichnen. System-Heap 0x3fc98c60, Dateicache 0x3fc98c78 in diesem
   Diagnose-ELF. Die Abfrage erfasst nicht den separaten TLS-Heap.
   Thread-Spitzen, Restplatz, Heap-Spitzen, drops1 und Neustarts notieren.
   Danach das reguläre Update verwenden und Start und Verbindung wiederholen.

Je Schritt Soll, Ist, Zeitpunkt, Dateiname und Ergebnis festhalten.
Nicht ausgeführte Prüfungen offen lassen. Die historische Löschanleitung
zur Werkskonfiguration aus der Hybrid-Dokumentation ist kein Update-Schritt.

## Buildnachweis

Pristine west-Sysbuild mit SDK 1.0.1, Zephyr e642f1831c70, Ziel
heltec_wifi_lora32_v3/esp32s3/procpu. Fragmente repeater.conf,
repeater_uplink.conf und hybrid_repeater.conf, MCUboot mit mcuboot.conf
und mcuboot-quiet.conf. Die Diagnose ergänzt CONFIG_ZEPHCORE_MEM_STATS=y.

| Anwendung | FLASH | DRAM belegt | DRAM frei |
| --- | ---: | ---: | ---: |
| Regulär | 957012 B | 362616 B | 18056 B |
| Diagnose | 957092 B | 363240 B | 17432 B |

Die regulären aktiven Kconfig-Werte der Anwendung stimmen mit dem Hybrid
aus Meilenstein 3 überein. 32 ACL-Clients, 50 Nachbarn, 32 Regionseinträge,
4 lokale AX.25-Links, 4 segmentierte Paare, 24 TX-Poolplätze. Ein MQTT-Ziel,
3 Queue-Plätze, 12288 B MQTT-Stack, 72000 B TLS-Heap, 2 TLS-Kontexte,
57344 B System-Heap. Je Richtung 12 Netzwerkpakete und 24 Netzwerkpuffer.
Keine serienmäßige Speicherdiagnose im regulären Image.

Hybrid-Hosttests regulär und mit Sanitizern jeweils 442/442 profilgerechte
Fälle. ELF-Symbole, Partitionen, MCUboot-Header, SHA-256-TLV beider Anwendungen,
ESP32-S3-Bootloader und Position der Anwendung im kombinierten Image geprüft.
MCUboot prüft die Integrität ohne kryptografische Herausgebersignatur.
Die DRAM-Zahlen sind Linkerwerte. Es wurden keine Geräte verbunden.

### SHA-256

```
779e6ec5ee7008d39e9f5420bfe790402828ac61976e9de3e15106f0644b92f8  ZInkCore-0.2.8-test-Heltec-V3-Hybrid-diagnose-update-0x10000.bin
e61665dd5f6e8541cd2857e84c385f5354e28c50d8bc29d8295b68c371007bad  ZInkCore-0.2.8-test-Heltec-V3-Hybrid-merged-0x0.bin
85014c1a60531a3e1e060c0e556ff16a54c5cc1c4e9af1c05ccb5953a954e558  ZInkCore-0.2.8-test-Heltec-V3-Hybrid-update-0x10000.bin
```
