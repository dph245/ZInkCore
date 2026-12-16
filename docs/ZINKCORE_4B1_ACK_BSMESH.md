# 4b.1 · DM über rund zwei Meter und ACK im bsmesh am 16.12.2026

**Praxistest im Alltagsbetrieb, Teilnachweis.** OnAir zeigt ein eigenständiges
geflutetes ACK über mehrere Pfade bis mindestens vier Hops. Die Zuordnung zur
DM und der Auslöser des Floods bleiben offen. Kein gezielt erzeugter Verlust.
[Abnahmeplan und Soll-Builds](ZINKCORE_4B1_M1.md). Die tatsächlich installierten
Images und die PocketMonitor-Version sind für diesen Vorfall nicht belegt.

## Beobachtungen des Nutzers

Eine DM vom ThinkNode M1 (`28`, mit PocketMonitor verbunden) zum T1000-E
(`ac`, ohne verbundenen PocketMonitor). PocketMonitor zeigte zwei Versuche
bei drei konfigurierten DIRECT- und drei FLOOD-Versuchen. Am T1000-E waren
zwei vollständige Tonfolgen im Abstand einiger Sekunden hörbar. Das spricht
für zweimalige Zustellung an die Benachrichtigungslogik. Ob die App zwei
Einträge anzeigte oder der erste ACK gesendet wurde, ist unbekannt.

## OnAir-Belege

Vom Nutzer übermittelte Rohframes. Zeiten aus „Lokal empfangen“ in UTC,
keine Sendezeiten. Observer Nord-Ost (6F33A9), außer #27010 Ost (747400).
Die Empfangsauswahl deckt nur einen Teil des Netzes ab.

| ID | UTC | dBm | SNR dB | Raw (Hex) |
| --- | --- | ---: | ---: | --- |
| #26993 | 17:46:58.746173 | -117 | 0.5 | `0CE0620000817773001AEF8012003E` |
| #26995 | 17:46:59.042027 | -113 | -1 | `0CE062000082747400306FA01AEF8012003E` |
| #26998 | 17:46:59.489191 | -101 | 10.2 | `0CE062000082777300BF92B91AEF8012003E` |
| #27002 | 17:47:00.307034 | -107 | 6 | `0CE062000083747400306FA041B6671AEF8012003E` |
| #27010 | 17:47:01.289038 | -39 | 12 | `2280AC28B102036877CB999620E446D214E8FC91220A` |
| #27013 | 17:47:01.980064 | -103 | 9.2 | `0CE062000084747400306FA041B667B317AC1AEF8012003E` |
| #27018 | 17:47:04.845674 | -121 | -4.2 | `0CE0620000837474008DBC814C22D11AEF8012003E` |

Sechs TC_FLOOD ACKs (`0x0C`) mit Transportbytes `e0620000` (OnAir-Scope
`bsmesh`) und identischer Payload `1aef8012003e`. ACK-Hash in Drahtreihenfolge
`1aef8012`, Little Endian `0x1280ef1a`, Zusatzbytes `003e`. Keine sichtbaren
Endgeräteadressen. Die Beobachtungen passen zu Kopien eines Floods.
Die längsten beobachteten Pfade je Zweig nach OnAir-Zuordnung sind

- Rodeland → Mitte (#26993, #26998)
- Ost → RoteSchanze → Brocken1 → Brocken3 (#26995, #27002, #27013)
- Ost → TjülüTjülü → Falkenhorst (#27018)

Acht verschiedene 3-Byte-Hop-Präfixe. Die Pfade belegen weder den Empfang
am M1 über den Brocken noch die Gesamtzahl der Aussendungen.

#27010 ist ein DIRECT PATH (`0x22`) mit leerem Restpfad (`0x80`),
Absenderpräfix `28`, Zielpräfix `ac` (mehrdeutig), MAC ungeprüft.
Die ein Byte langen Präfixe erlauben keine eindeutige Identifikation.
Zurückgemeldeter Pfad und mögliche Zusatzdaten sind verschlüsselt.

## Arbeitshypothese zum Integrationsstand 3a5ea8c

1. Der M1 bekommt rechtzeitig keine passende Bestätigung und wiederholt
   DIRECT. Die App-Einstellung stützt diese Annahme. Beide DM-Frames fehlen.
2. Der T1000-E erkennt denselben Absender und Nachrichtenzeitstempel.
   [BaseChatMesh.cpp](../zephcore/helpers/BaseChatMesh.cpp#L276) ruft die
   Nachrichtenverarbeitung vor der [Wiederholungserkennung](../zephcore/app/CompanionMesh.cpp#L862)
   auf und sendet bei wiederholter DIRECT-DM ein eigenständiges FLOOD ACK.
   Eine FLOOD-DM würde dagegen einen FLOOD PATH mit ACK auslösen.
3. Bei passendem FLOOD ACK und bekanntem Rückweg plant der M1 einen
   [DIRECT PATH nach 3000 ms](../zephcore/helpers/BaseChatMesh.cpp#L417).
   Zwischen #26993 und #27010 liegen 2,542865 s. #26993 hat schon einen
   Hop. Zwei Observer und der unbekannte Empfangszeitpunkt am M1 erlauben
   keine Messung des Timers aus dieser Differenz.

Auch beim ersten Empfang kann [ein unbekannter Rückweg](../zephcore/helpers/BaseChatMesh.cpp#L53)
ein FLOOD ACK auslösen. Ein [FLOOD PATH](../zephcore/src/Mesh.cpp#L242)
kann seinerseits nach 500 ms einen DIRECT PATH auslösen. Fremdverkehr ist
möglich. Für eine belastbare Zuordnung beide DIRECT-Versuche, den erwarteten
ACK-Hash aus dem Senderprotokoll und möglichst ein früheres DIRECT ACK mit
demselben Vierbyte-Hash abgleichen. Ein fehlender Observer-Treffer beweist
keinen Funkverlust. Ursache des erneuten Versuchs offen.

## Referenz für MeshCoreDigitalTwin

Empfehlung für eine spätere Simulation mit zeitlich passender Topologie,
Scope, Funkparametern, Hintergrundlast und Observer-Abdeckung. Zunächst die
beobachteten Pfade, Paketlängen (15–24 Byte) und das ACK-Empfangsfenster
von 6,099501 s am Observer Nord-Ost vergleichen. Fehlende Beobachtungen als
unbekannt behandeln. Bei Kalibrierung an diesem Fall weitere Fälle für
eine unabhängige Validierung verwenden.

Der Nutzer vermutet eine Ausbreitung im gesamten bsmesh über 50–60 Repeater.
Das ist eine Szenarioannahme. Tatsächliche Reichweite, Kollisionen und
kumulierte Airtime sind unbekannt. Pro Szenario eindeutige Weiterleiter,
Aussendungen, summierte Sendezeit, lokale Kanalbelegung und Zeit bis zur
Bestätigung getrennt auswerten. Bei identischen Randbedingungen den heutigen
Fallback mit späterem Flood und hypothetischen Hop-Grenzen vergleichen.
Keine Simulation durchgeführt und keine Änderung des Protokolls beschlossen.
