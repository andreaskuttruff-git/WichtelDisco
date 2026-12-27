// Erkennt am CC-Draht der USB-C-Buchse, wie viel Strom die Gegenseite erlaubt.
// Spannung an CC mit 5,1 kΩ gegen GND:
//   etwa 0,4 V = normaler USB-Anschluss (PC), 0,9 V = 1,5 A, 1,7 V = 3 A
#pragma once
#include <stdint.h>

const uint16_t CC_3A_MIN = 1230;   // mV, darunter sind höchstens 1,5 A erlaubt
const uint16_t CC_3A_MAX = 2200;   // mV, darüber stimmt etwas nicht (z. B. 5,1 kΩ fehlt)

// Bekommt alle 250 ms einen Messwert. "Stark" gilt erst nach 1 s stabiler 3-A-Werte,
// zurück geht es schon nach zwei schlechten Messungen. Startet immer mit "schwach".
struct Netzteil {
  bool stark = false;
  uint8_t zaehler = 0;
  void messwert(uint16_t mV) {
    bool gut = mV >= CC_3A_MIN && mV <= CC_3A_MAX;
    if (gut == stark) { zaehler = 0; return; }
    if (++zaehler >= (stark ? 2 : 4)) { stark = gut; zaehler = 0; }
  }
};
