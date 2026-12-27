# T1000-E · 0.2.8-sky6 · bestätigter Sleep Lock

MeshCore Companion BLE auf 1af85242 mit lokalen sky1–6-Änderungen.
Unter sky5 blieb der erste Zyklus ohne Lock-ACK und GSV. Zwei Warmstarts
lieferten mit LOW jeweils nach fünf Versuchen ein ACK und 22 bzw. 28
Skyplot-Einträge. Die Ursache des Startproblems bleibt offen.

## Ablauf

GPS_SLEEP_INT bleibt LOW. Nach der ersten Versionsabfrage aus [sky5](GPS_SKY5.md)
folgen höchstens drei Serien zu 25 PAIR382,1 mit 40 ms Abstand und 700 ms
Wartezeit nach dem letzten Versuch jeder Serie. Nur ein prüfsummengültiges
PAIR001,382,0 im Lock-Fenster erlaubt den Übergang zur zweiten Versionsabfrage
und zur GSV-Konfiguration. Der normale GPS-Abschaltzeitpunkt hat Vorrang.
Auch nach ausbleibendem ACK versucht die Firmware die Freigabe bis zu viermal.
Die Antworten auf Lock und Freigabe tragen dieselbe ID. Eine verspätete
Antwort bleibt mehrdeutig.

Nach der Gesamtabfrage erfolgt eine Einzelabfrage der Rate mit bis zu drei
Versuchen. Nur eine explizite Null führt zum Schreiben. Bei erneut gelesener
Null folgt maximal ein zweiter Schreibversuch. Positive Raten bleiben erhalten.
Zur Kontrolle liest die Firmware erneut mit 250 ms Abstand. Auch nach einem
Schreib-ACK zählt erst eine positive Rücklesung als enabled. Keine Speicherung
per PAIR513. Für den Nachweis tatsächlich empfangener Satelliten separat
GSV-Zähler und Skyplot prüfen.

## Geräteprüfung

Mit `start ota` und dem unveränderten ZIP per Legacy DFU oder per `start dfu`
und UF2 aktualisieren. [SHA-256](../firmware/0.2.8-sky6/SHA256SUMS).
Mit `ver` prüfen. Den ersten Zyklus vor einem erneuten `gps once` lesen.

- `gps pair guard` liefert Zyklus, Ergebnis, Lock- und Freigabeversuche mit
  ACK sowie die Anzahl der Einzelabfragen, Schreibversuche und Kontrollabfragen.
  no-lock, no-read und no-verify unterscheiden fehlende Bestätigungen.
  disabled bedeutet eine zurückgelesene Null. Bei frühem Ende vor dem Lock
  kann pending stehen bleiben. Dazu `gps pair test` und `gps pair` lesen.
- `gps gsv log` zählt Diagnoseereignisse seit Boot. `gps gsv log 0` bis
  `gps gsv log 7` lesen die letzten acht mit Zyklus und Uptime in ms, neueste
  zuerst. X enthält die Rohzeile bei fehlender oder fehlerhafter Prüfsumme.
  Q vergleicht erwartete und empfangene Teile einer fortlaufenden GSV-Gruppe.
  H bezeichnet einen auffälligen Header. Die unabhängige Prüfung erwartet
  einstellige Teilnummern und kann auch verschachtelte Gruppen melden.
- Matcher-Ereignisse sind separat markiert. H steht für Header, S für Sequenz,
  F für Felder, B für Kapazität und L für eine unvollständige letzte Nachricht.
  T markiert ein mindestens drei Sekunden offenes Diagnosefenster. Ein Block
  kann mehrere Zeilen enthalten. Zeitliche Nähe belegt keine Zuordnung.
  Die Auswertung verändert den Zephyr-Parser nicht.
- `gps gsv errors`, `gps gsv`, `gps quality` und `gps sky` vergleichen.
  Die [Snapshot-Regeln](GPS_SKY_AP1.md) gelten weiter.

## Buildprüfung

Separate Quellkopie build-tests/t6/sky6-src mit Versionssuffix sky6,
Board t1000_e und EXTRA_CONF_FILE=boards/common/gps_sky6.conf.
509/509 Hosttests regulär und mit ASan/UBSan. M1-Standardprofil ohne
PAIR_GUARD als Gegenprobe gebaut. Buildordner und Kopie zusammen rund 148 MiB.
Flash 408004 B (+2148 B), RAM 229792 B (+1024 B gegenüber sky5).
1594 UF2-Blöcke ab 0x27000 und Legacy-DFU mit SD 0x0123 und CRC16 0x4a3a
gegen zephyr.bin geprüft. Hardwaretest für sky6 offen.
