# T1000-E · 0.2.8-sky7 · erste GSV-Gruppe

MeshCore Companion BLE auf 1af85242 mit lokalen sky1–7-Änderungen und
Zephyr e642f1831 samt Projektpatches. Im sky6-Gerätetest kam das erste
Lock-ACK bei Versuch 70. Der Matcher meldete einmal S beim Start.
Die beiden Warmstarts brauchten 5 bzw. 12 Versuche ohne weiteres S.

Das Profil boards/common/gps_sky7.conf aktiviert CONFIG_ZEPHCORE_GSV_START.
Patch 0025 setzt bei der Matcher-Initialisierung die erwartete Nummer mit
dem vorhandenen GSV-Reset auf 1. Im ersten GPS-Zyklus nach Firmwarestart
sind vier Serien zu 25 Lock-Versuchen möglich, danach wie in [sky6](GPS_SKY6.md)
drei. Bei Erfolg stoppt die Serie vorzeitig. Abschaltpfade haben Vorrang.
GPS_SLEEP_INT bleibt per GPIO-Hog LOW.

## Prüfung

Im separaten Workspace build-tests/t6 mit sky7-src und Versionssuffix sky7
gebaut. In sky7/matcher.py werden Init, Reset und Callback aus dem Zephyr-Code
mit simulierten Parser- und Publikationsfunktionen getestet. Bei einer
zweiteiligen Gruppe vor dem Patch zwei Sequenzfehler und keine Veröffentlichung,
danach keine Sequenzfehler und eine Veröffentlichung. Eine verwaiste zweite
Zeile wird weiter abgewiesen. Startwert 1 im T1000-E-ELF kontrolliert.
510/510 Hosttests regulär und mit ASan/UBSan bestanden. M1-Standardprofil
ohne sky7-Option gebaut. Build und Quellkopie rund 148 MiB.

Flash 408036 B (+32 B), RAM 229792 B (unverändert). 1594 UF2-Blöcke ab
0x27000 und Legacy-DFU mit SD 0x0123 und CRC16 0x7e79 gegen zephyr.bin
geprüft. [SHA-256](../firmware/0.2.8-sky7/SHA256SUMS).

## Hardwaretest am T1000-E vom 27. Dezember 2026

Lokale CLI über den Proxy, Version mit ver geprüft. Lock nach 38, 5 und 5
Versuchen, Freigabe jeweils beim ersten Versuch bestätigt. GSV beim Start von
0 auf 1 gesetzt. Manueller und automatischer Warmstart lasen 1 ohne Schreiben.
Im Standby jeweils 26, 28 und 28 Einträge auf sieben Seiten, 12, 13 und 13
Satelliten im Fix. 363 von 363 Zeilen erkannt, 175 Gruppen bis zum Skyplot,
keine Sequenz- oder Prüfsummenfehler, keine unvollständige Gruppe.
Weitere unabhängige Neustarts und Dauertest stehen aus.

## Reproduktion

Mit `start ota` und unverändertem ZIP per Legacy DFU oder `start dfu`
und UF2 aktualisieren. Nach `ver` zunächst `gps pair guard`, `gps gsv`,
`gps gsv errors`, `gps gsv log`, `gps quality` und `gps sky` auslesen.
Vor einem weiteren Wake den ersten Zyklus sichern. Auf mehreren Neustarts
und regulären GPS-Zyklen prüfen, ob bei tatsächlich empfangenen Gruppen
seq auf 0 bleibt, Lock und Freigabe bestätigt werden und alle Seiten
derselben Snapshot-ID lesbar sind.
