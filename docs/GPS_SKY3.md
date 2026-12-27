# T1000-E · Airoha PAIR · 0.2.8-sky3

Beim sky2-Hardwaretest blieb der GSV-Eingangszähler trotz 11 Satelliten
im Fix und 120 GGA/RMC-Meldungen auf null. Die Ursache bleibt offen.
sky3 prüft die Ausgabekonfiguration und den Messpunkt getrennt.

## Quellen und Grenzen

Die [K35-Dokumentation für die AG3335-Plattform](https://www.kalmixtech.com/blogs/doc-guide/protocol)
beschreibt PAIR001, PAIR062/063 und die separate Speicherung mit PAIR513.
[Quectel V1.5, Abschnitte 2.4.13 und 2.4.14](https://www.quectel.com/content/uploads/2024/04/Quectel_LC26GLC26G-TLC76GLC86G_Series_GNSS_Protocol_Specification_V1.5.pdf#page=82)
bestätigt die Satznummer und das Antwortformat. Ob die Firmware im T1000-E
diese Kommandos unterstützt, muss der Test zeigen.

## Versuch

Nur im T1000-E-Profil gps_sky3.conf. Nach dem normalen Konfigurationsablauf
bei jedem GPS-Start sendet der Hauptthread im Abstand von 500 ms:

1. `$PAIR063,-1*0F` liest die NMEA-Ausgaberaten.
2. `$PAIR063,3*20` fragt die GSV-Rate einzeln ab.
3. `$PAIR062,3,1*3C` fordert einmal GSV pro Fix an, auch wenn keine Rate
   zurückkam. Bei bereits gemeldeter Rate 1 entfällt dieser Schritt.
4. Eine zweite Einzelabfrage prüft die Rate. Standby oder Aus beendet den
   Ablauf auch vorzeitig. Der GPS-Takt bleibt unverändert.

Alle Sätze enden mit CR/LF. Kein PAIR513, kein Reset. Die Laufzeiteinstellung
kann einen Warmstart überdauern. Keine weiteren neuen Schreibbefehle.

## Geräteprüfung

[Pakete und SHA-256](../firmware/0.2.8-sky3/SHA256SUMS). Nur T1000-E.
Für BLE über die lokale CLI `start ota`, anschließend das ZIP unverändert
mit nRF Legacy DFU übertragen. Alternativ `start dfu` und die UF2 über USB
kopieren. `ver` prüfen und einen GPS-Zyklus beobachten.

- `gps pair` zeigt den letzten Zyklus. tx zählt Sendeversuche. pre und post
  sind GSV-Raten vor und nach dem Versuch, 0 bedeutet aus, 1 pro Fix.
  set ist das Ergebnis von PAIR001,062. ack_all, ack_pre und ack_post
  gehören zu PAIR001,063. 0 bedeutet Erfolg, 1 in Bearbeitung, -1 kein
  passender Wert. Ein übersprungener SET hat ebenfalls -1. Bei vollständig
  durchlaufenem Zyklus steht tx auf 3 ohne SET oder 4 mit SET. done allein
  beweist keine vollständige Sequenz. Antworten haben keine Transaktions-ID.
  Sehr späte Antworten können ins nächste gleichartige Zeitfenster fallen.
- `gps pair rates` gibt die vor dem Versuch einzeln empfangenen Typen aus der
  Sammelabfrage wieder. Fehlende Typen bleiben -1. Ein ACK ersetzt keine Rate.
- `gps pair rx` zählt seit Boot Bytes, Zeilen ab sieben Zeichen mit
  Dollarpräfix, GGA-, RMC- und GSV-Kennungen sowie PAIR-Antworten am selben
  Messpunkt wie sky2. invalid zählt u. a. ungültige Prüfsummen bei PAIR
  oder überlange PAIR-Zeilen. other zählt fremde oder verspätete Antworten.
  Keine Positionsfelder in der Ausgabe.
- Parallel `gps diag`, `gps gsv`, `gps gsv errors`, `gps gsv ids`,
  `gps gsv 0`, `gps quality` und `gps sky` lesen. Nur echte GSV-Daten
  und vollständige [Skyplot-Seiten](GPS_SKY_AP1.md) bestätigen die Funktion.
  [sky2-Zähler](GPS_SKY2.md) bleiben erhalten.

## Softwareprüfung

Basis 1af85242 plus lokale sky1–3, Zephyr e642f1831c70, SDK 1.0.1.
Wie sky2 mit sky3-src, Version 0.2.8-sky3-zinkcore in der Buildkopie und
`-DEXTRA_CONF_FILE=boards/common/gps_sky3.conf`. 501/501 Hosttests regulär
und mit ASan/UBSan. Flash 402296 B (+1576), RAM 221728 B (+192).
1572 UF2-Blöcke ab 0x27000, SD-REQ 0x0123, DFU CRC16 0x0e6b. Firmware,
PAIR-XOR, UF2 und ZIP in build-tests/t6/sky3/verify.py geprüft.
