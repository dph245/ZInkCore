# ZInkCore · Übergabe vom 27. Dezember 2026

Vor der Übergabe stand `dev` auf `247a413b083c5c54ffd01dc62067d7884163418e`. Push auf `origin/dev` separat per Remote-Hash bestätigt. Index und Arbeitsbaum sauber, keine unversionierten Dateien. Die Übergabe folgt auf Nutzerwunsch als eigener Commit nur für HANDOFF.md. Kein Tag oder Release veröffentlicht.

## T1000-E · 0.2.8-sky7

[Projektstand](PROJECT_STATUS.md), [Regeln](AGENTS.md), [Hardwareprotokoll](docs/GPS_SKY7.md) und [Format 1](docs/GPS_SKY_AP1.md). Nutzer hat den T1000-E geflasht und den lokalen Proxy bereitgestellt. Version per CLI bestätigt. PocketMonitor 0.4.18 auf Moto G77 gehört zu `21ee5b43`. Nutzerbilder zeigen vier Systeme bei aktiver Suche und im Standby. Keine Standortdaten übernehmen.

[sky7-Profil](zephcore/boards/common/gps_sky7.conf) ist optional für den MeshCore BLE Companion. Der reguläre Build aktiviert es nicht. Quellbasis 1af85242 mit den jetzt eingecheckten Änderungen und eigenem Versionssuffix in der Buildkopie. GPS_SLEEP_INT bleibt auf Nutzerwunsch LOW. Ein Wechsel auf HIGH war für diesen Versuch unnötig. [PAIR-Steuerung](zephcore/helpers/gps_pair.h) verlangt einen bestätigten Sleep Lock, weil blinde Befehle beim Start unzuverlässig waren. Maximal 100 Versuche beim ersten Zyklus, danach 75. Nur bei gelesener Null flüchtig aktivieren, danach zurücklesen. Auch bei Abbruch Freigabe versuchen. Lock und Freigabe haben dieselbe ACK-ID, verspätete Antworten sind mehrdeutig. UART-Register allein belegen keinen Empfang.

[Patch 0025](zephcore/patches/zephyr/0025-gsv-start.patch) initialisiert den Matcher auf 1. [GSV-Probe](zephcore/helpers/gsv_probe.h) trennt Rohdaten und Parserereignisse. [Snapshot](zephcore/helpers/gps_sky.h) friert bis zu 64 Einträge für 30 Sekunden ein. Erneutes gps sky ersetzt die ID. gps quality ist unabhängig. Keine Änderung der Standardprofile.

## Nachweise vom 27. Dezember

- Host · [Regulär](build-tests/t6/sky7/regular.log) und [ASan/UBSan](build-tests/t6/sky7/sanitize.log) je 510/510. Patches 0024 und 0025 vor Push auf den Dateien der [gepinnten Zephyr-Version](zephcore/west.yml) anwendbar. Git-Whitespace-Hinweise betrafen nur notwendige Kontextpräfixe der Patchdateien.
- Simulation · [Lokaler Matcher-Test](build-tests/t6/sky7/matcher.py) mit simuliertem Parser und Publikation. Vorher zwei Sequenzfehler ohne Veröffentlichung, danach eine Veröffentlichung ohne Sequenzfehler. Keine separate Emulatorprüfung für sky7.
- Builds · [T1000-E](build-tests/t6/sky7/t1000_e.log) und [M1-Standardprofil](build-tests/t6/sky7/m1.log) erfolgreich. [Pakete und Prüfsummen](firmware/0.2.8-sky7/SHA256SUMS) sowie [Paketprüfung](build-tests/t6/sky7/verify.py) sind lokal und nicht im Push. Die lokalen Buildbelege bei Speicherpflege berücksichtigen.
- Hardware und reale GNSS-Signale · Start, manueller Warmstart und automatischer Zyklus nach 300 Sekunden. Lock nach 38/5/5 Versuchen, Freigabe jeweils beim ersten Versuch bestätigt. GSV 0 auf 1, danach ohne Schreiben 1. 363 Zeilen erkannt und 175 Gruppen übernommen, keine Sequenz- oder Prüfsummenfehler. Im Standby 26/28/28 Einträge und 12/13/13 im Fix. Keine neue LoRa-HF- oder Strommessung. M1-Skyplot am Gerät offen.

## Empfehlungen

1. Bei weiteren vom Nutzer gestarteten Neustarts zuerst gps pair guard, gps gsv errors und gps gsv log lesen. Bei empfangenen Gruppen seq 0 und vollständige Seiten derselben ID prüfen. Bisher nur ein sky7-Start nach Flash belegt.
2. Langzeitbetrieb und Stromaufnahme mit identischem Suchintervall vergleichen. M1 getrennt mit passendem Profil validieren. Die T1000-E-spezifischen PAIR-Befehle nicht ungeprüft übertragen.
3. Vor einer Übernahme in Standardprofile gezielt entscheiden, welche Diagnosepuffer bleiben. Noch kein Auftrag dafür. Flashen übernimmt der Nutzer.

## Andere Arbeitsstränge

Die früheren Details bleiben in der Übergabe vom 25. Dezember über `git show 247a413b:HANDOFF.md` und im [Projektstand](PROJECT_STATUS.md) nachvollziehbar. Historische t6d3-V- und BLE-KISS-Angaben beschreiben nicht den aktuellen sky7-Test.

- T1000-E Ladeanzeige und DM-Doppelblitz t6l3 vom Nutzer bestätigt. PWM1 für Rot getrennt von PWM0 erhalten. P4.6-Hardwarebefunde und RX-Duty-Beobachtungen sind keine quantitative Empfindlichkeitsmessung. Dauerläufe nicht stören. P5.3c.3 bleibt ein Vorschlag zur Offline-Auswertung nach [P5.3](docs/P5_3.md).
- ZephCore SX126x Issue #141 im separaten Arbeitsbaum. Auf Wunsch des Nutzers vor PR auf Rückmeldung des Maintainers warten. Keine Upstream-Integration beauftragt.
- Heltec V3 Hybrid t3w1 bleibt beim Nutzer für Flash und Test. Bei erneutem WLAN-Ausfall vor Neustart [Diagnose](docs/CLI_commands.md#hybrid-uplink-diagnostics) mit DHCP und MQTT abgleichen. Reconnect unverändert lassen.
- Speicherpflege A–D abgeschlossen. Weitere Löschungen nur nach gesonderter Pfadfreigabe. West-Arbeitsbereiche wiederverwenden, abweichende Treiberpatches im selben Workspace nacheinander bauen.
- AP2 abgenommen. AP3 bleibt bis erfolgreicher Repeater-Abnahme und ausdrücklicher Nutzerfreigabe gesperrt. K5 am Heltec V3 mit MeshCore-Weiterleitung und AX.25 bei aktivem MQTT einschließlich VPS-Verteilung prüfen. [Abnahme](docs/ZINKCORE_4B2_HELTEC_V3.md). K2 klassische Builds ohne AX.25, K3 TX-Vektoren und K4 Ressourcen separat offen halten. Q1 Reproduzierbarkeit und Q2 Betriebssicherheit einschließlich MQTT-Zertifikatsprüfung und unverschlüsseltem TCP getrennt behandeln. Q3 laut Nutzer abgeschlossen.
