/*
  WICHTELDISKO  –  AZ-Delivery ESP32 DevKitC V4 (ESP32-WROOM-32, 38 Pins)
  ------------------------------------------------------------
  6 Micro-Lichterketten einzeln + DFPlayer Mini (mono) + PIR

  Ablauf:
    Ruhe     -> Lichterketten glimmen und atmen leise
    Trigger  -> Bewegungsmelder (PIR) oder BOOT-Taste zum Testen
    Show     -> zufälliges Lied + Lichteffekte im Takt,
                endet mit dem Lied (BUSY-Pin), spätestens nach MAX_SHOW
    Pause    -> 20 s Sperrzeit, dann wieder Ruhe
    BOOT     -> in Show oder Pause: sofort nächstes Lied
    Handy    -> WLAN "WichtelDisko" verbinden, im Browser 192.168.4.1 öffnen:
                Start/nächstes Lied, Lied wählen, Stopp, Lautstärke,
                Bewegungsmelder an/aus

  Arduino IDE:
    Board-Paket "esp32" von Espressif (Version 3.x)
    Board: "ESP32 Dev Module"
    Bibliothek: DFRobotDFPlayerMini

  AUFBAU / KANÄLE
  ------------------------------------------------------------
    Kanal 1  GPIO 25 : Gerüst, Ring 1 (Kette 1)
    Kanal 2  GPIO 26 : Gerüst, Ring 2 (Kette 2)
    Kanal 3  GPIO 27 : Gerüst, Ring 3 (Kette 3)
    Kanal 4  GPIO 32 : Gerüst, Ring 4 (Kette 4)
    Kanal 5  GPIO 33 : Tanzfläche links,  Kette 5
    Kanal 6  GPIO 23 : Tanzfläche rechts, Kette 6

  Würfel 30 cm. Ecken: VL/VR = vorne links/rechts, HL/HR = hinten
  links/rechts, u = unten, o = oben. Jede Gerüst-Kette ist ein Ring
  über 6 Kanten (180 cm), jede Kante trägt genau 2 Ketten (versetzt):
    Ring 1: VLu > VRu > VRo > HRo > HLo > HLu > VLu
    Ring 2: HRu > HLu > HLo > VLo > VRo > VRu > HRu
    Ring 3: VRu > HRu > HRo > HLo > VLo > VLu > VRu
    Ring 4: HLu > VLu > VLo > VRo > HRo > HRu > HLu

  Pro Kanal (6x aufbauen):
    GPIO   -> 220 Ω -> Gate MOSFET (BS170 oder 2N7000)
    Gate   -> 10 kΩ -> GND
    Source -> GND
    Drain  -> 47 Ω -> Minus-Draht der Kette
    Plus-Draht der Kette -> +5V
    (Reihenfolge Kette/Widerstand ist egal, so sitzt alles auf der Platine)

    Pinbelegung (flache Seite zu dir, Beinchen nach unten, von links):
      BS170 : Drain - Gate - Source
      2N7000: Source - Gate - Drain      (Achtung, umgekehrt!)

  DFPlayer Mini (mono, an ca. 4 V: 5V über Diode 1N4007, Ring zum DFPlayer.
  An 3,3 V bricht die Spannung beim Abspielen ein, an vollen 5 V wird er warm.)
    VCC  -> Diode 1N4007 -> 5V
    GND  -> GND
    TX   -> GPIO 16 (RX2) über 1 kΩ
    RX   -> GPIO 17 (TX2) über 1 kΩ
    BUSY -> GPIO 19 über 1 kΩ
    Elko 100 µF direkt an VCC/GND (Minus an GND) als Puffer
    SPK1 / SPK2 -> beide Lautsprecher PARALLEL (Plus an Plus, Minus an Minus)
    DAC_L / DAC_R bleiben frei

  PIR HC-SR501
    VCC -> 5V,  GND -> GND,  OUT -> GPIO 13
    Zeit-Poti ganz nach links, ca. 1 min Aufwärmzeit

  Board: 5V vom Netzteil an Pin "5V".  Alle GND verbinden!  Netzteil 5V / 2A.

  SD-KARTE (FAT32): /mp3/0001.mp3, /mp3/0002.mp3, ...
*/

#include <DFRobotDFPlayerMini.h>
#include <WiFi.h>
#include <WebServer.h>
#include "webseite.h"   // Handy-Seite
#include <Preferences.h>   // merkt sich das letzte Lied, auch nach Stromausfall

// ---------- Pins ----------
const uint8_t NUM_CH = 6;
const uint8_t CH_PINS[NUM_CH] = { 25, 26, 27, 32, 33, 23 };
enum { G1 = 0, G2, G3, G4, FL, FR };   // Gerüst-Ringe 1–4, Floor links/rechts

#define DF_RX       16   // <- TX vom DFPlayer
#define DF_TX       17   // -> RX vom DFPlayer (über 1 kΩ)
#define BUSY_PIN    19   // LOW = Lied läuft
#define PIR_PIN     13
#define BUTTON_PIN  0    // BOOT-Taste

// ---------- Einstellungen ----------
const uint8_t  FALLBACK_TRACKS = 13;   // Anzahl Lieder, falls der DFPlayer sie nicht meldet
const uint8_t  MAX_TRACKS   = 99;      // höhere Meldungen gelten als Fehler
const uint8_t  VOLUME       = 26;      // 0–30, Startwert (danach gilt der am Handy eingestellte)
const uint8_t  MAX_VOLUME   = 26;      // lauter geht es auch per Handy nicht
const uint16_t BPM          = 120;     // Takt der Lichteffekte
const uint8_t  MAX_LEVEL    = 255;     // maximale Helligkeit 0–255
const uint8_t  IDLE_LEVEL   = 40;      // Helligkeit im Ruhemodus
const uint32_t FALLBACK_SHOW = 60000;  // ms, falls BUSY nicht angeschlossen
const uint32_t MAX_SHOW     = 120000;  // ms, Show endet spätestens hier
const uint32_t COOLDOWN     = 20000;   // ms
const uint32_t EFFECT_TIME  = 8000;    // ms pro Effekt
const uint32_t PIR_WARMUP   = 60000;   // ms nach dem Einschalten: Bewegungsmelder ignorieren
const uint32_t PIR_STEADY   = 300;     // ms, so lange muss "Bewegung" anliegen

// Handy-Steuerung: eigenes WLAN der Disko, Seite unter http://192.168.4.1
const char *WIFI_NAME = "WichtelDisko";
const char *WIFI_PASS = "snorre2026";  // mindestens 8 Zeichen

// ---------- Globale Variablen ----------
HardwareSerial dfSerial(2);
DFRobotDFPlayerMini player;
Preferences prefs;
uint8_t lastTrack = 0;       // zuletzt gespieltes Lied (0 = noch keins)
uint8_t numTracks = FALLBACK_TRACKS;  // wird beim Start vom DFPlayer abgefragt
uint8_t volume = VOLUME;     // aktuelle Lautstärke, per Handy änderbar
bool pirEnabled = true;      // Bewegungsmelder per Handy abschaltbar
bool manual = false;         // Licht von Hand (Handy) statt Effekte
uint8_t manualMask = 0;      // Bit 0..5 = Kanal an
WebServer server(80);

enum State { IDLE, SHOW, PAUSE };
State state = IDLE;
uint32_t stateStart  = 0;
uint32_t effectStart = 0;
uint8_t  effect      = 0;
const uint8_t NUM_EFFECTS = 7;

bool     busySeen  = false;   // hat der DFPlayer "spielt" gemeldet?
uint32_t busyHighSince = 0;

uint8_t level[NUM_CH] = { 0 };

// ---------- Hilfsfunktionen ----------
uint32_t beatMs()    { return 60000UL / BPM; }
uint32_t showTime()  { return millis() - stateStart; }
uint32_t beatCount() { return showTime() / beatMs(); }
float    beatPhase() { return (showTime() % beatMs()) / (float)beatMs(); }  // 0..1
uint8_t  decay()     { float p = 1.0 - beatPhase(); return p * p * 255; }   // Blitz, der abklingt

// Helligkeit mit Gamma-Korrektur
void setCh(uint8_t ch, uint8_t v) {
  level[ch] = v;
  uint16_t g = (uint16_t)v * v / 255;
  ledcWrite(CH_PINS[ch], (uint32_t)g * MAX_LEVEL / 255);
}
void setAll(uint8_t v) { for (uint8_t i = 0; i < NUM_CH; i++) setCh(i, v); }
void setFrame(uint8_t v) { for (uint8_t i = G1; i <= G4; i++) setCh(i, v); }
void setFloor(uint8_t v) { setCh(FL, v); setCh(FR, v); }

// Sinuswelle 0..255
uint8_t wave(float hz, float offset) {
  float s = sin(2 * PI * (hz * millis() / 1000.0 + offset));
  return (uint8_t)((s + 1) * 127.5);
}

// ---------- Effekte ----------
// 1) Karussell: Ringe in der Reihenfolge 1,3,2,4 -> das Licht wandert
//    unten und oben im Kreis um den Würfel; Tanzfläche links/rechts
void fxChase() {
  uint8_t step = (showTime() / (beatMs() / 2)) % 4;   // halber Beat pro Schritt
  const uint8_t order[4] = { G1, G3, G2, G4 };
  for (uint8_t i = 0; i < 4; i++) setCh(order[i], i == step ? 255 : 15);
  bool left = beatCount() % 2;
  setCh(FL, left ? decay() : 10);
  setCh(FR, left ? 10 : decay());
}

// 2) Puls: alles blitzt auf dem Beat
void fxPulse() {
  setAll(decay());
}

// 3) Wechselblinker: Ringe 1+2 gegen 3+4 -> auf allen waagerechten
//    Kanten springt das Licht zwischen den versetzten LEDs hin und her
void fxAlternate() {
  bool a = beatCount() % 2;
  setCh(G1, a ? 255 : 10);  setCh(G2, a ? 255 : 10);
  setCh(G3, a ? 10 : 255);  setCh(G4, a ? 10 : 255);
  setCh(FL, a ? 10 : 200);  setCh(FR, a ? 200 : 10);
}

// 4) Sprung: Tanzfläche -> Ringe 1+2 -> Ringe 3+4 -> alles
void fxRise() {
  uint8_t step = beatCount() % 4;
  setFloor(step == 0 || step == 3 ? decay() : 10);
  uint8_t a = (step == 1 || step == 3) ? decay() : 10;
  uint8_t b = (step == 2 || step == 3) ? decay() : 10;
  setCh(G1, a); setCh(G2, a);
  setCh(G3, b); setCh(G4, b);
}

// 5) Welle: weiches Wogen durch alle 6 Kanäle
void fxWave() {
  float hz = BPM / 120.0;
  const uint8_t order[NUM_CH] = { FL, G1, G3, FR, G2, G4 };
  for (uint8_t i = 0; i < NUM_CH; i++) setCh(order[i], wave(hz, i / (float)NUM_CH));
}

// 6) Funkeln: zufällige Kette blitzt im halben Takt
uint32_t lastSparkle = 0;
void fxSparkle() {
  for (uint8_t i = 0; i < NUM_CH; i++) setCh(i, level[i] > 12 ? level[i] - 12 : 0);
  if (millis() - lastSparkle > beatMs() / 2) {
    lastSparkle = millis();
    setCh(random(NUM_CH), 255);
  }
}

// 7) Bass-Boden: Tanzfläche hämmert im Takt, Gerüst atmet langsam
void fxFloorBass() {
  setFloor(decay());
  for (uint8_t i = G1; i <= G4; i++) setCh(i, 20 + wave(0.25, i / 4.0) / 3);
}

// Kurzes Stroboskop beim Effektwechsel
bool strobe() {
  if (millis() - effectStart < 400) {
    setAll(((millis() / 50) % 2) ? 255 : 0);
    return true;
  }
  return false;
}

// Ruhemodus: leises Atmen, Tanzfläche etwas heller
void fxIdle() {
  for (uint8_t i = G1; i <= G4; i++)
    setCh(i, 6 + (uint16_t)wave(0.15, i / 4.0) * (IDLE_LEVEL - 6) / 255);
  setFloor(10 + (uint16_t)wave(0.1, 0) * (IDLE_LEVEL + 10) / 255);
}

// ---------- Ablauf ----------
// Zufälliges Lied, aber nie dasselbe wie beim letzten Mal
uint8_t pickTrack() {
  uint8_t t = 1;
  if (numTracks > 1) {
    do { t = random(1, numTracks + 1); } while (t == lastTrack);
  }
  lastTrack = t;
  prefs.putUChar("last", t);   // im Flash speichern
  return t;
}

void startShow(uint8_t track = 0) {   // 0 = zufälliges Lied
  state = SHOW;
  manual = false;                     // Show bringt immer die Lichteffekte zurück
  stateStart = effectStart = millis();
  effect = 0;
  busySeen = false;
  busyHighSince = 0;
  if (track == 0) track = pickTrack();
  else { lastTrack = track; prefs.putUChar("last", track); }
  player.playMp3Folder(track);
  Serial.printf("Disko an! Lied %u\n", track);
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

bool triggered() {
  return motion() || buttonPressed();
}

// Ist die Show vorbei?
bool showOver() {
  uint32_t t = showTime();
  if (t > MAX_SHOW) return true;

  bool playing = digitalRead(BUSY_PIN) == LOW;
  if (playing) { busySeen = true; busyHighSince = 0; }

  if (busySeen) {
    // Lied ist zu Ende, wenn BUSY eine halbe Sekunde HIGH bleibt
    if (!playing) {
      if (busyHighSince == 0) busyHighSince = millis();
      if (millis() - busyHighSince > 500) return true;
    }
    return false;
  }
  // BUSY hat nie "spielt" gemeldet -> feste Showdauer
  return t > FALLBACK_SHOW;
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

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT_PULLDOWN);   // ohne Sensor: sicher "keine Bewegung"
  pinMode(BUSY_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  for (uint8_t i = 0; i < NUM_CH; i++) {
    ledcAttach(CH_PINS[i], 1000, 8);   // 1 kHz, 8 Bit
    setCh(i, 0);
  }

  dfSerial.begin(9600, SERIAL_8N1, DF_RX, DF_TX);
  delay(1000);
  if (player.begin(dfSerial)) {
    Serial.println(F("DFPlayer bereit."));
  } else {
    // Diagnose: vielleicht sind TX und RX vertauscht gesteckt
    dfSerial.end();
    dfSerial.begin(9600, SERIAL_8N1, DF_TX, DF_RX);
    delay(500);
    if (player.begin(dfSerial)) {
      Serial.println(F("DFPlayer antwortet nur mit VERTAUSCHTEN Leitungen: TX/RX umstecken!"));
    } else {
      dfSerial.end();
      dfSerial.begin(9600, SERIAL_8N1, DF_RX, DF_TX);
      Serial.println(F("DFPlayer antwortet auch vertauscht nicht."));
    }
    // Viele Nachbauten antworten nicht korrekt, spielen aber trotzdem.
    Serial.println(F("DFPlayer antwortet nicht - versuche es trotzdem."));
  }
  // Ab hier nicht mehr auf Bestätigungen warten: Antwortet der Player nicht,
  // bleibt die Bibliothek sonst beim zweiten Befehl in einer Endlosschleife hängen.
  player.begin(dfSerial, false, false);
  delay(200);
  readTrackCount();

  prefs.begin("disko", false);
  lastTrack = prefs.getUChar("last", 0);
  volume = prefs.getUChar("vol", VOLUME);   // vom Handy eingestellte Lautstärke
  if (volume > MAX_VOLUME) volume = MAX_VOLUME;
  player.volume(volume);
  pirEnabled = prefs.getBool("pir", true);
  randomSeed(esp_random());
  Serial.printf("Zuletzt gespielt: Lied %u, Lautstärke %u, Bewegungsmelder %s\n",
                lastTrack, volume, pirEnabled ? "AN" : "AUS");

  startWeb();
}

// ---------- Handy-Steuerung ----------
// Die Seite selbst steht in webseite.h

void sendStatus() {
  char buf[96];
  snprintf(buf, sizeof(buf), "{\"state\":%d,\"track\":%u,\"vol\":%u,\"pir\":%s,\"man\":%s,\"mask\":%u}",
           state, lastTrack, (volume * 100 + MAX_VOLUME / 2) / MAX_VOLUME, pirEnabled ? "true" : "false",
           manual ? "true" : "false", manualMask);
  server.send(200, "application/json", buf);
}

void handleCmd() {
  String c = server.arg("c");
  if (c == "next") startShow();
  else if (c == "play") {
    int t = server.arg("t").toInt();
    if (t >= 1 && t <= numTracks) startShow(t);
  }
  else if (c == "stop") { if (state == SHOW) stopShow(); }
  else if (c == "volup" || c == "voldown") {
    if (c == "volup" && volume < MAX_VOLUME) volume++;
    if (c == "voldown" && volume > 0) volume--;
    player.volume(volume);
    prefs.putUChar("vol", volume);   // bleibt auch nach dem Ausschalten
  }
  else if (c == "pir") {
    pirEnabled = !pirEnabled;
    prefs.putBool("pir", pirEnabled);   // bleibt auch nach dem Ausstecken
  }
  else if (c == "light") {               // einzelne Kette umschalten
    int ch = server.arg("t").toInt();
    if (!manual) { manual = true; manualMask = 0; }
    if (ch >= 0 && ch < NUM_CH) manualMask ^= (1 << ch);
  }
  else if (c == "allon")  { manual = true; manualMask = (1 << NUM_CH) - 1; }
  else if (c == "alloff") { manual = true; manualMask = 0; }
  else if (c == "auto")   manual = false;
  if (c != "status") Serial.printf("Handy: %s\n", c.c_str());
  sendStatus();
}

void startWeb() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NAME, WIFI_PASS);
  WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t) {
    if (e == ARDUINO_EVENT_WIFI_AP_STACONNECTED) Serial.println(F("Handy mit WLAN verbunden."));
    if (e == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) Serial.println(F("Handy hat IP-Adresse bekommen."));
    if (e == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) Serial.println(F("Handy getrennt."));
  });
  server.on("/", []() {
    Serial.println(F("Seite angefragt."));
    String page = FPSTR(PAGE);
    page.replace("%TRACKS%", String(numTracks));
    server.send(200, "text/html", page);
  });
  server.on("/cmd", handleCmd);
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302); });
  server.begin();
  Serial.printf("WLAN \"%s\" offen, Seite: http://%s\n", WIFI_NAME,
                WiFi.softAPIP().toString().c_str());
}

// Diagnose: meldet jede Änderung an Bewegungsmelder, BOOT-Taste und BUSY
void logInputs() {
  static int8_t lastPir = -1, lastBtn = -1, lastBusy = -1, lastState = -1;
  int8_t pir = digitalRead(PIR_PIN), btn = digitalRead(BUTTON_PIN), busy = digitalRead(BUSY_PIN);
  if (pir != lastPir || btn != lastBtn || busy != lastBusy || state != lastState) {
    static const char *names[] = { "Warten", "Show", "Pause" };
    Serial.printf("[%lu s] Bewegung=%s  BOOT=%s  BUSY=%s  Zustand=%s\n",
                  millis() / 1000, pir ? "ja" : "nein", btn ? "los" : "GEDRUECKT",
                  busy ? "still" : "SPIELT", names[state]);
    lastPir = pir; lastBtn = btn; lastBusy = busy; lastState = state;
  }
}

void loop() {
  server.handleClient();
  logInputs();
  switch (state) {
    case IDLE:
      if (!manual) fxIdle();
      if (triggered()) startShow();
      break;

    case SHOW:
      if (millis() - effectStart > EFFECT_TIME) {
        effect = (effect + 1) % NUM_EFFECTS;
        effectStart = millis();
      }
      if (!manual && !strobe()) {
        switch (effect) {
          case 0: fxChase();     break;
          case 1: fxPulse();     break;
          case 2: fxAlternate(); break;
          case 3: fxRise();      break;
          case 4: fxWave();      break;
          case 5: fxSparkle();   break;
          case 6: fxFloorBass(); break;
        }
      }
      if (buttonPressed()) startShow();      // BOOT während der Show: nächstes Lied
      else if (showOver()) stopShow();
      break;

    case PAUSE:
      if (!manual) for (uint8_t i = 0; i < NUM_CH; i++) setCh(i, level[i] > 2 ? level[i] - 2 : 0);
      if (buttonPressed()) startShow();      // BOOT überspringt die Pause
      else if (millis() - stateStart > COOLDOWN) state = IDLE;
      break;
  }
  if (manual)
    for (uint8_t i = 0; i < NUM_CH; i++) setCh(i, (manualMask >> i) & 1 ? 255 : 0);
  delay(10);
}
