# ZephCore 1.19.1 – Meilenstein 4a, 16. Dezember 2026

Geprüfter Firmwarestand `d0ae88f` auf `codex/zephcore-1191-integration`.
Zwei neue LittleFS-Tests schlagen reproduzierbar fehl. Vor einem Gerätetest
mit gespeicherten Kontakten sollte die Bereinigung korrigiert und erneut
geprüft werden. Die Firmware blieb in dieser Prüfung unverändert.

## Befunde zur Kontaktmigration

Die Tests verwenden synthetische 152-Byte-Datensätze auf dem LittleFS-
RAM-Blockgerät mit 32 Blöcken zu 4096 Byte. Die vier LittleFS-Quelldateien
stimmen mit dem gepinnten Modul aus dem neuen Build-Workspace überein.
Pro Datei passen 26 ganze Datensätze. Ein Schnitt nach N Operationen lässt
weitere Programmier- und Löschoperationen bis zum erneuten Mount scheitern.
Das ist eine Fehlersimulation und keine Messung am Flash-Chip.

### 1. Alte Kontakte kehren nach einem Downgrade zurück

`REVIEW-CHUNK-001` in [fs_chunks_tests.cpp](../tests/unit/fs_chunks_tests.cpp#L307)
speichert 81 Kontakte in vier Dateien. Wie bei einem zwischenzeitlichen
Downgrade wird danach eine einzelne `contacts3` mit zehn aktuellen Einträgen
angelegt. Beim erneuten Upgrade unterbricht der Test die Bereinigung nach
der ersten von 35 Operationen. Nach erneutem Mount, Wiederholung der Migration
und einem weiteren Mount liefert die ungefilterte Ladeschnittstelle **65 statt
10 Datensätze**.

`remove_from` löscht
aufsteigend und meldet beim ersten fehlenden Index Erfolg. Nach dem Entfernen
von .000 bleiben .001 bis .003 mit 26 + 26 + 3 alten Einträgen stehen.
Beim nächsten Start endet die Bereinigung sofort an der fehlenden .000.
`zephcore_chunks_migrate`
schreibt die zehn aktuellen Einträge nach .000 und entfernt die Einzeldatei.
Jetzt ist die alte Folge wieder lückenlos erreichbar. Der Kontrollfall
`UNIT-CHUNK-007` ohne Unterbrechung besteht. Die Zahl 65 beschreibt den
Chunk-Loader, nicht eine Anzeige auf einem realen Companion.

### 2. Verkürzen und anschließendes Leeren lässt eine Datei zurück

`REVIEW-CHUNK-002` in [fs_chunks_tests.cpp](../tests/unit/fs_chunks_tests.cpp#L329)
verkürzt 81 Kontakte auf zehn, ohne Downgrade. Nach 29 von 31 Operationen
und erneutem Mount meldet das Speichern einer leeren Liste Erfolg. Nach
dem Neustart liefert der Loader eine leere Liste, aber `contacts3.002`
existiert noch. Auch hier bricht die Bereinigung nach dem Speichern
an einer Lücke ab. Belegt ist eine zurückgelassene Datei. Dieser Test zeigt
keinen erneuten Import und keine physische Datenlöschung.

`ZephyrFsChunks.c` und `ZephyrFsUtil.c` stimmen mit Upstream `e6da09fa`
überein. Eine Korrektur sollte auch bereits vorhandene Lücken und temporäre
Dateien berücksichtigen, fremde Dateien schützen und Zugriffsfehler von
fehlenden Dateien unterscheiden. Ein Wechsel der Löschrichtung allein
erreicht bereits verwaiste Dateien nicht. Beide Erwartungen bleiben aktiv.

## Prüfergebnisse

| Hostprofil | Regulär | ASan, UBSan und LeakSanitizer |
| --- | ---: | ---: |
| Standard | 436/438 | 436/438 |
| Hybrid, profilgerechte Auswahl | 436/438 | 436/438 |

Die beiden Fehler sind fehlgeschlagene Testbedingungen. Keine zusätzliche
Sanitizer-Meldung in den ausgeführten Fällen. Alle bisherigen 430 Standard-
und 428 passenden Hybridfälle bestanden. Von zehn neuen Tests gelten acht
für beide Profile und zwei zusätzlich für den Hybrid.

- `UNIT-CHUNK-009..012` prüfen Migration, Reihenfolge und bytegenauen Inhalt,
  Änderung am Listenende, erneutes Mounten, schreibfreie Wiederholung,
  unvollständige Datensätze, übersprungene Einträge und einen begrenzten
  Empfänger. Listenlängen 0, 1, 12, 25, 26, 27, 50, 54, 110, 120, 140, 280,
  300, 350, 450 und 510. Das ist ein Test der Speicherfunktionen mit
  synthetischen Daten. Das Linux-Profil mit 2048 Kontakten und die Migration
  zwischen zwei physischen Volumes sind nicht abgedeckt.
- `UNIT-PJSON-014` trennt den bisherigen Backoff-Multiplikator, Twin Guard und
  die automatische Request-Drosselung. `UNIT-PJSON-015` prüft im Hybrid ein
  vorangestelltes aktives mqtt2 bei deaktiviertem mqtt1 samt erneutem Laden.
- `UNIT-KISS-AX25-003` prüft die Ausgabe von 509 Bytes bei maximaler Maskierung
  und einem Byte zu wenig Platz. `UNIT-AX25-LINK-HYBRID-001` belegt vier
  Verbindungen, die Ablehnung eines fünften Peers und die Wiederverwendung
  des letzten Platzes bei drei weiterhin aktiven Verbindungen.

## Review und Grenzen

- In `RepeaterMesh::allowPacketForward` greifen manuelle Ausschlüsse vor
  Twin Guard und automatischer Buchführung. Die bisherigen Hostfälle für
  ACK, Pfadantwort, Adverts, gemeinsame Airtime, manuelle Filter, Twin Guard,
  Backoff, Segmentierung, WA8DED und M1 Nearby liefen mit.
- `RepeaterMesh::startHybridBroker` übergibt genau eine Konfiguration.
  `ZephyrMQTTPublisher.c` prüft das WLAN-Ereignis, beendet bei Verlust die
  Sitzung und wartet vor dem Neuaufbau auf WLAN. Dieser Pfad wurde im
  Quellcode geprüft. Echte Wiederverbindungen, TLS, Broker und VPS-Verteilung
  bleiben offen.
- Erneuter Abgleich der elf generierten Companion-Konfigurationen aus
  [Meilenstein 3](ZEPHCORE_1191_BUILDS.md) bestätigt 4 × 350, 4 × 120,
  1 × 110 und 2 × 280 Kontakte, jeweils 256 Offline-Nachrichten.
  Keine neuen Gerätebuilds. WLAN und BLE unter Last, RTC-Zeichenliste nach
  dem Aufwachen, E-Paper, Funk und Stromverbrauch erfordern Hardwaretests.

## Wiederholung

```sh
python3 tests/run.py run
python3 tests/run.py run --sanitize
python3 tests/run.py run --case REVIEW-CHUNK-001
python3 tests/run.py run --case REVIEW-CHUNK-002
```

Der LittleFS-Test benötigt das Modul gemäß [tests/README.md](../tests/README.md).
Für Hybrid wurden die separaten CMake-Builds `build-tests/hybrid-host` und
`build-tests/hybrid-sanitize` mit `-DCMAKE_CXX_FLAGS=-DCONFIG_ZEPHCORE_HYBRID_REPEATER=1`
neu gebaut. Beide Testprogramme wurden über `--list` erfasst und jeder
passende Fall mit `tests/run.py:run_case` isoliert ausgeführt. Wie in
[Meilenstein 2](../PROJECT_STATUS.md) gelten sechs feste Standardfälle
nur für die größere Link- bzw. Poolkonfiguration. Ausgenommen im Hybrid
waren `UNIT-AX25-LINK-009`, `UNIT-AX25-DATA-012`, `UNIT-AX25-SEGMENT-020`,
`REVIEW-AX25-21-30-003`, `UNIT-WA8DED-009` und `UNIT-WA8DED-016`.
Alle sechs liefen im Standardprofil. Die lokale Auswahl und Protokolle
liegen in `build-tests/m4a/`.
