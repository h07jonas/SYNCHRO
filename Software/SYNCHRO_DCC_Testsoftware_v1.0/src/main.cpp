// Lok-Rampentest + Einschalttest (hart vs. sanft)
//   g = Rampe: vorwaerts 1 % -> 25 %, Stopp, rueckwaerts 1 % -> 25 %, Stopp, Endlosschleife
//   c = Einschalttest: 5x hart, dann 5x sanft einschalten, Latch-Ausloesungen zaehlen
// DCC an L6203: IO13 = IN1, IO12 = IN2
#include <Arduino.h>
#define DCC_PIN_A  13
#define DCC_PIN_B  12
#define DCC_PIN_EN -1
#include "dcc.h"

uint16_t addr = 3;                       // Lokadresse (Werkseinstellung DH10C: 3)
float    pctStart = 1.0f;                // Rampe Start in %
float    pctEnd   = 25.0f;               // Rampe Ende in %
uint32_t rampMs   = 10000;               // Dauer einer Rampe
uint32_t pauseMs  = 1000;                // Stillstand zwischen den Rampen

enum Phase { RAMP_FWD, STOP_FWD, RAMP_REV, STOP_REV } phase = RAMP_FWD;
bool running = false;                    // Rampe laeuft erst nach "g"
uint32_t phaseStart = 0;

// --- Einschalttest: hart vs. sanft, mehrere Durchlaeufe ---
#define FAULT_PIN -1          // falls das Latch-Signal am ESP32 haengt: Pin eintragen (LOW/HIGH je nach Schaltung)
const int RUNS_PER_MODE = 5;
const uint32_t OFF_MS = 2000;     // Gleis aus, Kondensatoren entladen
const uint32_t SOFT_IDLE_MS = 1500;
const uint32_t RUN_MS = 5000;

enum TestState { T_OFF, T_STARTUP, T_RUN, T_DONE } tState = T_DONE;
int  tMode = 0;                   // 0 = hart, 1 = sanft
int  tRun  = 0;
uint32_t tStart = 0;
int  trips[2] = {0, 0};

// Prozent -> 128-Fahrstufen-Wert (2..127; 1 % ~ Stufe 2, 25 % ~ Stufe 33)
uint8_t stepFor(float pct) {
  int s = (int)(pct * 126.0f / 100.0f + 0.5f);
  if (s < 1) s = 1;
  if (s > 126) s = 126;
  return s + 1;
}

dcc::Packet makeSpeed(int dir, uint8_t stepVal) {
  dcc::Packet p; uint8_t i;
  if (addr <= 127) { p.data[0] = addr; i = 1; }
  else { p.data[0] = 0xC0 | (addr >> 8); p.data[1] = addr & 0xFF; i = 2; }
  p.data[i++] = 0x3F;
  p.data[i++] = (dir >= 0 ? 0x80 : 0x00) | stepVal;
  p.len = i; return p;
}

void setPhase(Phase p) {
  phase = p; phaseStart = millis();
  const char* names[] = {"vorwaerts Rampe", "Stopp", "rueckwaerts Rampe", "Stopp"};
  Serial.printf("%s\n", names[p]);
}

void testBegin() {
  running = false;
  tMode = 0; tRun = 0; trips[0] = trips[1] = 0;
  tState = T_OFF; tStart = millis();
  dcc::trackPower(false);
  Serial.println("TEST gestartet: 5x hart, dann 5x sanft");
}

bool faultActive() {
#if FAULT_PIN >= 0
  return digitalRead(FAULT_PIN) == LOW;     // Polaritaet anpassen
#else
  return false;
#endif
}

void testLoop() {
  uint32_t t = millis() - tStart;
  switch (tState) {
    case T_OFF:
      if (t >= OFF_MS) {
        dcc::trackPower(true);
        tState = T_STARTUP; tStart = millis();
        Serial.printf("Modus %s, Durchlauf %d/%d: Gleis EIN\n", tMode ? "sanft" : "hart", tRun + 1, RUNS_PER_MODE);
      }
      break;
    case T_STARTUP:
      if (faultActive()) { trips[tMode]++; Serial.println("  -> Latch ausgeloest"); tState = T_OFF; tStart = millis(); dcc::trackPower(false); tRun++; }
      else if (t >= (tMode ? SOFT_IDLE_MS : 0)) { tState = T_RUN; tStart = millis(); }
      break;
    case T_RUN:
      if (faultActive()) { trips[tMode]++; Serial.println("  -> Latch ausgeloest"); tState = T_OFF; tStart = millis(); dcc::trackPower(false); tRun++; }
      else if (t >= RUN_MS) { Serial.println("  -> ok"); tState = T_OFF; tStart = millis(); dcc::trackPower(false); tRun++; }
      break;
    default: return;
  }
  if (tRun >= RUNS_PER_MODE) {
    tRun = 0;
    if (tMode == 0) tMode = 1;
    else { tState = T_DONE; dcc::trackPower(false);
           Serial.printf("ERGEBNIS: hart %d/%d ausgeloest, sanft %d/%d ausgeloest\n", trips[0], RUNS_PER_MODE, trips[1], RUNS_PER_MODE); }
  }
}

void handleLine(String s) {
  s.trim(); if (!s.length()) return;
  int v = s.substring(1).toInt();
  switch (s[0]) {
    case 'x': running = false; tState = T_DONE; Serial.println("HALT (g = Rampe, c = Test)"); break;
    case 'g': tState = T_DONE; running = true; dcc::trackPower(true); setPhase(RAMP_FWD); break;
    case 'c': testBegin(); break;
    case 'l':                                          // Latch von Hand melden (kein Fault-Pin vorhanden)
      if (tState != T_DONE) { trips[tMode]++; Serial.printf("  -> Latch notiert (%s)\n", tMode ? "sanft" : "hart"); }
      break;
    case 'o': running = false; tState = T_DONE; dcc::trackPower(false); Serial.println("Gleis AUS"); break;
    case 'a': addr = constrain(v, 0, 10239); Serial.printf("Adresse %u\n", addr); break;
    case 'p': pctEnd = constrain(v, 2, 100); Serial.printf("Ende %.0f %%\n", pctEnd); break;
    case 't': rampMs = constrain(v, 1, 600) * 1000UL; Serial.printf("Rampe %u s\n", (unsigned)(rampMs / 1000)); break;
    default:  Serial.println("g Rampe | c Einschalttest | l Latch melden | x Halt | o Gleis aus | a<n> Adresse | p<%> Endtempo | t<s> Rampendauer");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
#if FAULT_PIN >= 0
  pinMode(FAULT_PIN, INPUT_PULLUP);
#endif
  dcc::begin();                          // Gleis bleibt AUS bis "g" oder "c"
  Serial.println("g Rampe | c Einschalttest | x Halt | o Gleis aus | a<n> Adresse | p<%> Endtempo | t<s> Rampendauer");
}

void loop() {
  if (Serial.available()) handleLine(Serial.readStringUntil('\n'));
  testLoop();

  uint32_t t = millis() - phaseStart;
  uint8_t  stepVal = 0;
  int      dir = (phase == RAMP_FWD || phase == STOP_FWD) ? +1 : -1;

  if (running) {
    switch (phase) {
      case RAMP_FWD:
      case RAMP_REV: {
        float f = t >= rampMs ? 1.0f : (float)t / (float)rampMs;
        stepVal = stepFor(pctStart + (pctEnd - pctStart) * f);
        if (t >= rampMs) setPhase(phase == RAMP_FWD ? STOP_FWD : STOP_REV);
        break;
      }
      case STOP_FWD:
      case STOP_REV:
        stepVal = 0;                                   // direkt Stopp
        if (t >= pauseMs) setPhase(phase == STOP_FWD ? RAMP_REV : RAMP_FWD);
        break;
    }
  }

  if (dcc::wantsPacket()) {
    static uint8_t n = 0;
    uint8_t k = n++ % 4;
    if (tState != T_DONE) {                              // Einschalttest
      bool idleOnly = (tState == T_STARTUP && tMode == 1);
      if (idleOnly || k == 3) dcc::submit(dcc::idle());
      else dcc::submit(makeSpeed(+1, 33));               // Tempo direkt (25 %), ohne Rampe
    } else {                                             // Rampe / Stillstand
      if (k == 3)      dcc::submit(dcc::idle());
      else if (k == 1) dcc::submit(dcc::functions(addr, 1, 0));   // F0 Licht an
      else             dcc::submit(makeSpeed(dir, stepVal));
    }
  }
}
