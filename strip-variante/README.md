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
| Widerstand 330 Ω | 1 |
| Widerstand 10 kΩ (CC-Messung) | 1 |
| Widerstand 1 kΩ | 3 |
| Elko 1000 µF, mindestens 10 V (am Strip) | 1 |
| Elko 100 µF (am DFPlayer) | 1 |

## Schaltplan

![Schaltplan](schaltplan.svg)

Die Buchse außen am Gehäuse dient für **Strom und Aufspielen**. Ihre Datenleitungen führen über ein
abgeschnittenes USB-Kabel in die USB-Buchse des ESP32. Der Strom für Strip und DFPlayer zweigt
vorher ab und fließt nicht durch den ESP32.

**USB-C-Buchse**

| Draht der Buchse | Nach |
|---|---|
| **V** (rot) | 1. roter Draht des USB-Kabels zum ESP32<br>2. über 1N5401 an **+5V** des Strips<br>3. über 1N5401 an VCC des DFPlayers |
| **G** (schwarz) | schwarzer Draht des USB-Kabels, dazu GND von Strip, DFPlayer und Bewegungsmelder |
| **D+** (blau) | **grüner** Draht des USB-Kabels |
| **D−** (weiß) | weißer Draht des USB-Kabels |
| **CC** (grün) | 1. über 5,1 kΩ an G<br>2. über 10 kΩ an GPIO 34 des ESP32 |

> ⚠️ **Grün ist nicht gleich Grün:** Im USB-Kabel ist Grün üblicherweise D+, an der Buchse dagegen CC.
> Die Farben können abweichen, deshalb vor dem Löten jeden Draht durchmessen.

**ESP32**

| Pin | Nach |
|---|---|
| GPIO 18 | über 330 Ω an **DIN** des Strips |
| GPIO 17 | über 1 kΩ an RX des DFPlayers |
| GPIO 16 | über 1 kΩ an TX des DFPlayers |
| GPIO 19 | über 1 kΩ an BUSY des DFPlayers |
| GPIO 13 | OUT des HC-SR501 |
| GPIO 34 | über 10 kΩ an CC der Buchse |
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
- **Steckverbinder** in den drei Leitungen zum Strip (+5V, DIN, GND), damit er sich abziehen lässt.
  Nur stromlos stecken und abziehen. Der Elko sitzt direkt davor auf der Seite des ESP32.
- **Leitungen** zum Strip etwa 0,5 mm², nicht über den ESP32 führen.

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

1. **Regenbogen:** wandert über den ganzen Strip
2. **Kometen:** drei Punkte mit Schweif laufen im Kreis
3. **Puls:** alles blitzt im Takt, jeder Schlag in neuer Farbe
4. **Wechsel:** Dreierblöcke tauschen auf jeden Schlag die Farbe
5. **Welle:** weiche Lichtwellen laufen gegeneinander
6. **Funkeln:** zufällige bunte Blitze
7. **Bass:** Licht springt im Takt aus der Mitte nach außen

Alle 8 s kommt der nächste Effekt, dazwischen ein kurzer weißer Blitz. In Ruhe atmet der Strip
leise in warmem Licht. Der Takt ist fest eingestellt (`BPM` = 120), er folgt nicht der Musik.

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
