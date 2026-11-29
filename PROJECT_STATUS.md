# ZInkCore – Projektübergabe

Stand 25. November 2026, geprüft am lokalen Checkout vor dieser Dokumentationsänderung.
Dauerhafte Regeln stehen in [AGENTS.md](AGENTS.md). Bedienung, Implementierung und die
bisherigen Ressourcenmessungen stehen in [docs/THINKNODE_M1_EINK.md](docs/THINKNODE_M1_EINK.md).

## Repository und Entwicklungslinie

| Referenz am Stichtag | Stand | Bedeutung |
| --- | --- | --- |
| Gemeinsame Basis mit dem lokal bekannten `upstream/dev` | `de9471b` | ZephCore 1.18.3, ursprüngliche Basis des M1-Meilensteins |
| `zinkcore/dev`, lokal und `origin/zinkcore/dev` | `1784139` | Statusseite, ursprüngliches Nearby und Branding 0.2.0 |
| `zinkcore/nearby-last-heard`, lokal und `origin/zinkcore/nearby-last-heard` | `ded0238` | Aktueller Arbeitsbranch mit drei zusätzlichen Commits |
| `upstream/dev`, lokale Remote-Tracking-Referenz | `eb84ba2` | 23 upstream-exklusive Commits seit der gemeinsamen Basis. Der Fork hat seitdem sechs eigene Commits. |

Der Arbeitsbaum war anfangs sauber. Die Remote-Tracking-Referenzen wurden lokal
gelesen. Der Live-Stand des Servers wurde in dieser Übergabe nicht abgefragt.
Ältere Meldungen über einen noch ausstehenden Font-Push bezogen sich auf einen
früheren Stand. Lokal steht die Tracking-Referenz jetzt ebenfalls auf `ded0238`.

Das Projekt begann mit einer Machbarkeitsanalyse einer von InkCore inspirierten
Oberfläche. Danach wurde der erste native M1-Meilenstein aus einem getrennten
Arbeitsstand mit gesichertem Arbeitsbaum und byteweise geprüften Änderungen auf
die ursprüngliche ZephCore-Historie zurückgesetzt. Der Fork behält diese
Abstammung. Der heutige gemeinsame Zephyr-Pin ist
`f2c2b38702dd9318c9fc724a8704dbbe71f34388` in
[zephcore/west.yml](zephcore/west.yml). Für Vergleiche der Fork-Arbeit eignet sich
`git diff de9471b..HEAD`. Ein Vergleich mit der Spitze von `upstream/dev` enthält
auch späteren Upstream-Fortschritt.

## Implementiert

| Commit | Ergebnis |
| --- | --- |
| `17a2d99` | Native M1-Statusseite mit Akkustand, Funkbereitschaft inklusive RX-Duty-Cycle und Anzahl wartender App-Nachrichten. Einzeldruck und Doppeldruck der Seitentaste navigieren vorwärts und zurück. Die Aktionstaste aktualisiert Status. Die bestehende Buzzer-Seite und die CLI-Einstellung bleiben verfügbar. |
| `9983603` | Erste Nearby-Seite aus bereits passiv gehörten und akzeptierten Zero-Hop-Repeater-Adverts. Dieser Datenpfad erklärt den historischen Sprint-2-Stand. |
| `1784139` | Branding auf Anzeige, BLE-Scanname und Device Information, USB, CLI und Release-Artefakten. Das Versionsfeld meldet `0.2.0-zinkcore`. `ver` nennt auch ZephCore 1.18.3. |
| `416131d` | Nearby nach Last-Heard-Vorbild aus PocketMonitor. Last Hop von empfangenen Floods, Zuordnung zum Repeater-Kontakt oder Anzeige des Präfixes, Paket-SNR/RSSI, 30-Sekunden-Ablauf, Sortierung und volle Seiten. |
| `ee10198` | Ursache der falsch angezeigten Umlaute behoben. Die Zeichenkonvertierung unterstützte den erweiterten Zeichensatz bereits, der große Zephyr-CFB-Font endete bei ASCII 126. Patch `0020` erweitert den 10×16-Font bis 255. |
| `ded0238` | Kräftiger Terminus-basierter 8×16-Bitmap-Schnitt für den großen CFB-Modus, inklusive Umlauten und ß. Bei jeweils 10 px Rand passen 22 statt 18 Zeichen pro Zeile. Nearby gewinnt je nach Wertespalte bis zu vier Zeichen im Namen. Die SIL Open Font License liegt bei der Fontquelle. |

Der Fork übernimmt die ZephCore-Rollen Companion, Repeater, Room Server,
Observer und KISS-Modem. Das M1-Boardmanifest baut Companion und Repeater.
Für Storage, BLE, GPS, Funk und die übrigen Boards gelten
[Architektur](docs/ARCHITECTURE.md), [Design](docs/DESIGN.md) und die
[Board-Matrix](docs/supported_boards.md).

### Nearby am aktuellen Branch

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
- Kurzer Aktionsdruck wechselt zwischen `NEW`, `SNR` und `RSSI`. Nur der
  gewählte Wert erscheint pro Zeile. Eine Sekunde halten und loslassen
  blättert seitenweise mit Umlauf. Die Liste hat keinen Auswahlmarker.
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

## Validierung und Artefakte

| Stand | Historische Nachweise |
| --- | --- |
| Status-Meilenstein | 133 Hosttests und Builds für M1 Companion, M1 Repeater und T-Echo Companion. Status und Seitentasten wurden laut Nutzer und M1-Guide auf einem M1 erprobt. Der M1 Companion belegte 419.080 B Flash und 221.728 B statischen RAM, gegenüber 419.160 B und 221.728 B auf dem gleichen Basisstand mit Splash. |
| Nearby und Branding auf `zinkcore/dev` | Je 138 Hosttests regulär und mit ASan/UBSan. Builds für M1 Companion, M1 Repeater, T-Echo Companion, Wio Tracker L1 Companion und RAK4631 Room Server. Der zusätzliche ESP32-C3-Observer-Build blieb an der lokalen Anforderung `esptool >= 5.0.2` hängen. |
| Last Heard und Umlautkorrektur | Für Last Heard je 144 Hosttests regulär und mit ASan/UBSan. Last Heard belegte auf dem M1 Companion 422.092 B Flash und 223.648 B statischen RAM. Die spätere 10×16-Umlautkorrektur benötigte laut Commit weitere 2.580 B Flash bei gleichem RAM. |
| 8×16-Font | Historischer Quick-Report `20261124T170400Z-33555b20` meldet 145 PASS ohne Fehler für den Arbeitsstand vor dem Commit. Der damalige Abschlussbericht nennt sieben Firmware-Builds: M1, T-Echo und T114 jeweils als Companion und Repeater sowie RAK4631 Companion. Gegenüber dem vorherigen M1-Companion-Build +3.648 B Flash bei gleichem statischem RAM. Das UF2 wurde gegen das Build-Binary geprüft. |

Bei historischen instrumentierten Läufen in der Sandbox war die Leckprüfung
deaktiviert. Flash/RAM sind Linkerbelegungen einschließlich statischer
Reservierungen. Sie liefern keine Laufzeit-, Spitzenstack- oder Strommessung.
Für diese Übergabe lief die Quick-Suite auf `ded0238` mit den
Dokumentationsänderungen erneut erfolgreich. Alle 145 Fälle bestanden.

Das lokal vorgefundene M1-Companion-Artefakt
`firmware/zinkcore-thinknode_m1-companion-8x16.uf2` hat 857.088 B und SHA-256
`18a15ade1b5167db8a5fef8917a1091b62e993cbff64ba81e907f11853249daa`.
Die zugehörige `.OFL.txt` liegt daneben. Ältere lokale UF2s dokumentieren
Zwischenstände. `firmware/` und Testberichte sind lokal und Git-ignoriert.
Für den Umzug die Artefakte separat übertragen oder im neuen Workspace aus
dem passenden Commit neu bauen. In den lokalen Tags wurde kein ZInkCore-Tag
gefunden. Eine veröffentlichte GitHub-Version oder ein aktiver ZInkCore-Eintrag
beim Browser-Flasher ist für diesen Fork nicht bestätigt.

### Hardwaretest mit ZInkCore 0.2.2

Laut Rückmeldung des Maintainers ließ sich der BLE-Kurzname mit der
Companion-Firmware `0.2.2-zinkcore` (Commit `68da3c7`) auf dem ThinkNode M1,
dem Heltec V3 und dem SenseCAP T1000-E erfolgreich umstellen.

## Offene Punkte und nächste Schritte

1. **Nearby und 8×16 am ThinkNode M1 abnehmen.** Lesbarkeit von Umlauten und
   langen Namen, Kürzung an der Wertespalte, Gesten bei dunklem Frontlight,
   Seitenumlauf, Ein-Byte-/mehrdeutige Präfixe und Ablauf bei Funkstille
   prüfen. Ein Messlauf soll Refreshzahl, Ghosting, Frontlight, BLE-/USB-Reaktion,
   RAM-/Stackreserve sowie Strom und Laufzeit mit demselben Gerätesetup
   vergleichen. Rund fünf Tage waren das ursprüngliche Laufzeitziel bei weitgehend
   autarkem Betrieb. Eine Messung für den heutigen Stand liegt nicht vor.
2. **Danach die Übernahme in `zinkcore/dev` entscheiden.** Die drei Commits
   sind vollständig im Featurebranch enthalten. Es gibt keine belegte
   angefangene, uncommittete Firmwarearbeit aus der Zeit vor dieser Übergabe.
   Bei späterer Integration den gesamten Diff und die betroffenen Rollen
   erneut prüfen. Upstream-Aktualisierung separat behandeln.
3. **Weitere UI-Schritte erst nach neuer Priorisierung.** Die ursprüngliche
   Ausbauskizze nannte eine Detailansicht und optional Entfernung. Nearby zeigt
   schon Alter, SNR oder RSSI im jeweiligen Sortiermodus. Eine Detailansicht
   wurde im Nearby-Sprint bewusst zurückgestellt. Entfernung braucht
   belastbare Positionsdaten und Zuordnung. Frühere Ideen wie Nachrichtenansichten,
   Karten und lokales Senden sind mögliche spätere Meilensteine ohne Zusage.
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
