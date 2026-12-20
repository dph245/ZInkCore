# ZInkCore · Übergabe vom 20. Dezember 2026

**AP2 abgenommen. AP3 bleibt gesperrt, bis der Repeater erfolgreich abgenommen wurde und der Nutzer AP3 ausdrücklich freigibt.** Der Nutzer übernimmt die Hardwaretests. Eingehende Testergebnisse allein sind keine Freigabe. Die separat beauftragte AX.25-Fernadministration und die vier Testbuilds sind abgeschlossen. Keine offenen Aufträge für weitere Änderungen, Builds, Pushes, Releases, Gerätezugriffe oder reale HF.

## Git vor der lokalen Übergabe

20.12.2026, 13:46:38 MEZ. `git status --short --branch --untracked-files=all` ergab nur `## dev...origin/dev`. Index und Arbeitsbaum sauber, keine unversionierten Dateien. `git rev-parse --verify HEAD` und der unmittelbar zuvor nach dem Push geprüfte GitHub-Branch `origin/dev` ergaben beide `b04ecff619585cfc941663b87bc90e3ad635f0b3`.

ZInkCore ist führend. `dev` wurde erstmals auf GitHub angelegt. `zinkcore/dev` blieb bei `9d09bce0`, die lokale AP2-Integration bei `e8887af0`. Kein Merge, keine Änderung an master oder CI, kein Release. Die allgemeine Branchregel in [AGENTS.md](AGENTS.md) nennt noch die ältere Linie. Keine automatische Übernahme zwischen den Linien. Die frühere Anweisung aus ZInkPacket, im dortigen Worktree weiterzuarbeiten, ist überholt.

Der separate Übergabe-Commit ändert ausschließlich `HANDOFF.md` und ersetzt die Übergabe vom 19.12. aus `ba80f03e`.

## Aktueller Teststand

- [Vier Profile und Prüfsummen](docs/ZINKCORE_T3.md) · [lokales Gesamtpaket](firmware/ZInkCore-0.2.8-t3-Testpaket-4-Profile.zip) · [Einzeldateien](firmware/0.2.8-t3/SHA256SUMS). Firmware und Buildlogs sind ignoriert und wurden nicht gepusht. Das Viererpaket enthält zusätzlich zum Dreierpaket den Heltec BLE-Companion mit stillem MCUboot. Für den Hybrid das t3-Image statt des früheren test2 verwenden.
- Die Nutzerangabe zu fehlenden MeshCore-Änderungen auf den installierten 0.2.7-Geräten ist ungeprüft. Der Quellstand meldet 0.2.7, enthält bereits ZephCore 1.19.1. Nur der isolierte Export trägt 0.2.8-t3. Die längere Kennung test3 scheiterte am 20-Byte-Feld. Das M1-BLE-KISS-Testfragment ist in der Doku und im Paket enthalten, kein reguläres Releaseprofil.
- [ADR 0024](docs/adr/0024-heltec-v3-hybrid-repeater.md) und [CLI](docs/CLI_commands.md#hybrid-ax25-remote-admin). Der Hybrid nutzt nach Admin-Prüfung die bestehenden Link-Handler und CommonCLI. Dadurch bleiben Sperren bei aktiven Links und die Modus-Persistenz erhalten. Kompakte Statistiken passen ins 161-Byte-Antwortfeld einschließlich Präfix und Terminator. UART-Umschaltung, lokale Adresse und Nutzdaten bleiben lokal. Keine Fernsteuerung des Hosts.
- Host am 20.12. mit den Änderungen aus `b04ecff6` vor dem Commit [regulär](build-tests/remote-39OOZ2/normal.log) und [ASan/UBSan](build-tests/remote-39OOZ2/asan.log) je 444/444 inklusive 18 LittleFS. LeakSanitizer scheiterte unter ptrace, Wiederholung ohne Leckprüfung. [CLI-Tests](tests/unit/ax25_cli_tests.cpp) mit echter Handlerlogik und nachgebildeter Ein-/Ausgabe, keine vollständige Remote-Anmeldung.
- Pristine-Builds bestanden für [M1](build-tests/remote-39OOZ2/thinknode_m1.log), [T1000-E](build-tests/remote-39OOZ2/t1000_e.log), [Heltec Companion](build-tests/remote-39OOZ2/t3-quiet.log) und [Heltec Hybrid](build-tests/remote-39OOZ2/t3.log). UF2, DFU, MCUboot und Paketprüfsummen geprüft. M1 statisch 13.672 B frei, Laufzeitspitzen unbekannt.
- Keine neue Simulation, kein Emulatorlauf, keine Hardware- oder HF-Prüfung im Auftrag. Für t3 fehlen Gerätebelege. Als Nächstes beim Heimtest Profil, Hash und `ver` protokollieren, AX.25-Modus bei inaktiven Paaren remote ändern, lokal gegenprüfen und zurückstellen. Auch gesperrte Hostbefehle und Statistikantworten prüfen. Danach die unten genannten K5-Kriterien bewerten. Rollenwechsel können Speicher formatieren, vorab Identität und Kontakte sichern. Das WLAN-TCP-Profil gehört nicht zum Viererpaket.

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
| Hardware | AP2 ohne Gerätezugriff. Aktuelle Nutzerabnahmen für [4b.1](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B1_M1.md), [4b.2](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B2_HELTEC_V3.md) und [4b.3](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B3_KISS.md) stehen aus. Testexport 0.2.8-test, dev meldet 0.2.7. Profil und Hash festhalten. Vor Gerätearbeiten Kontakte und Identität sichern, ältere Firmware liest die neuen Chunks nicht. |
| Reale HF | [ACK-Feldfall 16.12.](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B1_ACK_BSMESH.md) mit sechs passenden ACK-Empfängen bis vier Hops. DM-Zuordnung, Auslöser und installierte Images ungeklärt. [Frühere Hybridversuche](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/HELTEC_V3_HYBRID.md) mit zwei Brokern belegen keine Abnahme des aktuellen Ein-Broker-Profils. |

## Prioritäten und offene Kriterien

1. **K5 bleibt verbindlich.** Bei Vorlage der Ergebnisse zuerst den Heltec-V3-Heimtest nach 4b.2 auswerten. MeshCore-Weiterleitung und AX.25-Fall bei aktivem MQTT samt VPS-Verteilung nachweisen. WLAN- und Broker-Reconnect, Queue-Verwerfungen und Speicher unter Last getrennt beurteilen. Weitere Geräteabnahmen umfassen Kontaktmigration, PocketMonitor, Nearby, Standby, NUS/KISS und die unabhängigen TCP-Dienste. Keine automatische Freigabe durch einen erfolgreichen Einzeltest.
2. **Erst nach erfolgreicher Repeater-Abnahme und ausdrücklicher Nutzerfreigabe für AP3** die weiteren verbindlichen Kriterien im freigegebenen Umfang bearbeiten.
   - **K2** Klassische Builds ohne AX.25-Objekte, Puffer und Queues. Fehlende Testabhängigkeiten dürfen den Umfang nicht unbemerkt reduzieren. Erwartete Programme und Test-IDs prüfen. LittleFS-Pin `e9a8638fc228e43a3156ed3ac602229af3e3c1d5`. Lokal kann CMake 18 Fälle auslassen. 424 allein reichen nicht.
   - **K3** Die historischen 23 und aktuellen 33 TX-Vektoren am tatsächlichen Dispatcher auf identische Bytes, Reihenfolge und virtuelle Zeiten prüfen. Startbudget, Abbruch, verspätete Abschlüsse, CAD und Mischlast abgleichen. Der ZephPacket-Hostnachweis allein genügt nicht.
   - **K4** Ressourcen unter gleichen Bedingungen vergleichen, Kontaktlimits erhalten und Laufzeitspitzen separat messen. Statisch frei sind beim Tracker 2.600 B, beim Heltec TCP-KISS 17.016 B und beim Hybrid 18.056 B.
3. **Nachgelagert** bleiben Q1 für reproduzierbare Binärdateien und Q2 für Betriebssicherheit einschließlich fehlender MQTT-Serverzertifikatsprüfung, unverschlüsseltem TCP und Dauerlauf. Keine Umsetzung freigegeben.
