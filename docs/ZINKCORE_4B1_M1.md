# Meilenstein 4b.1 – ThinkNode M1 Companion

Vorbereitet am 16. Dezember 2026. Geräteabnahme offen. Nur das M1-Image
gehört auf den ThinkNode. Die separate T1000-E-Datei ist für den zweiten
Gerätetyp vorgesehen. Beide sind MeshCore-BLE-Companions ohne AX.25,
KISS und WA8DED. Der M1-Test und das M1-Paket verwenden identische Bytes.

[Praxistest vom 16.12.2026 im bsmesh](ZINKCORE_4B1_ACK_BSMESH.md) · Mehrere ACK-Pfade beobachtet. Zuordnung zur DM und vollständige Funkabnahme offen.

## Vor dem Test

- [ ] Gerät und bisherige Companion-Version, öffentlichen Schlüssel,
  Knotennamen, Kontaktzahl, Kanalzahl und Funkprofil notieren. Einstellungen,
  Kontakte und Identität privat sichern und den Export auf Lesbarkeit prüfen.
  Keine privaten Schlüssel, Kanalgeheimnisse oder PINs ins Protokoll aufnehmen.
- [ ] Nur ein Gerät mit passendem UF2-Bootloader und bestehender Companion-Rolle
  verwenden. Ein Rollenwechsel kann den Speicher formatieren. Bei unklarer
  Ausgangslage oder fehlendem Backup abbrechen.
- [ ] Die Datei auf dem Rechner gegen SHA256SUMS prüfen. Für den eigentlichen
  Test nach Freigabe nur die passende UF2 auf das Bootloader-Laufwerk kopieren.
  Beim ersten Start Stromversorgung erhalten. Die alte Firmware liest die
  neuen Kontaktdateien nicht. Ein einfaches Zurückflashen stellt sie nicht wieder her.

## Abnahme auf dem M1

| Schritt | Erfolgskriterium | Ergebnis |
| --- | --- | --- |
| Erststart mit vorhandenen Kontakten | Kein Resetzyklus, gleiche öffentliche Identität, Name, Kanäle und Funkparameter | offen |
| PocketMonitor über BLE | Bestehende Bindung verbindet sich, Geräteinfo meldet 0.2.8-test-zinkcore, CLI ver nennt ZephCore 1.19.1 | offen |
| Migration | Vollständigen Gerätebestand nach frischem Auslesen anhand öffentlicher Schlüssel und Namen mit Export vergleichen, ohne App-Cache oder Rückimport als Nachweis | offen |
| Speichern | Einen Testkontakt anlegen, umbenennen und löschen. Nach jedem Schritt neu starten und erneut auslesen. Keine Duplikate oder alten Kontakte | offen |
| Kapazität auf Testbestand | 350 eindeutige Testkontakte nach Neustart vollständig. An der Grenze 26/27 Einträge und nach Verkürzung erneut vergleichen | offen |
| Anzeige und Bedienung | E-Paper, Tasten, Frontlicht, Seitenwechsel, Umlaute und Aufwachen prüfen. Nearby bleibt passiv und kennzeichnet mehrdeutige Hops | offen |
| Funk nach separater Freigabe | Mit bekannter Gegenstelle Direktnachricht und Kanalnachricht prüfen. Über einen Repeater ACK und Pfad protokollieren. Kein doppelter Nachrichteneintrag | offen |
| Offline und Wiederverbindung | Bei getrennter App empfangene Testnachrichten nach Wiederverbindung vollständig und ohne Duplikate abrufen | offen |

Bei Abweichungen vor weiteren Schreibvorgängen stoppen. Zeitpunkt, Version,
Soll/Ist und bereinigte Logs sichern. Kein Downgrade und kein erzwungener
Stromausfall auf einem Gerät mit produktivem Bestand. Gezielte Abbruchtests
nur mit separatem Testbestand. Für jeden Schritt zwischen bestanden,
fehlgeschlagen und nicht geprüft unterscheiden.

## Buildnachweis

Lokaler Branch `codex/zephcore-1191-integration`, Quellstand `84a81c0`.
Im isolierten Buildexport wurde ausschließlich ZEPHCORE_FIRMWARE_VERSION
in zephcore/CMakeLists.txt von 0.2.7-zinkcore auf 0.2.8-test-zinkcore
geändert. Pristine-Standardbuilds für thinknode_m1 und t1000_e mit
Zephyr e642f1831c70 und SDK 1.0.1. Die aktiven Kconfig-Werte stimmen bis
auf die BLE-Firmwareversion mit 4a.1 überein. Jeweils 350 Kontakte,
40 Kanäle und 256 Offline-Nachrichten. Lokale Dateien in
`firmware/0.2.8-test-zinkcore/`. Die ZIPs enthalten die jeweilige UF2,
Prüfsumme, Hinweise und Lizenztexte.

| Gerät | FLASH / RAM in Byte | UF2-Blöcke | Adressbereich inkl. Padding |
| --- | ---: | ---: | --- |
| ThinkNode M1 | 510200 / 226848 | 1993 | 0x26000–0xa28ff |
| T1000-E | 392376 / 218656 | 1533 | 0x27000–0x86cff |

Geprüft wurden Familien-ID, Blockfolge, Adressen, Nutzdaten gegen zephyr.bin,
0xff-Padding, ELF-Symbole, Versionsstrings und die aus den ZIPs gelesenen Bytes.
SHA-256 der UF2-Dateien auf dem Buildrechner

```
737d35c8d07a3047ba7df113aacc04da8fef4fc869950c30b97ba3b3b9281d75  ZInkCore-0.2.8-test-T1000-E-Companion.uf2
46df62664fda91cd850e2dd5c4240d906c30819a22d3d6032b4a758829fec07e  ZInkCore-0.2.8-test-ThinkNode-M1-Companion.uf2
```
