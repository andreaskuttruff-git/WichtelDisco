# WichtelDisco

<p align="center"><img src="docs/dj-glitzerzipfel.svg" alt="DJ Glitzerzipfel" width="340"></p>

Eine Mini-Disko für Wichtel: ein Holzwürfel (30 cm) mit Lichterketten, Spiegelkugel
und leuchtender Tanzfläche. Kommt jemand vorbei, startet ein Bewegungsmelder die Show:
Ein Disko-Lied läuft, und die Lichterketten blinken im Takt.

<p align="center"><img src="docs/fotos/wichteldisko.jpg" alt="Die fertige WichtelDisko: Holzwürfel mit Lichterketten, Spiegelkugeln und Tanzfläche" width="480"></p>

**Projektseite mit Videos:** https://andreaskuttruff-git.github.io/WichtelDisco/

**Video der Show im Dunkeln** (knapp 1 min, aufs Bild klicken):

<p align="center"><a href="https://andreaskuttruff-git.github.io/WichtelDisco/"><img src="docs/fotos/show.jpg" alt="WichtelDisko in Aktion: bunte Lichterketten und leuchtende Tanzfläche" width="320"></a></p>

<p align="center"><em>Das Video ist aus urheberrechtlichen Gründen ohne Ton. In echt läuft dazu natürlich Disko-Musik.</em></p>

## Ablauf

1. **Ruhe:** Die Lichterketten glimmen und atmen leise.
2. **Show:** Bewegungsmelder (oder BOOT-Taste) startet ein zufälliges Lied, nie dasselbe
   wie beim letzten Mal. Dazu wechseln alle 8 s die Lichteffekte, jeweils mit kurzem Stroboskop.
   BOOT während der Show oder Pause springt sofort zum nächsten Lied.
3. **Ende:** Die Show endet mit dem Lied (BUSY-Pin des DFPlayers), spätestens nach 2 min.
4. **Pause:** 20 s Sperrzeit, dann wieder Ruhe.

## Handy-Steuerung

Die Disko macht ein eigenes WLAN auf: **WichtelDisko**, Passwort `snorre2026`
(änderbar oben im Sketch, `WIFI_NAME` / `WIFI_PASS`). Handy damit verbinden und
im Browser **http://192.168.4.1** öffnen. Die Seite bietet:

- **Disko! / Nächstes Lied** – startet sofort ein zufälliges Lied
- **Stopp**
- **Leiser / Lauter** – höchstens 26, wird gespeichert und gilt auch nach dem Ausschalten
- **Bewegungsmelder an/aus** – zum Beispiel für eine Tanzpause. Wird gespeichert und gilt auch
  nach dem Ausstecken, also bei Bedarf wieder einschalten
- **Licht** – jeden Ring (1–4) und beide Tanzflächen einzeln an- und ausschalten,
  dazu „Alle an“, „Alle aus“ und „Automatik“ (zurück zu den Lichteffekten).
  Startet eine Show (Knopf, Bewegungsmelder oder BOOT), laufen wieder die Effekte.
- **Lied wählen** – ein Knopf für jedes Lied auf der SD-Karte

Solange das Handy mit dem Disko-WLAN verbunden ist, hat es über WLAN kein Internet.
Manche Handys fragen deshalb, ob sie verbunden bleiben sollen: mit Ja bestätigen.
Die Seite selbst steht in `webseite.h`.

<p align="center"><img src="docs/fotos/handy-seite.jpg" alt="Handy-Seite der WichtelDisko" width="300"></p>

**QR-Karte zum Ausdrucken:** [docs/qr-karte.html](docs/qr-karte.html) im Browser öffnen und
drucken (A6 quer). Der linke Code verbindet das Handy mit dem Disko-WLAN, der rechte öffnet
die Seite. Erzeugt mit `tools/qr-karte.py`.

**Zwei kleine Karten, je 5 × 5 cm:** [docs/qr-karten-5x5.pdf](docs/qr-karten-5x5.pdf) auf A4
mit 100 % („Tatsächliche Größe“) drucken und am Rand ausschneiden. Darunter sind zwei
Rückseiten mit DJ Glitzerzipfel zum Einschweißen, Rücken an Rücken. Erzeugt mit
`tools/qr-karten-klein.py`, danach die HTML-Datei im Browser als PDF speichern.

Video vom ersten Ringtest über die Handy-Seite (ohne Ton): [auf der Projektseite](https://andreaskuttruff-git.github.io/WichtelDisco/)

Im seriellen Protokoll steht, wenn sich ein Handy verbindet („Handy mit WLAN verbunden.“)
und wenn die Seite aufgerufen wird. Öffnet sich die Seite nicht: mobile Daten am Handy
ausschalten und genau `http://192.168.4.1` eintippen.

## Hardware

| Teil | Anzahl |
|---|---|
| AZ-Delivery ESP32 DevKitC V4 (ESP32-WROOM-32, 38 Pins) | 1 |
| DFPlayer Mini + microSD-Karte (FAT32) | 1 |
| Lautsprecher 8 Ω / 2 W (parallel an SPK1/SPK2) | 2 |
| PIR-Bewegungsmelder HC-SR501 | 1 |
| Micro-Lichterkette 2 m / 20 LEDs (Batteriekästchen abgeschnitten) | 6 |
| MOSFET 2N7000 | 6 |
| Widerstände 47 Ω / 220 Ω / 10 kΩ | je 6 |
| Widerstand 1 kΩ | 3 |
| Elko 100 µF (Puffer am DFPlayer) | 1 |
| Diode 1N4007 (DFPlayer-Versorgung) | 1 |
| Netzteil 5 V / 2 A | 1 |
| Mini-Spiegelkugel (nur aufgehängt) | 1 |

## Schaltplan

![Schaltplan Übersicht](docs/schaltplan-uebersicht.svg)

![Ein Lichterketten-Kanal](docs/schaltplan-kanal.svg)

### Treiberplatine

Sechs Kanaltreiber (je 2N7000, 220 Ω, 10 kΩ, 47 Ω) auf Lochraster.
Oben die 2 × 6 Stiftleiste für die steckbaren Lichterketten, links die
Steckleiste zum ESP32 (Flachbandkabel):

| Reihe | Signal |
|---|---|
| H | +5 V |
| dazwischen | die sechs Steuerleitungen (GPIO 25, 26, 27, 32, 33, 23) |
| P | GND |

Der Stecker ist kodiert (ein Pfosten gezogen, Buchse blind gesteckt),
damit man ihn nicht verdreht aufsteckt.

![Treiberplatine bestückt](docs/fotos/treiber-bestueckt.jpg)

Lötseite (gespiegelt): oben die +5-V-Schiene, unten der Massedraht.

![Treiberplatine Lötseite](docs/fotos/treiber-loetseite.jpg)

### Platine (Entwurf)

> ⚠️ **Noch nicht umgesetzt und geprüft.** Das Layout wurde nur am Rechner kontrolliert,
> die Platine ist bisher weder gefertigt noch aufgebaut oder getestet. Nachbau auf eigenes Risiko.

Zweiseitige Platine, 100 × 65 mm, für ESP32, DFPlayer Mini, alle sechs Treiberstufen,
Bewegungsmelder und zwei Lautsprecher. Die Pinbelegung ist dieselbe wie beim Lochraster-Aufbau.

![Bestückungsplan der Platine, noch nicht umgesetzt und geprüft](platine/platine-vorschau.png)

- [platine-druckvorlage.pdf](platine/platine-druckvorlage.pdf): Bestückungsplan, Stückliste und Papier-Anprobe 1:1
- [wichteldisko-gerber.zip](platine/wichteldisko-gerber.zip): Gerber- und Bohrdaten für den Hersteller (z. B. JLCPCB, PCBWay)
- [wichteldisko-aisler.zip](platine/wichteldisko-aisler.zip): dieselben Daten mit den Dateinamen und Bohrdaten, die Aisler verlangt
- `platine/layout.py` und `platine/erzeugen.py`: erzeugen diese Dateien
  (`pip install numpy shapely matplotlib`, dann `python erzeugen.py`)

Vor dem Bestellen Seite 2 der PDF auf 100 % drucken und die Module durchstecken. Für den ESP32 gibt
es rechts zwei Lochreihen (22,86 und 25,4 mm Reihenabstand), bestückt wird nur die passende.
Stecker J1 hat von oben die Reihenfolge 6, 4, 5, 1, 2, 3 (außen +5 V, innen Minus).

### Einbau im Sockel

Die Tanzfläche lässt sich hochklappen, darunter sitzt die Elektronik auf der Bodenplatte.
Von links nach rechts: Treiberplatine, ESP32 und DFPlayer Mini mit SD-Karte. Die
gelb-grünen Leitungen führen zu den beiden Lichterketten in der Tanzfläche. Den Strom
liefert das USB-Kabel am ESP32, eine Schlaufe mit Kabelbinder dient als Zugentlastung.

<p align="center"><img src="docs/fotos/einbau-sockel.jpg" alt="Hochgeklappte Tanzfläche mit Elektronik auf der Bodenplatte" width="420"></p>

Der ESP32 auf seiner Trägerplatine: links das Flachbandkabel zur Treiberplatine und der
Stecker mit GPIO 13 (Bewegungsmelder), rechts die drei 1-kΩ-Widerstände zum DFPlayer.

<p align="center"><img src="docs/fotos/einbau-esp32.jpg" alt="ESP32 auf der Trägerplatine mit Steckverbindern" width="480"></p>

Alle drei Platinen von der Seite, vorne der DFPlayer Mini mit SD-Karte:

<p align="center"><img src="docs/fotos/einbau-platinen.jpg" alt="DFPlayer, ESP32 und Treiberplatine im Sockel" width="480"></p>

## Pinbelegung

| Funktion | GPIO |
|---|---|
| Gerüst, Ring 1 (Kette 1) | 25 |
| Gerüst, Ring 2 (Kette 2) | 26 |
| Gerüst, Ring 3 (Kette 3) | 27 |
| Gerüst, Ring 4 (Kette 4) | 32 |
| Tanzfläche links (Kette 5) | 33 |
| Tanzfläche rechts (Kette 6) | 23 |
| DFPlayer TX → ESP32 RX2 (über 1 kΩ) | 16 |
| ESP32 TX2 → DFPlayer RX (über 1 kΩ) | 17 |
| DFPlayer BUSY (über 1 kΩ) | 19 |
| PIR OUT | 13 |
| Test-Taste (BOOT) | 0 |

### DFPlayer Mini

VCC über eine Diode 1N4007 an 5V (Ring zum DFPlayer), das ergibt etwa 4 V.
An 3V3 bricht die Spannung beim Abspielen ein, dann antwortet der DFPlayer nicht und der
USB-Chip des ESP32-Boards hängt sich auf. An vollen 5 V wird der DFPlayer spürbar warm. Die 1-kΩ-Widerstände in TX,
RX und BUSY schützen die 3,3-V-Eingänge des ESP32. Einen Elko 100 µF direkt an
VCC und GND des DFPlayers stecken (Minus an GND): Er puffert die Stromspitzen des
Lautsprecher-Verstärkers, sonst kann es knacken oder der ESP32 neu starten.
Lautstärke: Startwert `VOLUME` im Sketch (0–30, eingestellt 26). Am Handy geänderte Lautstärke wird gespeichert und gilt danach. Höchstwert `MAX_VOLUME` = 26, lauter geht es auch per Handy nicht.

| Pin am DFPlayer | Verbunden mit |
|---|---|
| VCC | 5V über Diode 1N4007 (Ring zum DFPlayer) |
| GND | GND |
| RX | GPIO 17 über 1 kΩ |
| TX | GPIO 16 über 1 kΩ |
| BUSY | GPIO 19 über 1 kΩ (LOW = Lied läuft) |
| SPK_1 / SPK_2 | Lautsprecher 8 Ω |

Alle anderen Pins bleiben frei. Test ohne ESP32: IO_2 kurz mit GND verbinden, dann spielt
der Player das nächste Lied.

### Bewegungsmelder HC-SR501

| Am Modul | Verbindung / Einstellung |
|---|---|
| Power (4,5–20 V) | 5V |
| Digital OUT | GPIO 13 |
| Ground | GND |
| Delay Time Adjust | Minimum (ca. 3 s) |
| Sensitivity Adjust | fast Maximum (ca. 7 m), danach ein Stück zurückgedreht |

Nach dem Einschalten braucht der Sensor bis zu 1 min Aufwärmzeit, so lange ignoriert ihn der
Sketch. Er reagiert am besten auf Bewegungen quer zum Sensor und sieht nicht durch Glas.

## Kettenführung am Würfel

![Kettenführung](docs/kettenfuehrung.svg)

Ecken: VL/VR = vorne links/rechts, HL/HR = hinten links/rechts, u = unten, o = oben.
Jede Gerüst-Kette läuft als Ring über 6 Kanten (180 cm), jede der 12 Kanten trägt genau
zwei Ketten. Die beiden Ketten einer Kante versetzt legen (LEDs abwechselnd) und leicht verdrillen.

| Kette | Weg |
|---|---|
| 1 | VLu → VRu → hoch → HRo → HLo → runter → VLu |
| 2 | HRu → HLu → hoch → VLo → VRo → runter → HRu |
| 3 | VRu → HRu → hoch → HLo → VLo → runter → VRu |
| 4 | HLu → VLu → hoch → VRo → HRo → runter → HLu |
| 5 | Tanzfläche links: 6 Reihen von vorn nach hinten, Schlangenlinie |
| 6 | Tanzfläche rechts: 6 Reihen von vorn nach hinten, Schlangenlinie |

![Tanzfläche](docs/tanzflaeche.svg)

Die Reihen liegen etwa 2,5 cm auseinander, so passen die 2 m einer Kette genau auf eine
Bodenhälfte (15 × 30 cm). Darunter ein weißer Untergrund (Papier oder Alufolie), darüber
Butterbrotpapier zum Streuen und die transparente Platte.

## Lichteffekte

1. **Karussell:** Ringe 1, 3, 2, 4 nacheinander, das Licht kreist um den Würfel
2. **Puls:** alles blitzt im Takt
3. **Wechselblinker:** Ringe 1+2 gegen 3+4
4. **Sprung:** Tanzfläche → Ringe 1+2 → Ringe 3+4 → alles
5. **Welle:** weiches Wogen durch alle 6 Ketten
6. **Funkeln:** zufällige Kette blitzt
7. **Bass-Boden:** Tanzfläche hämmert, Gerüst atmet

## Musik

Die MP3s liegen auf der SD-Karte als `/mp3/0001.mp3`, `/mp3/0002.mp3` … (nicht im Repository).
Jedes Lied ist auf 75 s gekürzt, ein- und ausgeblendet und in der Lautstärke angeglichen
(mono, 128 kbps). Die Anzahl der Lieder meldet der
DFPlayer beim Einschalten, neue Lieder also einfach fortlaufend nummeriert auf die Karte
kopieren (bis `0099.mp3`, ohne Lücken) und die Disko neu einschalten. Meldet der Player
nichts, gelten die ersten 13 (`FALLBACK_TRACKS` im Sketch). Er zählt alle MP3s auf der
Karte, deshalb gehören dort keine anderen MP3s hin.

## Bauen und Flashen

Mit [PlatformIO](https://platformio.org/):

```
pio run              # kompilieren
pio run -t upload    # auf den ESP32 flashen
pio device monitor   # serielle Ausgabe (115200 Baud)
```

Klappt das Flashen nicht („Timed out waiting for packet header“): BOOT-Taste halten,
sobald „Connecting…“ erscheint, oder dauerhaft einen 10-µF-Elko zwischen EN und GND.

Alternativ geht auch die Arduino IDE (Board „ESP32 Dev Module“, esp32-Paket 3.x,
Bibliothek DFRobotDFPlayerMini).

## Test-Sketch Bewegungsmelder

`tests/pir-test/` liest nur den Bewegungsmelder an GPIO 13 aus: Eine LED an GPIO 2
(mit 220 Ω gegen GND) leuchtet, solange er „Bewegung“ meldet, und jede Änderung
erscheint im seriellen Monitor. Flashen im Ordner `tests/pir-test` mit
`pio run -t upload`; danach im Hauptordner die Disko wieder aufspielen.

Zum Einstellen der Empfindlichkeit (Sx-Poti) zeigt `tests/pir-test/pir-anzeige.py`
den Zustand groß am Bildschirm (grün = Bewegung, grau = ruhig) und piept bei jeder
Auslösung, so hört man auch von der Tür aus, ab wo der Sensor reagiert:
`python tests/pir-test/pir-anzeige.py COM4` (braucht `pyserial`, der Test-Sketch muss laufen).

## Kanaltest Treiberplatine

`tests/kanal-test/` schaltet die sechs Ketten nacheinander einzeln ein (je 3 s),
danach alle zusammen. Das serielle Protokoll (115200 Baud) sagt, welche Kette
gerade leuchten sollte. Flashen mit `pio run -t upload` in diesem Ordner,
danach im Hauptordner die Disko wieder aufspielen.
