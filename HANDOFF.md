# ZInkCore · Übergabe vom 19. Dezember 2026

**AP2 vollständig abgenommen. Projekt pausiert. AP3 bleibt gesperrt, bis der Repeater erfolgreich abgenommen wurde UND der Nutzer AP3 ausdrücklich freigibt.** Eingehende Testergebnisse allein erteilen keine Freigabe. Der Nutzer übernimmt die Hardwaretests.

ZInkCore ist das führende Repository. Die Anweisung in der [älteren ZInkPacket-Übergabe](../ZInkPacket/HANDOFF.md), im dortigen Integrations-Worktree weiterzuentwickeln, ist überholt. Die lokale Basis ist vorbereitet, die operative Übernahme steht aus. Keine Firmwareänderungen, Integrationsarbeiten, Branchwechsel, Pushes, Veröffentlichungen oder Änderungen an CI und Release-Automatisierung. Keine weiteren Builds oder Tests ohne konkreten Prüfbedarf. Gerätezugriffe, Flashen, Löschen und reale HF erfordern gesonderte Freigaben.

## Lokal verifizierter Git-Stand vor dieser Übergabe

Am 19.12.2026 um 15:08 MEZ im Projektstamm mit `git status --short --branch --untracked-files=all` und `git rev-parse --verify HEAD` erfasst. Index und Arbeitsbaum sauber, keine unversionierten Dateien. Der ausgecheckte Branch stimmt mit dem lokalen Tracking-Ref `origin/zinkcore/dev` überein. Kein erneuter Online-Abgleich.

| Branch | Vollständige Commit-ID | Zustand |
| --- | --- | --- |
| `zinkcore/dev` | `9d09bce0fb1bf35f4758da055b95c6901306b126` | HEAD, bisherige Linie 0.2.7 auf ZephCore 1.19.0 |
| `dev` | `e8887af0937f7edfd32eaf844b3219395b20bda8` | Bestätigte gemeinsame Basis, nur lokal |
| `integration/ap2-konsolidierung` | `e8887af0937f7edfd32eaf844b3219395b20bda8` | Temporär, nur lokal, identischer Baum |

Eigene Änderung ausschließlich diese neu angelegte, unversionierte `HANDOFF.md` im ZInkCore-Stamm. Kein Staging oder Commit. Die Datei gehört zum lokalen Arbeitsverzeichnis und ist in keinem der genannten Commits enthalten.

**Beim Wiedereinstieg** die Branches lesend vergleichen. [AGENTS.md](AGENTS.md) und [PROJECT_STATUS.md](PROJECT_STATUS.md) im Checkout beziehen sich auf die frühere Linie. Für die gemeinsame Basis sind `git show dev:AGENTS.md`, `git show dev:PROJECT_STATUS.md` und die abgenommenen AP2-Entscheidungen maßgeblich. Die 4b-Belege unten liegen im früheren Integrations-Worktree und sind auch unter denselben Pfaden in `dev:docs/` vorhanden.

## Abnahme und Sicherung

- **K1 abgeschlossen.** [AP2.4-Nachtrag](../zinkcore-backups/AP2.4-e8887af/AP2.4.md), [Integrität](../zinkcore-backups/AP2.4-e8887af/integrity.txt) und [Git-Transaktion](../zinkcore-backups/AP2.4-e8887af/transaction.txt). AP2.4 belegte 17.097 identische erreichbare Objekte, zwei erfolgreiche fsck-Läufe und 103 unveränderte frühere Refs. Alle 46 Herkunftsreferenzen unter `refs/provenance/ap2/` bleiben erhalten. Gesamtbaum von dev `058f16ae895b32d9a831753f2755ae49027135d3`, Firmwarebaum `d0dec85cff255ebc71469816f96e94e22ed8f0a7`. Kein neuer stabiler main. Release-Workflow auf master mit möglichem Ersetzen bestehender Releases und Aktualisieren von firmware-dist. Kein eigener Push-Test für dev.
- **Q3 abgeschlossen laut Nutzer.** Die vollständige [AP2-Sicherung](../zinkcore-backups/AP2-20261219-e8887af/AP2.md) wurde per rsync auf die zweite physische SSD übertragen. `rsync -aHnc --itemize-changes` zeigte keine Abweichungen. Der AP2.4-Nachtrag ersetzt die frühere offene Bewertung von Q3. Die Bestätigung gilt für den Sicherungsstand vor AP2.4. Spätere Referenzen und diese Übergabe sind dadurch nicht als auf der SSD geprüft belegt. Private Sicherungen nicht veröffentlichen.

## Architektur und Prüfstand

Gemeinsame Firmware auf ZephCore 1.19.1. Klassisches MeshCore bleibt vollständig unterstützt, AX.25 nur per Kconfig. Der vorhandene Dispatcher steuert Funkzugriff, CAD und Airtime für beide Protokolle. `radio.txband` bleibt optional und standardmäßig aus. Der ZephPacket-Codec wurde bereits übernommen und erweitert. [ZephPacket](../ZephPacket/PROJECT_STATUS.md) bleibt Forschungs- und Testreferenz. Kein zweiter Radio Manager oder konkurrierender Treiberstack wegen doppelter Zuständigkeiten und knapper RAM-Reserven. Keine neuen Funktionen oder Upstream-Upgrades während der Konsolidierung.

Ergebnisse aus AP2.3 bei identischem Dateibaum und gleichen Buildbedingungen weiterverwenden. Bei der Übergabe keine neuen Läufe.

| Ebene | Stand, Ergebnis und Grenzen |
| --- | --- |
| Host | 19.12., [Firmwareläufe](../zinkcore-backups/AP2-20261219-e8887af/results/firmware.summary) mit Sanitizern. ZInkCore 9d09bce 283/283, 47 Manifeste. e8887af 424/424 plus [18/18 LittleFS](../zinkcore-backups/AP2-20261219-e8887af/results/fs.log), 48 Manifeste. ZephPacket bfa10e2 [Release](../zinkcore-backups/AP2-20261219-e8887af/results/Release.log) und [Debug mit Sanitizern](../zinkcore-backups/AP2-20261219-e8887af/results/Debug-native.log) je 7/7. Erster Debug-Lauf scheiterte an LeakSanitizer unter ptrace, Wiederholung außerhalb bestanden. |
| Builds | [56 Messungen](../zinkcore-backups/AP2-20261219-e8887af/results/builds.tsv), 49 vorhandene und sieben frische Builds. Keine vollständige Release-Matrix. Q1 offen, drei klassische UF2 mit gleichen Linkerwerten unterscheiden sich in 10–11 Nutzbytes, darunter das Baudatum. |
| Simulation | [Review vom 16.12.](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZEPHCORE_1191_REVIEW.md) auf RAM-LittleFS. Unterbrochene Kontaktbereinigung zunächst fehlerhaft, nach 84a81c0 bestanden. Keine physische Stromtrennung belegt. |
| Emulator | Kein gesonderter Ergebnisbeleg für e8887af bekannt. |
| Hardware | AP2 ohne Gerätezugriff. Aktuelle Nutzerabnahmen für [4b.1](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B1_M1.md), [4b.2](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B2_HELTEC_V3.md) und [4b.3](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B3_KISS.md) stehen aus. Testexport 0.2.8-test, dev meldet 0.2.7. Profil und Hash festhalten. Vor Gerätearbeiten Kontakte und Identität sichern, ältere Firmware liest die neuen Chunks nicht. |
| Reale HF | [ACK-Feldfall 16.12.](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/ZINKCORE_4B1_ACK_BSMESH.md) mit sechs passenden ACK-Empfängen bis vier Hops. DM-Zuordnung, Auslöser und installierte Images ungeklärt. [Frühere Hybridversuche](../../.codex/worktrees/zephcore-1191/ZInkPacket/docs/HELTEC_V3_HYBRID.md) mit zwei Brokern belegen keine Abnahme des aktuellen Ein-Broker-Profils. |

## Prioritäten und offene Kriterien

1. **Jetzt abwarten. K5 bleibt verbindlich.** Bei Vorlage der Ergebnisse zuerst den Heltec-V3-Heimtest nach 4b.2 auswerten. MeshCore-Weiterleitung und AX.25-Fall bei aktivem MQTT samt VPS-Verteilung nachweisen. WLAN- und Broker-Reconnect, Queue-Verwerfungen und Speicher unter Last getrennt beurteilen. Weitere Geräteabnahmen umfassen Kontaktmigration, PocketMonitor, Nearby, Standby, NUS/KISS und die unabhängigen TCP-Dienste. Keine automatische Freigabe durch einen erfolgreichen Einzeltest.
2. **Erst nach erfolgreicher Repeater-Abnahme und ausdrücklicher Nutzerfreigabe für AP3** die weiteren verbindlichen Kriterien im freigegebenen Umfang bearbeiten.
   - **K2** Klassische Builds ohne AX.25-Objekte, Puffer und Queues. Fehlende Testabhängigkeiten dürfen den Umfang nicht unbemerkt reduzieren. Erwartete Programme und Test-IDs prüfen. LittleFS-Pin `e9a8638fc228e43a3156ed3ac602229af3e3c1d5`. Lokal kann CMake 18 Fälle auslassen. 424 allein reichen nicht.
   - **K3** Die historischen 23 und aktuellen 33 TX-Vektoren am tatsächlichen Dispatcher auf identische Bytes, Reihenfolge und virtuelle Zeiten prüfen. Startbudget, Abbruch, verspätete Abschlüsse, CAD und Mischlast abgleichen. Der ZephPacket-Hostnachweis allein genügt nicht.
   - **K4** Ressourcen unter gleichen Bedingungen vergleichen, Kontaktlimits erhalten und Laufzeitspitzen separat messen. Statisch frei sind beim Tracker 2.600 B, beim Heltec TCP-KISS 17.016 B und beim Hybrid 18.056 B.
3. **Nachgelagert** bleiben Q1 für reproduzierbare Binärdateien und Q2 für Betriebssicherheit einschließlich fehlender MQTT-Serverzertifikatsprüfung, unverschlüsseltem TCP und Dauerlauf. Keine Umsetzung freigegeben.
