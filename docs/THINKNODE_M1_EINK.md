# ThinkNode M1 E-Ink – ZInkCore

ZInkCore ergänzt den Companion um eine native Startseite für das
200×200-Display. Sie zeigt den Akkustand, die Funkbereitschaft einschließlich
aktivierter RX-Duty-Cycle-Konfiguration und die Anzahl der Nachrichten in der
Offline-Warteschlange für die App. Unter den Statuswerten stehen die
Firmwareversion und das Builddatum (UTC). Der Nachrichtenzähler kommt aus
ZephCore und beschreibt den aktuellen Warteschlangenbestand.

## Bedienung

Die obere Taste **O** heißt bei Elecrow *Function Button* (Aktionstaste).
Die untere Taste **V** heißt *Page Turn Button* (Seitentaste).
Die Hinweise auf dem Display verwenden die Gehäusemarkierungen.

- Die Seitentaste an P1.10 wechselt mit einfachem Druck zur nächsten und mit
  Doppeldruck zur vorherigen Seite. Der bestehende Multi-Tap-Filter nutzt ein
  Fenster von 400 ms.
- Ein Druck auf die Seitentaste für mindestens eine Sekunde schaltet die
  Frontbeleuchtung dauerhaft ein. Der nächste lange Druck schaltet sie aus.
  Bei eingeschaltetem Buzzer ertönt beim Ein- und Ausschalten ein kurzer
  Quittungston. Nach einem Neustart gilt wieder die normale Beleuchtungsdauer.
- Die Aktionstaste an P1.07 aktualisiert die Statusseite. Beide Tasten sind auf
  der Statusseite auch bei ausgeschalteter Beleuchtung direkt bedienbar. Auf
  den übrigen Seiten gelten die vorhandenen Aktionen.
- Den Buzzer schaltet man auf der vorhandenen Seite `Buzzer` mit der
  Aktionstaste oder über die Companion-CLI mit `set buzzer on` und
  `set buzzer off`. Die vorhandene Einstellung wird gespeichert.
- Auf `Light time` schaltet die Aktionstaste die Beleuchtungsdauer nach dem
  letzten Tastendruck durch 5, 10, 20, 30, 60, 120 und 300 Sekunden. Die
  Auswahl wird gespeichert. Das E-Paper-Bild bleibt nach dem Abschalten sichtbar.

## GPS-Seite

Ein bestätigter Fix aktualisiert die geöffnete GPS-Seite automatisch, auch
bei ausgeschaltetem Frontlicht. Unter Suchstatus, Fix-Alter und gegebenenfalls
der nächsten Suche stehen Satellitenzahl, Breiten- und Längengrad sowie die
Höhe des letzten bestätigten Fixes. Die Werte werden beim Zeichnen aus dem
GPS-Anzeigestand übernommen.

## Direktnachrichten und Benachrichtigungen

Eine neue Direktnachricht öffnet sofort ihre erste Textseite mit dem
Absender und der Empfangszeit, auch bei verbundener App und ausgeschalteter
Frontbeleuchtung. Auf jeder Textseite stehen Datum und Uhrzeit des Empfangs
laut Geräteuhr. Die Anzeige formatiert den gespeicherten
Zeitpunkt als `TT.MM.JJJJ HH:MM`. Der feste UTC-Offset lässt sich mit
`get tz.offset` abfragen und mit `set tz.offset 1` zum Beispiel auf UTC+1 setzen.
Eine Änderung wirkt sich auch auf bereits empfangene DMs aus. Ohne gültige
Geräteuhr beim Empfang steht für diese Nachricht `Time unavailable`.

Ist das Frontlicht aus, schaltet ein Druck auf die Aktionstaste zunächst
nur das Licht ein. Die aktuelle Textseite bleibt stehen.
In der Übersicht `Messages` öffnet die Aktionstaste die neueste
Direktnachricht. Jeder weitere Druck blättert im Text oder öffnet die
nächstältere Nachricht.
`O: Done` führt zurück zur Übersicht. Mit der Seitentaste kann man die
Ansicht jederzeit verlassen. Der M1 hält die letzten acht empfangenen DMs
bis zum Neustart im RAM. Emojis wie 🙂, 😂, ❤️, 👍, 🙏, 🔥, 🎉 und 🫎
erscheinen als monochrome Symbole. Unterstützte Handzeichen verwenden für
alle Hauttöne dasselbe Symbol. Für nicht verfügbare Zeichen erscheint ein
`?`. Bei zusammengesetzten Emojis zeigt der M1 die verfügbaren Einzelsymbole.

Auf `Msg alerts` wechselt die Aktionstaste zwischen `DM only` und
`DM + groups` (Standard). Der M1 speichert die Auswahl. Trifft eine passende
Nachricht ohne Companion-Client ein, gibt der M1 einen Ton aus und blinkt.
Der DM-Ton besteht aus drei Gruppen mit je vier kurzen Signalen.
Die LED erinnert im bestehenden Vier-Sekunden-Takt. Bei einer DM endet
die Erinnerung, wenn man auf ihrer letzten Textseite die Aktionstaste
drückt. Eine vollständig synchronisierte App-Warteschlange beendet auch
die Erinnerung an Gruppenmeldungen. Lokal gelesene DMs bleiben für den
App-Abruf verfügbar. Die vorhandenen Buzzer- und LED-Einstellungen
steuern weiterhin, welche Ausgänge aktiv sind.

## Ereignisse und Energie

Devicetree liefert den SSD1681, die Auflösung und die zweite Taste. Die
Statusseite übernimmt die vorhandenen ZephCore-Daten und zeichnet auf der
bestehenden System-Workqueue mit ZephCores CFB-Schnittstelle. Sie verwendet
denselben 5.000-Byte-Framebuffer wie die übrigen Seiten.

Der Start zeigt Status nach der bisherigen Startverzögerung von drei Sekunden.
Der separate Splash und dessen anschließender E-Ink-Vollrefresh entfallen.
Änderungen der Nachrichtenanzahl und der angezeigten Funkbereitschaft bündeln
sich bei sichtbarer Statusseite in einem einmaligen Workqueue-Auftrag. Weitere
Ereignisse im selben Fenster verschieben dessen Fälligkeit nicht. Tasten
verwenden weiterhin den vorhandenen Render-Entprellwert von 200 ms.

Der Akku wird bei Bedarf auf dem Renderpfad über den vorhandenen 30-Sekunden-Cache
abgefragt. Stehen keine Messdaten zur Verfügung, steht `--` auf dem Display.
Der Displaypfad vergleicht die Zeichenoperationen mit dem vorherigen Frame
und überspringt den Hardware-Refresh bei gleicher Signatur. Der Frontlight-
Timeout beträgt zunächst 10 Sekunden und folgt danach der gespeicherten
Auswahl. Die vorhandene Entghosting-Logik bleibt aktiv.
Die UI fügt keine periodischen Wakeups oder Speicherallokationen beim
Paketempfang hinzu.

`CONFIG_ZEPHCORE_UI_EINK_STATUS_UPDATE_MS` bestimmt die Zeit zum Bündeln von
automatischen Aktualisierungen beim Build. Standard sind 5.000 ms. Mit `0`
warten die Werte auf den nächsten anderweitig ausgelösten Refresh.
ZephCores vorhandener Vollrefresh-Abstand ist separat über
`CONFIG_ZEPHCORE_DISPLAY_EPD_FULL_REFRESH_INTERVAL` konfigurierbar.

## Build und Messung

Der [Projektstatus](../PROJECT_STATUS.md#validierung-von-025) führt die
Builds und Prüfnachweise für 0.2.5 auf. Der Maintainer hat Empfangszeit und
Elch-Emoji auf dem M1 mit dem vorangegangenen Testbuild geprüft.

### Erster Status-Meilenstein

Basis des ersten Vergleichs war ZephCore `dev` bei `de9471bea554b2d3278f7497d32285fa22e1e9df` mit
Zephyr `f2c2b38702dd9318c9fc724a8704dbbe71f34388`. Beide M1-Companion-Varianten
wurden mit Zephyr SDK 1.0.1 (Arm GCC 14.3.0) und den gleichen west-Modulen
gebaut. Die Vergleichswerte stammen aus den Linker-Regionen des finalen ELF.

| M1 Companion | Flash | Statischer RAM einschließlich reservierter Stacks und Heap |
| --- | ---: | ---: |
| ZephCore `dev` | 419.160 B | 221.728 B |
| Mit E-Ink-Statusseite | 419.080 B | 221.728 B |
| Differenz | −80 B | 0 B |
| Mit E-Ink-Statusseite und Auto-Update `0` | 419.048 B | 221.728 B |

Die Statusseite belegt keinen zusätzlichen Framebuffer. Die Linker-Map zeigt
den neuen Renderer und das entfallene Startlogo samt Splash-Renderer.
Vorhandene Heap- und Stackreservierungen sind in beiden Builds gleich.

Im eingerichteten west-Workspace lassen sich der Prototyp und die Variante
mit manueller Aktualisierung so bauen.

```sh
west build -b thinknode_m1 -d build-m1-status zephcore --pristine
west build -b thinknode_m1 -d build-m1-status-manual zephcore --pristine -- \
  -DCONFIG_ZEPHCORE_UI_EINK_STATUS_UPDATE_MS=0
python3 tests/run.py run --profile quick
```

133 Hosttests bestanden. Die neuen Tests prüfen die Anzeige auf 200×200
Pixeln mit 10×16-Pixel-Schrift. Sie decken Randwerte des Akkustands, den maximal
darstellbaren Zähler und die drei Funkzustände ab. Ein weiterer Test bestätigt,
dass Uhrzeit und kurzzeitige Funkaktivität dieselben Zeichenoperationen ergeben.
Die Kontrollbuilds umfassen den ThinkNode-M1-Repeater und den LilyGo-T-Echo-Companion.

Die Statusseite und die Tasten-Navigation aus Meilenstein 1 wurden auf einem
ThinkNode M1 getestet. Refreshzahl, Strom und Laufzeit bleiben Hardware-Messziele.

## Nearby

Die Seitentaste wechselt mit Einzeldruck von Status zu Nearby und mit
Doppeldruck zurück. Auf Nearby wechselt ein kurzer Druck auf die Aktionstaste
zwischen `TIME` (zuletzt gehört), `SNR (dB)` (höchster SNR zuerst), `RSSI (dB)`
(stärkstes Signal zuerst) und `KM` (nächster Repeater zuerst). Bei gleichen
Werten steht der neuere Empfang zuerst. Wenn mehr als neun Einträge vorliegen,
zeigt der Kopf die Seitennummer.
Die Aktionstaste mindestens eine Sekunde halten und loslassen blättert zur
nächsten Seite. Nach der letzten Seite folgt wieder die erste. Die Anzeige
zeigt bis zu neun Zeilen mit einer Wertespalte.
`TIME` zeigt das Empfangsalter in Sekunden, `SNR (dB)` das Signal-Rausch-Verhältnis
in dB, `RSSI (dB)` die Signalstärke in dBm und `KM` die Luftlinie in Kilometern
mit einer Nachkommastelle. Das Empfangsalter wird bei jedem
regulären Zeichnen der Seite berechnet. Unterstützte Unifont-Emojis erscheinen im Repeaternamen. Ein `~` markiert
einen gekürzten Namen.
Nearby bleibt bei ausgeschalteter Beleuchtung bedienbar.

`KM` verwendet die eingestellte oder zuletzt per GPS aktualisierte Position
des Companion und die beim Empfang bekannten Koordinaten aus dem direkten
Repeater-Advert oder der Kontaktliste. Bei fehlenden oder ungültigen
Koordinaten, mehrdeutigen oder unbekannten Hops sowie bei Ein-Byte-Hops
erscheint `-`. Diese Einträge stehen hinter den bekannten Entfernungen.
Die Berechnung verwendet die gespeicherte Position auch während einer
GPS-Schlafphase.

Nearby wertet bei jedem per Funk empfangenen Flood-Paket den letzten
Pfad-Hop aus, auch bei Transport-Floods. Das geschieht vor der Mesh-Deduplizierung.
Der letzte Hop bezeichnet das Relais, das den unmittelbar empfangenen Flood
weitergeleitet hat. Direktpfade beschreiben den weiteren Sendeweg. TRACE
verwendet ein eigenes Pfadformat. Bei einem Zero-Hop-Paket kann ein akzeptierter,
signaturgeprüfter Repeater-Advert weiterhin einen Eintrag liefern.

Wie in PocketMonitor wird ein Zwei- oder Drei-Byte-Präfix nur bei genau einem
passenden Kontakt vom Typ Repeater aufgelöst. Auch andere Kontakttypen zählen
bei der Mehrdeutigkeitsprüfung. Bei unbekannten Hops zeigt Nearby die auf dem
Funkweg vorhandenen Präfixbytes in Hex, bis zu drei Bytes. Ein-Byte-Präfixe
tragen immer ein `?`. Ist ein Name zuordenbar, erscheint zum Beispiel
`Beta (9B?)`. Zusätze wie Hash oder Trefferzahl stehen in derselben Zeile.

Die RAM-Tabelle hält bis zu 16 Einträge. Aufgelöste Zwei- und Drei-Byte-Hops
und direkte Repeater-Adverts werden anhand des vollständigen öffentlichen
Schlüssels zusammengeführt. Ein-Byte-Hops und nicht aufgelöste Hops bekommen
einen Eintrag pro Präfix. Bei voller Tabelle verdrängt ein neuer Eintrag den
ältesten. Jeder Empfang verlängert die Anzeigedauer dieses Eintrags auf
30 Sekunden ab Empfang. Die Frist verwendet die monotone Laufzeit.
SNR und RSSI stammen aus dem RX-Ringpuffer-Eintrag des jeweiligen Pakets.

Nearby wertet Empfangsdaten nur aus, solange die Seite ausgewählt ist.
Ein Einmal-Timer meldet den nächsten Ablauf auch bei Funkstille. Beim
Verlassen wird der Timer gestoppt. Beim erneuten Öffnen werden abgelaufene
Einträge vor der Anzeige entfernt. Die Seite bleibt auf dem E-Paper bei
ausgeschalteter Frontbeleuchtung aktiv.

Der Main-Thread stellt nur den sichtbaren Ausschnitt bereit. Ein geänderter
sichtbarer Inhalt aus neuen Empfängen nutzt denselben einmaligen
5-Sekunden-Auftrag wie Status (konfigurierbar mit
`CONFIG_ZEPHCORE_UI_EINK_STATUS_UPDATE_MS`). Beim Öffnen und beim Ablauf
eines Eintrags greift die normale Render-Entprellung von 200 ms. Die
Frame-Signatur verhindert einen Panel-Refresh bei gleichen
Zeichenoperationen. Der vorhandene CFB-Framebuffer und die Entghosting-Logik
gelten auch für Nearby.

### Ursprünglicher Nearby-Build

| M1 Companion | Flash | Statischer RAM |
| --- | ---: | ---: |
| Meilenstein 1 (`17a2d99`) | 419.080 B | 221.728 B |
| Mit Nearby | 420.148 B | 221.984 B |
| Nearby gegenüber Meilenstein 1 | +1.068 B | +256 B |

Vergleich aus vollständigen, frischen M1-Companion-Builds mit Zephyr SDK 1.0.1.
138 Hosttests bestanden. Die neuen Tests prüfen die Null-Hop-Kriterien,
leere Listen und Einzellisten, Scrollen und Umbruch, Namenskürzung, Darstellung
ohne Positions- und SNR-Werte sowie unveränderte Ansichten. Panel-Refreshs und
Tastengesten für Nearby wurden noch nicht auf einem ThinkNode M1 gemessen.

## ZInkCore 0.2.0

| M1 Companion | Flash | Statischer RAM |
| --- | ---: | ---: |
| Nearby mit Branding | 420.256 B | 221.984 B |
| Branding gegenüber dem Nearby-Commit | +108 B | 0 B |
| Sprint 2 gegenüber Meilenstein 1 | +1.176 B | +256 B |

Die Werte sind Linkerbelegungen einschließlich reservierter Stacks und
Heap. `ver` zeigt `ZInkCore 0.2.0 (based on ZephCore 1.18.3)` mit Build-Datum.
BLE-Apps finden den Companion weiterhin unter dem `MeshCore-`-Präfix.
Der Scan-Name beginnt mit `MeshCore-ZInkCore-`, sofern ein Knotenname vorliegt.
Lange Namen werden in der Scan-Antwort gekürzt. Der GAP-Name und der
gespeicherte Mesh-Knotenname behalten ihr bisheriges Format.

Die Abschlussprüfung umfasst die Quick-Suite mit 138 Hosttests und einen
zweiten Lauf unter ASan/UBSan. LeakSanitizer war in der Sandbox deaktiviert.
Kontrollbuilds bestanden für ThinkNode M1 Repeater, LilyGo T-Echo Companion,
Wio Tracker L1 Companion und RAK4631 Room Server. Der ergänzende XIAO
ESP32-C3 Observer-Build erreichte die Konfiguration, die lokal
`esptool >= 5.0.2` benötigt. Die Sprint-2-Firmware wurde nicht auf einem
Gerät ausgeführt.

### Nearby mit Last-Hop-Zuordnung, SNR und RSSI

| M1 Companion | Flash | Statischer RAM |
| --- | ---: | ---: |
| 0.2.0 vor Empfangsverlauf und Sortierung (`1784139`) | 420.256 B | 221.984 B |
| Nearby mit Last-Hop-Zuordnung, 30-Sekunden-Fenster und einer Wertespalte | 422.092 B | 223.648 B |
| Differenz | +1.836 B | +1.664 B |

Beide M1-Companion-Builds verwenden dieselben west-Module, Zephyr
`f2c2b38702dd9318c9fc724a8704dbbe71f34388` und Zephyr SDK 1.0.1.
Kontrollbuilds für ThinkNode M1 Repeater und LilyGo T-Echo Companion sind
abgeschlossen. 144 Hosttests bestanden regulär und unter ASan/UBSan
(LeakSanitizer deaktiviert). Die neue Anzeige wurde ohne Hardware geprüft.
