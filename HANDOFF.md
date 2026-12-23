# ZInkCore · Übergabe vom 23. Dezember 2026

**t5 ist lokal gebaut und ungecommittet. Die anschließenden Aufträge zu automatischem TX-Retry und TX-Klassifikation waren reine Analysen und sind abgeschlossen.** Keine Umsetzung von TX1–TX4 beauftragt. Der Nutzer übernimmt Flashen und Hardwaretests. T1000-E mit t4 im mehrtägigen RX-Duty-Test weiterlaufen lassen. Für t5 wünscht er M1 sowie beide Heltec-V3-Rollen in getrennten Paketen. PocketMonitor unverändert lassen.

## Git vor der lokalen Übergabe

23.12.2026, 19:03:26 MEZ. `git rev-parse --verify HEAD` ergab `257c735c15d18743e4084e580823469722ebfb25`. `git status --short --branch --untracked-files=all` meldete `dev...origin/dev` ohne angezeigte Differenz zum lokalen Tracking-Stand. Index sauber. 18 versionierte Dateien im Arbeitsbaum geändert (3 Dokumente, 7 Testdateien, 8 Firmware-/Patchdateien). Drei unversionierte t5-Tests unbedingt mit erhalten, da [CMake](tests/CMakeLists.txt) sie einbindet.

- [lora_radio_abort_tests.cpp](tests/unit/lora_radio_abort_tests.cpp)
- [lr20xx_standby_tests.cpp](tests/unit/lr20xx_standby_tests.cpp)
- [sx126x_stop_tests.cpp](tests/unit/sx126x_stop_tests.cpp)

Eigene Änderung dieser Übergabe ausschließlich `HANDOFF.md`, zusätzlich zum obigen Stand. Keine Git-Schreibaktionen. Kein Commit, Push oder Release von t5. `git diff --check` meldet Leerraum in Kontextzeilen der verschachtelten Patches 0003 und 0021. Die angewandten nativen Treiber bestanden die Leerraumprüfung. Vor einem später beauftragten Commit die Patches samt Kontext prüfen.

ZInkCore ist führend. `dev` wurde erstmals auf GitHub angelegt. `zinkcore/dev` blieb bei `9d09bce0`, die lokale AP2-Integration bei `e8887af0`. Kein Merge, keine Änderung an master oder CI, kein Release. Die allgemeine Branchregel in [AGENTS.md](AGENTS.md) nennt noch die ältere Linie. Keine automatische Übernahme zwischen den Linien. Die frühere Anweisung aus ZInkPacket, im dortigen Worktree weiterzuarbeiten, ist überholt.

## t5 · Umsetzung und Nachweise vom 23.12.

[Projektstatus mit Speichervergleich](PROJECT_STATUS.md) · [Architektur](docs/ARCHITECTURE.md#52-loraradio-state-machine) · [Release Notes](releasenotes/RELEASE_NOTES_0.2.8-zinkcore.md). Selektive Portierung aus ZephCore `db164aaf` und der TX_DONE-Auswertung aus `280627eb`. Kein zusätzlicher automatischer Retry, keine txfail-Logs, keine T114/M9-Änderung. Das bisherige Wiedereinreihen bei abgelehntem Start besteht weiter.

- **A/B** Standby beim Verlassen von RX-Duty verifizieren, maximal zwei Versuche. LR11xx erster Wake mit 20 ms je BUSY-Wartevorgang, danach 3 s. t4-Einschwingzeit und begrenzte Recovery erhalten. Im Pin `e642f1831c70a4596f5187e4c2b25f8e8e7cf5a4` ruft der gemeinsame Operationsbeginn bereits Wake auf.
- **C** [Direkter TX und CAD→TX](zephcore/patches/zephyr-new/drivers/lora/native/common/lora_radio_zc.c#L596) aktivieren den vorhandenen Software-Watchdog bei zweimal Airtime plus 600 ms. [Patch 0021](zephcore/patches/zephyr/0021-lora-radio-hooks.patch#L109) wertet beim Abbruch einer TX-Operation ein noch anstehendes TX_DONE als Erfolg. Dispatcher und AX.25-Link unverändert.
- **Host** [458/458 regulär](build-tests/t5/host.log) mit LittleFS `e9a8638f`. [san.log](build-tests/t5/san.log) enthält den fehlgeschlagenen Sandbox-Lauf (LeakSanitizer unter ptrace). Wiederholung außerhalb der Sandbox mit ASan, UBSan und LeakSanitizer 458/458 bestanden laut Sitzung und Projektstatus.
- **Simulation** In den Hosttests enthaltene Fake-Bus-Fälle für Standby, TX-Watchdog und Abbruch. LR11xx-Samplertest zunächst fehlgeschlagen. Zusätzlicher Status-Read isoliert, acht Messwerte bei 18 statt 17 Transfers, Fehlerpositionen bis 18 abgedeckt. **Emulator** Kein separater t5-Beleg bekannt.
- **Pristine-Builds** [M1](build-tests/t5/m1.log), [Heltec Companion](build-tests/t5/quiet.log), [Heltec Hybrid](build-tests/t5/hybrid.log), [T1000-E](build-tests/t5/lr11.log) und [W12](build-tests/t5/lr20.log) erfolgreich. Letzte zwei nur Buildprüfung. Bestehende Formatwarnung in Wa8dedHost.cpp:466. [Buildprofile](build-tests/t5/build.sh), [Binärprüfung](build-tests/t5/verify.py) und [Paketprüfung](build-tests/t5/pack.py) lokal. UF2 und DFU gegen BIN, MCUboot, kombinierte Images und SHA-256 geprüft. M1 nutzt das t3-Testfragment. Keine Änderung der Kontaktlimits.
- **Hardware** Keine t5-Installation bestätigt. **Reale HF** Keine t5-Messungen bekannt. Bei Rückmeldung Paket, Version, Rolle, Laufzeit, Funkparameter und `get rxduty` erfassen. Standard aus, bei kurzer Präambel ggf. Dauerempfang. T4-Ergebnisse getrennt halten.

Lokale, Git-ignorierte Pakete mit Flashhinweisen und Lizenzen für [M1 BLE-KISS](firmware/0.2.8-t5/ZInkCore-0.2.8-t5-M1-BLE-KISS-Paket.zip), [Heltec V3 BLE-KISS](firmware/0.2.8-t5/ZInkCore-0.2.8-t5-Heltec-V3-Companion-BLE-KISS-Paket.zip) und [Heltec V3 Hybrid](firmware/0.2.8-t5/ZInkCore-0.2.8-t5-Heltec-V3-Hybrid-Paket.zip) · [Prüfsummen](firmware/0.2.8-t5/SHA256SUMS). Rollenwechsel kann Speicher formatieren. Vorher Identität und Daten sichern.

## TX-Analyse · offene Befunde und Vorschlag

**Im Code bestätigt.** [zc_claim](zephcore/patches/zephyr-new/drivers/lora/native/common/lora_radio_zc.c#L269) und echte CAD-Belegung liefern beide -EBUSY. [LoRaRadio](zephcore/adapters/radio/LoRaRadio.cpp#L813) unterscheidet intern mehrere Fehler, liefert aber false. configureTx gibt Konfigurationsfehler nicht weiter. [Dispatcher](zephcore/src/Dispatcher.cpp#L786) ruft dann stets [onLbtRefused](zephcore/src/Dispatcher.cpp#L487) auf. Das kann Wiedereinreihung ohne Airtime-Buchung, falsche CAD-Anpassung und bei konfiguriertem Ceiling ohne TX-Band später TX ohne CAD auslösen. [Separate KISS-Modem-Rolle](zephcore/app/KissModem.cpp#L436) hat eine eigene CSMA-Schleife.

- [SX126x-HAL](build-tests/t5/zephyr/drivers/lora/native/sx126x/sx126x_hal_common.c#L146), [LR11xx-HAL](zephcore/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_hal_zephyr.c#L195) und [LR20xx-HAL](zephcore/patches/zephyr-new/drivers/lora/lr20xx/lr20xx_hal_zephyr.c#L205) können nach dem SPI-Transfer noch am BUSY-Warten scheitern. Bei [LR11xx](zephcore/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_lora.c#L622) und [LR20xx](zephcore/patches/zephyr-new/drivers/lora/lr20xx/lr20xx_lora.c#L1458) werden zudem Fehler beim Vorbereiten des TX-Puffers teilweise ignoriert und IRQ-Lesefehler teilweise als leere IRQs gemeldet.
- [LR20xx CAD_LBT](zephcore/patches/zephyr-new/drivers/lora/lr20xx/lr20xx_lora.c#L2279) bis 379 ms geschätzter Airtime kann selbst senden, während Software noch CAD führt. Ab 380 ms Host-CAD wie SX126x/LR11xx. Bei verlorenem CAD_DONE greift die t5-Abbruchprüfung für TX allein zu kurz.
- [Airtime](zephcore/src/Dispatcher.cpp#L222) wird bei angenommenem TX mit unklarem Abschluss derzeit nur bei aktivem TX-Band belastet. [AX.25](zephcore/app/Ax25Link.cpp#L627) schreibt V(S), T1 und Sendeversuche erst nach Erfolg fort. Frühe UA/RR können ohne diesen Fortschritt ignoriert werden. Pauschaler Retry nach fehlendem TX_DONE könnte bereits empfangene Frames wiederholen oder nach negativem Callback eine beendete Verbindung betreffen. **Keine HF-Reproduktion** von Duplikaten, falschen Nutzdaten oder Fehlbuchungen. Kein Nachweis eines Zusammenhangs mit dem t4-RX-Hänger.

**Empfehlung nach neuem Auftrag**, bisher weder umgesetzt noch getestet. t6 ist nur ein Vorschlag.

1. **TX1** Start als DEFERRED, CHANNEL_BUSY, INVALID, NOT_STARTED, STARTED oder UNKNOWN klassifizieren. Abschluss PENDING, COMPLETED oder UNKNOWN. Nur gültiges CAD-Busy darf LBT-Zähler und adaptive Lockerung beeinflussen. Beide Aufrufer prüfen.
2. **TX2** Unter Radiomutex je Operation den Beginn des sendewirksamen SPI-Transfers markieren, bei LR20xx auch SetCAD mit TX-Ausgang. Vorbereitungsfehler weiterreichen. Fehler vor, während und nach Transfer sowie CAD/TX-IRQ-Kombinationen und 379/380-ms-Grenze im Hosttest trennen.
3. **TX3** UNKNOWN ohne transparentes Wiedereinreihen, genau eine Budgetbuchung und höchstens ein zugehöriger Abschlusscallback. Konservative Abrechnung auch ohne TX-Band separat entscheiden. Testfälle für verspätete IRQs, Slot-Wiederverwendung, Antwortfristen und Mischbetrieb. Reale Duplikate später nur mit unabhängiger HF-Beobachtung bewerten.
4. **TX4** Automatischen Retry separat nur bei sicherem NOT_STARTED prüfen. Kein pauschales Übernehmen von Liquidravers Retry. AX.25-Timer und Wiederholungslogik zunächst unverändert lassen.

## T1000-E · t4 auf ZephCore 1.19.1

Ziel sind zuverlässige RSSI-Messungen, adaptive CAD-Probes, fortlaufender Empfang und normale Companion-Reaktion mit RX-Duty. Nutzerangabe zum laufenden Versuch vom 22.12. mit unveränderten Parametern wie bei t3d4 (869,618 MHz, BW 62,5 kHz, SF8, CR8, Probeintervall 15 s). Genaue Startzeit und Geräteausgabe von `ver` für t4 liegen noch nicht vor.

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

**Hardware laut Nutzer.** Seit dem Abend des 22.12. ohne Neustart, RX-Duty aktiv und Funkparameter unverändert. Companion-Bedienung normal. Der Nutzer lässt den mehrtägigen Versuch weiterlaufen. Die genaue Laufzeit ist unbekannt.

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

### Nächste Schritte für den Langzeittest (Empfehlung)

1. Bei der nächsten Rückmeldung möglichst nach 48 und 72 Stunden Version, Laufzeit, eventuelle Neustarts und unveränderte Parameter zuordnen. Über mehrere Tage neue Pakete, normale Bedienbarkeit, plausiblen Noise Floor sowie weiter steigende gültige Bursts und CAD-Probes prüfen. Zählerdifferenzen mit Zeitbezug bewerten. −106 dBm ist ein Vergleichswert, kein Sollwert.
2. Bei Verzögerungen Zeitpunkt, Dauer, BLE-Verbindung und parallel beobachteten Empfang getrennt erfassen. t4 enthält keine temporären `get rxd.*`-Kommandos. Unauffällige Bedienung beweist daher keine Timeoutfreiheit. Für eine erneute instrumentierte Ursachenanalyse oder Firmwareänderungen erst den Auftrag mit dem Nutzer klären.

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
