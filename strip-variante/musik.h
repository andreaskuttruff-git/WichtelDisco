// Erkennt Takt und Lautstärke aus dem Ton des DFPlayers.
// Vor dem ESP32 lässt ein Filter (10 kΩ, 100 nF) nur die tiefen Töne durch.
//
// 1. Alle 10 ms wird gemessen, wie stark der Bass gerade lauter geworden ist.
// 2. Für jedes Tempo von 85 bis 170 läuft ein "Pendel" mit. Bassschläge stoßen alle an,
//    nur das Pendel mit dem richtigen Tempo schwingt sich auf. Es gibt dann den Takt vor.
// 3. Solange keines deutlich schwingt, zählt jeder einzelne kräftige Bassschlag.
#pragma once
#include <math.h>
#include <stdint.h>

const uint16_t MUSIK_HZ = 2000;       // so oft pro Sekunde wird gemessen
const uint16_t BLOCK = 20;            // 20 Messwerte = 10 ms
const float    TON_MIN = 6;           // schwächer (in ADC-Schritten) gilt als Stille
const float    SCHWELLE = 1.35f;      // so viel lauter als der Durchschnitt muss ein Einzelschlag sein
const uint16_t SPERRE = 28;           // Blöcke (280 ms) bis zum nächsten möglichen Einzelschlag
const uint8_t  TEMPO_MIN = 85, TEMPO_ANZAHL = 86;   // 85–170 Schläge pro Minute
const float    SICHER = 0.22f;        // ab dieser Deutlichkeit (0–1) gilt der Takt als erkannt
const float    GENUG = 7;            // so viele Bassstöße in den letzten etwa 6 s braucht ein Takt
const float    VORLAUF = 0.03f;       // s, gleicht die Verzögerung von Filter und Messung aus

class Musik {
public:
  volatile uint32_t schlaege = 0;     // Anzahl Schläge
  volatile uint32_t seitSchlag = 100000;   // Blöcke seit dem letzten Schlag
  volatile uint32_t stille = 100000;  // Blöcke, seit zuletzt Ton da war
  volatile uint8_t  pegel = 0;        // Basslautstärke 0–255, an das Lied angepasst
  volatile uint8_t  tempo = 0;        // erkanntes Tempo, 0 = noch keins
  volatile uint8_t  deutlich = 0;     // wie klar der Takt ist, 0–100

  Musik() {
    for (uint8_t k = 0; k < TEMPO_ANZAHL; k++) {
      float w = 2 * (float)M_PI * (TEMPO_MIN + k) / 60 * BLOCK / MUSIK_HZ;
      c1[k] = cosf(w) * DAEMPFUNG;     s1[k] = sinf(w) * DAEMPFUNG;
      c2[k] = cosf(2 * w) * DAEMPFUNG; s2[k] = sinf(2 * w) * DAEMPFUNG;
    }
  }

  void neuesLied() { neu = true; }             // Takt neu suchen
  bool ton() const { return stille < 200; }    // in den letzten 2 s etwas gehört

  void messwert(uint16_t x) {
    if (mitte < 0) mitte = x;
    mitte += (x - mitte) / 1000;      // Ruhespannung (etwa 1,65 V) langsam nachführen
    tief += (x - mitte - tief) * 0.35f;
    summe += fabsf(tief);
    if (++n < BLOCK) return;
    float e = summe / BLOCK;
    n = 0; summe = 0;
    block(e);
  }

private:
  static constexpr float DAEMPFUNG = 0.9983f;   // Gedächtnis der Pendel etwa 6 s
  float c1[TEMPO_ANZAHL], s1[TEMPO_ANZAHL], c2[TEMPO_ANZAHL], s2[TEMPO_ANZAHL];
  float x1[TEMPO_ANZAHL] = {}, y1[TEMPO_ANZAHL] = {}, x2[TEMPO_ANZAHL] = {}, y2[TEMPO_ANZAHL] = {};
  float mitte = -1, tief = 0, summe = 0, mittel = 0, spitze = 0, vorher = 0, menge = 0, stoesse = 0, phaseVorher = 0;
  uint16_t n = 0, seitStoss = 1000;
  uint8_t wahl = 0;
  volatile bool neu = false;

  void block(float e) {
    if (neu) {
      neu = false; menge = stoesse = 0; tempo = 0;
      for (uint8_t k = 0; k < TEMPO_ANZAHL; k++) x1[k] = y1[k] = x2[k] = y2[k] = 0;
    }
    bool laut = e > TON_MIN;
    if (laut) stille = 0; else stille = stille + 1;
    seitSchlag = seitSchlag + 1;

    // Anstieg des Basses, bezogen auf die Durchschnittslautstärke
    float anstieg = laut && mittel > 0 ? (e - vorher) / (mittel + TON_MIN) : 0;
    if (anstieg < 0) anstieg = 0;
    if (anstieg > 2) anstieg = 2;
    bool einzel = laut && e > mittel * SCHWELLE && e > vorher * 1.1f && seitSchlag >= SPERRE;

    menge = menge * DAEMPFUNG + anstieg;
    // Wenige Schläge passen zufällig zu fast jedem Tempo, deshalb werden sie gezählt
    stoesse *= DAEMPFUNG;
    if (seitStoss < 1000) seitStoss++;
    if (anstieg > 0.25f && seitStoss >= 20) { stoesse += 1; seitStoss = 0; }
    float beste = 0, aktuell = 0;
    uint8_t b = 0;
    for (uint8_t k = 0; k < TEMPO_ANZAHL; k++) {
      float x = x1[k] * c1[k] - y1[k] * s1[k] + anstieg;
      y1[k] = x1[k] * s1[k] + y1[k] * c1[k]; x1[k] = x;
      x = x2[k] * c2[k] - y2[k] * s2[k] + anstieg;
      y2[k] = x2[k] * s2[k] + y2[k] * c2[k]; x2[k] = x;
      float wert = sqrtf(x1[k] * x1[k] + y1[k] * y1[k]) + 0.5f * sqrtf(x2[k] * x2[k] + y2[k] * y2[k]);
      if (k == wahl) aktuell = wert;
      if (wert > beste) { beste = wert; b = k; }
    }
    // Kleine Korrekturen sofort, auf ein ganz anderes Tempo nur bei deutlichem Vorsprung
    int sprung = b > wahl ? b - wahl : wahl - b;
    if (sprung <= 2 || beste > aktuell * 1.2f || !tempo) wahl = b;

    float klar = menge > 0 ? sqrtf(x1[wahl] * x1[wahl] + y1[wahl] * y1[wahl]) / menge : 0;
    bool sicher = menge > 3 && stoesse > GENUG && klar > (tempo ? SICHER * 0.7f : SICHER);
    deutlich = menge > 3 && ton() ? (uint8_t)(klar * 100) : 0;
    float hz = (TEMPO_MIN + wahl) / 60.0f;
    float phase = atan2f(y1[wahl], x1[wahl]) / (2 * (float)M_PI) + VORLAUF * hz;
    phase -= floorf(phase);
    if (sicher && ton()) {
      tempo = TEMPO_MIN + wahl;
      if (phase < 0.5f && phaseVorher >= 0.5f && seitSchlag * hz > 60) schlag();   // mindestens 0,6 Takte Abstand
    } else {
      tempo = 0;
      if (einzel) schlag();
    }
    phaseVorher = phase;

    mittel += (e - mittel) * 0.015f;
    vorher += (e - vorher) * 0.5f;
    spitze = e > spitze ? e : spitze * 0.998f;
    float p = spitze > TON_MIN ? e / spitze * 255 : 0;
    pegel = p > 255 ? 255 : (uint8_t)p;
  }

  void schlag() { seitSchlag = 0; schlaege = schlaege + 1; }
};
