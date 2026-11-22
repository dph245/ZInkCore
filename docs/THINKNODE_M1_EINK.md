# ThinkNode M1 E-Ink – Statusprototyp

Der Prototyp ergänzt den ZephCore-Companion um eine native Startseite für das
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

Darstellung und Tastengesten auf dem Gerät, tatsächliche Refreshzahl, Strom
und Laufzeit wurden noch nicht am ThinkNode M1 gemessen. Das Ziel von ungefähr
fünf Tagen bleibt ein Hardware-Messziel. Nearby und die Detailseite folgen
als eigene Etappen.
