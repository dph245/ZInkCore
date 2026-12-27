# T1000-E · PAIR-Rohdaten · 0.2.8-sky4

Beim sky3-Test waren 35 PAIR-Zeilen unter other und keine GSV-Zeile zu
sehen. Die Ursache bleibt offen. sky4 behält [die Befehlsfolge](GPS_SKY3.md)
und das 500-ms-Zeitfenster bei. Der PAIR-Zeilenpuffer wächst von 48 auf
256 Byte. Dadurch können zuvor verworfene lange Meldungen erstmals in den
bisherigen Zählern erscheinen.

## Hardwaretest

Nur T1000-E, MeshCore Companion BLE. [Prüfsummen](../firmware/0.2.8-sky4/SHA256SUMS).
Mit `start ota` in den BLE-Bootloader wechseln und das unveränderte ZIP per
Legacy DFU übertragen. Alternativ `start dfu` für USB und UF2. Mit `ver`
prüfen. Bei verbundenem Proxy möglichst schon vor dem nächsten GPS-Zyklus
die erste Aufzeichnung lesen. Die lokale CLI weckt GPS beim Lesen nicht.

- `gps pair raw` meldet gespeicherte und insgesamt empfangene Zeilen,
  verworfene Fragmente (dropped), nicht dreistellige IDs (unknown) und
  Meldungen weiterer IDs nach Belegung der 32 Zählerplätze (excess).
- `gps pair raw 0` bis `gps pair raw 15` liefern die neuesten 16 druckbaren
  PAIR-Zeilen mit originaler Prüfsumme, soweit vorhanden, ohne CR/LF.
  Index 0 ist die neueste. Bis 255 Byte, 104 Byte pro Teil. Bei p:0/3
  mit `gps pair raw 0 1` und `gps pair raw 0 2` fortsetzen. Nur Daten
  gleicher rx-Nummer und Länge zusammenfügen. Bei laufendem Empfang können
  sich die Indizes verschieben. Überlange Zeilen werden verworfen.
- `gps pair ids` zählt die empfangenen dreistelligen IDs seit Boot, auch bei
  falscher Prüfsumme. Sieben IDs pro Seite. Weiter mit `gps pair ids 1`.
- `gps pair trace` zeigt die letzten 48 PAIR-Ereignisse, neueste zuerst,
  vier pro Seite. Weiter mit `gps pair trace 1` usw. Zeit in Millisekunden
  seit Boot modulo 2^32. T063,3 bedeutet UART-Sendeversuch unmittelbar vor
  dem Schreiben. R12/001 bezeichnet die Verarbeitung der Zeile rx:12 mit
  ID 001. Die zeitliche Nähe allein beweist keine Befehlszuordnung.

Der Verlauf bleibt über Standby im RAM. Beim Neustart geht er verloren.
Keine GGA- oder RMC-Positionsfelder im PAIR-Verlauf. Die bisherigen
`gps pair`, `gps gsv`, `gps quality` und `gps sky` bleiben verfügbar.

## Softwareprüfung

Basis 1af85242 mit lokalen sky1–4, Zephyr e642f1831c70, SDK 1.0.1.
Wie sky3 mit sky4-src, Version 0.2.8-sky4-zinkcore in der Buildkopie und
`-DEXTRA_CONF_FILE=boards/common/gps_sky4.conf`. 505/505 Hosttests je
regulär und ASan/UBSan. Flash 403992 B (+1696), statisches RAM 227296 B
(+5568). UF2 mit 1579 Blöcken ab 0x27000, SD-REQ 0x0123, DFU CRC16
0xfa3c. Paketvergleich und Vergleich der PAIR-Kommandos mit sky3 unter
build-tests/t6/sky4/verify.py. Reale Empfangsprüfung offen.
