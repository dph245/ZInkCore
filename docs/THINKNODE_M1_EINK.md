# ThinkNode M1 E-Ink – ZInkCore

ZInkCore ergänzt den Companion um eine native Startseite für das
200×200-Display. Sie zeigt den Akkustand, die Funkbereitschaft einschließlich
aktivierter RX-Duty-Cycle-Konfiguration und die Anzahl der Nachrichten in der
Offline-Warteschlange für die App. Der Nachrichtenzähler kommt aus ZephCore und
beschreibt den aktuellen Warteschlangenbestand.

## Bedienung

- Die Seitentaste an P1.10 wechselt mit einfachem Druck zur nächsten und mit
  Doppeldruck zur vorherigen Seite. Der bestehende Multi-Tap-Filter nutzt ein
  Fenster von 400 ms.
- Die Aktionstaste an P1.07 aktualisiert die Statusseite. Beide Tasten sind auf
  der Statusseite auch bei ausgeschalteter Beleuchtung direkt bedienbar. Auf
  den übrigen Seiten gelten die vorhandenen Aktionen.
- Den Buzzer schaltet man auf der vorhandenen Seite `Buzzer` mit der
  Aktionstaste oder über die Companion-CLI mit `set buzzer on` und
  `set buzzer off`. Die vorhandene Einstellung wird gespeichert.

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
Timeout von 10 Sekunden und die vorhandene Entghosting-Logik bleiben aktiv.
Die UI fügt keine periodischen Wakeups oder Speicherallokationen beim
Paketempfang hinzu.

`CONFIG_ZEPHCORE_UI_EINK_STATUS_UPDATE_MS` bestimmt die Zeit zum Bündeln von
automatischen Aktualisierungen beim Build. Standard sind 5.000 ms. Mit `0`
warten die Werte auf den nächsten anderweitig ausgelösten Refresh.
ZephCores vorhandener Vollrefresh-Abstand ist separat über
`CONFIG_ZEPHCORE_DISPLAY_EPD_FULL_REFRESH_INTERVAL` konfigurierbar.

## Build und Messung

Basis ist ZephCore `dev` bei `de9471bea554b2d3278f7497d32285fa22e1e9df` mit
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

## Sprint 2: Nearby

Die Seitentaste wechselt mit Einzeldruck von Status zu Nearby und mit
Doppeldruck zurück. Auf Nearby liest ein kurzer Druck auf die Aktionstaste
die gespeicherten Empfangsdaten erneut. Ab einer Sekunde Haltedauer rückt
die Auswahl beim Loslassen um einen Eintrag vor. Die Anzeige zeigt bis zu
neun Namen, wechselt am Ende des Ausschnitts zur nächsten Gruppe und springt
nach dem letzten Eintrag zum ersten zurück. Die Reihenfolge folgt den Slots
der vorhandenen Tabelle. Die Auswahl ist eine Zeilenposition und kann sich
bei ersetzten Einträgen auf einen anderen Namen beziehen. Nearby bleibt bei
ausgeschalteter Beleuchtung bedienbar.

Die Quelle ist die RAM-Tabelle `_advert_paths` im Companion. Sie hält pro
7-Byte-Schlüsselpräfix den zuletzt akzeptierten Advert-Pfad, den Namen und den
lokalen Empfangszeitstempel `recv_timestamp`. Die Nearby-Kennzeichnung wird
nur für einen signaturgeprüften Repeater-Advert gesetzt, der per Funk mit
null Pfad-Hops empfangen wurde. Das umfasst reguläre Zero-Hop-Adverts und
Flood-Adverts mit null Hops. Geteilte Adverts im Transport-Direct-Format,
Transport-Floods mit `{0,0}` und lokale Kontaktimporte zählen nicht. Ein
später akzeptierter Advert über einen Relay-Pfad entfernt die Kennzeichnung.

`ContactInfo::last_advert_timestamp` ist der vom Sender signierte Zeitstempel.
`lastmod` dient der Kontaktsynchronisation und kann sich beim Import oder
Bearbeiten ändern. `out_path_len` beschreibt den gespeicherten Sendeweg. Die
Nearby-Liste verwendet keines dieser Felder als Nachweis für direkten Empfang.

Die Tabelle ist auf standardmäßig 16 Adverts aller Knotentypen begrenzt und
wird beim Neustart geleert. Kontakte können in Nearby erscheinen, ohne in der
Kontaktliste gespeichert zu sein. Die Firmware dedupliziert Adverts vor dem
Eintrag in die Tabelle. Ein zuerst akzeptierter Relay-Pfad kann deshalb eine
spätere Kopie desselben Adverts verdrängen. Nearby zeigt beobachteten
Direktempfang nach MeshCore-Advert-Konvention und verwendet kein zusätzliches
Ablaufintervall. Rückweg und aktuelle Erreichbarkeit sind aus den Daten nicht
ableitbar. Die Routenmetadaten selbst sind nicht Teil der Advert-Signatur.

Die Tabelle hält weder eine gültigkeitsmarkierte Position dieses Adverts noch
einen sicher dem Eintrag zugeordneten SNR-Wert vor. Kontaktkoordinaten können
aus einem älteren Advert oder einem Import stammen. Der Radioadapter führt
SNR als letzte Empfangsmetrik, die sowohl im RX-Callback als auch beim
Auslesen der RX-Warteschlange aktualisiert wird. Die Anzeige bleibt deshalb
bei Name, Anzahl und Auswahl.

Der Main-Thread stellt nur den sichtbaren Ausschnitt bereit. Ein geänderter
sichtbarer Inhalt nutzt denselben einmaligen 5-Sekunden-Auftrag wie Status
(konfigurierbar mit `CONFIG_ZEPHCORE_UI_EINK_STATUS_UPDATE_MS`). Unveränderte
Ausschnitte lösen keinen automatischen Renderauftrag aus. Bei manueller
Aktualisierung verhindert die vorhandene Frame-Signatur einen Refresh bei
gleichen Zeichenoperationen. Der vorhandene CFB-Framebuffer und die
Entghosting-Logik gelten auch für Nearby.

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
