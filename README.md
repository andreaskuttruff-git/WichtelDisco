# WichtelDisco

Eine Mini-Disko für Wichtel: ein Holzwürfel (30 cm) mit Lichterketten, Spiegelkugel
und leuchtender Tanzfläche. Kommt jemand vorbei, startet ein Bewegungsmelder die Show:
Ein Disko-Lied läuft, und die Lichterketten blinken im Takt.

## Ablauf

1. **Ruhe:** Die Lichterketten glimmen und atmen leise.
2. **Show:** Bewegungsmelder (oder BOOT-Taste) startet ein zufälliges Lied, nie dasselbe
   wie beim letzten Mal. Dazu wechseln alle 8 s die Lichteffekte, jeweils mit kurzem Stroboskop.
3. **Ende:** Die Show endet mit dem Lied (BUSY-Pin des DFPlayers), spätestens nach 2 min.
4. **Pause:** 20 s Sperrzeit, dann wieder Ruhe.

## Hardware

| Teil | Anzahl |
|---|---|
| AZ-Delivery ESP32 DevKitC V4 (ESP32-WROOM-32, 38 Pins) | 1 |
| DFPlayer Mini + microSD-Karte (FAT32) | 1 |
| Lautsprecher 8 Ω / 2 W (parallel an SPK1/SPK2) | 2 |
| PIR-Bewegungsmelder HC-SR501 | 1 |
| Micro-Lichterkette 2 m / 20 LEDs (Batteriekästchen abgeschnitten) | 6 |
| MOSFET 2N7000 | 6 |
| Widerstände 68 Ω / 220 Ω / 10 kΩ | je 6 |
| Widerstand 1 kΩ | 1 |
| Elko 100 µF (Puffer am DFPlayer) | 1 |
| Netzteil 5 V / 2 A | 1 |
| Mini-Spiegelkugel (nur aufgehängt) | 1 |

## Schaltplan

![Schaltplan Übersicht](docs/schaltplan-uebersicht.svg)

![Ein Lichterketten-Kanal](docs/schaltplan-kanal.svg)

## Pinbelegung

| Funktion | GPIO |
|---|---|
| Gerüst, Ring 1 (Kette 1) | 25 |
| Gerüst, Ring 2 (Kette 2) | 26 |
| Gerüst, Ring 3 (Kette 3) | 27 |
| Gerüst, Ring 4 (Kette 4) | 32 |
| Tanzfläche links (Kette 5) | 33 |
| Tanzfläche rechts (Kette 6) | 23 |
| DFPlayer TX → ESP32 RX2 | 16 |
| ESP32 TX2 → DFPlayer RX (über 1 kΩ) | 17 |
| DFPlayer BUSY | 34 |
| PIR OUT | 35 |
| Test-Taste (BOOT) | 0 |

**DFPlayer:** VCC an 3V3 (dann passen alle Pegel zum ESP32). Einen Elko 100 µF direkt an
VCC und GND des DFPlayers stecken (Minus an GND): Er puffert die Stromspitzen des
Lautsprecher-Verstärkers, sonst kann es knacken oder der ESP32 neu starten.
Ist es zu leise: VCC an 5V und je 1 kΩ in die Leitungen TX → GPIO 16 und BUSY → GPIO 34.

**Helligkeit:** Mit 68 Ω fließen pro Kette etwa 25–30 mA, ungefähr so viel wie mit den
Knopfzellen. Zu dunkel: 47 Ω, nicht unter 33 Ω.

### Ein Lichterketten-Kanal (6× aufbauen)

```
+5V ── 68 Ω ── Kette (+) ── Kette (−) ── Drain ┐
                                              2N7000
GPIO ── 220 Ω ──┬──────────────────────── Gate ┤
                10 kΩ                          │
                │                       Source ┘
               GND                             GND
```

2N7000 von vorn (flache Seite zu dir, Beine unten): **Source – Gate – Drain**.
Vor dem Einbau mit dem Multimeter (Diodentest) prüfen.

Alle GND verbinden. Das Netzteil versorgt ESP32 (Pin 5V), PIR und Lichterketten.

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

Die Tanzfläche bekommt Kette 5 (links) und Kette 6 (rechts) in Schlangenlinien auf weißem
Untergrund, darüber Butterbrotpapier zum Streuen und die transparente Platte.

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
(mono, 128 kbps). `NUM_TRACKS` im Sketch muss zur Anzahl der Dateien passen.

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
