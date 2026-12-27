# WichtelDisko, Strip-Variante

> ⚠️ **Entwurf, noch nicht aufgebaut und getestet.** Das Programm lässt sich übersetzen,
> lief aber noch nicht auf echter Hardware. Nachbau auf eigenes Risiko.

Eigenständige Variante der [WichtelDisco](../README.md): Statt sechs Lichterketten mit
Treiberstufen leuchtet ein **WS2812B-Strip**, bei dem jede LED einzeln jede Farbe annehmen kann.
Musik (DFPlayer Mini), Bewegungsmelder und Handy-Steuerung funktionieren wie bei der ersten Disko.
Das Projekt im Hauptordner bleibt davon unberührt.

## Teile

| Teil | Anzahl |
|---|---|
| ESP32 DevKitC V4 (ESP32-WROOM-32) | 1 |
| WS2812B-Strip 5 V, 30 LEDs/m, 2 m (IP30, nicht wasserdicht) | 1 |
| DFPlayer Mini + microSD-Karte (FAT32) | 1 |
| Lautsprecher 8 Ω / 2 W (parallel an SPK_1/SPK_2) | 2 |
| Bewegungsmelder HC-SR501 | 1 |
| USB-C-Einbaubuchse mit 5 Drähten (V, D+, D−, CC, G) | 1 |
| Widerstand 5,1 kΩ (an CC, falls nicht eingebaut) | 1 |
| kurzes USB-**Datenkabel** zum Abschneiden, Stecker passend zum ESP32 | 1 |
| Steckverbinder 3-polig, mindestens 2 A (z. B. JST-SM, am Strip oft schon dran) | 1 |
| USB-C-Netzteil 5 V / 3 A mit C-auf-C-Kabel (mit weniger Licht auch USB-A, 5 V / 2 A) | 1 |
| Diode 1N5401, 3 A (eine für den Strip, eine für den DFPlayer) | 2 |
| *optional:* selbstrückstellende Sicherung (PTC), Haltestrom 1,6 A, z. B. RXEF160 | 1 |
| Widerstand 330 Ω | 1 |
| Widerstand 10 kΩ (CC-Messung und Tonmessung) | 2 |
| Widerstand 100 kΩ (Tonmessung) | 2 |
| Kondensator 1 µF und 100 nF, Keramik oder Folie (Tonmessung) | je 1 |
| **Optional:** Mikrofonmodul MAX9814, Widerstand 10 kΩ, Kondensator 100 nF (Musik von außen) | je 1 |
| Widerstand 1 kΩ | 3 |
| Elko 1000 µF, mindestens 10 V, höchstens 10 mm Durchmesser (am Strip) | 1 |
| Elko 100 µF (am DFPlayer) | 1 |

## Schaltplan

![Schaltplan](schaltplan.svg)

Die Buchse außen am Gehäuse dient für **Strom und Aufspielen**. Ihre Datenleitungen führen über ein
abgeschnittenes USB-Kabel in die USB-Buchse des ESP32. Der Strom für Strip und DFPlayer zweigt
vorher ab und fließt nicht durch den ESP32.

**USB-C-Buchse**

| Draht der Buchse | Nach |
|---|---|
| **V** (rot) | 1. roter Draht des USB-Kabels zum ESP32<br>2. über die Sicherung (optional) und 1N5401 an **+5V** des Strips<br>3. über 1N5401 an VCC des DFPlayers |
| **G** (schwarz) | schwarzer Draht des USB-Kabels, dazu GND von Strip, DFPlayer und Bewegungsmelder |
| **D+** (blau) | **grüner** Draht des USB-Kabels |
| **D−** (weiß) | weißer Draht des USB-Kabels |
| **CC** (grün) | 1. über 5,1 kΩ an G<br>2. über 10 kΩ an GPIO 34 des ESP32 |

> ⚠️ **Grün ist nicht gleich Grün:** Im USB-Kabel ist Grün üblicherweise D+, an der Buchse dagegen CC.
> Die Farben können abweichen, deshalb vor dem Löten jeden Draht durchmessen.

**ESP32**

| Pin | Nach |
|---|---|
| GPIO 25 | über 330 Ω an **DIN** des Strips |
| GPIO 17 | über 1 kΩ an RX des DFPlayers |
| GPIO 16 | über 1 kΩ an TX des DFPlayers |
| GPIO 19 | über 1 kΩ an BUSY des DFPlayers |
| GPIO 13 | OUT des HC-SR501 |
| GPIO 34 | über 10 kΩ an CC der Buchse |
| GPIO 39 (Aufschrift „VN“) | Tonmessung, siehe unten |
| GPIO 36 (Aufschrift „VP“) | Mikrofon (optional), siehe unten |
| 5V | VCC des HC-SR501 |

- **Dioden:** Der Ring zeigt immer zum Verbraucher, also weg von der Buchse. Die Drähte der 1N5401 sind
  etwa 1,3 mm dick und passen nicht ins Steckbrett, auf Lochraster die Löcher etwas aufbohren.
- **5,1 kΩ an CC:** Ohne ihn liefert ein USB-C-Netzteil an einem C-auf-C-Kabel keine Spannung. Vorher
  zwischen CC und G messen: Sind es schon etwa 5,1 kΩ, ist er eingebaut. Weil nur ein CC-Draht
  herausgeführt ist, geht ein C-auf-C-Kabel eventuell nur in einer Steckrichtung. Mit A-auf-C-Kabel
  spielt CC keine Rolle.
- **D+ und D−** unter 20 cm halten und miteinander verdrillen.
- **Elko 1000 µF** nah am Strip zwischen +5V und GND, **100 µF** direkt am DFPlayer. Minus jeweils an GND.
- **Diode am Strip:** Er läuft dadurch mit etwa 4,2 V und erkennt das 3,3-V-Signal des ESP32 in der
  Regel ohne Pegelwandler. Flackert er trotzdem, einen 74AHCT125 in die Datenleitung setzen.
- **Strom:** Das Programm begrenzt den Strip rechnerisch auf höchstens 1200 mA, je nach Versorgung auch weniger. Die Diode
  1N5401 verträgt 3 A und hat damit reichlich Reserve. ESP32 und DFPlayer brauchen in
  Spitzen bis zu 1 A zusätzlich, zusammen also bis zu 2,2 A. Höher sollte der Wert nicht liegen.
- **Sicherung (optional, empfohlen):** Eine PTC mit 1,6 A Haltestrom in der Plusleitung zum Strip, vor der
  Diode. Sie schützt Drähte und Lötstellen bei einem Kurzschluss im Strip. Nach dem Auslösen das Netzteil
  abziehen, Fehler beheben und abkühlen lassen. Sie wird dabei heiß, also Abstand zu Papier und Watte
  halten. Alternativ eine Glassicherung 2 A träge mit Halter. Ohne Sicherung V direkt mit der Diode verbinden.
- **Steckverbinder** in den drei Leitungen zum Strip (+5V, DIN, GND), damit er sich abziehen lässt.
  Nur stromlos stecken und abziehen. Der Elko sitzt direkt davor auf der Seite des ESP32.
- **Leitungen** zum Strip etwa 0,5 mm², nicht über den ESP32 führen.

### Tonmessung

Damit das Licht der Musik folgt, misst der ESP32 den Ton am Pin **DAC_L** des DFPlayers mit:

- DAC_L → 10 kΩ → 1 µF → GPIO 39 (VN)
- GPIO 39 → 100 kΩ → 3V3 und GPIO 39 → 100 kΩ → GND (legt den Ruhewert in die Mitte)
- GPIO 39 → 100 nF → GND (lässt nur den Bass durch)

Die Lautsprecher bleiben an SPK_1 und SPK_2. Den Ton **nicht** dort abgreifen, das ist ein
Brückenausgang. Leitungen kurz halten und nicht neben die Strip-Leitungen legen.
Ohne diese Bauteile läuft das Licht im festen Takt.

### Mikrofon (optional)

Damit läuft die Lichtshow auch zu Musik aus einer anderen Quelle, zum Beispiel einem MP3-Player mit Box:

- VDD des MAX9814 → 3V3 des ESP32 (nicht 5 V), GND → GND
- OUT → 10 kΩ → GPIO 36 (VP), dazu GPIO 36 → 100 nF → GND
- GAIN und AR bleiben frei

Die Öffnung des Mikrofons zeigt aus dem Gehäuse. Die Reihenfolge der Anschlüsse ist je nach Modul verschieden,
deshalb nach der Aufschrift verdrahten.

### Platine (Entwurf)

> ⚠️ **Noch nicht umgesetzt und geprüft.** Das Layout wurde nur am Rechner kontrolliert,
> die Platine ist bisher weder gefertigt noch aufgebaut oder getestet. Nachbau auf eigenes Risiko.

Zweiseitige Platine, 87,3 × 65 mm, für alle Bauteile aus dem Schaltplan.

![Bestückungsplan der Strip-Platine, noch nicht umgesetzt und geprüft](platine/platine-vorschau.png)

- [platine-druckvorlage.pdf](platine/platine-druckvorlage.pdf): Bestückungsplan, Stückliste und Papier-Anprobe 1:1
- [wichteldisko-strip-gerber.zip](platine/wichteldisko-strip-gerber.zip): Daten für z. B. JLCPCB, PCBWay
- [wichteldisko-strip-aisler.zip](platine/wichteldisko-strip-aisler.zip): dieselben Daten für Aisler
- `platine/layout.py` und `platine/erzeugen.py`: erzeugen diese Dateien

| Platz | Bedeutung |
|---|---|
| **F1 (optional)** | Sicherung PTC 1,6 A. **Ohne Sicherung eine Drahtbrücke einlöten** (mindestens 0,5 mm²), sonst bekommt der Strip keinen Strom. |
| J5 | die fünf Drähte der USB-C-Buchse |
| J6 | abgeschnittenes USB-Kabel, der Stecker kommt in den ESP32 |
| J1 | 3-poliger Steckverbinder zum Strip |
| J2 | Bewegungsmelder. Reihenfolge G, OUT, 5V beachten |
| J3, J4 | Lautsprecher |
| C1, C2 | Elkos 100 µF und 1000 µF. Stehende (radiale) Bauform: + und – nebeneinander einstecken. Liegende (axiale) Bauform stehend einbauen: Plus nach unten ins Loch **+**, den Minus-Draht oben umbiegen und außen am Elko herunter ins Loch **– ax** (C1) oder **– axial** (C2) führen. Das andere Minus-Loch bleibt frei. C1 höchstens 8 mm, C2 höchstens 10 mm Durchmesser. |
| C3, C4, C5 | Je drei Löcher für verschiedene Bauformen. Ein Draht kommt immer ins einzelne Signal-Loch (C3 links, C4 und C5 rechts), der andere in eines der beiden übrigen (diese zwei sind miteinander verbunden). Abstände: C4 und C5 2,5 oder 5 mm, C3 5 oder 10 mm. Axiale C4 und C5 stehend einbauen, einen axialen C3 flach hinlegen (höchstens 5 mm dick), weil darüber der DFPlayer sitzt. |
| R7–R9, C3, C4 | Tonmessung. R7 und C3 (höchstens 7 mm hoch) liegen unter dem DFPlayer, deshalb zuerst einlöten und den DFPlayer auf Buchsenleisten setzen. |
| J7, R10, C5 | Optionales Mikrofon. Reihenfolge an J7: 3V3, G, OUT. Ohne Mikrofon alle drei weglassen. |
| R2 | 5,1 kΩ, weglassen, wenn er in der Buchse schon eingebaut ist |

Für J5 und J1 die Drähte am besten direkt einlöten und mit Kabelbinder entlasten. Vor dem Bestellen
Seite 2 der PDF auf 100 % drucken und alle Bauteile durchstecken. Für den ESP32 gibt es rechts zwei
Lochreihen (22,86 und 25,4 mm Reihenabstand), bestückt wird nur die passende.

### PC oder Netzteil?

Über den CC-Draht teilt die Gegenseite mit, wie viel Strom sie liefern darf. Der ESP32 misst dort die
Spannung und stellt den Strip danach ein (Grenzen in `versorgung.h`):

| Spannung an CC | Erlaubt | Strip |
|---|---|---|
| etwa 0,4 V | normaler USB-Anschluss, meist PC | gedrosselt auf 150 mA (`KLEIN_STROM`) |
| etwa 0,9 V | 1,5 A | gedrosselt auf 150 mA |
| etwa 1,7 V | 3 A | volles Licht, höchstens 1200 mA (`MAX_STROM`) |

Von den 150 mA brauchen 60 LEDs etwa 60 mA schon im dunklen Zustand, der Rest ist Licht.
Nach dem Einschalten ist der Strip immer erst gedrosselt, ein 3-A-Netzteil erkennt er nach etwa 1 s.

**Das geht nur mit USB-C-Netzteil und C-auf-C-Kabel.** An einem A-auf-C-Kabel sieht jede Quelle wie ein PC
aus, der Strip leuchtet also nur schwach. Dann auf der Handy-Seite „Licht gedrosselt (PC?) – freigeben“ antippen,
aber nur am Netzteil mit mindestens 2 A. Freigegeben werden höchstens 700 mA
(`HAND_STROM`), und nur bis zum Ausstecken.

## Strip am Würfel

1,2 m laufen einmal oben um den Würfel (30 cm Kantenlänge), weitere 60 cm an zwei senkrechten
Kanten hinunter. Der Strip wird nur an den markierten Stellen geschnitten. Die Stücke mit drei
kurzen Drähten verbinden: +5V an +5V, GND an GND, **DOUT an DIN**, immer in Pfeilrichtung.

Danach in `effekte.h` die Zahl der LEDs eintragen, die wirklich angeschlossen sind:
`NUM_LEDS` (60 bei 2 m mit 30 LEDs/m, nach dem Kürzen entsprechend weniger).

## Lichteffekte

1. **Regenbogen:** wandert über den ganzen Strip und wird auf jeden Schlag heller
2. **Kometen:** drei Punkte mit Schweif laufen im Kreis, jeder Schlag wechselt die Farben
3. **Puls:** alles blitzt im Takt, jeder Schlag in neuer Farbe
4. **Wechsel:** Dreierblöcke tauschen auf jeden Schlag die Farbe
5. **Welle:** weiche Lichtwellen laufen gegeneinander, lauter Bass macht sie heller
6. **Funkeln:** zufällige bunte Blitze, auf jeden Schlag viele auf einmal
7. **Bass:** Licht springt im Takt aus der Mitte nach außen

Alle 8 s kommt der nächste Effekt, dazwischen ein kurzer weißer Blitz. In Ruhe atmet der Strip
leise in warmem Licht.

**Licht im Takt der Musik** (`musik.h`): Das Programm sucht im Bass nach dem Tempo (85 bis 170 Schläge
pro Minute) und schwingt sich in wenigen Sekunden darauf ein. Bis dahin, und wenn kein klares Tempo zu finden
ist, zählt jeder kräftige Bassschlag. Ist kein Ton messbar, gilt der feste Takt (`BPM` = 120). Die Handy-Seite
zeigt während der Show „Takt 126“, „nach Bass“ oder „fester Takt“, der serielle Monitor alle 5 s Tempo und
Pegel. Kommt das Licht hörbar zu früh oder zu spät, `VORLAUF` in `musik.h` ändern.

Am Rechner mit 33 Disko-Liedern simuliert: Bei den meisten stimmt das erkannte Tempo, bei einzelnen
mit unregelmäßigem Bass springt das Licht zwischen den Schlägen. Am echten Aufbau noch nicht geprüft.

## Musik von außen

Mit dem Mikrofon auf der Handy-Seite **„Musik von außen (Mikrofon)“** einschalten. Die Einstellung bleibt gespeichert.

- Nach mindestens 6 s mit klarem Takt startet die Lichtshow von selbst. Etwa 8 s nachdem kein Takt mehr
  erkannt wird, endet sie. Weil die Erkennung nachklingt, dauert beides ein paar Sekunden länger.
- Findet das Programm keinen Takt, startet „Licht jetzt starten“ oder die BOOT-Taste das Licht für mindestens 3 Minuten.
  Während der Show schalten beide zum nächsten Effekt.
- „Stopp“ macht 20 s Pause. Danach startet das Licht wieder, wenn Musik läuft.
- Der Bewegungsmelder startet in dieser Zeit kein Lied. Wer am Handy ein Lied auswählt, schaltet das Mikrofon wieder aus.
- Einen gewählten Effekt oder eine feste Farbe behält die Lichtshow bei. „Automatik“ wechselt wieder durch.
- Der DFPlayer darf fehlen.

Das Programm hört nur auf den Bass. In der Simulation mit 33 Disko-Liedern startete das Licht bei 28 Liedern
an einer Anlage, bei 26 an einer kleinen Box und nur bei 19 an einem Handylautsprecher. Eine von fünf Sprachproben und
gleichmäßiges Poltern lösten es fälschlich aus. Strenger wird es mit `START` und `KLAR` in `mikrofon.h`.
Mit einem echten Mikrofon ist das noch nicht geprüft.

## Handy-Steuerung

WLAN **WichtelDisko-Strip**, Passwort `snorre2026`, dann **http://192.168.4.1** öffnen. Zusätzlich zu
Lied, Lautstärke und Bewegungsmelder gibt es: Helligkeit, einzelnen Effekt wählen, feste Farbe und
Licht aus, dazu die Anzeige, ob das Licht gedrosselt ist. Startet eine neue Show, laufen wieder alle Effekte. Lautstärke, Helligkeit und
Bewegungsmelder werden gespeichert und gelten auch nach dem Ausstecken.

## Aufspielen

In diesem Ordner:

```
pio run              # kompilieren
pio run -t upload    # auf den ESP32 flashen
pio device monitor   # serielle Ausgabe (115200 Baud)
```

Aufgespielt wird über die USB-C-Buchse außen am Gehäuse. Am PC drosselt
das Programm den Strip von selbst. **Beim ersten Aufspielen den Stecker zum Strip trotzdem abziehen**,
und auch später, bis die Erkennung am eigenen Aufbau geprüft ist.

## Erster Test

1. Nur die Buchse ans Netzteil stecken und zwischen V und G messen: 5 V, Plus und Minus richtig herum.
   Ein C-auf-C-Kabel in beiden Steckrichtungen probieren.
2. Netzteil abziehen, alles verlöten und auf Kurzschluss zwischen V und G prüfen. ESP32, DFPlayer und
   Strip noch nicht anschließen, wieder einstecken und messen: Am roten und schwarzen Draht des
   USB-Steckers müssen 5 V anliegen, an den Leitungen für Strip und DFPlayer kommt Plus an.
3. Strip abgezogen lassen, ESP32 anstecken und das Programm vom PC aufspielen.
4. USB-Kabel abziehen, Strip und DFPlayer anschließen, dann ans Netzteil stecken. Beim Start leuchten kurz LED 1 rot, LED 2 grün
   und LED 3 blau. Bei vertauschten Farben im Sketch `GRB` ändern, zum Beispiel in `RGB`.
5. BOOT drücken: Ein Lied und die Lichteffekte starten.
6. Erkennung prüfen: Am 3-A-Netzteil zeigt die Handy-Seite „Netzteil 3 A erkannt“, am PC „Licht gedrosselt“.
   Im seriellen Monitor steht bei jedem Wechsel die gemessene Spannung.

SD-Karte: wie bei der ersten Disko, siehe [Musik](../README.md#musik).
