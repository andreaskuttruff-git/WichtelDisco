// Kanaltest Treiberplatine
// Schaltet die sechs Lichterketten nacheinander einzeln ein (je 3 s),
// danach alle zusammen. Im seriellen Protokoll steht, welche Kette
// gerade leuchten sollte. So sieht man, ob jede Stufe geht und ob
// die Zuordnung stimmt.
//
// Flashen:  pio run -t upload --upload-port COM4   (in diesem Ordner)
// Zurück zur Disko: im Hauptordner wieder  pio run -t upload

#include <Arduino.h>

// 1 = Durchgangstest: alle Ketten zusammen 1 s an, 1 s aus
// 0 = Kanaltest: Ketten nacheinander einzeln
#define ALLE_BLINKEN 1

const uint8_t CH_PINS[6] = {25, 26, 27, 32, 33, 23};
const char *CH_NAME[6] = {
  "K1 Ring 1", "K2 Ring 2", "K3 Ring 3", "K4 Ring 4",
  "K5 Boden links", "K6 Boden rechts"
};

void allOff() {
  for (uint8_t p : CH_PINS) digitalWrite(p, LOW);
}

void setup() {
  Serial.begin(115200);
  for (uint8_t p : CH_PINS) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  delay(500);
  Serial.println("\nKanaltest Treiberplatine");
}

void loop() {
#if ALLE_BLINKEN
  for (uint8_t p : CH_PINS) digitalWrite(p, HIGH);
  Serial.println("alle an");
  delay(1000);
  allOff();
  Serial.println("alle aus");
  delay(1000);
  return;
#endif
  for (int i = 0; i < 6; i++) {
    allOff();
    digitalWrite(CH_PINS[i], HIGH);
    Serial.printf("%s (GPIO %d) an\n", CH_NAME[i], CH_PINS[i]);
    delay(3000);
  }
  for (uint8_t p : CH_PINS) digitalWrite(p, HIGH);
  Serial.println("alle an");
  delay(3000);
  allOff();
  Serial.println("alle aus\n");
  delay(1500);
}
