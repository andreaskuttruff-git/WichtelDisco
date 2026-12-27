// "Musik von außen": entscheidet anhand der Takterkennung, wann die Lichtshow läuft.
// Alle 100 ms aufrufen. Nur ein klarer, gleichmäßiger Takt startet die Show, damit
// Gespräche und Klopfen es nicht tun. Lautstärke zählt nicht, denn das Mikrofon
// verstärkt in der Stille auch das Rauschen.
#pragma once
#include <stdint.h>

struct Aussenmusik {
  static const uint8_t START = 60;       // 6 s lang ein klarer Takt, bis die Show beginnt
  static const uint8_t ENDE  = 80;       // 8 s ohne, bis sie endet (überbrückt Pausen im Lied)
  static const uint8_t KLAR  = 22;       // so deutlich (0–100) muss der Takt zum Starten sein
  static const uint8_t NOCH  = 15;       // und so deutlich, damit die Show weiterläuft
  static const uint8_t SPRUNG = 4;       // schwankt das Tempo stärker, ist es kein echter Takt
  bool laeuft = false;

  void pruefe(uint8_t tempo, uint8_t deutlich) {   // tempo 0 = kein Takt erkannt
    if (tempo && deutlich >= NOCH) ohne = 0;
    else if (ohne < ENDE) ohne++;
    if (ohne >= ENDE) laeuft = false;

    if (!tempo || deutlich < KLAR) { mit = 0; return; }
    if (!mit) von = bis = tempo;
    if (tempo < von) von = tempo;
    if (tempo > bis) bis = tempo;
    if (bis - von > SPRUNG) { von = bis = tempo; mit = 0; }
    if (mit < START) mit++;
    if (mit >= START) laeuft = true;
  }
  void neu() { laeuft = false; mit = ohne = 0; }

private:
  uint8_t mit = 0, ohne = 0, von = 0, bis = 0;
};
