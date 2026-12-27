// Lichteffekte für den WS2812B-Strip.
// Alle Effekte bekommen die Zeit seit Showbeginn (ms) und schreiben nur in leds[].
#pragma once
#include <FastLED.h>

const uint16_t NUM_LEDS = 60;    // Anzahl LEDs am Strip (2 m mit 30 LEDs/m = 60)
const uint16_t BPM      = 120;   // Takt der Lichteffekte
const uint32_t BEAT_MS  = 60000UL / BPM;

CRGB leds[NUM_LEDS];

// Blitz, der bis zum nächsten Schlag abklingt (255 -> 0)
uint8_t decay(uint32_t t) {
  uint32_t rest = 255 - (t % BEAT_MS) * 255 / BEAT_MS;
  return rest * rest / 255;
}

// Jeder Schlag bekommt eine andere, deutlich verschiedene Farbe
uint8_t beatHue(uint32_t t) { return (t / BEAT_MS) * 67; }

// 1) Regenbogen: wandert über den ganzen Strip
void fxRegenbogen(uint32_t t) {
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    leds[i] = CHSV(i * 256UL / NUM_LEDS + t / 8, 255, 255);
}

// 2) Kometen: drei farbige Punkte mit Schweif laufen im Kreis
void fxKometen(uint32_t t) {
  fadeToBlackBy(leds, NUM_LEDS, 40);
  uint16_t kopf = t * NUM_LEDS / (BEAT_MS * 4) % NUM_LEDS;   // eine Runde in 4 Schlägen
  for (uint8_t k = 0; k < 3; k++)
    leds[(kopf + k * NUM_LEDS / 3) % NUM_LEDS] = CHSV(k * 85 + t / 64, 255, 255);
}

// 3) Puls: alles blitzt im Takt, jeder Schlag in einer neuen Farbe
void fxPuls(uint32_t t) {
  fill_solid(leds, NUM_LEDS, CHSV(beatHue(t), 230, decay(t)));
}

// 4) Wechsel: Dreierblöcke in zwei Farben tauschen auf jeden Schlag
void fxWechsel(uint32_t t) {
  uint32_t schlag = t / BEAT_MS;
  uint8_t farbe = (schlag / 4) * 40;
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    leds[i] = CHSV((i / 3 + schlag) % 2 ? farbe : farbe + 128, 255, 220);
}

// 5) Welle: zwei weiche Lichtwellen laufen gegeneinander
void fxWelle(uint32_t t) {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t a = sin8(i * 512UL / NUM_LEDS + t / 6);
    uint8_t b = sin8(i * 768UL / NUM_LEDS - t / 9);
    leds[i] = CHSV(a / 2 + t / 40, 240, b);
  }
}

// 6) Funkeln: zufällige bunte Blitze, die nachglühen
void fxFunkeln(uint32_t) {
  fadeToBlackBy(leds, NUM_LEDS, 18);
  if (random8() < 90) leds[random16(NUM_LEDS)] = CHSV(random8(), 160, 255);
}

// 7) Bass: auf jeden Schlag springt das Licht aus der Mitte nach außen
void fxBass(uint32_t t) {
  uint16_t mitte = NUM_LEDS / 2;
  uint16_t weite = (uint32_t)decay(t) * mitte / 255;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint16_t abstand = i < mitte ? mitte - 1 - i : i - mitte;
    leds[i] = abstand < weite ? CRGB(CHSV(beatHue(t) + abstand * 3, 255, 255)) : CRGB(CRGB::Black);
  }
}

typedef void (*Effekt)(uint32_t);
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
