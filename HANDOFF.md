# ZInkCore · Übergabe vom 25. Dezember 2026

## 25.12.2026 · T1000-E · Ladeanzeige und DM-Doppelblitz

**Praktisch hardwarevalidiert laut Nutzer.** Auf dem T1000-E Companion BLE-KISS
mit t6d3-V-Basis funktionierte die rote Ladeanzeige (t6l1). Der DM-Doppelblitz
(t6l2) fiel zunächst mit Grün zusammen. Mit t6l3 bestätigt der Nutzer den
Doppelblitz zwischen den grünen Takten. Damit ist der UI-Auftrag abgeschlossen.
Die älteren Angaben zum zuletzt verwendeten T1000-E-Build sind historisch.
Keine Aussage über eine unterbrechungsfreie RX-Duty-Messreihe über Updates hinweg.

**Vor dieser Übergabe** am 25.12.2026 um 22:58 MEZ standen dev und lokales
origin/dev auf `512c07ef3c6b32cf3ec9ea180a33c79c5bd44e2f`. Index leer,
zehn geänderte Dateien für Board, LED/UI, Build, Tests und Doku. Unversioniert
waren charge_indicator_tests.cpp, charge_indicator.h, charge_led.c und charge_led.h.
Für die Übergabe ändere ich separat nur HANDOFF.md. Der Nutzer beauftragt
zusätzlich die Abnahmedokumentation und gemeinsamen Commit und Push auf dev.

**Technik.** [PWM1 für Rot](zephcore/helpers/charge_led.c) bleibt auf Wunsch des
Nutzers getrennt von PWM0 für den Buzzer. [Grüne Pulse](zephcore/helpers/ui/ui_common.c)
geben den Zeitbezug vor. Ein weiterer Puls verschiebt das rote Paar erneut
um zwei Sekunden. Bei vielen Nachrichten kann es sich dadurch verzögern.
Die Erinnerung endet beim Leeren der Offline-Queue. [Anzeigeprioritäten](docs/ARCHITECTURE.md)
und [Taktprüfungen](tests/unit/charge_indicator_tests.cpp).

**Nachweise vom 25.12.** [Host](build-tests/t6/ap2b-host.log) und ASan/UBSan/LSan
je 490/490 bestanden. [t6l3-Build](build-tests/t6/ap2b-after.log), [M1 Companion](build-tests/t6/ap2b-m1.log)
und [T1000-E Repeater](build-tests/t6/ap2b-repeater.log) erfolgreich. Letztere
beide nur gebaut. [Lokale Testpakete](firmware/0.2.8-t6l3/) und [Prüfung](build-tests/t6/ap2b-verify.py)
bleiben außerhalb von Git. Bei Folgearbeiten t6d3-V und dev im selben
West-Workspace nacheinander bauen. Parallele Treiberpatches führten bei AP2
zum Linkfehler um p4_report, separat neu gebaut und geprüft.

**Offen.** Kein separater Simulator- oder Emulatorlauf, keine quantitative
HF- oder Strommessung für diese Änderung. Der Nutzer empfindet den Empfang
als verbessert. Daraus folgt kein Messwert für die Empfindlichkeit.
Empfehlung bei weiteren Tests: DM während des Ladens und bei vollem Akku
beobachten, anschließend Queue leeren und Rückkehr zur Ladeanzeige prüfen.
Für ZephCore #141 gilt die unten festgehaltene Warteentscheidung weiter.

## Wiedereinstieg · 25.12.2026 · ZephCore SX126x · Issue #141

**Nutzerentscheidung: Mit dem PR auf liquidravers Rückmeldung warten.** [Issue #141](https://github.com/liquidraver/ZephCore/issues/141) wurde am 25.12. als dph245 eröffnet und damals offen und textgleich mit dem [Entwurf](../zephcore-work/sx126x-standby/build-tests/issue.md) verifiziert. Kein PR eröffnet. Bei dieser Übergabe keine externe Abfrage. Empfehlung bei Wiederaufnahme: Rückmeldung prüfen und mit dem Nutzer abstimmen. Bei Einladung zum PR den Diff gegen aktuelles liquidraver/ZephCore dev prüfen, [PR-Entwurf](../zephcore-work/sx126x-standby/build-tests/pr.md) aktualisieren und die Veröffentlichung dem Nutzer überlassen, sofern er sie nicht ausdrücklich beauftragt. Ohne Hardware-Reproduktion gilt [Issue zuerst](../zephcore-work/sx126x-standby/AGENTS.md#pr-description).

**Git vor der Übergabe am 25.12.** ZInkCore dev und lokales origin/dev auf `224c4e712e5596bd9f720ef7e2da7aea89b7e7dd` (t3w1-Übergabe unten inzwischen eingecheckt). Separater [ZephCore-Worktree](../zephcore-work/sx126x-standby/) im Fork dph245/ZephCore, `fix/sx126x-standby-verification` und gleichnamiger origin-Trackingbranch auf `ced8038ef8b90fb550137bc7ef3467a26d1aab1f`, Push in der Sitzung verifiziert. Basis liquidraver/dev `7ba0f93ddfb6f4ae97ac5fbc4bcd1d2045b99ea0`. Beide Indexe und Arbeitsbäume sauber, keine unversionierten Dateien laut Git. Nur diese ZInkCore-HANDOFF.md kommt separat hinzu.

**Fix:** [Patch 0003](../zephcore-work/sx126x-standby/zephcore/patches/zephyr/0003-lora-sx126x-native.patch) konnte trotz zweimal unbestätigtem STDBY_RC Erfolg melden. sx126x_recalibrate wertet diesen Rückgabewert aus. sx126x_stop propagiert Wake- und Statuslesefehler sofort und liefert nach zwei unbestätigten Versuchen -EIO. Keine zusätzlichen Versuche. GDFU und CAD/TX-Übergabe unverändert.

**Prüfstand 25.12.** [Hosttests mit simuliertem Bus](../zephcore-work/sx126x-standby/tests/unit/sx126x_stop_tests.cpp), UNIT-SX126X-STOP-004/007/008 vor Fix jeweils fehlgeschlagen und danach bestanden (red- und green-Logs im [lokalen Belegordner](../zephcore-work/sx126x-standby/build-tests/)). [Regulär](../zephcore-work/sx126x-standby/build-tests/all.log) und [ASan/UBSan](../zephcore-work/sx126x-standby/build-tests/san.log) je 378/378. Patchprüfung auf Zephyr 69b0171c bestanden, SDK 1.0.1. Companion-Builds M1 [vorher](../zephcore-work/sx126x-standby/build-tests/baseline.log) 438304 B und [nachher](../zephcore-work/sx126x-standby/build-tests/restored.log) 438320 B Flash (+16), RAM jeweils 196000 B. [T1000-E](../zephcore-work/sx126x-standby/build-tests/t1000_e.log) als LR1110-Kontrolle gebaut. Kein separater Simulator, Emulator, Hardware- oder HF-Test des Fixes. Paketverlust dadurch unbelegt. Separater Workspace wegen abweichendem Zephyr-Pin, ca. 1,1 GiB, nutzt Modul-Links u.a. nach ZInkCore build-tests/t6. Bis Abschluss des Reviews erhalten.

**ZInkCore unverändert.** RX-Duty-Dauerlauf M1/T1000-E ungestört lassen, t3w1-Hardwaretests beim Nutzer. Keine Upstream-Integration. Weitere mögliche Beiträge zur LR1110-RSSI-Fehlerbehandlung und zum Standby-Flag sind Analysebefunde. Automatische TX-Wiederholung wegen unklarer HF-Aussendung und gemeinsamer Airtime-Abrechnung zurückgestellt.

## Wiedereinstieg · 25.12.2026 · Heltec V3 Hybrid t3w1

**Flashen und Hardwaretests der t3w1 übernimmt der Nutzer.** Er meldete nach WLAN-Ausfällen sporadisch ausbleibende Wiederverbindungen unter `0.2.8-t3+hybrid`. Die Ursache ist offen. Die Diagnose lässt Reconnect, DHCP, MQTT-Backoff und Funkbetrieb unverändert. Kein zusätzlicher Retry auf Verdacht, da parallele Verbindungsversuche mit dem Treiber kollidieren können ([LLD 08 §26](docs/lld/08-connectivity.md#L722)).

**Git vor der Übergabe:** `dev`, HEAD und lokales `origin/dev` auf `2e79063222f5317f60cde892ffaefeb8bb1f4f76`. Index sauber. Geändert waren docs/ARCHITECTURE.md, docs/CLI_commands.md, tests/unit/helper_tests.cpp, zephcore/Kconfig, beide Adapter ZephyrWiFiStation.c und ZephyrMQTTPublisher.c sowie RepeaterUplink.cpp. Neu und unversioniert waren [Diagnosehelfer](zephcore/helpers/HybridUplinkDiag.h) und [Release Notes](releasenotes/RELEASE_NOTES_0.2.8-t3w1-zinkcore.md). HANDOFF.md kommt separat durch diese Aktualisierung hinzu. Commit und Push nach origin/dev sind beauftragt.

**Build und Umsetzung:** Auf dev ist `CONFIG_ZEPHCORE_HYBRID_UPLINK_DIAG` standardmäßig aus. Das [lokale Testpaket](firmware/ZInkCore-0.2.8-t3w1-Heltec-V3-Hybrid.zip) basiert auf `b04ecff619585cfc941663b87bc90e3ad635f0b3` mit [t3w1-Patch](firmware/0.2.8-t3w1/t3w1.patch) und aktivierter Diagnose. [Anleitung](firmware/0.2.8-t3w1/TEST.md) und [Prüfsummen](firmware/0.2.8-t3w1/SHA256SUMS) bleiben lokal. Firmware und build-tests sind Git-ignoriert. [Remote Admin](zephcore/app/RepeaterUplink.cpp) liest flüchtige Zustände von [WLAN](zephcore/adapters/wifi/ZephyrWiFiStation.c) und [MQTT](zephcore/adapters/mqtt/ZephyrMQTTPublisher.c).

**Empfehlung nach Rückmeldung:** Die [sechs Abfragen](docs/CLI_commands.md#hybrid-uplink-diagnostics) vor dem Neustart mit Uhrzeiten, AP-Clientliste, DHCP-Lease und frischem Broker-Eingang abgleichen. Prüfkriterium ist die selbstständige Wiederaufnahme der Veröffentlichung nach Rückkehr des Netzes. Treiberzustand, DHCP-Bindung, ready nach SNTP-Versuch und MQTT-Phase getrennt beurteilen. WLAN- und MQTT-Wartezeiten können jeweils 300 s erreichen. Zephyr fasst Disconnect-Gründe zusammen. Ein fehlendes Ereignis ist mit den Zählern allein nicht nachweisbar. Ein lokaler QoS-0-Publish belegt keinen Broker-Empfang.

**Prüfstand 25.12. vor der Übergabe**

- Host t3 [regulär](build-tests/t3wifi/t3-host.log) und [ASan/UBSan ohne Leakprüfung](build-tests/t3wifi/t3-san.log) jeweils 447/447. Dev [regulär](build-tests/t3wifi/host.log) 486/486. [Sanitizer in der Sandbox](build-tests/t3wifi/san.log) scheiterte an LeakSanitizer unter ptrace. Außerhalb 486/486 einschließlich Leakprüfung laut Sitzung, kein separates Erfolgslog.
- Heltec V3 Hybrid [t3-Vergleich](build-tests/t3wifi/base.log), [Diagnose](build-tests/t3wifi/diag.log) mit [finalem Link](build-tests/t3wifi/relink.log) und [M1 Companion](build-tests/t3wifi/m1.log) gebaut. Diagnose 958.916 B Flash (+1.600 B), 362.680 B statisches DRAM (+56 B). Kein separater Simulator- oder Emulatorlauf. Hardware, Remote-CLI, reale Netzwerk- und HF-Abnahme offen.
- [Bereinigung und Wiederherstellung](build-tests/t3wifi/evidence/README.md) abgeschlossen, [100.912 Einträge verglichen](build-tests/t3wifi/evidence/verified.log). 1,28 GiB netto frei, 107,2 MiB verbleiben. Stufe-B-Basisarchiv und t6-Module samt Bootloader für die Wiederherstellung erhalten.

## Vorheriger Stand · 25.12.2026 · RX-Duty und Speicherpflege

**Nutzervorgabe:** Den zuletzt gemeldeten RX-Duty-Dauerlauf auf M1 und T1000-E ungestört lassen. Flashen und Hardwaretests übernimmt der Nutzer. PocketMonitor unverändert lassen. Kein Live-Status erhoben. Die Hardwareabnahme von P4.6 und der Auslöser des ersten LR1110-BUSY-Hängers bleiben offen.

**Git vor dieser Aktualisierung:** Branch `dev`, HEAD und lokales `origin/dev` auf `eb11e6700627a53cc30a1629485633a00f1d4573` ohne Remote-Abfrage. Index sauber, keine unversionierten Dateien laut Git. Im Arbeitsbaum waren [AGENTS.md](AGENTS.md#build-workspace-storage) und diese HANDOFF.md mit der Speicherbilanz A–D bereits geändert. Dieser Übergabeschritt ergänzt ausschließlich HANDOFF.md. Kein Commit oder Push.

**Speicherpflege abgeschlossen.** 25,82 GiB netto frei geworden, 12,81 GiB verbleiben. Der Nutzer möchte erneutes Anwachsen vermeiden. Die neue lokale Regel in AGENTS.md verlangt vor Buildserien eine Platzprüfung, Wiederverwendung kompatibler Workspaces und zum Meilenstein eine Bilanz samt Bereinigung entbehrlicher Zwischenprodukte. Für getrennte Quellbäume Grund und Rückbauzeitpunkt festhalten. Bestehende Workspaces nur nach abgestimmtem Umfang und verifizierter Sicherung einzigartiger Daten entfernen. Die lokalen Archive B–D sind Git-ignoriert und liegen auf demselben Laufwerk. Keine externe Sicherung belegt.

**Prüfstand 25.12.** Die unten verlinkten Wiederherstellungsprotokolle bestätigen 9 Bäume für B, 36.537 Dateien für C und 30 Git-Repositories für D. Für die Speicherregel und Übergabe keine neuen Hosttests, Simulationen, Emulatorläufe, Firmware-Builds, Hardware- oder HF-Messungen. Die folgenden P5.3-Nachweise stammen vom 24.12.

## Firmware · P5.3c.2 abgeschlossen, nächster Vorschlag P5.3c.3

P5.1 und P5.2 sowie P5.3 bis H4 (`3e5dda6d`) sind in `dev` enthalten. Nach der Unterbrechung wurde nur an Speicherpflege und Dokumentation gearbeitet.

- [P5.3 und Ressourcenvergleich](docs/P5_3.md) umfasst die standardmäßig deaktivierte LR11xx-Diagnose und optional CRC32. H1 nach SPI, H2 im RX-Ring, H3 nach Entnahme, H4 über RF-Bytes des fertigen 0x88-Frames vor dem Transport. Die Sequenz reist im Ringplatz mit. Die [Mesh-Historie](zephcore/include/mesh/RxCrcHistory.h) hält 32 Entnahmen getrennt vom Treiber, da dieser bereits weitere Pakete einreihen kann. [Companion](zephcore/app/CompanionMesh.cpp) ergänzt den aktuellen Eintrag synchron. AX.25 kann H4 überspringen. Transportannahme umfasst auch den Überlaufplatz und belegt keine BLE-Zustellung.
- **Host am 24.12.** vor dem Commit 483/483 regulär und 483/483 mit ASan, UBSan und LeakSanitizer laut Sitzung. [Treibertests](tests/unit/lr11xx_rx_tests.cpp) und [Übergabetests](tests/unit/packet_rssi_tests.cpp) simulieren Bus und Transport. Kein separater Simulator- oder Emulatorlauf für P5.3. Keine erneuten Tests zur Übergabe.
- **Pristine-Builds** T1000-E Companion AX.25-KISS [aus](build-tests/p53d/off.log), [a/b](build-tests/p53d/diag.log), [H1–H4](build-tests/p53d/crc.log) und [M1 Companion](build-tests/p53d/m1.log) erfolgreich. Lokale Logs Git-ignoriert. H4 gegenüber [H1–H3](build-tests/p53c/crc.log) +480 B Flash und +256 B statisches RAM. Keine Hardware- oder HF-Abnahme für P5.3. Timing, Energie und Ursache auffälliger Pakete offen.
- **Empfehlung für die nächste Sitzung** zuerst P5.3c.3 analysieren. H5 offline aus [Recorder](scripts/p52f.py) und [RF-Bytes](scripts/p5rx.py) bilden. Interner Diagnoseabruf und Zuordnung zu externen IDs fehlen noch. Zeitbasis, Reihenfolge, Länge, RSSI und SNR berücksichtigen. Prüfkriterium ist, auch gezielt veränderte Bytes trotz abweichender CRC zuzuordnen und mehrdeutige Fälle offen zu lassen. Die [P5.1-Sicherung](docs/P5_1.md) enthält laut lokaler Analyse 2540 T1000-E-Empfänge mit eindeutigen Paaren aus Länge und CRC32, aber keine H1–H4-Messwerte.
- [Recorder und Startvorlage](docs/P5_2f.md) auf dem Raspi vorbereitet, seinerzeit nicht gestartet. Aktueller Betriebszustand ungeprüft. Dauerlauf unberührt lassen, keine Verbindung aufnehmen oder Geräte umstellen.

## 25.12.2026 · build-tests nach Stufe D, A–D abgeschlossen

- **D netto 5,17 GiB gewonnen. Insgesamt 25,82 GiB (66,84 %) weniger als vor A.** `du -sB1 build-tests` vor D 19.303.677.952 Byte, danach 13.753.602.048 Byte (12,81 GiB). Entfernte Workspaces 7.324.393.472 Byte abzüglich Sicherung 1.774.317.568 Byte ergeben 5.550.075.904 Byte Gewinn. Kumuliert seit A 27.721.072.640 Byte. Dateisystemweit laut `df -B1` vor und nach D 231.767.121.920 bzw. 237.314.719.744 Byte verfügbar.
- Ausschließlich `build-tests/m1-button-west` und `build-tests/firmware-025-west` entfernt. [Lokale Sicherung und Wiederherstellung](build-tests/stage-d-20261225/README.md) im ignorierten build-tests auf demselben Laufwerk. Den ganzen Ordner inklusive packs/ zusammenhalten. Die TAR-Dateien allein enthalten die ursprünglichen Git-Alternates. Das Skript ersetzt sie in den Kopien durch lokale Objekte. 14 eigenständige Packs für 27 Modul-Repositories. Die 11 bereits flachen Klone behalten ihre Historiengrenzen.
- Vor dem Löschen beide Archive in getrennten temporären Verzeichnissen wiederhergestellt. [M1](build-tests/stage-d-20261225/m1-button-west.verification.log) 207.923 und [Heltec](build-tests/stage-d-20261225/firmware-025-west.verification.log) 128.483 Einträge inklusive .git, versteckter Dateien, Metadaten und Links mit den Originalmanifesten verglichen. Alle 30 Repositories ohne externe Git-Objektspeicher mit `git fsck --full` sowie HEAD-, Referenz-, Reflog-, Index- und Statusvergleich geprüft. Originale erneut verglichen. [SHA-256-Prüfliste](build-tests/stage-d-20261225/SHA256SUMS) vor und nach Entfernung erfolgreich geprüft.
- Die historischen Skripte package.py und fetch-esp.py in build-tests/firmware-025-tools bleiben erhalten. Vor erneuter Nutzung wegen der absoluten Pfade und 15.657 Links die benötigten Workspaces am ursprünglichen Ort wiederherstellen. Keine neuen Firmware-Builds, Hardwarezugriffe oder HF-Tests.

## 25.12.2026 · build-tests nach C1–C3

- **Netto 2,41 GiB gewonnen, kumuliert A–C 20,65 GiB.** Laut `du -sB1 build-tests` von 21.890.576.384 auf 19.303.677.952 Byte (17,98 GiB). Entfernt 3.102.965.760 Byte, lokale Sicherung samt Manifesten 516.067.328 Byte. Differenz 2.586.898.432 Byte. Seit Beginn von A sind es 22.170.996.736 Byte. Dateisystemweit laut `df -B1` vor und nach C 229.195.767.808 bzw. 231.769.358.336 Byte verfügbar. Diese Messung enthält auch Änderungen außerhalb von build-tests.
- 77 historische Ninja-Buildverzeichnisse in `remote-39OOZ2`, `t3-rxd1` bis `t3-rxd4`, `t4`, `t5`, `t6d1` bis `t6d3`, `p53` und `p53c`. C1 umfasst 33.937 generierte Objekte, statische Bibliotheken und Ninja-Abhängigkeitsdateien, C2 2.380 Compiler-Dumps, C3 220 Buildbeschreibungen. Alle 36 P5.3-Vergleichsobjekte in p53 und p53c weiterhin vorhanden.
- [Lokale Archive und Wiederherstellung](build-tests/stage-c-20261225/README.md) im ignorierten build-tests auf demselben Laufwerk. Vor dem Löschen alle drei Gruppen getrennt extrahiert und [36.537/36.537 Dateien verifiziert](build-tests/stage-c-20261225/verification.log). Pfade, SHA-256, Größe, Modus, UID/GID und Änderungszeit in ns stimmten. Originale nochmals gegen die Manifeste geprüft, nur diese Dateien entfernt, Abwesenheit und [Archivprüfsummen](build-tests/stage-c-20261225/SHA256SUMS) nachgeprüft. Für Neubauten auch A und B beachten. Keine Builds, Firmwaretests oder Gerätezugriffe.

## 25.12.2026 · build-tests nach Stufe B

- **Netto 6,34 GiB gewonnen, kumuliert A+B 18,24 GiB.** `du -sB1 build-tests` vor B 28.696.961.024 Byte, danach 21.890.576.384 Byte (20,39 GiB). Die neun entfernten Bäume belegten 7.128.772.608 Byte. Abzüglich 322.387.968 Byte Sicherung bleiben 6.806.384.640 Byte Gewinn. Gegenüber dem Start von A sind es 19.584.098.304 Byte. Auf dem gesamten Dateisystem stieg der verfügbare Platz während B laut `df -B1` von 222.388.498.432 auf 229.194.260.480 Byte.
- Nur den jeweiligen Unterordner `zephyr/` in `remote-39OOZ2`, `t3-rxd1` bis `t3-rxd4`, `t4`, `t6d1`, `t6d2` und `p53` entfernt. Zephyr-HEAD jeweils `e642f1831c70a4596f5187e4c2b25f8e8e7cf5a4`. Lokale [Sicherung mit Anleitung](build-tests/stage-b-20261225/README.md) im ignorierten build-tests auf demselben Laufwerk zusammenhalten. Das Basisarchiv und die acht Differenzarchive enthalten auch Git-Daten und ignorierte Dateien. Keine externe Kopie angelegt.
- Vor dem Löschen alle neun Arbeitskopien separat in leeren Zielverzeichnissen wiederhergestellt. [9/9 Vergleiche](build-tests/stage-b-20261225/verification.log) bestanden für HEAD und SHA-256 des vollständigen Baums einschließlich Pfaden, Inhalten, Rechten, UID/GID, Linkzielen und Änderungszeiten. Vor dem Löschen auf zwischenzeitliche Änderungen geprüft. [Archivprüfsummen](build-tests/stage-b-20261225/SHA256SUMS) vor und nach dem Löschen bestätigt.
- 12.978 generierte Syscall-Links in historischen Builds zeigen bis zur Wiederherstellung ins Leere. Für Neubauten zuerst das jeweilige Zephyr-Archiv nach Anleitung wiederherstellen, dann die Abhängigkeiten aus A ergänzen und frisch konfigurieren. Keine Firmwaretests, Builds oder Gerätezugriffe.

## 25.12.2026 · build-tests nach Stufe A

- **Kumuliert 11,90 GiB gewonnen.** Belegte Blöcke laut `du -s -B1 build-tests` von 41.474.674.688 auf 28.696.961.024 Byte (38,63 → 26,73 GiB). Differenz 12.777.713.664 Byte. Verfügbar laut `df -B1 .` unmittelbar vor und nach dem Entfernen 209.605.652.480 → 222.383.362.048 Byte (+12.777.709.568 Byte). Die Messungen weichen um einen 4-KiB-Block ab.
- Unter `build-tests/` jeweils nur `modules/` und `bootloader/` in `remote-39OOZ2`, `t3-rxd1` bis `t3-rxd4`, `t4`, `t5`, `t6d1` bis `t6d3`, `p53` und `p53c` entfernt. Dazu nur `p53c/zephyr/`. Alle 25 Pfade anschließend auf Abwesenheit geprüft.
- Vorher gegen [p53d](build-tests/p53d/) verglichen, einschließlich versteckter Dateien, SHA-256, Dateimodi, Linkzielen und Git-Daten der 193 Repository-Kopien. HEAD, Referenzen, Reflog-Commitfolgen und Indexeinträge stimmten überein. Unterschiede nur beim binären Zephyr-Index und dem in p53d erweiterten Toolchain-Cache. Host und Sanitizer nutzen weiter [LittleFS aus t6](build-tests/t6/modules/fs/littlefs/).
- Historische Workspaces vor einem Neubau mit privaten Kopien der in A entfernten Bäume aus p53d ergänzen und frisch konfigurieren. Die 1.236 generierten Syscall-Links in den vier alten p53c-Builds zeigen bis dahin ins Leere. [H1–H3](build-tests/p53c/crc.log) und [H1–H4](build-tests/p53d/crc.log) bleiben belegt. Keine neuen Tests, Builds oder Hardwarezugriffe.

## RX-Duty · Abendstand 24.12.

- **Hardware und reale HF laut Nutzer** im [Projektstatus](PROJECT_STATUS.md) dokumentiert. M1 t6 mit `signal`, 869,618 MHz, BW 62,5 kHz, SF8, CR8, RX-Duty an, Messintervall 15 s. Noise Floor jeweils −117 dBm mit und ohne RX-Duty. Initialisierung mit RX-Duty praktisch hardwarevalidiert. Im Chat beobachtet wurde HarlyT bis −126 dBm bei −10,5 dB SNR. Die 0 dBm Paket-RSSI des direkt benachbarten Rodeland sind getrennt zu betrachten. Sättigung unbewiesen. Bilder nur im Chat.
- **Startwert 0** ist im [Schätzer](zephcore/adapters/radio/NoiseFloorEstimator.h#L36) bis zur ersten gültigen Messung vorgesehen. Nach dem Start bereits ein gültiger Burst mit 16 Reads, d=2, c=1, b/a/l=0. Eine verzögerte Initialisierung ist plausibel. Für die frühere Null fehlt eine zeitgleiche CLI-Probe. [Lokale Diagnose](docs/CLI_commands.md) und [Sampler](zephcore/adapters/radio/LoRaRadio.cpp#L1057). Rechnerisch passen beide Bursts ins RX-Fenster. Kein Anlass für eine Timingänderung aus diesem Befund.
- **T1000-E** zuletzt t6d3-V, jetzt ebenfalls RX-Duty an. Der Nutzer beobachtet eine deutliche Verbesserung beim T1000-E und eine kleine beim M1. Der aktuelle T1000-E-RSSI-Modus ist ungeklärt. Keine isolierte Wirkung einzelner Änderungen belegt.
- **Nächster Schritt empfohlen** bei der nächsten regulären Beobachtung je Gerät Uptime, neue Pakete, Bedienbarkeit, Noise Floor und Fortschritt der gültigen Bursts erfassen. Bei erneuter Null gleichzeitig lokal `get cad.stats` sichern. Bei bereits gültigen Bursts die Radio-Stats mit der Anzeige vergleichen. Laufzeit, Energieverbrauch und vergleichbare Empfangsquoten offen. USB-Prüfungen erst nach dem Dauerlauf.
- **Nachweisgrenze** für diesen Nachtrag nur Quellenvergleich, Timingrechnung und Nutzerbeobachtungen. Keine neuen Host-, Simulations-, Emulator- oder Buildläufe. Die älteren Nextcloud-Bildlinks unten waren zuletzt lokal nicht verfügbar.

## P4.6.1 · Wiedereinstecken nach Disable-Fehler

Auf Basis von `1a1c1ec2` spiegelt [UsbVbus](zephcore/adapters/usb/UsbVbus.h) die Zustände des gepinnten Zephyr `e642f183`. [USBD](build-tests/t6d3/zephyr/subsys/usb/device_next/usbd_device.c#L372) und [UDC](build-tests/t6d3/zephyr/drivers/usb/udc/udc_common.c#L889) löschen ihre Aktivmarkierung auch bei Treiberfehler. Der Adapter gibt den Fehler weiter und lässt den nächsten READY-Aufruf durch. Kein Retry und kein Eingriff in den Treiber. Arduino MeshCore `26079dea` nutzt [Serial.begin](../MeshCore/examples/companion_radio/main.cpp#L136) ohne entsprechenden Zephyr-Zustand.

- **Rot–Grün am Host** mit `python3 tests/run.py run --case UNIT-VBUS-004`. Der [Test](tests/unit/usb_vbus_tests.cpp) simuliert erfolgreiches Einschalten, Disable mit `-EIO`, direktes Wiedereinstecken und doppeltes READY. [Vorher](build-tests/t6d3/p461/red.log) 0/1, zweiter Enable-Aufruf blieb aus. [Nachher](build-tests/t6d3/p461/green.log) 1/1, genau zwei Enable-Aufrufe insgesamt. UNIT-VBUS-003 prüft zusätzlich beide Richtungen von `-EALREADY`.
- **Gesamtläufe** [regulär](build-tests/t6d3/p461/host.log) und [ASan/UBSan](build-tests/t6d3/p461/san.log) je 467/467 bestanden, LeakSanitizer deaktiviert. Lokale Protokolle sind Git-ignoriert.
- **Pristine-Builds** im [lokalen Buildverzeichnis](build-tests/t6d3/p461/) erfolgreich. Gegenüber P4.6 in derselben Konfiguration jeweils unverändertes statisches RAM. Flash beim T1000-E Companion BLE/USB-KISS, M1 Repeater und T-Echo KISS-Modem unverändert, M1 Companion und T-Echo Room Server jeweils +16 B. T1000-E mit neu gebauter regulärer P4.6-Basis ohne V-Diagnose verglichen, übrige Rollen mit den früheren regulären Builds.
- **Grenze** Der Hosttest prüft die Aufrufreihenfolge mit simuliertem Fehler. Kein beobachteter Hardwareausfall, keine Aussage zur tatsächlichen Freigabe von Endpunkten oder HFXO im Fehlerfall. Keine Gerätezugriffe, kein Emulatorlauf. Der parallele Dauerlauf verwendet weiter die bisherigen Images.

## P4.6 · Übernahme auf dev

Aufbauend auf dem Dokumentationscommit `1c96d1bcdde9c807bca368256faba55088d75c55` umfasst P4.6 den [USB-Adapter](zephcore/adapters/usb/ZephyrUSBCDC.cpp), [UsbVbus](zephcore/adapters/usb/UsbVbus.h), Board- und Companion-Anbindung, [KISS-Profil](zephcore/boards/nrf52840/t1000_e/ax25_kiss.conf), Buildkonfiguration, [Hosttests](tests/unit/usb_vbus_tests.cpp), [Architektur](docs/ARCHITECTURE.md#74-usb-adaptersusb) und [Release Notes](releasenotes/RELEASE_NOTES_0.2.8-zinkcore.md).

Vor dem Commit am 24.12. erneut 466/466 regulär und 466/466 unter ASan/UBSan mit deaktivierter Leckprüfung bestanden. Vergleich der betroffenen Firmwaredateien mit dem lokalen regulären t6d3-Buildexport ergab nur eine Kommentaränderung in ZephyrUSBCDC.h. Keine neuen Firmwarebuilds oder Gerätetests für diesen Commit. Diagnostik V und lokale Buildartefakte bleiben außerhalb des Commits.

## P4 · Befunde und Entscheidung vom 24.12.

**Reale HF laut Nutzer** am selben T1000-E mit 869,618 MHz, BW 62,5 kHz, SF8, CR8. Arduino MeshCore 1.19.0-a292187 ca. −116 dBm, originales ZephCore 1.19.1 e6da09fa −108 dBm, ZInkCore t6 bei `packet`, RX-Duty 0 und RX-Gain on −108 dBm. Boost aus brachte ca. −111 dBm. [t6d1 A–D](firmware/0.2.8-t6d1/TEST.md) mit geänderter Image-Kalibrierung und Startreihenfolge blieben bei −107 bis −108 dBm. Keine pauschale RSSI-Korrektur oder Änderung des Noise-Floor-Filters.

**[t6d2 E–R–E](firmware/0.2.8-t6d2-REF/TEST.md)** im Akkubetrieb ohne VBUS, gleich instrumentiert, SPI 8 MHz, BLE +8 dBm. Einziger Kconfig-Unterschied war USB-Enable beim Start. Noise Floor −111 / −108 / −112 dBm, geschätzter HFXO-Anteil im Leerlauf 0,9 / 99,9 / 0,8 %. Schwache Stationen mit E mehrfach besser empfangen, darunter Funkfeuer Braunschweig. Zeitversetzte Stichproben ohne kontrollierten Sender oder Verlustquote. Kein kalibrierter Empfindlichkeitsgewinn. F–H zurückgestellt.

**Quellbefund.** ZephCore 1.19.1 und damals geprüftes dev b5367451 aktivierten USB im eigenen Adapter ohne VBUS-Prüfung. Das alte BLE-KISS-Profil verwendete separat Zephyrs CDC-Autostart. [Nordic-UDC](build-tests/t6d3/zephyr/drivers/usb/udc/udc_nrf.c) fordert beim Enable den HFXO an und gibt diese Anforderung beim Disable frei. Arduino/TinyUSB reagiert auf die Versorgung. Permanente Abschaltung wie bei E würde USB-KISS verhindern. P4.6 verwendet daher den gemeinsamen Adapter, registriert vor dem Init den Callback, liest auf Nordic zusätzlich den VBUS-Startpegel und schaltet bei READY/REMOVED. Ohne Erkennungsfähigkeit sofort aktivieren. Suspend und Reset sind keine Kabeltrennung. Keine direkte Taktabschaltung oder Polling. KISS behält seine USB-Kennung und bleibt ohne 1200-Baud-Touch. Beim regulären CDC bleiben DTR und DFU erhalten.

### P4.6 · Nachweise vor der Übergabe

- **Host** [regulär](build-tests/t6d3/unit.log) und [ASan/UBSan](build-tests/t6d3/san.log) je 466/466 bestanden, Leckprüfung deaktiviert. UNIT-VBUS-001 bis 003 prüfen Boot, Steckfolgen, Detach, fehlende Erkennung und Fehler. **Simulation** [separater Callback-Test](build-tests/t6d3/callback.cpp) für reguläres CDC und KISS einschließlich Suspend, DTR, Reset und 1200 Baud laut Sitzung bestanden. **Emulator** kein gesonderter Nachweis.
- **Builds** [T1000-E](build-tests/t6d3/final-lr11.log) 421.696 B Flash / 240.920 B statisches RAM und [M1](build-tests/t6d3/final-m1.log) 537.036 / 248.856 B. [t6d3-Paketdateien](firmware/0.2.8-t6d3/) mit [Prüfsummen](firmware/0.2.8-t6d3/SHA256SUMS), OTA und UF2 gegen Binärdaten geprüft. V-Diagnose und [M1-KISS-Testfragment](build-tests/t6d3/zephcore/boards/nrf52840/thinknode_m1/ax25_kiss.conf) nur im isolierten Export. Regulärer Baum weiterhin t6. Zusätzlich M1 Companion/Repeater und T-Echo Room Server/KISS-Modem gebaut. Keine vollständige Matrix. Lokale Build- und Firmwareverzeichnisse sind Git-ignoriert.
- **Hardware laut Nutzer** t6d3-V auf T1000-E mit `packet`, RX-Duty 0, RX-Gain on. Boot auf Akku, USB-Hotplug, Linux-Enumeration als CDC ACM 2fe3:0004, Abziehen ohne Neustart und erneuter Start mit bereits angeschlossenem Kabel praktisch hardwarevalidiert. BLE-CLI blieb bei den Steckvorgängen nutzbar. Boot mit Kabel ergab vbus=1, usb=1, HFXO-Anzeige 99,8 %. USB-KISS-Nutzdaten damit noch nicht bestätigt.
- **Reale HF und Takt laut Nutzer** am Fenster auf Akku −112 dBm, am PC nach Standortwechsel Rohburst −102 dBm, zurück am Fenster ohne Neustart Rohmedian −112 dBm. PC-Einfluss nicht isoliert. HFXO-Schätzung aus den Intervallen Akku / Kabel / Akku 0,86 / 100 / 1,00 %. Nach dem Abziehen 3.315 von 331.993 ms. `permil` ist kumuliert. `auto=0` bleibt auch bei angeschlossenem Kabel konstant. Der [Schätzer](zephcore/adapters/radio/NoiseFloorEstimator.h) glättet den angezeigten Floor, Rohbursts können früher reagieren. Einkopplungsweg, Restdifferenz zu Arduino und Stromersparnis offen.

### Empfohlene nächste Schritte

1. [Messanleitung](firmware/0.2.8-t6d3/TEST.md) am T1000-E fortsetzen. Zwei bis drei weitere Steckzyklen, echte passive USB-KISS-Daten nach jeder Enumeration, BLE-KISS, Suspend/Resume und nächste BLE-OTA prüfen. Ohne VBUS muss USB wieder aus sein. HFXO-Anteil als 100 × Δxtal_ms / Δidle_ms innerhalb desselben Boots bestimmen.
2. Vor dem M1-Wechsel t6-Ausgangswerte sichern. Nutzer testet M1-V mit denselben Steck- und Bootfällen sowie unveränderter Funkkonfiguration. Keine Übertragung der T1000-E-HF-Ergebnisse auf den M1 voraussetzen.
3. P4.6.1 korrigiert den lokalen Zustand nach einem Disable-Fehler. Bei einem tatsächlich beobachteten Treiberfehler separat prüfen, ob EP0 und HFXO freigegeben wurden. Kein Release beauftragt.
4. **P5.1 und P5.2**. [Offline-Auswertung](docs/P5_2d.md) einschließlich
   Flood-Gruppierung abgenommen. [Recorder](docs/P5_2f.md) vorbereitet, kein
   Start im laufenden Hardwaretest. [P5.2e.3](docs/adr/0027-encrypted-flood-length.md)
   auf dem Host geprüft, HF-Abnahme offen. [Projektstatus](PROJECT_STATUS.md)
   enthält die Grenzen der Zuordnung.
   Seltene unbekannte letzte Hops bei schwachen LR1110-Paketen. OnAir 492847 mit Brocken1 ist ein möglicher Vergleich zum auffälligen PATH, kein gesicherter Mitschnitt derselben Aussendung. Ursache offen. Keine gemeinsame Ursache mit P4 oder P2 annehmen.

## P3 · Paket-RSSI und frühere t6-Tests

- **Ursprüngliche t6-Firmware** aus dem Stand `dc0c7254` auf Basis von t5 (`d15b7198`). Ab Werk noch `packet`. Der Nutzer hat zuerst den T1000-E, dann den M1 auf t6 und `signal` umgestellt. Der [Projektstatus](PROJECT_STATUS.md) trennt den Ausgangsstand vom laufenden Test.
- **Aktuelles dev** ab `bf23598c` hat ohne Versionswechsel den freigegebenen Standard `signal` für SX126x und LR11xx. [NodePrefs](zephcore/helpers/NodePrefs.h) setzt bei fehlender oder ungültiger Einstellung 1. Gespeichertes `zc.signal_rssi=0` in `prefs.json` bleibt beim Upgrade wirksam. [Lokale CLI](docs/CLI_commands.md) mit `get radio.rssi`, `set radio.rssi packet` und `set radio.rssi signal`. Kein Neubau für die Standardänderung. Die Versionsanzeige allein unterscheidet die Stände nicht.
- **Grund** war die Häufung um −106 dBm bei sehr unterschiedlichem negativem SNR auf dem T1000-E. [Empfangspfad](zephcore/adapters/radio/LoRaRadio.cpp) wählt beim Auslesen des Pakets zwischen Paketmittelwert und Signalschätzung nach Despreading. Beide Werte stammen aus demselben Statusabruf. Ohne Treiberfähigkeit bleibt der Paketwert. [Architektur](docs/ARCHITECTURE.md#52-loraradio-state-machine) und [Release Notes](releasenotes/RELEASE_NOTES_0.2.8-zinkcore.md). SNR, Noise Floor, CAD und LBT unverändert. Keine pauschale Pegelkorrektur, da die Ursache der Pegeldifferenz ungeklärt ist.

### Nachweise vom 24.12.

- **Host** t6 vor Standardwechsel 463/463 regulär und mit ASan/UBSan/LeakSanitizer inklusive LittleFS laut [Projektstatus](PROJECT_STATUS.md). Für den Standardwechsel scheiterte [UNIT-PJSON-016](tests/unit/prefs_json_tests.cpp) zunächst am alten Standard. Danach laut Sitzung je 463/463 regulär und mit ASan/UBSan ohne Leckprüfung bestanden. Fehlender Schlüssel, ungültiger Wert und beide gespeicherten Modi abgedeckt.
- **Simulation** [CLI und Paketzuordnung](tests/unit/packet_rssi_tests.cpp) mit nachgebildetem Empfang im Hostlauf. **Emulator** kein gesonderter Beleg bekannt.
- **Builds** t6 vor Standardwechsel erfolgreich für M1 und T1000-E Companion, Heltec V3 Companion und Hybrid sowie W12 Companion. [Lokale BLE-KISS-Testpakete](firmware/0.2.8-t6/) mit [Prüfsummen](firmware/0.2.8-t6/SHA256SUMS). Keine Prüfung der tatsächlich installierten Binärhashes.
- **Hardware laut Nutzer** beide Geräte nebeneinander mit identischen Funkparametern und RX-Duty. Der T1000-E zeigt mit `signal` subjektiv plausiblere RSSI-Dynamik. Laufzeit seit t6-Start, Persistenz nach Neustart und mehrtägige Stabilität beider Geräte noch offen.
- **Reale HF laut PocketMonitor** [T1000-E t6](../../Nextcloud/motoG77_Pictures/Screenshots/Screenshot_20261224-095650_MeshCore%20PocketMonitor.png) schwache Pakete −121 bis −114 dBm bei −13 bis −6,25 dB SNR, Noise Floor laut Nutzer weiterhin −106 bis −104 dBm. [M1 t6](../../Nextcloud/motoG77_Pictures/Screenshots/Screenshot_20261224-100905_MeshCore%20PocketMonitor.png) u. a. −126 dBm bei −11,5 dB und −125 dBm bei −10,25 dB. M1-Floor −115 dBm stammt aus t5. Keine zeitgleichen Paketpaare, keine unabhängige Kalibrierung oder Aussage zur relativen Empfindlichkeit. Antennenunterschiede sind eine mögliche Einflussgröße.

### Empfohlene nächste Schritte

1. Den M1-Dauerlauf bis zum geplanten Wechsel ungestört lassen. Bei Rückmeldung je Gerät Laufzeit, Neustarts, neue Pakete, Companion-Reaktion, Noise Floor und gültige Bursts mit CAD-Probes dokumentieren. Für den Pegelvergleich möglichst dieselbe Aussendung mit gleichem letzten Hop zuordnen.
2. Bei Verzögerungen Zeitpunkt, Dauer, BLE und parallelen Empfang erfassen. Reguläre Firmware ohne temporäre `get rxd.*`-Diagnose belegt keine Timeoutfreiheit. Instrumentierung oder weitere Änderungen erst nach Auftrag.
3. Bei einem später geplanten Neustart gespeicherten Modus prüfen. Bei einem künftigen Build den Standard ohne vorhandenen Schlüssel und den Erhalt von explizitem `packet` getrennt prüfen. Dafür laufende Tests nicht unterbrechen.

ZInkCore ist führend. `dev` wurde erstmals auf GitHub angelegt. `zinkcore/dev` blieb bei `9d09bce0`, die lokale AP2-Integration bei `e8887af0`. Kein Merge, keine Änderung an master oder CI, kein Release. Die allgemeine Branchregel in [AGENTS.md](AGENTS.md) nennt noch die ältere Linie. Keine automatische Übernahme zwischen den Linien. Die frühere Anweisung aus ZInkPacket, im dortigen Worktree weiterzuarbeiten, ist überholt.

## t5 · Umsetzung und Nachweise vom 23.12.

[Projektstatus mit Speichervergleich](PROJECT_STATUS.md) · [Architektur](docs/ARCHITECTURE.md#52-loraradio-state-machine) · [Release Notes](releasenotes/RELEASE_NOTES_0.2.8-zinkcore.md). Selektive Portierung aus ZephCore `db164aaf` und der TX_DONE-Auswertung aus `280627eb`. Kein zusätzlicher automatischer Retry, keine txfail-Logs, keine T114/M9-Änderung. Das bisherige Wiedereinreihen bei abgelehntem Start besteht weiter.

- **A/B** Standby beim Verlassen von RX-Duty verifizieren, maximal zwei Versuche. LR11xx erster Wake mit 20 ms je BUSY-Wartevorgang, danach 3 s. t4-Einschwingzeit und begrenzte Recovery erhalten. Im Pin `e642f1831c70a4596f5187e4c2b25f8e8e7cf5a4` ruft der gemeinsame Operationsbeginn bereits Wake auf.
- **C** [Direkter TX und CAD→TX](zephcore/patches/zephyr-new/drivers/lora/native/common/lora_radio_zc.c#L596) aktivieren den vorhandenen Software-Watchdog bei zweimal Airtime plus 600 ms. [Patch 0021](zephcore/patches/zephyr/0021-lora-radio-hooks.patch#L109) wertet beim Abbruch einer TX-Operation ein noch anstehendes TX_DONE als Erfolg. Dispatcher und AX.25-Link unverändert.
- **Host** [458/458 regulär](build-tests/t5/host.log) mit LittleFS `e9a8638f`. [san.log](build-tests/t5/san.log) enthält den fehlgeschlagenen Sandbox-Lauf (LeakSanitizer unter ptrace). Wiederholung außerhalb der Sandbox mit ASan, UBSan und LeakSanitizer 458/458 bestanden laut Sitzung und Projektstatus.
- **Simulation** In den Hosttests enthaltene Fake-Bus-Fälle für Standby, TX-Watchdog und Abbruch. LR11xx-Samplertest zunächst fehlgeschlagen. Zusätzlicher Status-Read isoliert, acht Messwerte bei 18 statt 17 Transfers, Fehlerpositionen bis 18 abgedeckt. **Emulator** Kein separater t5-Beleg bekannt.
- **Pristine-Builds** [M1](build-tests/t5/m1.log), [Heltec Companion](build-tests/t5/quiet.log), [Heltec Hybrid](build-tests/t5/hybrid.log), [T1000-E](build-tests/t5/lr11.log) und [W12](build-tests/t5/lr20.log) erfolgreich. Letzte zwei nur Buildprüfung. Bestehende Formatwarnung in Wa8dedHost.cpp:466. [Buildprofile](build-tests/t5/build.sh), [Binärprüfung](build-tests/t5/verify.py) und [Paketprüfung](build-tests/t5/pack.py) lokal. UF2 und DFU gegen BIN, MCUboot, kombinierte Images und SHA-256 geprüft. M1 nutzt das t3-Testfragment. Keine Änderung der Kontaktlimits.
- **Hardware und reale HF laut Nutzer** M1 t5 vor Wechsel auf t6 nach 14 h 20 min mit −115 dBm Noise Floor, 1.760 gültigen Bursts, 0,3 dB Streuung und 402 Probes bei Offset −1. [Vergleich mit Paketmittelwert](../../Nextcloud/motoG77_Pictures/Screenshots/Screenshot_20261224-095903_MeshCore%20PocketMonitor.png).

Lokale, Git-ignorierte Pakete mit Flashhinweisen und Lizenzen für [M1 BLE-KISS](firmware/0.2.8-t5/ZInkCore-0.2.8-t5-M1-BLE-KISS-Paket.zip), [Heltec V3 BLE-KISS](firmware/0.2.8-t5/ZInkCore-0.2.8-t5-Heltec-V3-Companion-BLE-KISS-Paket.zip) und [Heltec V3 Hybrid](firmware/0.2.8-t5/ZInkCore-0.2.8-t5-Heltec-V3-Hybrid-Paket.zip) · [Prüfsummen](firmware/0.2.8-t5/SHA256SUMS). Rollenwechsel kann Speicher formatieren. Vorher Identität und Daten sichern.

## TX-Analyse · offene Befunde und Vorschlag

**Im Code bestätigt.** [zc_claim](zephcore/patches/zephyr-new/drivers/lora/native/common/lora_radio_zc.c#L269) und echte CAD-Belegung liefern beide -EBUSY. [LoRaRadio](zephcore/adapters/radio/LoRaRadio.cpp#L813) unterscheidet intern mehrere Fehler, liefert aber false. configureTx gibt Konfigurationsfehler nicht weiter. [Dispatcher](zephcore/src/Dispatcher.cpp#L786) ruft dann stets [onLbtRefused](zephcore/src/Dispatcher.cpp#L487) auf. Das kann Wiedereinreihung ohne Airtime-Buchung, falsche CAD-Anpassung und bei konfiguriertem Ceiling ohne TX-Band später TX ohne CAD auslösen. [Separate KISS-Modem-Rolle](zephcore/app/KissModem.cpp#L436) hat eine eigene CSMA-Schleife.

- [SX126x-HAL](build-tests/t5/zephyr/drivers/lora/native/sx126x/sx126x_hal_common.c#L146), [LR11xx-HAL](zephcore/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_hal_zephyr.c#L195) und [LR20xx-HAL](zephcore/patches/zephyr-new/drivers/lora/lr20xx/lr20xx_hal_zephyr.c#L205) können nach dem SPI-Transfer noch am BUSY-Warten scheitern. Bei [LR11xx](zephcore/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_lora.c#L622) und [LR20xx](zephcore/patches/zephyr-new/drivers/lora/lr20xx/lr20xx_lora.c#L1458) werden zudem Fehler beim Vorbereiten des TX-Puffers teilweise ignoriert und IRQ-Lesefehler teilweise als leere IRQs gemeldet.
- [LR20xx CAD_LBT](zephcore/patches/zephyr-new/drivers/lora/lr20xx/lr20xx_lora.c#L2279) bis 379 ms geschätzter Airtime kann selbst senden, während Software noch CAD führt. Ab 380 ms Host-CAD wie SX126x/LR11xx. Bei verlorenem CAD_DONE greift die t5-Abbruchprüfung für TX allein zu kurz.
- [Airtime](zephcore/src/Dispatcher.cpp#L222) wird bei angenommenem TX mit unklarem Abschluss derzeit nur bei aktivem TX-Band belastet. [AX.25](zephcore/app/Ax25Link.cpp#L627) schreibt V(S), T1 und Sendeversuche erst nach Erfolg fort. Frühe UA/RR können ohne diesen Fortschritt ignoriert werden. Pauschaler Retry nach fehlendem TX_DONE könnte bereits empfangene Frames wiederholen oder nach negativem Callback eine beendete Verbindung betreffen. **Keine HF-Reproduktion** von Duplikaten, falschen Nutzdaten oder Fehlbuchungen. Kein Nachweis eines Zusammenhangs mit dem t4-RX-Hänger.

**Empfehlung nach neuem Auftrag**, bisher weder umgesetzt noch getestet. TX1–TX4 gehören nicht zum umgesetzten t6-Stand.

1. **TX1** Start als DEFERRED, CHANNEL_BUSY, INVALID, NOT_STARTED, STARTED oder UNKNOWN klassifizieren. Abschluss PENDING, COMPLETED oder UNKNOWN. Nur gültiges CAD-Busy darf LBT-Zähler und adaptive Lockerung beeinflussen. Beide Aufrufer prüfen.
2. **TX2** Unter Radiomutex je Operation den Beginn des sendewirksamen SPI-Transfers markieren, bei LR20xx auch SetCAD mit TX-Ausgang. Vorbereitungsfehler weiterreichen. Fehler vor, während und nach Transfer sowie CAD/TX-IRQ-Kombinationen und 379/380-ms-Grenze im Hosttest trennen.
3. **TX3** UNKNOWN ohne transparentes Wiedereinreihen, genau eine Budgetbuchung und höchstens ein zugehöriger Abschlusscallback. Konservative Abrechnung auch ohne TX-Band separat entscheiden. Testfälle für verspätete IRQs, Slot-Wiederverwendung, Antwortfristen und Mischbetrieb. Reale Duplikate später nur mit unabhängiger HF-Beobachtung bewerten.
4. **TX4** Automatischen Retry separat nur bei sicherem NOT_STARTED prüfen. Kein pauschales Übernehmen von Liquidravers Retry. AX.25-Timer und Wiederholungslogik zunächst unverändert lassen.

## T1000-E · t4 auf ZephCore 1.19.1

Ziel sind zuverlässige RSSI-Messungen, adaptive CAD-Probes, fortlaufender Empfang und normale Companion-Reaktion mit RX-Duty. Nutzerangabe zum damaligen Versuch vom 22.12. mit unveränderten Parametern wie bei t3d4 (869,618 MHz, BW 62,5 kHz, SF8, CR8, Probeintervall 15 s). Genaue Startzeit und Geräteausgabe von `ver` für t4 liegen noch nicht vor.

- [Projektstatus](PROJECT_STATUS.md) · [Architektur §5.4](docs/ARCHITECTURE.md#54-lr1110-driver-errata-workarounds) · [Release Notes](releasenotes/RELEASE_NOTES_0.2.8-zinkcore.md). Build auf Basis von `5f204a2e` mit den anschließend in `f6aa33bb` eingecheckten Änderungen. [UF2](firmware/0.2.8-t4/ZInkCore-0.2.8-t4-T1000-E-BLE-KISS.uf2), [OTA](firmware/0.2.8-t4/ZInkCore-0.2.8-t4-T1000-E-BLE-KISS-OTA.zip) und [SHA-256](firmware/0.2.8-t4/SHA256SUMS) nur lokal. Companion mit BLE-KISS, 350 Kontakten, 40 Kanälen und 256 Offline-Nachrichten.
- **P1** im [LR11xx-Treiber](zephcore/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_lora.c) unter `lr11xx_rssi_settle_us`. Nach Wechsel in temporären Dauerempfang mindestens 3 ms oder 16 RSSI-Mittelungsfenster warten. Bei 1 ms enthielten Bursts zunächst −127 dBm, später etwa −106 dBm. Der Median lag oft unter der Schwelle −126 dBm. Dauerempfang bleibt ohne Zusatzwartezeit. BUSY kann auch im Empfang hoch sein und eignet sich nicht als Schlafindikator. Daher bleibt d=0 erwartbar. LBT-Regeln unverändert.
- **P2.1/P2.2** im [HAL](zephcore/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_hal_zephyr.c) und Treiber. t3d2 zeigte nach dem ersten BUSY-Timeout vor ClearIrq weitere Wartezeiten von je 3 s, zuletzt keinen aktiven RX-Auftrag und keinen Callback trotz aktivem Adapterflag. Jetzt markiert `wait_on_busy` den letzten Timeout. IRQ- und Samplerpfad brechen die Kaskade ab. `lr11xx_dc_restore` versucht unter dem Funkmutex einmal Reset, RX-Vorbereitung und direkten Neustart mit bisherigen Zeiten und Callback. `dc_epoch` verhindert einen überholten Watchdog-Reset. Bei Fehlschlag endet RX, das [Adapterflag](zephcore/adapters/radio/LoRaRadio.cpp) wird gelöscht und beim nächsten Aufwecken ist ein Reset nötig.
- **Offen** ist der Auslöser des ersten BUSY-Hängers. Eine Kollision mit dem autonomen Schlafübergang ist plausibel. Der Trace belegt BUSY high am Timeout, keinen durchgehenden Pegelverlauf. t3d4 zeigte den ersten Timeout bereits vor SetStandby (W011c), t3d3 danach (w011c). Die Folgen sind begrenzt, der einzelne 3-s-Timeout bleibt. Keine Verkürzung auf Verdacht. Die P1-Einschwingzeit erklärt den Hänger nicht. Im damaligen Vergleich waren die relevanten ZephCore-Pfade zwischen 1.19.1 und dev `173a53ea` unverändert.

### Prüfstand vom 22.12.

| Ebene | Ergebnis und Grenze |
| --- | --- |
| Host t4 | [Regulär](build-tests/t4/host.log) und ASan/UBSan je 431/431 bestanden laut Lauf und [Status](PROJECT_STATUS.md). LeakSanitizer scheiterte unter ptrace, Wiederholung ohne Leckprüfung erfolgreich. Die lokalen Buildverzeichnisse enthalten kein eigenes LittleFS-Testprogramm. Die 18 früheren LittleFS-Fälle sind für t4 nicht belegt. |
| Simulation t4 | Fünf [Regressionstests](tests/unit/lr11xx_rx_tests.cpp) in den 431 enthalten. [Extrahierte Treiberfunktionen](tests/support/extract_lr11xx.py) mit [simuliertem Bus](tests/support/lr11xx_rx.c) prüfen Wartezeit, IRQ, Sampler, überlappende Recovery und BUSY-Markierung. Kein Nachweis realer Chipabläufe. |
| Emulator t4 | Kein gesonderter Ergebnisbeleg bekannt. |
| Builds t4 | Companion für [T1000-E](build-tests/t4/t4.log), [M3](build-tests/t4/thinknode_m3.log), [M9](build-tests/t4/thinknode_m9.log) und [M1](build-tests/t4/thinknode_m1.log) bestanden. T1000-E 414368 B Flash und 240344 B statisches RAM (+708/+64 B zu t3). [Paketprüfung](build-tests/t4/verify.py) einschließlich Binärvergleich bestanden. |
| Hardware laut Nutzer | [Diagnoseversion t3d4](firmware/0.2.8-t3d4/TEST.md) lief 32 519 s. Zwei BUSY-Timeouts, drei erfolgreiche Wiederherstellungen einschließlich einer Watchdog-Ausführung, eine überholte Prüfung. Mainloop maximal 3369 ms, BLE maximal 221 ms. Bedienung normal. |
| Reale HF laut Nutzer | T1000-E t3d4 empfing neue MeshCore-Pakete. PocketMonitor zeigte rund −106 dBm. 1908 gültige Bursts, eine Bestätigung, kein zu niedriger Endwert, Streuung 0,6 dB, 516 Probes am aktiven Punkt, Offset von −2 auf −1. Keine quantitative Empfangsquote. |

### Erster t4-Nachttest vom 22. auf den 23.12.2026 erfolgreich

**Hardware laut Nutzer.** Seit dem Abend des 22.12. ohne Neustart, RX-Duty aktiv und Funkparameter unverändert. Companion-Bedienung normal. Der Versuch lief anschließend bis zum Wechsel auf t6 weiter.

**Reale HF laut Nutzer.** Regelmäßig neue MeshCore-Pakete und Noise Floor um −105 bis −106 dBm. Die folgenden kumulierten Werte stammen aus den lokalen PocketMonitor-Screenshots [LBT und CAD](../../Nextcloud/motoG77_Pictures/Screenshots/Screenshot_20261223-111541_MeshCore%20PocketMonitor.png) und [CAD und RSSI](../../Nextcloud/motoG77_Pictures/Screenshots/Screenshot_20261223-111547_MeshCore%20PocketMonitor.png) vom 23.12. gegen 11:15 Uhr. Beide Ausschnitte als einen Zwischenstand behandeln.

- **RSSI** · 3.503 gültige Bursts, 28.032 Abfragen, 6 abgewiesene Abfragen, 466 abgebrochene Bursts, 0 durch Schlafphase blockiert. Eine abgeschlossene Bestätigung (c), kein endgültig zu niedriger Wert (l). Rechnerisch passen (3.503 + 1) × 8 = 28.032. Mittlere Streuung 0,6 dB, 45 % der Bursts ohne Streuung.
- **LBT** · 42 frei, 19 belegt (31 % der 61 CAD-Prüfungen), davon 10 mit anschließendem Empfang. Verweigerungsdauer aktuell 0 ms, maximal 1.119 ms. Keine aufeinanderfolgenden Verweigerungen, Treiberfehler, Gate-Verweigerungen oder Ceiling-Auslösungen angezeigt. Slot 20 ms, 4 CAD-Symbole.
- **Adaptive CAD** · aktiv, Chip-Basis 50, 4 Symbole, Busy Cap 15 %. Insgesamt 1.883 Probes an den drei angezeigten Arbeitspunkten. Prozentwerte je Probe wie angezeigt.

| Offset | detPeak | Probes | Busy | Fehlalarme | Treffer | Unvollständig | Fehlalarmrate |
| --- | --- | --- | --- | --- | --- | --- | --- |
| −1 | 49 | 494 | 53 | 30 | 17 | 5 | 6 % |
| **0 (aktiv)** | **50** | **932** | **79** | **36** | **36** | **6** | **4 %** |
| +1 | 51 | 457 | 24 | 14 | 9 | 0 | 3 % |

**Bewertung.** P1 ist für diese Konfiguration im ersten t4-Nachttest praktisch hardwarevalidiert. Für P2 wurde keine anhaltende Bedienverzögerung gemeldet. Die LBT-Treiberfehler erfassen keine allgemeine BUSY-Statistik. Ob Timeouts oder Recoveries auftraten, bleibt ohne die temporäre Diagnose unbekannt. Die Ursache des BUSY-Hängers und die mehrtägige Stabilität bleiben offen.

### Letzter dokumentierter t4-Stand vor dem Wechsel auf t6

24.12. gegen 09:26 Uhr laut Nutzer nach 38 h 44 min weiterhin normale Bedienung und regelmäßiger Empfang. Noise Floor −107 dBm, 8.138 gültige Bursts bei 65.168 Abfragen, c=8, l=0, Streuung 0,6 dB. Offset −1, detPeak 49, 567 Probes. LBT 50 frei, 22 belegt, keine angezeigten Treiberfehler. [HF-Diagnose](../../Nextcloud/motoG77_Pictures/Screenshots/Screenshot_20261224-092628_MeshCore%20PocketMonitor.png). Der t4-Test endete mit dem Flashen von t6. Keine durchgehende mehrtägige t4-Abnahme.

## Separater Hybrid-Stand und frühere t3-Profile

**AP2 abgenommen. AP3 bleibt bis zur erfolgreichen Repeater-Abnahme und ausdrücklichen Nutzerfreigabe gesperrt.** Die [HF-Teilabnahme vom 21.12.](docs/ZINKCORE_4B2_HELTEC_V3.md#hf-befunde-vom-21-dezember-2026) bestätigt qualitativ SABM+ über zwei Repeater, AX.25 zwischen MeshCore-Sendungen und keine beobachteten Fehlinterpretationen. Die [Teilabnahme vom 23.12.](docs/ZINKCORE_4B2_HELTEC_V3.md#hf-befunde-vom-23-dezember-2026) belegt zusätzlich Connected Mode, bidirektionale Daten mit RR und selbstständigen Abbau nach Stationsausfall. Exakte Image-Hashes, Lastmessungen und die vollständige Repeater-Abnahme bleiben offen. Die vier Profile unten betreffen t3.

- [Vier Profile und Prüfsummen](docs/ZINKCORE_T3.md) · [lokales Gesamtpaket](firmware/ZInkCore-0.2.8-t3-Testpaket-4-Profile.zip) · [Einzeldateien](firmware/0.2.8-t3/SHA256SUMS). Firmware und Buildlogs sind ignoriert und wurden nicht gepusht. Das Viererpaket enthält zusätzlich zum Dreierpaket den Heltec BLE-Companion mit stillem MCUboot. Für den Hybrid das t3-Image statt des früheren test2 verwenden.
- Die Nutzerangabe zu fehlenden MeshCore-Änderungen auf den installierten 0.2.7-Geräten ist ungeprüft. Der damalige Quellstand meldete 0.2.7, enthält bereits ZephCore 1.19.1. Nur der isolierte Export trägt 0.2.8-t3. Die längere Kennung test3 scheiterte am 20-Byte-Feld. Das M1-BLE-KISS-Testfragment ist in der Doku und im Paket enthalten, kein reguläres Releaseprofil.
- [ADR 0024](docs/adr/0024-heltec-v3-hybrid-repeater.md) und [CLI](docs/CLI_commands.md#hybrid-ax25-remote-admin). Der Hybrid nutzt nach Admin-Prüfung die bestehenden Link-Handler und CommonCLI. Dadurch bleiben Sperren bei aktiven Links und die Modus-Persistenz erhalten. Kompakte Statistiken passen ins 161-Byte-Antwortfeld einschließlich Präfix und Terminator. UART-Umschaltung, lokale Adresse und Nutzdaten bleiben lokal. Keine Fernsteuerung des Hosts.
- Host am 20.12. mit den Änderungen aus `b04ecff6` vor dem Commit [regulär](build-tests/remote-39OOZ2/normal.log) und [ASan/UBSan](build-tests/remote-39OOZ2/asan.log) je 444/444 inklusive 18 LittleFS. LeakSanitizer scheiterte unter ptrace, Wiederholung ohne Leckprüfung. [CLI-Tests](tests/unit/ax25_cli_tests.cpp) mit echter Handlerlogik und nachgebildeter Ein-/Ausgabe, keine vollständige Remote-Anmeldung.
- Pristine-Builds bestanden für [M1](build-tests/remote-39OOZ2/thinknode_m1.log), [T1000-E](build-tests/remote-39OOZ2/t1000_e.log), [Heltec Companion](build-tests/remote-39OOZ2/t3-quiet.log) und [Heltec Hybrid](build-tests/remote-39OOZ2/t3.log). UF2, DFU, MCUboot und Paketprüfsummen geprüft. M1 statisch 13.672 B frei, Laufzeitspitzen unbekannt.
- Für das damalige Viererpaket fehlt die vollständige Geräteabnahme. Als Nächstes beim Heimtest Profil, Hash und `ver` protokollieren, AX.25-Modus bei inaktiven Paaren remote ändern, lokal gegenprüfen und zurückstellen. Auch gesperrte Hostbefehle und Statistikantworten prüfen. Danach die unten genannten K5-Kriterien bewerten. Rollenwechsel können Speicher formatieren, vorab Identität und Kontakte sichern. Das WLAN-TCP-Profil gehört nicht zum Viererpaket.

## Abnahme und Sicherung

- **K1 abgeschlossen.** [AP2.4-Nachtrag](../zinkcore-backups/AP2.4-e8887af/AP2.4.md), [Integrität](../zinkcore-backups/AP2.4-e8887af/integrity.txt) und [Git-Transaktion](../zinkcore-backups/AP2.4-e8887af/transaction.txt). AP2.4 belegte 17.097 identische erreichbare Objekte, zwei erfolgreiche fsck-Läufe und 103 unveränderte frühere Refs. Alle 46 Herkunftsreferenzen unter `refs/provenance/ap2/` bleiben erhalten. Gesamtbaum der damaligen AP2-Basis `058f16ae895b32d9a831753f2755ae49027135d3`, Firmwarebaum `d0dec85cff255ebc71469816f96e94e22ed8f0a7`. Kein neuer stabiler main. Release-Workflow auf master mit möglichem Ersetzen bestehender Releases und Aktualisieren von firmware-dist. Der erste Push von dev erfolgte am 20.12.
- **Q3 abgeschlossen laut Nutzer.** Die vollständige [AP2-Sicherung](../zinkcore-backups/AP2-20261219-e8887af/AP2.md) wurde per rsync auf die zweite physische SSD übertragen. `rsync -aHnc --itemize-changes` zeigte keine Abweichungen. Der AP2.4-Nachtrag ersetzt die frühere offene Bewertung von Q3. Die Bestätigung gilt für den Sicherungsstand vor AP2.4. Spätere Referenzen, Testpakete und Übergaben sind dadurch nicht als auf der SSD geprüft belegt. Private Sicherungen nicht veröffentlichen.

## Historische AP2-Belege bis 19. Dezember

Gemeinsame Firmware auf ZephCore 1.19.1. Klassisches MeshCore bleibt vollständig unterstützt, AX.25 nur per Kconfig. Der vorhandene Dispatcher steuert Funkzugriff, CAD und Airtime für beide Protokolle. `radio.txband` bleibt optional und standardmäßig aus. Der ZephPacket-Codec wurde bereits übernommen und erweitert. [ZephPacket](../ZephPacket/PROJECT_STATUS.md) bleibt Forschungs- und Testreferenz. Kein zweiter Radio Manager oder konkurrierender Treiberstack wegen doppelter Zuständigkeiten und knapper RAM-Reserven. Keine neuen Funktionen oder Upstream-Upgrades während der Konsolidierung.

Die folgenden Ergebnisse gelten für frühere Stände. Die aktuelle Firmware hat sich seit AP2 geändert.

| Ebene | Stand, Ergebnis und Grenzen |
| --- | --- |
| Host | 19.12., [Firmwareläufe](../zinkcore-backups/AP2-20261219-e8887af/results/firmware.summary) mit Sanitizern. ZInkCore 9d09bce 283/283, 47 Manifeste. e8887af 424/424 plus [18/18 LittleFS](../zinkcore-backups/AP2-20261219-e8887af/results/fs.log), 48 Manifeste. ZephPacket bfa10e2 [Release](../zinkcore-backups/AP2-20261219-e8887af/results/Release.log) und [Debug mit Sanitizern](../zinkcore-backups/AP2-20261219-e8887af/results/Debug-native.log) je 7/7. Erster Debug-Lauf scheiterte an LeakSanitizer unter ptrace, Wiederholung außerhalb bestanden. |
| Builds | [56 Messungen](../zinkcore-backups/AP2-20261219-e8887af/results/builds.tsv), 49 vorhandene und sieben frische Builds. Keine vollständige Release-Matrix. Q1 offen, drei klassische UF2 mit gleichen Linkerwerten unterscheiden sich in 10–11 Nutzbytes, darunter das Baudatum. |
| Simulation | [Review vom 16.12.](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZEPHCORE_1191_REVIEW.md) auf RAM-LittleFS. Unterbrochene Kontaktbereinigung zunächst fehlerhaft, nach 84a81c0 bestanden. Keine physische Stromtrennung belegt. |
| Emulator | Kein gesonderter Ergebnisbeleg für e8887af bekannt. |
| Hardware | AP2 ohne Gerätezugriff. Aktuelle Nutzerabnahmen für [4b.1](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B1_M1.md), [4b.2](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B2_HELTEC_V3.md) und [4b.3](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B3_KISS.md) stehen aus. Testexport 0.2.8-test, dev meldete damals 0.2.7. Profil und Hash festhalten. Vor Gerätearbeiten Kontakte und Identität sichern, ältere Firmware liest die neuen Chunks nicht. |
| Reale HF | [ACK-Feldfall 16.12.](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B1_ACK_BSMESH.md) mit sechs passenden ACK-Empfängen bis vier Hops. DM-Zuordnung, Auslöser und installierte Images ungeklärt. [Frühere Hybridversuche](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/HELTEC_V3_HYBRID.md) mit zwei Brokern belegen keine Abnahme des aktuellen Ein-Broker-Profils. |

## Weitere Prioritäten und offene Kriterien der Konsolidierung

1. **K5 bleibt verbindlich.** Bei Vorlage weiterer Repeater-Ergebnisse den Heltec-V3-Heimtest nach 4b.2 auswerten. MeshCore-Weiterleitung und AX.25-Fall bei aktivem MQTT samt VPS-Verteilung nachweisen. WLAN- und Broker-Reconnect, Queue-Verwerfungen und Speicher unter Last getrennt beurteilen. Weitere Geräteabnahmen umfassen Kontaktmigration, PocketMonitor, Nearby, Standby, NUS/KISS und die unabhängigen TCP-Dienste. Keine automatische Freigabe durch einen erfolgreichen Einzeltest.
2. **Erst nach erfolgreicher Repeater-Abnahme und ausdrücklicher Nutzerfreigabe für AP3** die weiteren verbindlichen Kriterien im freigegebenen Umfang bearbeiten.
   - **K2** Klassische Builds ohne AX.25-Objekte, Puffer und Queues. Fehlende Testabhängigkeiten dürfen den Umfang nicht unbemerkt reduzieren. Erwartete Programme und Test-IDs prüfen. LittleFS-Pin `e9a8638fc228e43a3156ed3ac602229af3e3c1d5`. Lokal kann CMake 18 Fälle auslassen. 424 allein reichen nicht.
   - **K3** Die historischen 23 und aktuellen 33 TX-Vektoren am tatsächlichen Dispatcher auf identische Bytes, Reihenfolge und virtuelle Zeiten prüfen. Startbudget, Abbruch, verspätete Abschlüsse, CAD und Mischlast abgleichen. Der ZephPacket-Hostnachweis allein genügt nicht.
   - **K4** Ressourcen unter gleichen Bedingungen vergleichen, Kontaktlimits erhalten und Laufzeitspitzen separat messen. Statisch frei sind beim Tracker 2.600 B, beim Heltec TCP-KISS 17.016 B und beim Hybrid 18.056 B.
3. **Nachgelagert** bleiben Q1 für reproduzierbare Binärdateien und Q2 für Betriebssicherheit einschließlich fehlender MQTT-Serverzertifikatsprüfung, unverschlüsseltem TCP und Dauerlauf. Keine Umsetzung freigegeben.
