# T1000-E · GSV-Diagnose 0.2.8-sky2

Testprofil auf 1af85242 mit lokalem AP1 und sky2. Beim T1000-E mit sky1
lieferte der beobachtete 300-s-Zyklus einen Fix mit neun Satelliten, aber
keine Skyplot-Zeilen. Die Ursache ist offen. Die GSV-Ausgabekonfiguration
und die Parserentscheidungen bleiben in sky2 unverändert.

## Test über die lokale Companion-CLI

Nur T1000-E. Für BLE-OTA mit `start ota` in den BLE-Bootloader wechseln und
das ZIP unverändert per Legacy DFU übertragen. Alternativ `start dfu` für
USB und die UF2 aufs Bootlaufwerk kopieren. Nach dem Neustart `ver` prüfen.
[Pakete und SHA-256](../firmware/0.2.8-sky2/SHA256SUMS).

Vor und nach einem regulären GPS-Zyklus `gps diag`, `gps gsv`,
`gps gsv errors`, `gps gsv ids` vergleichen. `gps quality` und `gps sky`
während der Suche oder kurz nach dem Fix lesen. Die [AP1-Befehle](GPS_SKY_AP1.md)
bleiben gültig. Die GSV-Diagnose zählt seit Boot und übersteht Standby im RAM.

- `gps gsv` zeigt mit rx vollständige druckbare GSV-Zeilen am Eingang von
  modem_chat vor der Zerlegung, mit match die Aufrufe des GSV-Parsers,
  mit pub die Veröffentlichungen, mit cb die Satelliten-Callbacks und mit
  sky die ins Skyplot-Modell übernommenen Gruppen. rx und match zählen
  Zeilen, pub, cb und sky Gruppen. open bezeichnet eine angefangene Gruppe.
  partial zählt Abbrüche nach Teilgruppen, unvollständige letzte Teile und
  nach 3 s noch offene Gruppen. Der Timeout ist eine Diagnoseheuristik.
  Er setzt den Zephyr-Parser nicht zurück.
- `gps gsv errors` zählt Headerfehler einschließlich unbekannter Talker
  (hdr), unerwartete Teilnummern (seq), fehlerhafte Satellitenfelder (sv),
  Kapazitätsfehler (full), Meldungen mit null Satelliten (zero), falsche
  Prüfsummen (bad), fehlende Prüfsummen (none) und zu lange Zeilen (long).
  Die Prüfsummenkontrolle dient nur der Beobachtung.
- `gps gsv ids` nennt die ersten zwölf verschiedenen Talker und die Zahl
  gespeicherter Beispiele. `gps gsv 0` bis `gps gsv 5` lesen die laufend
  aktualisierten letzten sechs GSV-Zeilen, neueste zuerst, bis 115 Zeichen
  ohne CR/LF. Kein vollständiger UART-Mitschnitt. Keine GGA/RMC-Ausgabe.
- Bleibt rx bei steigendem GGA/RMC-Zähler null, ist am Messpunkt keine
  vollständige passende Zeile angekommen. Das allein beweist keine
  abgeschaltete GSV-Ausgabe. Bei rx > 0 und match = 0 den Zeilenabgleich
  prüfen, bei match > 0 und pub = 0 die Parserzähler und Beispiele prüfen.

## Build und Softwareprüfung

Wie AP1 im vorhandenen west-Workspace t6, Zephyr e642f1831c70 mit Patch
0024. Versionskennung nur in der Quellkopie sky2-src auf
0.2.8-sky2-zinkcore gesetzt. `west build -b t1000_e -d sky2/t1000_e-release sky2-src -- -DEXTRA_CONF_FILE=boards/common/gps_sky2.conf`.
Einzige Unterschiede in der erzeugten .config gegenüber sky1 sind die
Version und CONFIG_ZEPHCORE_GSV_PROBE. 400720 B Flash (+2520), 221536 B
statisches RAM (+960). 497/497 Hosttests regulär und mit ASan/UBSan.
UF2 mit 1566 Blöcken ab 0x27000, BLE-DFU SD-REQ 0x0123, CRC16 0xf9df.
Beide Nutzdaten gegen zephyr.bin geprüft. Hardwareprüfung offen.
