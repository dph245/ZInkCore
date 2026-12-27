# GNSS Skyplot AP1 · 0.2.8-sky1

Lokaler Teststand auf dev `1af85242` plus AP1, Zephyr `e642f1831c70` mit
ZInkCore-Patches. Beide Images sind MeshCore-Companions mit BLE NUS, ohne
AX.25/KISS. Wer die BLE-KISS-Testreihe nutzt, verliert mit diesem Profil die
KISS-Funktion. Die normale 0.2.8-Konfiguration bleibt unverändert.

## Geräteprüfung

1. Nur die zum Board passende Datei aus [firmware/0.2.8-sky1](../firmware/0.2.8-sky1/)
   verwenden. Im Verzeichnis mit `sha256sum -c SHA256SUMS` prüfen. Für UF2
   mit `start dfu` den UF2-Bootloader starten und die UF2 aufs Bootlaufwerk
   kopieren. Für BLE-OTA über die lokale CLI `start ota` aufrufen und das
   passende ZIP unverändert per Nordic Legacy DFU übertragen. Nach Neustart
   verbinden und mit `ver` die Version 0.2.8-sky1 prüfen.
2. Unter freiem Himmel am M1 den GPS-Schalter prüfen. In der lokalen CLI
   `gps`, `gps diag`, bei Bedarf bewusst `gps on` und dann `gps sky` abfragen.
   Vorhandene Einstellungen merken und anschließend wiederherstellen.
3. Meldet der Kopf z. B. `id:1 n:7 pages:2`, innerhalb von 30 Sekunden
   `gps sky 1 0` und `gps sky 1 1` abfragen. Die echte ID einsetzen. Ein
   erneutes `gps sky` ersetzt den Snapshot. `gps quality` separat abrufen.
4. Vor und nach Fix, in Standby und nach dem Aufwachen wiederholen.
   Je Gerät bitte Kopf, vollständige Seiten, `gps diag` und `gps quality`
   festhalten. Keine Koordinaten nötig. Bei dauerhaft leerem Bestand
   während aktiver Suche besonders auf steigendes `ok` achten. Das zählt
   GGA/RMC und beweist allein keinen GSV-Empfang.
5. Prüfen, ob Fixdauer, BLE-Nachrichtenabruf und Anzeige weiterhin normal
   funktionieren. Insbesondere am M1 die 9600-Baud-UART unter GSV-Last
   praktisch prüfen. Ein Stromvergleich steht aus.

## Lokale CLI · Format 1

Nur bei aktiviertem Profil. Die Abfragen ändern keine GPS-Einstellungen.
Keine neue Funkfreigabe. Die CLI antwortet mit dem üblichen Präfix.

- `gps sky` erzeugt einen Snapshot pro Gerät, auch wenn dieser leer ist.
  `sky:1 id:<u32> n:<0..64> pages:<0..16> state:<missing|off|standby|acquiring> clipped:<0|1>`.
  Ein neuer Kopf ersetzt den vorherigen auch bei einem anderen lokalen Client.
  Bei Verbindungswechsel alle Clientdaten verwerfen. Alter pro Gruppe unter
  30000 ms, alter Bestand kann im Standby oder nach Ausschalten noch sichtbar
  sein. Beim Aufwachen beginnt die Erfassung neu. Abgeschlossene Snapshots
  bleiben bis zum Ersatz oder Ablauf lesbar.
- `gps sky <id> <seite>` ab Index 0 liefert `id:1 p:0/2 G12,327,54,46,850 ...`.
  Bis vier Einträge pro Seite, jeweils System und Zephyr-PRN, Azimut in Grad
  ab Nord, Elevation in Grad, Signalwert 0–99 oder 255 für fehlend, Alter
  in ms zum Aufnahmezeitpunkt. G GPS, S SBAS, R GLONASS, E Galileo,
  B BeiDou, Q QZSS, ? sonstige. GPS und SBAS teilen den GP-GSV-Zyklus.
  Ein Signalwert belegt keine Verwendung im Fix. Zephyr normalisiert PRNs.
  Der Treiber nimmt bis zu 24 Einträge je GSV-Gruppe auf. Fehlende Gruppen
  verfallen nach 30 s. `clipped` meldet nur das 64er-Limit der App.
  Bei Fehler, fehlender Seite oder abweichender ID den Abruf verwerfen.
- `gps quality` liefert separat die letzte Empfängermessung aus dem
  GGA/RMC-Callback. `age` in ms, `q` GGA-Qualität (0 ohne Fix, 6 geschätzt),
  `used` Anzahl, `hdop_milli` HDOP × 1000, `alt_mm` Höhe in mm. Bei q:0
  keine alten Messwerte übernehmen. Bei fehlender oder abgelaufener Messung
  erscheint q:-. Keine Aussage über die Positionsfreigabe durch den GPS-Guard.

## Reproduktion und Softwareprüfung

Im vorhandenen west-Workspace build-tests/t6 eine Quellkopie sky1-src
neben zephyr/ anlegen. Nur in der Kopie in CMakeLists.txt die Version von
0.2.8-zinkcore auf 0.2.8-sky1-zinkcore setzen. Mit SDK 1.0.1 und dem
vorhandenen env.sh beide Boards bauen.

```sh
source env.sh
for b in t1000_e thinknode_m1; do
  west build -b "$b" -d "sky1/$b-release" sky1-src -- -DEXTRA_CONF_FILE=boards/common/gps_sky.conf
done
```

| Board | Flash B (Delta) | Statisches RAM B (Delta) | UF2 ab | SD-REQ | CRC16 |
|---|---:|---:|---|---|---|
| T1000-E | 398200 (+2704) | 220576 (+1728) | 0x27000 | 0x0123 | 0x0dea |
| M1 | 514100 (+2888) | 228064 (+1216) | 0x26000 | 0x00b6 | 0x716e |

Vergleich mit stable028, je 494/494 Hosttests regulär und mit ASan/UBSan.
UF2-Blöcke und OTA-Anwendungsdaten gegen zephyr.bin sowie Legacy-DFU-Initdaten
und Prüfsummen geprüft. Logs, ELF und Paketprüfung unter build-tests/t6/sky1.
Die Warnungen zu SETTINGS_FILE_PATH und beim M1 zu eink_nearby.c gab es
bereits im Vergleichsbuild. Hardwareabnahme offen.
