# ZInkCore – Projektübergabe

## 27. Dezember 2026 – GNSS-Skyplot

[sky7](docs/GPS_SKY7.md) ist als opt-in Testprofil auf dem T1000-E mit
GPS_SLEEP_INT LOW praktisch validiert. Beim Start, manuellen Warmstart und
automatischen Aufwachen nach 300 Sekunden wurden 363 GSV-Zeilen und 175
veröffentlichte Gruppen ohne Sequenz- oder Prüfsummenfehler beobachtet.
PocketMonitor 0.4.18 zeigt laut Nutzerbildern Satelliten vor dem Fix und im
Standby. Weitere Neustarts, Langzeitbetrieb, Stromaufnahme und M1-Gerätetest
bleiben offen. Die Standardprofile aktivieren sky7 nicht.

Die Entwicklung führte von [AP1 für beide Boards](docs/GPS_SKY_AP1.md)
über [GSV-Diagnose](docs/GPS_SKY2.md), [Ratenabfrage](docs/GPS_SKY3.md),
[PAIR-Verlauf](docs/GPS_SKY4.md), [Sleep Lock](docs/GPS_SKY5.md) und
[bestätigte Initialisierung](docs/GPS_SKY6.md) zum korrigierten Matcher.
Die Testberichte der Zwischenstände beschreiben den jeweiligen Buildzeitpunkt.

## 25. Dezember 2026 – T1000-E Companion BLE-KISS

**Praktisch hardwarevalidiert durch den Nutzer** auf der lokalen t6d3-V-Reihe.

- AP1 (0.2.8-t6l1) zeigte den Ladezustand wie gewünscht an.
- AP2 (0.2.8-t6l2) signalisierte eine DM rot. Beide LEDs starteten beim
  Nachrichteneingang gleichzeitig und hatten dieselbe Vier-Sekunden-Periode.
- AP2b (0.2.8-t6l3) bezieht den roten Doppelblitz auf den grünen Puls.
  Der Nutzer bestätigte die gut sichtbare Trennung zwischen den grünen Takten.
  Die zwei Sekunden Versatz sind der Sollwert, visuell geprüft.

[Lokale Prüfsummen](firmware/0.2.8-t6l3/SHA256SUMS) für UF2 und BLE-OTA.
Beide Pakete enthalten dasselbe Binary. 423292 Byte Flash (+112 gegenüber
t6l2), 241048 Byte statisches RAM (unverändert). Die Bestätigung gilt für
diese Beobachtungen am Testprofil. Einzelne Lade- und Fehlerkombinationen,
Ruhestrom und HF-Empfindlichkeit wurden dabei nicht quantitativ geprüft.

## 24. Dezember 2026 – P5.1 und P5.2

[Import](docs/P5_1.md), [Auswertung](docs/P5_2d.md) und [Recorder](docs/P5_2f.md)
sind mit 23 Python-Tests geprüft. Private Daten bleiben außerhalb des Projekts.
Der Raspi-Recorder ist vorbereitet. Eine Live-Abnahme steht aus.

- P5.2a–b. Drei von 327 prüfbaren ADVERTs hatten ungültige Signaturen, alle
  beim T1000-E mit RF-Länge 4n+3. Bei SNR ≤ −12 dB waren dort 15 von 76 RX
  dieser Längenklasse auffällig, bei anderen Längen 0 von 107. Diese Auswahl
  der aufgezeichneten Empfänge erlaubt keine Aussage zur Paketverlustrate.
- P5.2c. Der LR11xx-Treiber setzt in kontinuierlichem RX den Timeout auf
  `0xFFFFFF`. Das Löschen des RX-Puffers und der Standby-Status nach dem Lesen
  bleiben ein separater Prüfpunkt in `lr11xx_lora.c` (Stand b3c55838, Zeilen
  715–716 und 900–906). Kein Nachweis einer Ursache für die beobachteten Fehler.
- P5.2d–e.1. Von 31 Auffälligkeiten bilden sechs REQs eine Gruppe mit wachsendem
  Pfad. Die Zuordnung zu einem beschädigten Vorgänger bleibt eine Hypothese.
- P5.2e.2–e.3. [ADR 0027](docs/adr/0027-encrypted-flood-length.md) begrenzt
  die Änderung auf die Weiterleitung verschlüsselter V1-Floods. Rot 469/471,
  grün 471/471 regulär und mit ASan, UBSan und LeakSanitizer. Je +80 Byte Flash
  und unverändertes statisches RAM gegenüber b3c55838 für M1 Companion und
  Repeater, T1000-E Companion AX.25-KISS sowie RAK4631 Forwarder mit RAK13300.
  Keine Geräteprüfung dieser Firmwareänderung.

## 24. Dezember 2026 – Paralleler RX-Duty-Dauerlauf

Der Nutzer lässt M1 und T1000-E mit RX-Duty laufen. Auf dem T1000-E
empfindet er den Empfang als deutlich besser, auf dem M1 als leicht
verbessert. Die Beobachtung erlaubt keine Zuordnung zu einer einzelnen
Änderung. Kontrollierter Paketvergleich, Langzeitstabilität und
Akkulaufzeit bleiben offen.

**M1 Companion, SX1262, 0.2.8-t6-zinkcore.** Bestätigt sind 869,618 MHz,
BW 62,5 kHz, SF8, CR8, `radio.rssi signal`, `rxduty 1` und
`probe.interval 15`. Noise Floor mit und ohne RX-Duty jeweils −117 dBm.
Die Initialisierung mit RX-Duty ist praktisch hardwarevalidiert. Die erste
CLI-Stichprobe nach dem Start enthielt einen gültigen Burst, 16 erfolgreiche
Einzelabfragen, zwei BUSY-Blockierungen und eine Bestätigung (b/a/l jeweils
null). Die frühere Null passt zum noch fehlenden ersten Messwert. Die
genaue Wartezeit und Ursache der damaligen Anzeige sind unbekannt.

Die [Fensterberechnung](zephcore/adapters/radio/LoRaRadio.cpp#L628)
ergibt im lokalen t6-Build rund 70,80 ms RX und 46,88 ms Schlaf nach
Rundung. Mit 11,5 ms Übergangsbudget ergibt das nominal 129,17 ms.
Die [Initialmessung](zephcore/adapters/radio/LoRaRadio.cpp#L1099) mit
zweimal acht Abfragen und 10 ms Pause passt ins Fenster. Ihr Beginn
ist nicht mit dem chipinternen Aufwachen synchronisiert. Die Zeiten
sind berechnet. Kein Eingriff in RX-Duty oder Filter.

**Reale HF laut Nutzerbild im Chat.** HarlyT bis −126 dBm bei −10,5 dB
SNR. Rodeland direkt neben dem M1 mit 0 dBm Signal-RSSI bei rund +13 dB
SNR. Das ist ein separater Paketwert. Eine Sättigung ist unbestätigt.

**T1000-E, LR1110.** Zuletzt t6d3-V mit der P4.6-USB-Änderung und lokaler Diagnose.
Boot auf Akku und mit Kabel, CDC-Enumeration und Abziehen ohne Neustart
laut Nutzer erfolgreich. Damalige Messungen bei `packet` und RX-Duty aus
siehe [Übergabe](HANDOFF.md). Für den neuen Lauf ist RX-Duty an bestätigt,
der aktuelle RSSI-Modus bleibt offen. USB-KISS-Nutzdaten und der M1-Test
mit t6d3-V stehen aus.

## 24. Dezember 2026 – 0.2.8-t6, P3.2 Paket-RSSI (Ausgangsstand)

Teststand auf `dev` ab `d15b7198`. [CLI](docs/CLI_commands.md) und
[Empfangspfad](docs/ARCHITECTURE.md).
Ursprünglicher t6-Standard `packet` wie ZephCore 1.19.1 und dev b5367451. Arduino MeshCore
0ec90837 mit RadioLib 7.8.1 liest bei LoRa auf dem SX1262 das dritte Statusbyte,
auf dem LR1110 das erste. RadioLib master 4790154a liest auf beiden das erste.

Der Nutzer beobachtet die Häufung um −106 dBm bei unterschiedlichem SNR auf
dem **T1000-E mit LR1110**. Der M1 mit SX1262 dient als Vergleich. Am 24.12.
lief t4 auf dem T1000-E seit 38 h 44 min mit regulärem Empfang und normaler
Bedienung. 8.138 gültige Bursts, c=8, l=0, Noise Floor −107 dBm. M1 t5 nach
14 h 20 min bei −115 dBm. Beide nebeneinander mit RX-Duty. Die Ursache des
BUSY-Hängers bleibt offen. Der Paket-RSSI-Schalter ändert den Noise Floor nicht.

463/463 Hosttests regulär und mit ASan, UBSan und LeakSanitizer einschließlich
LittleFS. Lokale BLE-KISS-Testpakete unter `firmware/0.2.8-t6/` mit geprüfter
UF2 und BLE-DFU. M1 mit t5-Testfragment 532136 B Flash und 248472 B statisches
RAM, T1000-E 415044 B und 240344 B. Je +452 B Flash und unverändertes RAM.
Weitere Pristine-Builds für Heltec V3 Companion und Hybrid sowie W12 Companion
bestanden. Beide Geräte wurden inzwischen mit `signal` erprobt. Ab
`bf23598c` ist `signal` auf dev Standard. Gespeichertes `packet` bleibt
erhalten. Die Versionsanzeige t6 allein unterscheidet die Stände nicht. AP3 bleibt gesperrt.

## 23. Dezember 2026 – 0.2.8-t5, Funkpfade A bis C

Lokaler Teststand auf `dev` ab `257c735c`. Selektive Portierung von
ZephCore `db164aaf` (Standby und TX-Überwachung) und ausschließlich der
TX_DONE-Abbruchauswertung aus `280627eb`. Kein automatisches Wiedereinreihen,
keine neuen LBT-Logeinträge, kein T114/M9-Umbau. Zephyr `e642f183` ruft
`wake` schon vor RX und Konfiguration auf. Die t4-Recovery bleibt begrenzt.
Der zusätzliche Status-Read erhöht den Host-Burst von 17 auf 18 Transfers.
Alle 18 Fehlerpositionen sind geprüft. Die Ursache des ersten BUSY-Hängers
auf dem T1000-E bleibt am Gerät zu bestätigen.

458/458 Hosttests normal und mit ASan, UBSan und LeakSanitizer, einschließlich
LittleFS `e9a8638f`. Pristine-Builds mit Flash und statischem RAM bzw. DRAM
in Bytes aus dem App-Linkerbericht. Vergleich der drei Testprofile mit den
lokalen t3-Builds und des T1000-E mit t4.

| Ziel | Flash (Delta) | RAM (Delta) |
|---|---:|---:|
| M1 BLE-KISS Companion, t3-Testfragment | 531684 (+212) | 248472 (0) |
| Heltec V3 BLE-KISS Companion, Sysbuild | 655716 (+16) | 315560 (0) |
| Heltec V3 Hybrid-Repeater, Sysbuild | 957172 (0) | 362624 (0) |
| T1000-E BLE-KISS Companion, nur Build | 414592 (+224) | 240344 (0) |
| Meshnology W12 Companion LR2021, Sysbuild, nur Build | 1030836 | 301424 |

Lokale Testpakete in `firmware/0.2.8-t5/`. M1 UF2 und BLE-DFU gegen
zephyr.bin geprüft, Heltec MCUboot-Images und zusammengeführte Dateien
rollengetrennt geprüft. Keine Geräte- oder HF-Tests durch Codex. Der
T1000-E bleibt im t4-Langzeittest. Keine Änderung der Abnahmekriterien.

## 23. Dezember 2026 – AX.25 über zwei Heltec V3 Hybrid-Repeater

Laut nachgereichter [Testkonfiguration](docs/ZINKCORE_4B2_HELTEC_V3.md#testkonfiguration-vom-23-dezember-2026) lief
WF2TST mit 0.2.8-t4 (T1000-E, BLE-KISS), WF1DIG und WF2DIG mit
0.2.8-t3+hybrid und WF4TST mit 0.2.7 (Heltec V3, USB/UART mit WA8DED).
Versionsbezeichnungen und Build-Daten liegen vor. Exakte Git-Commits und
Firmware-Hashes der installierten Images bleiben unbelegt. Der mehrtägige
RX-Duty-Test von t4 bleibt offen.

**Qualitativ hardwarevalidiert** sind Connected Mode zwischen PocketMonitor
und XPacket 1.81b8, bidirektionale Daten mit RR-Bestätigung sowie intelligentes
Digipeating mit Poll/Final-Überwachung. Nach hartem Ausfall von WF2TST ohne
DISC baute die Kette die Verbindung selbstständig ab. Polls und DISC-Versuche
endeten. MeshCore und MQTT liefen auf beiden Digis ohne beobachtete Störung weiter.

[HF-Befunde, Quellabgleich und Prüfplan 4b.2](docs/ZINKCORE_4B2_HELTEC_V3.md#hf-befunde-vom-23-dezember-2026)
halten die Grenzen fest. Offen bleiben insbesondere Slot- und TX-Pufferfreigabe,
Zeit- und Lastmessungen, Wiederaufbau, Parallelverbindungen, Langzeitbetrieb
und Digi-Ausfall. Keine Produktivfreigabe. AP3 bleibt bis zur erfolgreichen
Repeater-Abnahme und ausdrücklichen Freigabe gesperrt.

## 22. Dezember 2026 – 0.2.8-t4, LR11xx RX-Duty

P1, P2.1 und P2.2 aus t3d4 sind ohne temporäre Diagnose übernommen.
Der T1000-E lieferte mit t3d4 in 32 519 s bei 62,5 kHz Bandbreite und SF8
1908 gültige Bursts, eine Bestätigung und keinen zu niedrigen Endwert.
PocketMonitor zeigte rund −106 dBm. Alle drei Wiederherstellungen gelangen,
Paketempfang und Companion-Bedienung funktionierten am Morgen.
Die Ursache des BUSY-Hängers bleibt offen. Einzelne Pausen bis rund 3,37 s
wurden weiterhin beobachtet.

t4 auf Basis von `5f204a2e` mit ZephCore 1.19.1. Companion-Builds für
T1000-E (BLE-KISS), ThinkNode M3, M9 und M1 erfolgreich. 431 Hosttests
regulär und mit ASan/UBSan bestanden, Leckprüfung unter ptrace deaktiviert.
T1000-E mit 414368 B Flash und 240344 B statischem RAM (+708/+64 B zu t3).
Lokale Testdateien unter `firmware/0.2.8-t4/`. Hardwareabnahme von t4
einschließlich mehrtägigem RX-Duty-Test steht aus. AP3 bleibt gesperrt.

## 21. Dezember 2026 – Heltec V3 Hybrid im realen HF-Betrieb

Zwei Hybrid-Repeater mit gleichzeitig aktivem MeshCore und AX.25 haben
drei Prüfpunkte **qualitativ auf Hardware bestätigt**. Der SABM+-Frame lief
über WF1DIG und WF2DIG. AX.25-Aufträge warteten bei laufendem MeshCore-Verkehr
und kamen zwischen MeshCore-Sendungen zum Zug. Die beobachteten MeshCore-Observer
zeigten keine AX.25-Fehlinterpretationen, insbesondere keine verstümmelten
RAW-DIRECT-Frames.

Für Audits gelten die [HF-Befunde und Prüfgrenzen in 4b.2](docs/ZINKCORE_4B2_HELTEC_V3.md#hf-befunde-vom-21-dezember-2026).
Quantitative Messungen, Langzeittests und vollständige AX.25-Verbindungstests
bleiben offen. Keine Produktivfreigabe. AP3 bleibt gesperrt.

## 20. Dezember 2026 – Teststand 0.2.8-t3

Die gemeinsame Entwicklungslinie auf ZephCore 1.19.1 liegt auf `dev`.
AP2 ist abgenommen. Die [vier Testprofile](docs/ZINKCORE_T3.md) enthalten den
aktuellen Firmwarestand mit [AX.25 Remote Admin](docs/CLI_commands.md#hybrid-ax25-remote-admin)
für den Hybrid-Repeater. Die vollständige Geräteabnahme bleibt offen. AP3 setzt die erfolgreiche
Repeater-Abnahme und die ausdrückliche Freigabe des Nutzers voraus.

Dauerhafte Regeln stehen in [AGENTS.md](AGENTS.md). Bedienung, Implementierung und die
bisherigen Ressourcenmessungen stehen in [docs/THINKNODE_M1_EINK.md](docs/THINKNODE_M1_EINK.md).

## 16. Dezember 2026 – 4b.1 im Feld und Referenz für MeshCoreDigitalTwin

[Praxistest M1 → T1000-E](docs/ZINKCORE_4B1_ACK_BSMESH.md) mit sieben OnAir-Rohframes.
Sechs Empfänge eines übereinstimmenden TC_FLOOD ACK bis vier Hops und ein zeitlich
passender DIRECT PATH. Der ACK-Fallback ist plausibel, die Korrelation zur DM bleibt offen.

## 16. Dezember 2026 – Meilenstein 4b.3 vorbereitet

[Companion-KISS-Testplan und Buildnachweis](docs/ZINKCORE_4B3_KISS.md).
T1000-E BLE/USB, Heltec V3 BLE/UART und Heltec V3 WLAN/TCP auf Basis
von `2d3b77b`. Die lokalen Images liegen in `firmware/0.2.8-test-zinkcore/4b3/`.
Alle drei Profile behalten die bisherigen Kapazitäten. Geräteabnahme offen.

## 16. Dezember 2026 – Meilenstein 4b.2 vorbereitet

[Heltec V3 Hybrid – Prüfplan und Buildnachweis](docs/ZINKCORE_4B2_HELTEC_V3.md).
Reguläres Update, kombiniertes Image und Diagnose-Update auf Basis von
`e7150a3` liegen lokal unter `firmware/0.2.8-test-zinkcore/heltec-v3-hybrid/`.
HF-Teilabnahme am 21. Dezember dokumentiert. MQTT-Abnahme am VPS weiterhin offen.

## 16. Dezember 2026 – Meilenstein 4b.1 vorbereitet

[Prüfplan und UF2-Nachweis](docs/ZINKCORE_4B1_M1.md) für ThinkNode M1
und zusätzliches T1000-E-Testpaket. Beide Standard-Companions basieren auf
`84a81c0` und tragen im Build die Kennung `0.2.8-test-zinkcore`.
Die Testpakete liegen lokal in `firmware/0.2.8-test-zinkcore/`.
Geräteabnahme einschließlich Kontaktmigration steht aus.

## 16. Dezember 2026 – Meilenstein 4a.1, Kontaktbereinigung

Beide Fehler aus 4a sind behoben. Die Bereinigung erfasst Lücken und
temporäre Dateien und löscht vom höchsten Index abwärts. Ein Lesefehler
beim Prüfen der Einzeldatei oder des Markers stoppt die Migration.
[Nachprüfung und Linkerwerte](docs/ZEPHCORE_1191_REVIEW.md) für elf
Companions und den M1 Repeater. Keine Änderung der Kontaktgrenzen,
Offline-Queues oder statischen RAM-Belegung. Standard und profilgerechter
Hybrid jeweils 442/442 regulär und mit Sanitizern. Keine Geräteprüfung.

## 16. Dezember 2026 – Meilenstein 4a, Hosttests und Review

[Prüfbericht](docs/ZEPHCORE_1191_REVIEW.md) zum Firmwarestand `d0ae88f`.
Standard und Hybrid jeweils 436/438 regulär und mit Sanitizern.
Zwei neue Tests reproduzieren eine unvollständige Bereinigung von
Kontaktdateien nach unterbrochenen Löschvorgängen. Nach einem Downgrade
können alte Kontakte wieder erscheinen. Die Firmware ist unverändert.
Korrektur und erneute Prüfung vor der Geräteabnahme empfohlen.

## 16. Dezember 2026 – Meilenstein 3, Gerätebuilds

[Linkerwerte und Prüfgrenzen](docs/ZEPHCORE_1191_BUILDS.md) für 14
Vergleichsprofile und zwei zusätzliche RAK4631-Builds. Der Hybrid hat
18056 B DRAM-Reserve. Wireless Tracker, XIAO ESP32-C6 und T-LoRa C6 behalten
WLAN und BLE gleichzeitig, 110/280/280 Kontakte und je 256 Offline-Nachrichten.
Beim Tracker liegt die Zeichenliste im RTC-RAM. Auf den C6 kann die
Platzierung von WLAN-Code im Flash den Durchsatz beeinflussen. Gerätetests
stehen aus, insbesondere TFT nach dem Aufwachen und gleichzeitiger WLAN/BLE-Betrieb.

## 16. Dezember 2026 – Meilenstein 2a, Heltec V3 Hybrid

Der Hybrid nutzt nur noch ein MQTT-Ziel.
Die Verteilung an weitere Broker übernimmt der externe Multiplexer.
`mqtt1` bleibt erhalten. `mqtt2` wird beim Laden ignoriert und beim nächsten
Speichern weggelassen. Ein allein konfigurierter zweiter Broker aktiviert
den ersten nicht. Siehe [Hybrid-Anleitung](docs/HELTEC_V3_HYBRID.md).

- Vor der Umstellung scheiterten die neuen Erwartungen in `UNIT-MQTT-002`
  und `UNIT-PJSON-013`. Danach bestanden regulär und unter ASan, UBSan und
  LeakSanitizer jeweils 430/430 Standardfälle und 428/428 profilgerechte
  Hybridfälle. Die sechs unten dokumentierten Standardfälle bleiben im
  Standardlauf und sind im Hybridlauf ausgenommen.
- ESP32-S3-Objektvergleich gegen `2d58f9f` mit identischen vorhandenen
  Compileroptionen und generierten Headern der früheren Hybrid-, Uplink-
  und Observer-Builds (Zephyr `add26c03`). In `ZephyrMQTTPublisher.c.o`
  sinkt beim Hybrid die Summe aus data und bss von 36.964 auf 18.996 Byte.
  Die Symboltabelle bestätigt den Wegfall des zweiten Stacks (12.288 Byte),
  des Queue-Puffers (3.084 Byte) und der zweiten Publisher-Instanz.
  Beim Standard-Uplink und Observer sind die Größen unverändert.
  TLS-Heap, Socket-Kapazität, Netzwerkpuffer und die Queue für drei Nachrichten
  bleiben unverändert. Kein vollständiger Link mit dem neuen Zephyr-Pin,
  keine Broker- oder Geräteprüfung. Die RAM-Reserve ist in Meilenstein 3 zu messen.

## 16. Dezember 2026 – ZephCore 1.19.1, Meilensteine 1 und 2

Lokaler Branch `codex/zephcore-1191-integration`. Ausgangspunkt `f003fbab`,
gemeinsame Basis `0076c921`, Ziel `e6da09fa`. Der Rebase verwendet die
35 Commits des bereits aktualisierten ZInkCore-Zweigs bis `0df1e853`
und alle 43 Folgecommits nach `9d09bce`. Der Promotion-Merge hat denselben
Dateibaum wie `0df1e853`. Die älteren, bereits ersetzten Integrationsreihen
wurden nicht nochmals abgespielt. 28 gemeinsam geänderte Dateien, davon
14 mit Textkonflikten in der Dreiwegeprüfung.

Die Geräteversion bleibt bis zur Release-Entscheidung bei 0.2.7-zinkcore,
die Basisversion ist 1.19.1. Bestehende Kontaktgrenzen sind unverändert,
auch Heltec V3 120, Wireless Tracker 110, XIAO ESP32-C6 und T-LoRa C6 je 280.
Die neuen Chunk-Dateien sind für ältere Firmware nicht lesbar. Kontakte
vor einem späteren Gerätetest exportieren.

Manuelle Regeln behalten CLI und Dateiformat. Automatische Drosselung
lernt separat und greift erst nach `backoff on` ein (ADR 0026).
Der Twin Guard vergleicht weiterhin die gesamte Payload (ADR 0014).
AX.25-UART, Timer und Radiacode belegen Bits 9, 10 und 11.
Die vier Kombinationen der beiden Optionen wurden anhand der tatsächlichen
Ereignismasken mit dem Host-Compiler geprüft.

- `python3 tests/run.py run` und `python3 tests/run.py run --sanitize`
  bestanden je 430/430 einschließlich 8 LittleFS-Fällen. ASan, UBSan und
  LeakSanitizer aktiv. Alle 377 bisherigen Standardfälle sind enthalten.
- Zusätzliche Host-Builds mit `-DCMAKE_CXX_FLAGS=-DCONFIG_ZEPHCORE_HYBRID_REPEATER=1`
  bestanden je 427/427 passende Fälle mit und ohne Sanitizer. Dazu gehören
  `UNIT-AX25-SEGMENT-029`, `UNIT-PJSON-012` und `UNIT-WA8DED-HYBRID-001`.
  Der neue Fall prüft Kanal 4, die Abweisung von Kanal 5 und Extended Poll.
- Die ungefilterte Hybrid-Diagnose vor Ergänzung des neuen Kanaltests ergab
  426/432 gegenüber 373/379 auf `f003fbab`. Dieselben sechs Standardfälle
  setzen acht Links oder 48 Poolplätze voraus. `UNIT-AX25-LINK-009` greift
  im Test auf `bank[7]` bei vier Einträgen zu (UBSan). Auch
  `UNIT-AX25-DATA-012`, `UNIT-AX25-SEGMENT-020`, `REVIEW-AX25-21-30-003`,
  `UNIT-WA8DED-009` und `UNIT-WA8DED-016` gehören nur zum Standardlauf.
  Ihre festen Erwartungen bleiben unverändert. Im Hybridlauf wurden die
  übrigen IDs einzeln mit `tests/run.py:run_case` ausgeführt.
- 48 Board-Manifeste ohne Fehler. Im isolierten west-Workspace wurden
  Zephyr `e642f183` und LittleFS `e9a8638f` geprüft. Alle 13 Zephyr-Patches
  wurden per Projekt-CMake angewendet, beim zweiten Durchlauf wiedererkannt
  und rückwärts mit `git apply --reverse --check` geprüft. CFB ist inhaltlich
  identisch und trägt Nummer 0023.
- UART, BLE und TCP wurden auf unveränderte KISS-Verdrahtung und
  Profilbedingungen geprüft. Hosttests verwenden simulierte Streams.
  Keine Gerätebuilds, keine echten Verbindungen, keine Funk- oder Paneltests.
  Die folgenden Linkerwerte gelten nur für den vorherigen Stand.
  Besonders kritisch sind die vier ESP32-Kontaktgrenzen und die bisherige
  Reserve von 2744 B beim Hybrid wegen der zusätzlichen Paartabelle.

## Gemeinsame Codebasis für ZInkCore und ZInkPacket

Der lokale Integrationsbranch `codex/zinkcore-027-integration` setzt die
42 ZInkPacket-Commits von `df146cc` auf ZInkCore `9d09bce` auf. Dieser
Stand enthält den veröffentlichten Dateibaum von `0.2.7-zinkcore` und
ZephCore 1.19.0. Der Anwender meldet für das veröffentlichte Image
unauffälligen Companion-Betrieb mit fremden Companions, auch über ein bis
zwei Hops.

Standard-Companions behalten die ZInkCore-Kennung in `ver` und BLE Device
Information. Die Paketfunkprofile wählen den AX.25-Funkpfad zur
Compilezeit. Die bestehende T1000-E-BLE-KISS-Konfiguration ist im
Integrationsbranch enthalten. Die veröffentlichten 0.2.6- und 0.2.7-Notizen
entsprechen dort ihren Release-Ständen. Die Paketfunkänderungen stehen
in den [unveröffentlichten Notizen](releasenotes/RELEASE_NOTES_0.2.8-zinkcore.md).

Die Hostsuite bestand regulär und mit ASan, UBSan und LeakSanitizer
jeweils 377/377 Fälle. `UNIT-CHAT-012` prüft die tatsächliche
TX-Reihenfolge von Flood-ACK, Pfadantwort, AX.25 und normalem Flood bei
gemeinsamer Airtime-Begrenzung. Alle 47 Board-Manifeste bestanden.
Pristine-Builds mit Zephyr `add26c03d61f` und SDK 1.0.1:

| Profil | Flash | Statisches RAM bzw. internes DRAM |
| --- | ---: | ---: |
| M1 Companion | 507212 B | 226784 B |
| M1 Repeater | 303488 B | 92252 B |
| M1 Room Server | 297356 B | 91804 B |
| T-Echo Companion | 435908 B | 221856 B |
| T1000-E Companion mit BLE/USB-KISS | 410636 B | 240280 B |
| Heltec V3 Companion mit BLE/UART-KISS | 655668 B | 314160 B |
| Heltec V3 Companion mit TCP-KISS | 882340 B | 362160 B |
| Heltec V3 Hybrid-Repeater | 956804 B | 377928 B |

Gegenüber dem veröffentlichten 0.2.7-Build belegt der M1 Companion
1508 B zusätzliches Flash und 64 B zusätzliches statisches RAM. Das
T1000-E-KISS-Profil liegt 1812 B Flash und 512 B statisches RAM über dem
vorherigen Build bei `df146cc`. Das Hybrid-Profil lässt 2744 B Platz
im Linker-DRAM-Segment.

Kconfig, Compiler-Eingaben und ELF-Symbole wurden für die vier
MeshCore-Profile geprüft. Für die AX.25-Profile wurde die jeweils
aktivierte Implementierung im ELF geprüft. Geräteabnahme, ACK-Fallback
unter gezielt fehlendem ACK sowie gleichzeitiger MeshCore-, AX.25- und
MQTT-Betrieb des Integrationsstands stehen aus.

## Lokaler ZephCore-1.19.0-Teststand vom 11. Dezember 2026

Der Testbranch `codex/zephcore-1.19.0-test` übernimmt den normalen ZInkCore-Stand
`015f9ce` von der bisherigen Basis `c6e4958` auf den Release-Tag `0076c92`.
`upstream/dev` stand beim Abgleich auf `5af043e`. Die Firmware wurde aus
`94bf4be29d827952e8cf7d20716542eb8e37e799` gebaut. `ver` meldet
`ZInkCore 0.2.6 (based on ZephCore 1.19.0)`.

Die Hostsuite bestand regulär und mit ASan, UBSan und LeakSanitizer jeweils
283/283 Fälle. `UNIT-CHAT-011` prüft den Wechsel von direktem ACK auf Flood
bei einer wiederholten Nachricht. `UNIT-CHAT-012` prüft die Priorität von
gefluteten ACKs und Pfadrückgaben in der Weiterleitungsqueue. `UNIT-RHOLD-001`
bis `004` prüfen Routenerkennung, Freigabe und Wiederholungserkennung.
Die Manifestprüfung bestand alle 47 Einträge.

Pristine-Builds mit Zephyr `add26c03d61f469481fefca6256da82a3aff831a`
und SDK 1.0.1. Die Differenzen beziehen sich auf `015f9ce` mit denselben
Board- und Rollenkonfigurationen, gemessen am Linkergebnis.

| Board und Rolle | Flash | Statisches RAM | Flash-Differenz | RAM-Differenz |
| --- | ---: | ---: | ---: | ---: |
| ThinkNode M1 Companion | 505704 B | 226720 B | +1832 B | +448 B |
| ThinkNode M1 Repeater | 301968 B | 92188 B | +904 B | +128 B |
| LilyGO T-Echo Companion | 434400 B | 221792 B | +1768 B | +448 B |
| ThinkNode M1 Room Server | 295856 B | 91740 B | | |

In `firmware/zephcore-1.19.0-test/` liegen drei Test-UF2 für Companion und
Repeater mit SHA-256-Prüfsummen und Lizenztexten. Blocknummern, Adressbereich
und Nutzdaten wurden gegen das zugehörige `zephyr.bin` geprüft.

Für die HF-Abnahme zuerst eine bestätigte Direktnachricht über einen Repeater
als Referenz erfassen. Dann den ersten direkten ACK gezielt ausfallen lassen
und im Paketmitschnitt prüfen, ob der erste Wiederholungsversuch per Flood
quittiert wird und die App die Nachricht einmal anzeigt und bestätigt.
Bei wartendem normalem Flood-Verkehr die Reihenfolge der bereits fälligen
ACKs und Pfadrückgaben prüfen. HF, M1-Nearby, BLE und Display-Wakeup sind
noch auf Geräten zu prüfen.

## Repository und Entwicklungslinie

| Referenz am Stichtag | Stand | Bedeutung |
| --- | --- | --- |
| `origin/zinkcore/dev` | Entwicklungsbranch | Firmwareentwicklung und Projektdokumentation |
| Release-Tag `0.2.6-zinkcore` | `5fdc375` | Veröffentlichter Firmwarestand 0.2.6 |
| Release-Tag `0.2.5-zinkcore` | `cb7bba7` | Veröffentlichter Firmwarestand 0.2.5 |
| Release-Tag `0.2.4-zinkcore` | `54295b5` | Veröffentlichter Firmwarestand 0.2.4 |
| Release-Tag `0.2.3-zinkcore` | `23827db` | Veröffentlichter Firmwarestand 0.2.3 |
| `zinkcore/nearby-last-heard`, lokal und auf GitHub | `75c7524` | Historischer Nearby-Branch mit eigenem SX126x-CAD-Backport |
| ZephCore-Basis des veröffentlichten ZInkCore 0.2.4 | `eb84ba2` | Gemeinsame Basis mit `zinkcore/dev` vor dieser Integration |
| Release-Tag `1.18.3-zephcore` und `upstream/dev` | `c6e4958` | ZephCore-Stand des lokalen Integrationsbranches |

`origin` zeigt auf `git@github.com:dph245/ZInkCore.git`, `upstream` auf
`https://github.com/liquidraver/ZephCore.git`. Die Branchstände und der
Standardbranch wurden auf GitHub abgefragt.

Das Projekt begann mit einer Machbarkeitsanalyse einer von InkCore inspirierten
Oberfläche. Danach wurde der erste native M1-Meilenstein aus einem getrennten
Arbeitsstand mit gesichertem Arbeitsbaum und byteweise geprüften Änderungen auf
die ursprüngliche ZephCore-Historie zurückgesetzt. Der Fork behält diese
Abstammung. Die ursprüngliche ZephCore-Basis war `de9471b`. Mit
`e58ec4e` gelangte die Integration von `eb84ba2` nach `zinkcore/dev`.
Der Zephyr-Pin für 0.2.3 und 0.2.4 ist
`54b1e23b9ce303480ccbcab4b80d6f2f8442dac1` in
[zephcore/west.yml](zephcore/west.yml). Den Netto-Diff des veröffentlichten
Stands 0.2.3 zeigt `git diff eb84ba2..23827db`.

## Companion-CLI für Nachrichtenalarme

- `get msg.alerts` und `set msg.alerts dm|all|default` verwenden dieselbe
  gespeicherte Einstellung wie das M1-Menü. Sie steuert Ton und
  LED-Erinnerung, solange die Companion-App getrennt ist.
- Der Maintainer hat das DM-Paging auf dem T1000-E Companion mit der lokalen
  Pager-Test-UF2 bestätigt. Der Build meldet `0.2.6-zinkcore` und basiert auf
  `1ce3cae` plus dieser CLI-Änderung. Blockfolge, Startadresse `0x27000` und
  Nutzdaten der UF2 wurden gegen `zephyr.bin` geprüft. Der SHA-256 lautet
  `5829854ecebdba8238c3cae19210645210f2519620d20f66ffd050e8a8097eb2`.
- 268 von 268 Hosttests bestanden regulär und mit ASan/UBSan bei deaktivierter
  Leckprüfung. Pristine Builds mit SDK 1.0.1 bestanden für T1000-E,
  ThinkNode M1 und LilyGO T-Echo als Companion sowie T1000-E als Repeater.
  Beim T1000-E Companion stieg der Flashbedarf um 232 B. Der statische
  RAM-Bedarf blieb bei 218.080 B.

## Integration des veröffentlichten ZephCore 1.18.3

Das ZephCore-Release vom 3. Dezember 2026 zeigt auf
`c6e4958c49d5961e6d135f6e846e88f93587c18d`. Für
`codex/zephcore-1.18.3` wurden die Fork-Commits von `5d2a1da` auf
diesen Stand rebasiert. Der gepinnte Zephyr-Commit ist
`add26c03d61f469481fefca6256da82a3aff831a`.

Für den M1 relevant sind der SX126x-RX-Busy-Pfad bei aktivem `rxduty`, die
Sendewarteschlange sowie das Korrigieren einer vorgehenden Uhr ohne
Rücksprung. Repeater unterdrücken beschädigte Kopien bereits weitergeleiteter
Floods. Der SX126x-CAD-Fix war bereits in 0.2.4 und behält seinen
Regressionstest. Die neue Forwarder-Rolle benötigt zwei Funkmodule.
Details stehen in den [ZephCore-Release-Notes](releasenotes/RELEASE_NOTES_1.18.3-zephcore.md).

Der Fork behält `zc.ble_name` und das Scanformat aus ADR 0012. Der von
Upstream freigegebene Remote-CLI-Zugang nutzt dieselbe Einstellung. Der
CFB-Patch trägt die Nummer 0022, da Upstream 0020 für INA219 belegt.

### Validierung der Integration

- Der Quellstand `f6576a2` bestand 255 von 255 Hosttests regulär und mit
  ASan/UBSan bei deaktivierter Leckprüfung. 47 Boardmanifeste waren fehlerfrei.
- Pristine Builds mit SDK 1.0.1 bestanden für ThinkNode M1 Companion und
  Repeater, LilyGO T-Echo, T1000-E und Heltec T114 als Companion, RAK4631 als
  Forwarder mit RAK13300, Room Server und KISS-Modem, Heltec WiFi LoRa 32 V3
  als Observer und Heltec WiFi LoRa 32 V4 als Companion mit Sysbuild.
  Beim M1 Companion, M1 Repeater und T-Echo Companion wurden UF2-Blockfolge,
  Adressen und Nutzdaten gegen `zephyr.bin` geprüft.
- M1-Linkerwerte gegenüber dem 0.2.4-Release-Build `54295b5` (alt → neu):
  Companion 442.788 → 446.960 B Flash und 225.952 → 226.208 B statischer RAM.
  Repeater 295.508 → 300.368 B Flash und 88.348 → 92.060 B statischer RAM.
- Hardwaretests für SX126x-Empfang mit und ohne RX-Duty-Cycle, Nearby,
  E-Paper-Wake und BLE einschließlich der gespeicherten Scan-Namen stehen aus.

## Implementiert

| Commit | Ergebnis |
| --- | --- |
| `dc7cad8` | Native M1-Statusseite mit Akkustand, Funkbereitschaft inklusive RX-Duty-Cycle und Anzahl wartender App-Nachrichten. Einzeldruck und Doppeldruck der Seitentaste navigieren vorwärts und zurück. Die Aktionstaste aktualisiert den Status. |
| `e943a0a`, `4d4d40e` | Nearby entstand aus passiv gehörten Repeater-Adverts und wurde um Last Heard aus empfangenen Floods, Paket-SNR/RSSI, 30-Sekunden-Ablauf, Sortierung und Seitenwechsel erweitert. |
| `325dac4` | ZInkCore-Branding auf Anzeige, BLE-Scanname und Device Information, USB, CLI und Release-Artefakten. `ver` nennt auch die ZephCore-Basis. |
| `d05add0`, `50d15c2` | Korrektur der Umlautdarstellung und kräftiger Terminus-basierter 8×16-Bitmap-Font inklusive Umlauten und ß. Bei jeweils 10 px Rand passen 22 Zeichen pro Zeile. Die SIL Open Font License liegt bei der Fontquelle. |
| `e58ec4e` | Integration von 0.2.1 auf Basis von ZephCore `eb84ba2`. Der SX126x-CAD-Fix aus ZephCore kodiert die voreingestellten vier Symbole korrekt, der Fork behält den Regressionstest aus `88a9667`. Der E-Paper-Controller geht beim Ausschalten des Displays in Deep Sleep und wacht beim nächsten Zeichnen auf. |
| `b7ea437`, `68da3c7` | 0.2.2 führte einen separaten BLE-Scan-Kurznamen ein. `set ble.name <shortname>` speichert ihn getrennt vom Mesh-Knotennamen, ein Neustart aktiviert ihn. `get ble.name` liest die Einstellung, `set ble.name default` stellt die Ableitung aus dem Mesh-Knotennamen wieder her. |
| `2156793`, `088a587`, `23827db` | 0.2.3 ergänzt `KM` in Nearby, eine lokale Direktnachrichtenansicht und `Msg alerts`. Das Versionsfeld meldet `0.2.3-zinkcore`. |
| 0.2.4 auf `zinkcore/dev` | Der M1 öffnet eingehende DMs automatisch. Die Startseite zeigt Firmwareversion und Builddatum. Ein langer Druck auf Page schaltet das Frontlicht mit optionalem Quittungston um. Die Companion-Seite `Light time` speichert die Beleuchtungsdauer. |
| `5700b29`, `1830c8c`, `e467b79`, `24843fc` | 0.2.5 prüft GNSS-Kalenderdaten vor der Zeitsynchronisation, aktualisiert die GPS-Seite bei bestätigtem Fix und zeigt O und V in den Tastenhinweisen. M1-DMs zeigen Empfangszeit und unterstützte Emojis einschließlich 🫎. |
| `5fdc375` | 0.2.6 verwendet auf den M1-Companion-Seiten proportionale Noto Sans SemiCondensed Bold. Kompakte Seiten sind zentriert. DM und Nearby beginnen an festen Positionen und zeigen unterstützte GNU-Unifont-Emojis. |

Der Fork übernimmt die ZephCore-Rollen Companion, Repeater, Room Server,
Observer, KISS-Modem und Forwarder. Das M1-Boardmanifest baut Companion
und Repeater.
Für Storage, BLE, GPS, Funk und die übrigen Boards gelten
[Architektur](docs/ARCHITECTURE.md), [Design](docs/DESIGN.md) und die
[Board-Matrix](docs/supported_boards.md).

### Nearby auf dem ThinkNode M1 Companion

- Geöffnete Seite verarbeitet Floods inklusive Transport-Floods vor der
  Mesh-Deduplizierung. Ein akzeptierter, signaturgeprüfter Repeater-Advert
  ohne Hop kann ebenfalls einen Eintrag liefern. TRACE und Direktpfade haben
  andere Semantik. SNR und RSSI stammen vom jeweiligen Empfang.
- Zwei- und Drei-Byte-Präfixe werden nur bei einem eindeutigen passenden
  Repeater-Kontakt aufgelöst. Auch andere Kontakttypen zählen bei der
  Mehrdeutigkeitsprüfung. Unbekannte Präfixe erscheinen hexadezimal mit den
  tatsächlich vorhandenen Bytes. Ein-Byte-Hops behalten immer das Fragezeichen.
- Bis zu 16 Einträge im RAM, davon bis zu neun pro Seite. Aufgelöste längere
  Präfixe und direkte Adverts werden per vollständigem öffentlichem Schlüssel
  zusammengeführt. Unaufgelöste und Ein-Byte-Hops bleiben präfixbezogen.
  Bei voller Tabelle verdrängt ein neuer Eintrag den ältesten.
- Kurzer Aktionsdruck wechselt zwischen `TIME`, `SNR (dB)`, `RSSI (dB)` und `KM`.
  Nur der gewählte Wert erscheint pro Zeile. Eine Sekunde halten und loslassen
  blättert seitenweise mit Umlauf.
- `KM` zeigt die Luftlinie mit einer Nachkommastelle und sortiert nach
  aufsteigender Entfernung. Grundlage sind die eingestellte oder zuletzt per
  GPS aktualisierte Companion-Position und die Koordinaten aus Repeater-Advert
  oder Kontakt. Einträge ohne berechenbare Entfernung zeigen `-` und folgen
  danach. Das gilt auch für unbekannte, mehrdeutige und Ein-Byte-Hops.
- Empfangsauswertung läuft nur bei geöffneter Seite, auch bei ausgeschaltetem
  Frontlight. Ein Einmal-Timer entfernt Einträge nach 30 Sekunden auch bei
  Funkstille. Beim Wiederöffnen werden abgelaufene Einträge verworfen.
  Status und Nearby bündeln sichtbare Empfangsänderungen standardmäßig über
  fünf Sekunden. Die Frame-Signatur unterdrückt gleiche Panel-Refreshs.

Die Einstiegspunkte für Änderungen sind
[NearbyRepeaters.h](zephcore/app/NearbyRepeaters.h),
[CompanionMesh.cpp](zephcore/app/CompanionMesh.cpp),
[ui_mesh_actions.cpp](zephcore/helpers/ui/ui_mesh_actions.cpp),
[eink_nearby.c](zephcore/helpers/ui-button/eink_nearby.c),
[display.c](zephcore/helpers/ui/display.c) und
[eink_status_tests.cpp](tests/unit/eink_status_tests.cpp).

### Direktnachrichten und Benachrichtigungen

Auf dem M1 Companion öffnet eine eingehende Direktnachricht automatisch ihre
erste Textseite. `Messages` hält die letzten acht empfangenen DMs mit Absender,
Text und UTC-Empfangszeit bis zum Neustart im RAM. Die Anzeige verwendet
den mit `tz.offset` eingestellten Offset und stellt unterstützte Emojis
monochrom dar. Bei dunklem Frontlicht schaltet die Aktionstaste
zuerst das Licht ein. Bei eingeschaltetem Licht öffnet sie die neueste DM aus
der Übersicht, blättert durch den Text oder wechselt zur nächstälteren DM.
Lokal gelesene DMs bleiben in der App-Warteschlange zum Abruf verfügbar.

`Msg alerts` speichert einen gemeinsamen Filter für Buzzer und LED bei
Nachrichteneingang ohne verbundenen Companion-Client. Zur Wahl stehen
`DM only` und `DM + groups` (Standard). Die LED erinnert alle vier Sekunden.
Ein Aktionsdruck auf der letzten Textseite quittiert die Erinnerung an diese DM.
Die vollständige App-Synchronisierung der Warteschlange quittiert auch
Gruppenmeldungen. Die Buzzer- und LED-Haupteinstellungen bestimmen weiterhin,
welche Ausgänge aktiv sind.

## Validierung und Artefakte

| Stand | Historische Nachweise |
| --- | --- |
| Status-Meilenstein | 133 Hosttests und Builds für M1 Companion, M1 Repeater und T-Echo Companion. Status und Seitentasten wurden laut Nutzer und M1-Guide auf einem M1 erprobt. Der M1 Companion belegte 419.080 B Flash und 221.728 B statischen RAM, gegenüber 419.160 B und 221.728 B auf dem gleichen Basisstand mit Splash. |
| Nearby und Branding auf `zinkcore/dev` | Je 138 Hosttests regulär und mit ASan/UBSan. Builds für M1 Companion, M1 Repeater, T-Echo Companion, Wio Tracker L1 Companion und RAK4631 Room Server. Der zusätzliche ESP32-C3-Observer-Build blieb an der lokalen Anforderung `esptool >= 5.0.2` hängen. |
| Last Heard und Umlautkorrektur | Für Last Heard je 144 Hosttests regulär und mit ASan/UBSan. Last Heard belegte auf dem M1 Companion 422.092 B Flash und 223.648 B statischen RAM. Die spätere 10×16-Umlautkorrektur benötigte laut Commit weitere 2.580 B Flash bei gleichem RAM. |
| 8×16-Font | Historischer Quick-Report `20261124T170400Z-33555b20` meldet 145 PASS ohne Fehler für den Arbeitsstand vor dem Commit. Der damalige Abschlussbericht nennt sieben Firmware-Builds: M1, T-Echo und T114 jeweils als Companion und Repeater sowie RAK4631 Companion. Gegenüber dem vorherigen M1-Companion-Build +3.648 B Flash bei gleichem statischem RAM. Das UF2 wurde gegen das Build-Binary geprüft. |
| ZephCore-Integration `88a9667` | Laut Integrationsbericht je 170 von 170 Hosttests regulär und mit ASan/UBSan, 47 Manifestprüfungen und Builds für M1 Companion, M1 Repeater und T-Echo Companion. |

### GitHub-Release 0.2.6

[ZInkCore 0.2.6](https://github.com/dph245/ZInkCore/releases/tag/0.2.6-zinkcore)
wurde am 4. Dezember 2026 veröffentlicht. Der Tag zeigt auf
`5fdc3756fb155e2a896e298fc96625af2a676317`.

- 268 von 268 Hosttests bestanden regulär und mit ASan/UBSan bei deaktivierter
  Leckprüfung. Die Prüfung aller 47 Boardmanifeste meldete keine Fehler.
- Pristine Builds mit Zephyr SDK 1.0.1 und Zephyr-Pin
  `add26c03d61f469481fefca6256da82a3aff831a` bestanden für ThinkNode M1,
  SenseCAP T1000-E und Heltec WiFi LoRa 32 V3, jeweils als Companion und
  Repeater. Beide Heltec-Builds verwenden Sysbuild mit MCUboot. LilyGO T-Echo
  Companion wurde zusätzlich zur Prüfung gebaut.
- M1-Linkerwerte gegenüber 0.2.5. Companion 503.624 B Flash (+54.532 B) und
  226.272 B statischer RAM (±0 B). Repeater 301.064 B Flash (+16 B) und
  92.060 B statischer RAM (±0 B).
- Die UF2- und DFU-Dateien wurden gegen ihre Build-Binaries geprüft. Für
  Heltec wurden die Offsets im Komplettimage und der MCUboot-App-Digest
  überprüft. Dateigrößen und SHA-256-Digests aller 14 GitHub-Anhänge stimmen
  mit den lokalen Dateien überein. Das Release enthält zwölf Firmwaredateien,
  die [Lizenztexte](https://github.com/dph245/ZInkCore/releases/download/0.2.6-zinkcore/ZInkCore-0.2.6-zinkcore-5fdc375.LICENSES.txt)
  und die [Prüfsummenliste](https://github.com/dph245/ZInkCore/releases/download/0.2.6-zinkcore/SHA256SUMS-0.2.6-zinkcore-5fdc375.txt).
- Die veröffentlichten Images wurden nicht auf Geräten getestet.

### Validierung von 0.2.5

- 262 von 262 Hosttests bestanden regulär und mit ASan/UBSan bei deaktivierter
  Leckprüfung. Die Prüfung aller 47 Boardmanifeste meldete keine Fehler.
- Pristine Builds mit Zephyr SDK 1.0.1 und dem Zephyr-Pin
  `add26c03d61f469481fefca6256da82a3aff831a` für ThinkNode M1,
  SenseCAP T1000-E und Heltec WiFi LoRa 32 V3, jeweils Companion und Repeater.
  Beide Heltec-Builds verwenden Sysbuild mit MCUboot.
- Linkerwerte für den M1 mit 0.2.5. Companion 449.092 B Flash und
  226.272 B statischer RAM. Repeater 301.048 B Flash und 92.060 B statischer RAM.
- Die acht nRF-Dateien wurden gegen `zephyr.bin` geprüft. Bei den UF2-Dateien
  stimmen Blockfolge, Flashadressen und Nutzdaten, bei den DFU-ZIPs zusätzlich
  CRC und SoftDevice-Anforderung. Für Heltec wurden die MCUboot- und
  App-Positionen im Komplettimage und der MCUboot-App-Digest geprüft.
- Die zwölf Images und die M1-Fontlizenz liegen lokal in `firmware/` mit
  dem Suffix `0.2.5-zinkcore-24843fc-local` im Dateinamen.
  Alle Einträge aus `firmware/SHA256SUMS-0.2.5-zinkcore-24843fc-local.txt`
  stimmen mit den abgelegten Dateien überein.
- Der Maintainer hat Empfangszeit und Elch-Emoji auf dem M1 mit dem
  lokalen Testbuild `0.2.4-zinkcore-e467b79-dm-empfang-elch-test` bestätigt.
  Die Geräteprüfung der sechs auf 0.2.5 versionierten Images steht aus.

### GitHub-Release 0.2.5

[ZInkCore 0.2.5-zinkcore](https://github.com/dph245/ZInkCore/releases/tag/0.2.5-zinkcore)
wurde am 4. Dezember 2026 veröffentlicht. Der Tag zeigt auf Commit
`cb7bba72046691e2ae08fd0e48891aee6a442595` mit Versionsbump und
[Release Notes](releasenotes/RELEASE_NOTES_0.2.5-zinkcore.md).

Das Release enthält zwölf Firmwaredateien für ThinkNode M1, SenseCAP T1000-E
und Heltec WiFi LoRa 32 V3, jeweils als Companion und Repeater. Dazu kommen
die [SHA-256-Prüfsummenliste](https://github.com/dph245/ZInkCore/releases/download/0.2.5-zinkcore/SHA256SUMS-0.2.5-zinkcore-cb7bba7.txt)
und die [OFL-Lizenz des M1-Fonts](https://github.com/dph245/ZInkCore/releases/download/0.2.5-zinkcore/zinkcore-thinknode_m1-0.2.5-zinkcore-cb7bba7.OFL.txt).
Die Firmwaredateien entsprechen bytegenau den lokalen Builds. Ihre
Release-Dateinamen tragen das Commit-Kürzel `cb7bba7`.

Die Dateinamen, Dateigrößen und SHA-256-Werte aller 14 Anhänge wurden über
die GitHub-API mit den Upload-Dateien abgeglichen. Alle Werte stimmen überein.

### Validierung von 0.2.4

- 178 von 178 Hosttests bestanden regulär und mit ASan/UBSan. Beim
  instrumentierten Lauf war die Leckprüfung deaktiviert. Die Prüfung aller
  47 Boardmanifeste meldete keine Fehler.
- ThinkNode M1 Companion, M1 Repeater und LilyGO T-Echo Companion wurden
  mit Zephyr SDK 1.0.1 am dokumentierten Zephyr-Pin gebaut. Der M1 Companion belegt laut Linker
  442.788 B Flash und 225.952 B statischen RAM. Blockfolge, Flashadressen
  und Nutzdaten des Companion-UF2 wurden gegen das Build-Binary geprüft.
- Der Maintainer hat die Versions- und Buildanzeige auf dem ThinkNode M1 mit
  dem vorangegangenen Testbuild bestätigt. Für den Stand mit Versionsnummer
  `0.2.4-zinkcore` liegen Build- und Hosttestnachweise vor.

### GitHub-Release 0.2.4

[ZInkCore 0.2.4](https://github.com/dph245/ZInkCore/releases/tag/0.2.4-zinkcore)
wurde am 3. Dezember 2026 auf GitHub veröffentlicht. Der Tag
`0.2.4-zinkcore` zeigt auf Commit `54295b5`. Der veröffentlichte Text
entspricht den [Release Notes](releasenotes/RELEASE_NOTES_0.2.4-zinkcore.md).

Das Release enthält je vier Firmwaredateien für die drei Geräte, jeweils
als Companion und Repeater.

- ThinkNode M1 und SenseCAP T1000-E liefern je Rolle UF2 und DFU-ZIP.
- Heltec WiFi LoRa 32 V3 liefert je Rolle ein vollständiges MCUboot-Image
  (`-merged.bin`) und ein App-Update (`-update.bin`).
- Dazu kommen die [SHA-256-Prüfsummenliste](https://github.com/dph245/ZInkCore/releases/download/0.2.4-zinkcore/SHA256SUMS-0.2.4-zinkcore-54295b5.txt)
  und die [OFL-Lizenz des M1-Fonts](https://github.com/dph245/ZInkCore/releases/download/0.2.4-zinkcore/zinkcore-thinknode_m1-0.2.4-zinkcore-54295b5.OFL.txt).

Die Dateinamen, Dateigrößen und SHA-256-Werte aller 14 Anhänge wurden über
die GitHub-API mit den lokalen Dateien in `firmware/` abgeglichen. Alle
Werte stimmen überein.

### Validierung von 0.2.3

- `python3 tests/run.py run` und `python3 tests/run.py run --sanitize`
  bestanden je 176 von 176 Fällen. Beim instrumentierten Lauf war die
  Leckprüfung per `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1` deaktiviert.
- Vorhandene Build-Protokolle und ELF-Dateien belegen sechs Builds mit
  `0.2.3-zinkcore` am dokumentierten Zephyr-Pin. ThinkNode M1, SenseCAP T1000-E
  und Heltec WiFi LoRa 32 V3 wurden jeweils als Companion und Repeater gebaut.
  Der Heltec-Build verwendet Sysbuild mit MCUboot.
- Der M1 Companion belegt laut Linker 441.652 B Flash und 225.888 B statischen
  RAM einschließlich statischer Reservierungen. Spitzenstack, Strom und
  Laufzeit bleiben Hardware-Messgrößen.

Die zwölf lokalen Firmwaredateien für `23827db` liegen in `firmware/`. Für
M1 und T1000-E gibt es je Rolle ein UF2 und ein DFU-ZIP, für Heltec V3 je
Rolle ein zusammengeführtes Flash-Image und ein MCUboot-App-Update. Alle
zwölf SHA-256-Prüfsummen aus `SHA256SUMS-0.2.3-zinkcore-23827db.txt`
stimmen. Geprüft wurden auch die UF2-Blockfolge, Adressen und die Nutzdaten
von UF2 und DFU gegen `zephyr.bin`. Beim Heltec wurden MCUboot am Image-Anfang
und das MCUboot-App-Binary ab `0x10000` mit den Build-Ausgaben abgeglichen.
`firmware/` und `test-results/` sind Git-ignoriert.

### GitHub-Release 0.2.3

[ZInkCore 0.2.3](https://github.com/dph245/ZInkCore/releases/tag/0.2.3-zinkcore)
wurde am 1. Dezember 2026 auf GitHub veröffentlicht. Der Tag
`0.2.3-zinkcore` zeigt auf Commit `23827db`. Das Release enthält zwölf
Firmwaredateien, die SHA-256-Prüfsummenliste und die OFL-Lizenz für den
M1-Font. Dateinamen, Dateigrößen und die von GitHub gemeldeten SHA-256-Werte
aller 14 Anhänge stimmen mit den lokalen Dateien überein. Ein aktiver
Eintrag beim Browser-Flasher ist weiterhin unbelegt.

### Hardwaretest mit ZInkCore 0.2.2

Laut Rückmeldung des Maintainers ließ sich der BLE-Kurzname mit der
Companion-Firmware `0.2.2-zinkcore` (Commit `68da3c7`) auf dem ThinkNode M1,
dem Heltec V3 und dem SenseCAP T1000-E erfolgreich umstellen.

## Offene Punkte und nächste Schritte

1. **Nearby und 8×16 am ThinkNode M1 abnehmen.** Lesbarkeit von Umlauten und
   langen Namen, Kürzung an der Wertespalte, Gesten bei dunklem Frontlight,
   Seitenumlauf, Ein-Byte-/mehrdeutige Präfixe und Ablauf bei Funkstille
   prüfen. Für `KM` die Sortierung mit bekannten und fehlenden Positionen prüfen.
2. **Messages und Msg alerts am M1 prüfen.** Textseiten und Reihenfolge,
   beide Filter, Ton und LED ohne verbundenen Client sowie die lokale
   Quittierung und den anschließenden App-Abruf prüfen.
3. **Funk, Display und Energie am M1 prüfen.** RF-Empfang mit SX126x-CAD,
   Display-Schlaf und Aufwachen, Refreshzahl, Ghosting, Frontlight,
   BLE-/USB-Reaktion, Stackreserve sowie Strom und Laufzeit mit demselben
   Gerätesetup erfassen. Rund fünf Tage waren das ursprüngliche Laufzeitziel
   bei weitgehend autarkem Betrieb.
4. **Den ESP32-C3-Observer nur bei Bedarf nachprüfen.** Zuerst die Toolchain
   einschließlich passendem `esptool` vervollständigen und den Build wiederholen.
   Aus dem historischen Abbruch ergibt sich kein nachgewiesener Firmwarefehler.

Die Umlautmeldung hat Quellcode- und Buildnachweise für die Korrektur. Weitere
reproduzierte ZInkCore-Fehler sind in den geprüften Unterlagen nicht belegt.
Der Formatter war Gegenstand einer separaten, rein lesenden Analyse. Auf M1
löscht er die NVS- und LittleFS-Partitionen sowie erkannte externe QSPI
einschließlich gegebenenfalls dort liegender Identitäten. SoftDevice und
UF2-Bootloader liegen außerhalb der internen Löschpartitionen. Die
NFC-Pin-Konfiguration kann UICR bereits beim Startup ändern. Die Analyse
umfasste keinen Löschversuch. Details zur Bedienung stehen in
[formatter/README.md](formatter/README.md) und der Quellcode unter
[zephcore/tools/formatter](zephcore/tools/formatter).

Eine frühere Binäranalyse des offiziellen ZephCore 1.18.2 M1-Companion-UF2
(`da3513a`) fand keine Doom-Spielsignaturen. Das Wio-Tracker-L1-Artefakt
desselben Releases diente als positiver Vergleich. Im ZInkCore-Checkout
steuert `CONFIG_ZEPHCORE_EASTER_EGG_DOOM` die Einbindung, der M1 aktiviert
die Option standardmäßig nicht. Ein M1-Doom-Build und dessen Bedienbarkeit
auf E-Paper wurden nicht bestätigt. Dies ist kein geplanter ZInkCore-Meilenstein.
