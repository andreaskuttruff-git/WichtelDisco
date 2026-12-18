/*
  PIR-TEST  –  liest nur den Bewegungsmelder HC-SR501 aus

  Anschluss:  VCC -> 5V,  OUT -> GPIO 13,  GND -> GND
  Anzeige:    LED an GPIO 2 leuchtet, solange der Sensor "Bewegung" meldet.
              Zusätzlich jede Änderung im seriellen Monitor (115200 Baud).

  Hinweis: Das DevKitC V4 hat nur eine rote Power-LED, keine eigene LED an GPIO 2.
  Für die Anzeige eine LED mit 220 Ω an GPIO 2 und GND stecken
  (langes Bein = Plus zu GPIO 2). Manche Nachbauten haben dort schon eine blaue LED.

  Nach dem Einschalten braucht der Sensor 30–60 s zum Aufwärmen.
*/

#define PIR_PIN 13
#define LED_PIN 2

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT_PULLDOWN);
  pinMode(LED_PIN, OUTPUT);
  Serial.println(F("PIR-Test: Sensor an GPIO 13, LED an GPIO 2"));
}

void loop() {
  static int last = -1;
  int now = digitalRead(PIR_PIN);
  digitalWrite(LED_PIN, now);
  if (now != last) {
    Serial.printf("[%lu s] %s\n", millis() / 1000, now ? "BEWEGUNG" : "ruhig");
    last = now;
  }
  delay(20);
}
