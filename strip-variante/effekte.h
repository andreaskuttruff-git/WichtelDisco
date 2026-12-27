// Lichteffekte für den WS2812B-Strip.
// Alle Effekte bekommen Zeit und Takt und schreiben nur in leds[].
#pragma once
#include <FastLED.h>

const uint16_t NUM_LEDS = 60;    // Anzahl LEDs am Strip (2 m mit 30 LEDs/m = 60)
const uint16_t BPM      = 120;   // fester Takt, wenn keine Musik gemessen wird
const uint32_t BEAT_MS  = 60000UL / BPM;

CRGB leds[NUM_LEDS];

struct Takt {
  uint32_t t;        // ms seit Showbeginn
  uint32_t schlag;   // Nummer des Schlags
  uint8_t  blitz;    // 255 genau auf dem Schlag, klingt dann ab
  uint8_t  pegel;    // Basslautstärke der Musik (ohne Messung wie blitz)
};

// ms seit dem Schlag -> Helligkeit, nach einem halben Takt bei 120 bpm fast dunkel
uint8_t abklang(uint32_t ms) {
  if (ms >= 500) return 0;
  uint32_t rest = 255 - ms * 255 / 500;
  return rest * rest / 255;
}

Takt festerTakt(uint32_t t) {
  uint8_t b = abklang((t % BEAT_MS) * 500 / BEAT_MS);
  return { t, t / BEAT_MS, b, b };
}

// Jeder Schlag bekommt eine andere, deutlich verschiedene Farbe
uint8_t beatHue(const Takt &k) { return k.schlag * 67; }

// 1) Regenbogen: wandert über den ganzen Strip und wird auf jeden Schlag heller
void fxRegenbogen(const Takt &k) {
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    leds[i] = CHSV(i * 256UL / NUM_LEDS + k.t / 8, 255, 110 + k.blitz * 145 / 255);
}

// 2) Kometen: drei farbige Punkte mit Schweif laufen im Kreis
void fxKometen(const Takt &k) {
  fadeToBlackBy(leds, NUM_LEDS, 40);
  uint16_t kopf = k.t / 2 * NUM_LEDS / 1000 % NUM_LEDS;   // eine Runde in 2 s
  for (uint8_t i = 0; i < 3; i++)                          // die Farben springen mit dem Schlag
    leds[(kopf + i * NUM_LEDS / 3) % NUM_LEDS] = CHSV(i * 85 + beatHue(k), 255 - k.blitz / 2, 255);
}

// 3) Puls: alles blitzt im Takt, jeder Schlag in einer neuen Farbe
void fxPuls(const Takt &k) {
  fill_solid(leds, NUM_LEDS, CHSV(beatHue(k), 230, k.blitz));
}

// 4) Wechsel: Dreierblöcke in zwei Farben tauschen auf jeden Schlag
void fxWechsel(const Takt &k) {
  uint8_t farbe = (k.schlag / 4) * 40;
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    leds[i] = CHSV((i / 3 + k.schlag) % 2 ? farbe : farbe + 128, 255, 220);
}

// 5) Welle: zwei weiche Lichtwellen laufen gegeneinander
void fxWelle(const Takt &k) {
  uint8_t hell = 120 + k.pegel * 135 / 255;                // lauter Bass = hellere Welle
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t a = sin8(i * 512UL / NUM_LEDS + k.t / 6);
    uint8_t b = sin8(i * 768UL / NUM_LEDS - k.t / 9);
    leds[i] = CHSV(a / 2 + k.t / 40, 240, scale8(b, hell));
  }
}

// 6) Funkeln: zufällige bunte Blitze, auf jeden Schlag viele auf einmal
void fxFunkeln(const Takt &k) {
  fadeToBlackBy(leds, NUM_LEDS, 18);
  if (random8() < 20 + k.blitz * 3 / 4) leds[random16(NUM_LEDS)] = CHSV(random8(), 160, 255);
}

// 7) Bass: auf jeden Schlag springt das Licht aus der Mitte nach außen
void fxBass(const Takt &k) {
  uint16_t mitte = NUM_LEDS / 2;
  uint16_t weite = (uint32_t)k.blitz * mitte / 255;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint16_t abstand = i < mitte ? mitte - 1 - i : i - mitte;
    leds[i] = abstand < weite ? CRGB(CHSV(beatHue(k) + abstand * 3, 255, 255)) : CRGB(CRGB::Black);
  }
}

typedef void (*Effekt)(const Takt &);
const Effekt EFFEKTE[] = { fxRegenbogen, fxKometen, fxPuls, fxWechsel, fxWelle, fxFunkeln, fxBass };
const uint8_t NUM_EFFECTS = sizeof(EFFEKTE) / sizeof(EFFEKTE[0]);

// Kurzer weißer Lichtblitz beim Effektwechsel, true solange er läuft
bool fxBlitz(uint32_t seitWechsel) {
  if (seitWechsel >= 250) return false;
  uint8_t v = 255 - seitWechsel;
  fill_solid(leds, NUM_LEDS, CRGB(v, v, v));
  return true;
}

// Ruhemodus: warmes, leises Atmen wie Kerzenlicht
void fxRuhe(uint32_t t) {
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    leds[i] = CHSV(24, 220, 18 + scale8(sin8(t / 24 + i * 512UL / NUM_LEDS), 60));
}
