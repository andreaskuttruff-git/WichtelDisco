/*
  WICHTELDISKO, STRIP-VARIANTE  –  ESP32 DevKitC V4 (ESP32-WROOM-32)
  ------------------------------------------------------------
  WS2812B-Strip + DFPlayer Mini + Bewegungsmelder HC-SR501

  Noch nicht aufgebaut und getestet. Verdrahtung: siehe README.md

  Ablauf wie bei der Disko mit Lichterketten:
    Ruhe     -> Strip atmet leise in warmem Licht
    Trigger  -> Bewegungsmelder oder BOOT-Taste
    Show     -> zufälliges Lied + Lichteffekte im Takt,
                endet mit dem Lied (BUSY-Pin), spätestens nach MAX_SHOW
    Pause    -> 20 s Sperrzeit, dann wieder Ruhe
    BOOT     -> in Show oder Pause: sofort nächstes Lied
    Handy    -> WLAN "WichtelDisko-Strip", im Browser 192.168.4.1

  Beim Einschalten leuchten LED 1 rot, LED 2 grün und LED 3 blau (Farbtest).

  SD-KARTE (FAT32): /mp3/0001.mp3, /mp3/0002.mp3, ...
*/

#include <DFRobotDFPlayerMini.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "effekte.h"     // LED-Anzahl, Takt und Lichteffekte
#include "mikrofon.h"    // Lichtshow zu fremder Musik
#include "musik.h"       // Takt und Lautstärke der Musik
#include "versorgung.h"  // PC oder starkes Netzteil?
#include "webseite.h"    // Handy-Seite

// ---------- Pins ----------
#define STRIP_PIN   25   // -> 330 Ω -> DIN vom Strip
#define DF_RX       16   // <- TX vom DFPlayer (über 1 kΩ)
#define DF_TX       17   // -> RX vom DFPlayer (über 1 kΩ)
#define BUSY_PIN    19   // LOW = Lied läuft (über 1 kΩ)
#define PIR_PIN     13
#define CC_PIN      34   // <- CC der USB-C-Buchse (über 10 kΩ)
#define TON_PIN     39   // <- DAC_L vom DFPlayer über Filter (Aufschrift "VN")
#define MIKRO_PIN   36   // <- optionales Mikrofon MAX9814 über Filter (Aufschrift "VP")
#define BUTTON_PIN  0    // BOOT-Taste

// ---------- Einstellungen ----------
// Strom für den Strip in mA. ESP32 und DFPlayer brauchen in Spitzen bis zu 1 A zusätzlich.
const uint16_t MAX_STROM    = 1200;    // nur wenn über CC ein 3-A-Netzteil erkannt wurde
const uint16_t HAND_STROM   = 700;     // am Handy freigegeben, für Netzteile ab 2 A
const uint16_t KLEIN_STROM  = NUM_LEDS + 90;   // am PC oder an unbekannter Versorgung: 1 mA je LED
                                               // braucht der Strip schon dunkel, 90 mA bleiben fürs Licht
const uint8_t  HELLIGKEIT   = 60;      // %, Startwert (danach gilt der am Handy eingestellte)
const uint8_t  FALLBACK_TRACKS = 13;   // Anzahl Lieder, falls der DFPlayer sie nicht meldet
const uint8_t  MAX_TRACKS   = 99;      // höhere Meldungen gelten als Fehler
const uint8_t  VOLUME       = 26;      // 0–30, Startwert
const uint8_t  MAX_VOLUME   = 26;      // lauter geht es auch per Handy nicht
const uint32_t FALLBACK_SHOW = 60000;  // ms, falls BUSY nicht angeschlossen
const uint32_t MAX_SHOW     = 120000;  // ms, Show endet spätestens hier
const uint32_t LICHT_HAND   = 180000;  // ms, so lange läuft das von Hand gestartete Licht mindestens
const uint32_t COOLDOWN     = 20000;   // ms
const uint32_t EFFECT_TIME  = 8000;    // ms pro Effekt
const uint32_t PIR_WARMUP   = 60000;   // ms nach dem Einschalten: Bewegungsmelder ignorieren
const uint32_t PIR_STEADY   = 300;     // ms, so lange muss "Bewegung" anliegen

const char *WIFI_NAME = "WichtelDisko-Strip";
const char *WIFI_PASS = "snorre2026";  // mindestens 8 Zeichen

// ---------- Globale Variablen ----------
HardwareSerial dfSerial(2);
DFRobotDFPlayerMini player;
Preferences prefs;
WebServer server(80);

uint8_t numTracks = FALLBACK_TRACKS;
uint8_t lastTrack = 0;          // zuletzt gespieltes Lied (0 = noch keins)
uint8_t volume = VOLUME;
uint8_t helligkeit = HELLIGKEIT;   // 10–100 %
bool pirEnabled = true;
Musik musik;                    // misst den Ton vom DFPlayer oder Mikrofon
Aussenmusik aussen;             // startet und beendet die Lichtshow zu fremder Musik
bool lichtVonHand = false;      // Lichtshow ohne erkannten Takt gestartet
volatile bool vonAussen = false;   // am Handy gewählt: Mikrofon statt DFPlayer
volatile uint16_t ccMilliVolt = 0;
bool lichtNachMusik = false;    // false = fester Takt
Netzteil netzteil;              // Erkennung über CC
bool vollVonHand = false;       // am Handy freigegeben, gilt nur bis zum Ausstecken

enum Licht { AUTOMATIK, EFFEKT, FARBE };
Licht licht = AUTOMATIK;        // am Handy gewählt
uint8_t festerEffekt = 0;
CRGB festeFarbe = CRGB::Black;

enum State { IDLE, SHOW, PAUSE };
State state = IDLE;
uint32_t stateStart = 0, effectStart = 0;
uint8_t effect = 0;
bool busySeen = false;          // hat der DFPlayer "spielt" gemeldet?
uint32_t busyHighSince = 0;

void setHelligkeit() { FastLED.setBrightness(helligkeit * 255 / 100); }

// Erkanntes 3-A-Netzteil geht vor Freigabe am Handy, sonst gedrosselt
void setStrom() {
  uint16_t mA = netzteil.stark ? MAX_STROM : vollVonHand ? HAND_STROM : KLEIN_STROM;
  FastLED.setMaxPowerInVoltsAndMilliamps(5, mA);
}

// Läuft 2000-mal pro Sekunde im Hintergrund. Alle Messungen passieren nur hier,
// damit sich Ton und CC nicht in die Quere kommen.
void messen(void *) {
  static uint16_t n = 0;
  static uint32_t summe = 0;
  musik.messwert(analogRead(vonAussen ? MIKRO_PIN : TON_PIN));
  if (++n % 32 == 0) summe += analogReadMilliVolts(CC_PIN);
  if (n == 512) { ccMilliVolt = summe / 16; summe = 0; n = 0; }   // Mittel aus 16 Werten, alle 256 ms
}

void startMessung() {
  analogRead(TON_PIN);                // alle Eingänge einmal hier einrichten
  analogRead(MIKRO_PIN);
  analogReadMilliVolts(CC_PIN);
  esp_timer_create_args_t a = {};
  a.callback = messen;
  a.name = "messen";
  a.skip_unhandled_events = true;
  esp_timer_handle_t timer;
  if (esp_timer_create(&a, &timer) != ESP_OK || esp_timer_start_periodic(timer, 1000000 / MUSIK_HZ) != ESP_OK)
    Serial.println(F("Messung startet nicht: fester Takt, Strip gedrosselt."));
}

void pruefeVersorgung() {
  static uint32_t letzte = 0;
  if (millis() - letzte < 260) return;
  letzte = millis();
  bool vorher = netzteil.stark;
  netzteil.messwert(ccMilliVolt);
  if (netzteil.stark != vorher) {
    Serial.printf("Versorgung: %s (CC %u mV)\n", netzteil.stark ? "3 A erlaubt" : "schwach oder PC", ccMilliVolt);
    setStrom();
  }
}

// Takt aus der Musik, ohne messbaren Ton der feste Takt
Takt takt(uint32_t t) {
  bool jetzt = state == SHOW && musik.ton();
  if (jetzt != lichtNachMusik) {
    lichtNachMusik = jetzt;
    Serial.println(jetzt ? F("Licht folgt der Musik.") : F("Kein Ton messbar: fester Takt."));
  }
  if (state == SHOW) {
    static uint32_t letztes = 0;
    if (millis() - letztes > 5000) {
      letztes = millis();
      Serial.printf("Tempo %u, Pegel %u, Schläge %lu\n", musik.tempo, musik.pegel, (unsigned long)musik.schlaege);
    }
  }
  if (!jetzt) return festerTakt(t);
  return { t, musik.schlaege, abklang(musik.seitSchlag * 10), musik.pegel };
}

// ---------- Ablauf ----------
// Zufälliges Lied, aber nie dasselbe wie beim letzten Mal
uint8_t pickTrack() {
  uint8_t t = 1;
  if (numTracks > 1) {
    do { t = random(1, numTracks + 1); } while (t == lastTrack);
  }
  return t;
}

void setVonAussen(bool an) {
  if (vonAussen == an) return;
  vonAussen = an;
  prefs.putBool("aussen", an);
  aussen.neu();
  musik.neuesLied();
  Serial.println(an ? F("Mikrofon an: Licht zu Musik von außen.") : F("Mikrofon aus."));
}

// Nur Licht, der DFPlayer bleibt still. Gewählter Effekt oder Farbe bleiben.
void startLicht(bool vonHand) {
  lichtVonHand = vonHand;
  state = SHOW;
  stateStart = effectStart = millis();
  effect = 0;
  Serial.println(vonHand ? F("Licht von Hand gestartet.") : F("Musik von außen erkannt."));
}

void naechsterEffekt() {
  effect = (effect + 1) % NUM_EFFECTS;
  effectStart = millis();
}

// Taste und Handy bei "Musik von außen": Licht starten oder weiterschalten
void lichtTaste() {
  if (state == SHOW) naechsterEffekt();
  else startLicht(true);
}

void startShow(uint8_t track = 0) {   // 0 = zufälliges Lied
  setVonAussen(false);                // eigenes Lied: wieder den DFPlayer mitmessen
  state = SHOW;
  licht = AUTOMATIK;                  // Show bringt immer die Lichteffekte zurück
  stateStart = effectStart = millis();
  effect = 0;
  busySeen = false;
  busyHighSince = 0;
  lastTrack = track ? track : pickTrack();
  prefs.putUChar("last", lastTrack);
  musik.neuesLied();                  // Takt neu suchen
  player.playMp3Folder(lastTrack);
  Serial.printf("Disko an! Lied %u\n", lastTrack);
}

void stopShow() {
  state = PAUSE;
  stateStart = millis();
  player.stop();
  Serial.println(F("Disko aus."));
}

// BOOT-Taste: meldet nur den Moment des Drückens (entprellt)
bool buttonPressed() {
  static bool last = HIGH;
  static uint32_t lastChange = 0;
  bool now = digitalRead(BUTTON_PIN);
  if (now != last && millis() - lastChange > 50) {
    last = now;
    lastChange = millis();
    return now == LOW;
  }
  return false;
}

// Bewegungsmelder: in der Aufwärmzeit ignorieren, Störspitzen ausfiltern
bool motion() {
  static uint32_t highSince = 0;
  if (!pirEnabled || digitalRead(PIR_PIN) == LOW) { highSince = 0; return false; }
  if (highSince == 0) highSince = millis();
  if (millis() < PIR_WARMUP) return false;
  return millis() - highSince >= PIR_STEADY;
}

// Ist die Show vorbei?
bool showOver() {
  if (vonAussen) return !aussen.laeuft && !(lichtVonHand && millis() - stateStart < LICHT_HAND);
  uint32_t t = millis() - stateStart;
  if (t > MAX_SHOW) return true;
  bool playing = digitalRead(BUSY_PIN) == LOW;
  if (playing) { busySeen = true; busyHighSince = 0; }
  if (!busySeen) return t > FALLBACK_SHOW;   // BUSY hat nie "spielt" gemeldet
  if (playing) return false;
  // Lied ist zu Ende, wenn BUSY eine halbe Sekunde HIGH bleibt
  if (busyHighSince == 0) busyHighSince = millis();
  return millis() - busyHighSince > 500;
}

// Fragt den DFPlayer, wie viele MP3s auf der SD-Karte sind. Gilt nur, wenn zwei
// Antworten hintereinander gleich und plausibel sind, sonst bleibt es beim Fallback.
void readTrackCount() {
  int last = -1;
  for (uint8_t i = 0; i < 4; i++) {
    int n = player.readFileCounts();
    if (n >= 1 && n <= MAX_TRACKS && n == last) {
      numTracks = n;
      Serial.printf("DFPlayer meldet %d Lieder.\n", n);
      return;
    }
    last = n;
    delay(100);
  }
  Serial.printf("Liedanzahl nicht lesbar (letzte Antwort %d), nehme die ersten %u.\n", last, numTracks);
}

// ---------- Handy-Steuerung ----------
void sendStatus() {
  char buf[260];
  snprintf(buf, sizeof(buf),
           "{\"state\":%d,\"track\":%u,\"vol\":%u,\"pir\":%s,\"licht\":%d,\"fx\":%u,\"hell\":%u,\"stark\":%s,\"voll\":%s,\"tempo\":%d,\"aussen\":%s,\"farbe\":\"%02x%02x%02x\"}",
           state, lastTrack, (volume * 100 + MAX_VOLUME / 2) / MAX_VOLUME, pirEnabled ? "true" : "false",
           licht, festerEffekt, helligkeit, netzteil.stark ? "true" : "false",
           vollVonHand ? "true" : "false",
           lichtNachMusik ? musik.tempo : -1, vonAussen ? "true" : "false", festeFarbe.r, festeFarbe.g, festeFarbe.b);
  server.send(200, "application/json", buf);
}

void handleCmd() {
  String c = server.arg("c"), arg = server.arg("t");
  if (c == "next") { if (vonAussen) lichtTaste(); else startShow(); }
  else if (c == "play") {
    int t = arg.toInt();
    if (t >= 1 && t <= numTracks) startShow(t);
  }
  else if (c == "stop") { if (state == SHOW) stopShow(); }
  else if (c == "volup" || c == "voldown") {
    if (c == "volup" && volume < MAX_VOLUME) volume++;
    if (c == "voldown" && volume > 0) volume--;
    player.volume(volume);
    prefs.putUChar("vol", volume);
  }
  else if (c == "pir") {
    pirEnabled = !pirEnabled;
    prefs.putBool("pir", pirEnabled);
  }
  else if (c == "aussen") {
    if (state == SHOW) stopShow();       // nie zwei Musiken gleichzeitig
    if (state == PAUSE) { state = IDLE; stateStart = millis(); }
    setVonAussen(!vonAussen);
  }
  else if (c == "heller" || c == "dunkler") {
    if (c == "heller" && helligkeit < 100) helligkeit += 10;
    if (c == "dunkler" && helligkeit > 10) helligkeit -= 10;
    setHelligkeit();
    prefs.putUChar("hell", helligkeit);
  }
  else if (c == "voll") { vollVonHand = !vollVonHand; setStrom(); }
  else if (c == "auto") licht = AUTOMATIK;
  else if (c == "fx") {                  // einen Effekt dauerhaft zeigen
    int n = arg.toInt();
    if (arg.length() && n >= 0 && n < NUM_EFFECTS) { festerEffekt = n; licht = EFFEKT; }
  }
  else if (c == "farbe" && arg.length() == 6) {   // RRGGBB, 000000 = aus
    festeFarbe = CRGB((uint32_t)strtoul(arg.c_str(), nullptr, 16));
    licht = FARBE;
  }
  if (c != "status") Serial.printf("Handy: %s %s\n", c.c_str(), arg.c_str());
  sendStatus();
}

void startWeb() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NAME, WIFI_PASS);
  server.on("/", []() {
    String page = FPSTR(PAGE);
    page.replace("%TRACKS%", String(numTracks));
    server.send(200, "text/html", page);
  });
  server.on("/cmd", handleCmd);
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302); });
  server.begin();
  Serial.printf("WLAN \"%s\" offen, Seite: http://%s\n", WIFI_NAME, WiFi.softAPIP().toString().c_str());
}

// ---------- Start ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT_PULLDOWN);   // ohne Sensor: sicher "keine Bewegung"
  pinMode(BUSY_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  prefs.begin("strip", false);
  lastTrack  = prefs.getUChar("last", 0);
  volume     = min(prefs.getUChar("vol", VOLUME), MAX_VOLUME);
  helligkeit = constrain(prefs.getUChar("hell", HELLIGKEIT), 10, 100);
  pirEnabled = prefs.getBool("pir", true);
  vonAussen  = prefs.getBool("aussen", false);

  FastLED.addLeds<WS2812B, STRIP_PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  set_mcu_power_mW(0);                // Grenze gilt nur für den Strip, nicht für den ESP32
  setStrom();                         // beginnt immer mit dem kleinen Wert
  setHelligkeit();
  FastLED.clear();
  leds[0] = CRGB::Red;                // Farbtest, stimmt die Reihenfolge nicht: GRB oben ändern
  leds[1] = CRGB::Green;
  leds[2] = CRGB::Blue;
  FastLED.show();

  dfSerial.begin(9600, SERIAL_8N1, DF_RX, DF_TX);
  delay(1000);
  Serial.println(player.begin(dfSerial) ? F("DFPlayer bereit.")
                                        : F("DFPlayer antwortet nicht - versuche es trotzdem. TX/RX vertauscht?"));
  // Ab hier nicht mehr auf Bestätigungen warten: Antwortet der Player nicht,
  // bleibt die Bibliothek sonst beim zweiten Befehl in einer Endlosschleife hängen.
  player.begin(dfSerial, false, false);
  delay(200);
  readTrackCount();
  player.volume(volume);

  randomSeed(esp_random());
  random16_set_seed(esp_random());
  Serial.printf("Zuletzt gespielt: Lied %u, Lautstärke %u, Helligkeit %u %%, Bewegungsmelder %s\n",
                lastTrack, volume, helligkeit, pirEnabled ? "AN" : "AUS");
  startMessung();
  startWeb();
}

// Berechnet das Bild für den Strip
void zeichne() {
  uint32_t t = millis() - stateStart;
  if (licht == FARBE)       fill_solid(leds, NUM_LEDS, festeFarbe);
  else if (licht == EFFEKT) EFFEKTE[festerEffekt](takt(t));
  else if (state == SHOW)   { if (!fxBlitz(millis() - effectStart)) EFFEKTE[effect](takt(t)); }
  else if (state == PAUSE)  fadeToBlackBy(leds, NUM_LEDS, 5);
  else                      fxRuhe(t);
}

// Fremde Musik: alle 100 ms nachsehen, ob ein Takt da ist
void pruefeAussen() {
  static uint32_t letzte = 0;
  if (!vonAussen || millis() - letzte < 100) return;
  letzte = millis();
  aussen.pruefe(musik.ton() ? musik.tempo : 0, musik.deutlich);
}

void loop() {
  server.handleClient();
  pruefeVersorgung();
  pruefeAussen();
  bool taste = buttonPressed();
  if (taste && vonAussen) { lichtTaste(); taste = false; }
  switch (state) {
    case IDLE:
      if (vonAussen) { if (aussen.laeuft) startLicht(false); }   // Bewegungsmelder startet hier kein Lied
      else if (taste || motion()) startShow();
      break;
    case SHOW:
      if (millis() - effectStart > EFFECT_TIME) naechsterEffekt();
      if (taste) startShow();       // nächstes Lied
      else if (showOver()) {
        if (vonAussen) { state = IDLE; stateStart = millis(); }   // ohne Pause wieder bereit
        else stopShow();
      }
      break;
    case PAUSE:
      if (taste) startShow();            // BOOT überspringt die Pause
      else if (millis() - stateStart > COOLDOWN) { state = IDLE; stateStart = millis(); }
      break;
  }
  zeichne();
  FastLED.show();
  delay(10);
}
