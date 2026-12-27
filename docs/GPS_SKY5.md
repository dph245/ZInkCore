# T1000-E · Test A und UART-Diagnose · 0.2.8-sky5

MeshCore Companion BLE auf Basis von 1af85242 mit den lokalen sky1–4-Änderungen.
P1.12 GPS_SLEEP_INT bleibt wie in sky4 per GPIO-Hog LOW. Die bisherige
Einschaltfolge bleibt erhalten. Kein PAIR513 und keine automatische GPS-Aktivierung.

## Test am Gerät

Mit `start ota` den BLE-Bootloader starten und das unveränderte ZIP per
Legacy DFU übertragen. Alternativ `start dfu` für USB und UF2.
[SHA-256](../firmware/0.2.8-sky5/SHA256SUMS). Nach dem Verbinden mit `ver`
prüfen und einen GPS-Zyklus beobachten. Möglichst vor dem nächsten Aufwachen ablesen.

```
gps pair test
gps pair
gps pair rates
gps pair rx
gps uart
gps uart 1
gps pair trace
gps pair raw
gps sky
```

Die [sky4-Rohdaten](GPS_SKY4.md) bleiben verfügbar. Alle neuen Abfragen sind lokal.

## Test A

Nach der regulären Startkonfiguration folgen PAIR021 mit 900 ms Antwortfenster,
bis zu 25 PAIR382,1 mit 40 ms Pause und erneut PAIR021 mit 900 ms Fenster.
Danach PAIR063,-1 und PAIR063,3, bei Bedarf PAIR062,3,1 und erneut PAIR063,3.
Die Abstände für die Ratenabfrage sind auf 250 ms verkürzt, damit die Folge
auch in kurzen Wachphasen Platz findet. Nach mindestens einem Lock-Versuch
folgt PAIR382,0 bis zu viermal mit 40 ms Pause, auch beim Abbruch vor dem
Abschalten. Ein gültiges 382-ACK mit Ergebnis 0 beendet die jeweilige Serie.

`gps pair test` zeigt Zyklus und Phase. pre/post geben das 021-ACK als
Ergebnis@Millisekunden seit Abfragestart an, v die Anzahl gültiger
021-Datenzeilen und die Zeit bis zur ersten. lock/unlock zeigen Versuche/ACK.
-1 bedeutet unbeobachtet. Zeitstempel beziehen sich auf die Verarbeitung
in der Firmware. Spontane Versionsmeldungen sind möglich. Beide 382-Befehle
haben dieselbe ACK-ID, verspätete Antworten bleiben mehrdeutig.
Bei fehlender Bestätigung bleibt die tatsächliche Freigabe offen.

## UART

`gps uart` entspricht `gps uart 0`. Bis Index 47, neueste zuerst, über
Wachzyklen im RAM. Die ersten Felder sind Index/Anzahl, Uptime in ms,
Befehlsnummer mit erstem Parameter und Satzlänge n inklusive CR/LF.
Bei PAIR063,-1 erscheint nur das Minuszeichen als Parameter.

- pm ist der Zustand vor dem Senden (0 aktiv, -1 unbekannt), en das rohe ENABLE-Register (8 für UARTE), pin das hexadezimale PSEL.TXD (0000000d für P0.13).
- in liest P0.13 vor TX, bei getrenntem Eingang -1. out, sl und rtc lesen die GPIO-Ausgangsregister für P0.13, P1.12 und P0.15. Das sind keine elektrischen Pegelmessungen.
- ev zeigt die Ereignismaske vor und nach dem Schreiben. TXSTARTED zählt 1, ENDTX 2 und TXSTOPPED 4. Die Diagnose löscht keine Flags. Bereits gesetzte oder vom Treiber gelöschte Flags erlauben keinen eindeutigen Nachweis einzelner Flanken.
- amt ist TXD.AMOUNT nach dem letzten Byte. us misst die gesamte poll_out-Schleife in Mikrosekunden mit rund 31 µs Zeitauflösung einschließlich Unterbrechungen. Der Empfang im GNSS-Modul bleibt separat zu prüfen.

## Prüfung

507/507 Hosttests regulär und mit ASan/UBSan. Flash 405856 B (+1864 B),
RAM 228768 B (+1472 B gegenüber sky4). Build und Quellkopie rund 77 MiB.
1586 UF2-Blöcke ab 0x27000 und Legacy-DFU mit SD 0x0123 und CRC16 0x4f03
gegen zephyr.bin geprüft. Hardwarevalidierung offen.
