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
| Schalter, mindestens 1 A (Plusleitung zum Strip) | 1 |
| USB-Netzteil 5 V / 3 A (mindestens 2 A) mit Kabel | 1 |
| Diode 1N4007 (eine für den Strip, eine für den DFPlayer) | 2 |
| Widerstand 330 Ω | 1 |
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
| **V** (rot) | 1. roter Draht des USB-Kabels zum ESP32<br>2. über Schalter und 1N4007 an **+5V** des Strips<br>3. über 1N4007 an VCC des DFPlayers |
| **G** (schwarz) | schwarzer Draht des USB-Kabels, dazu GND von Strip, DFPlayer und Bewegungsmelder |
| **D+** (blau) | **grüner** Draht des USB-Kabels |
| **D−** (weiß) | weißer Draht des USB-Kabels |
| **CC** (grün) | über 5,1 kΩ an G |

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
| 5V | VCC des HC-SR501 |

- **Dioden:** Der Ring zeigt immer zum Verbraucher, also weg von der Buchse.
- **5,1 kΩ an CC:** Ohne ihn liefert ein USB-C-Netzteil an einem C-auf-C-Kabel keine Spannung. Vorher
  zwischen CC und G messen: Sind es schon etwa 5,1 kΩ, ist er eingebaut. Weil nur ein CC-Draht
  herausgeführt ist, geht ein C-auf-C-Kabel eventuell nur in einer Steckrichtung. Mit A-auf-C-Kabel
  spielt CC keine Rolle.
- **D+ und D−** unter 20 cm halten und miteinander verdrillen.
- **Elko 1000 µF** direkt am Strip zwischen +5V und GND, **100 µF** direkt am DFPlayer. Minus jeweils an GND.
- **Diode am Strip:** Er läuft dadurch mit etwa 4,2 V und erkennt das 3,3-V-Signal des ESP32 in der
  Regel ohne Pegelwandler. Flackert er trotzdem, einen 74AHCT125 in die Datenleitung setzen.
- **Strom:** Die 1N4007 verträgt höchstens 1 A. Das Programm begrenzt den Strip deshalb rechnerisch
  auf 700 mA (`MAX_STROM`). Den Wert nicht erhöhen, ohne die Diode zu tauschen (z. B. 1N5401).
- **Leitungen** zum Strip etwa 0,5 mm², nicht über den ESP32 führen.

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
Licht aus. Startet eine neue Show, laufen wieder alle Effekte. Lautstärke, Helligkeit und
Bewegungsmelder werden gespeichert und gelten auch nach dem Ausstecken.

## Aufspielen

In diesem Ordner:

```
pio run              # kompilieren
pio run -t upload    # auf den ESP32 flashen
pio device monitor   # serielle Ausgabe (115200 Baud)
```

Aufgespielt wird über die USB-C-Buchse außen am Gehäuse. **Vorher den Schalter zum Strip ausschalten:**
Am PC versorgt sonst dessen USB-Anschluss auch den Strip, und die Show kann mehr Strom ziehen, als
er liefern soll. Danach ans Netzteil stecken und wieder einschalten.

## Erster Test

1. Nur die Buchse ans Netzteil stecken und zwischen V und G messen: 5 V, Plus und Minus richtig herum.
   Ein C-auf-C-Kabel in beiden Steckrichtungen probieren.
2. Netzteil abziehen, alles verlöten und auf Kurzschluss zwischen V und G prüfen. ESP32, DFPlayer und
   Strip noch nicht anschließen, wieder einstecken und messen: Am roten und schwarzen Draht des
   USB-Steckers müssen 5 V anliegen, an den Leitungen für Strip und DFPlayer kommt Plus an.
3. Schalter aus, ESP32 anstecken und das Programm vom PC aufspielen.
4. Alles anschließen, ans Netzteil stecken, Schalter ein. Beim Start leuchten kurz LED 1 rot, LED 2 grün
   und LED 3 blau. Bei vertauschten Farben im Sketch `GRB` ändern, zum Beispiel in `RGB`.
5. BOOT drücken: Ein Lied und die Lichteffekte starten.

SD-Karte: wie bei der ersten Disko, siehe [Musik](../README.md#musik).
