// Lok-Test: 5 s langsamste Fahrstufe vorwaerts, dann 5 s langsamste Fahrstufe rueckwaerts
// DCC an L6203: IO13 = IN1, IO12 = IN2 (von dcc.h gegenphasig getrieben)
#include <Arduino.h>
#define DCC_PIN_A  13
#define DCC_PIN_B  12
#define DCC_PIN_EN -1
#include "dcc.h"

uint16_t addr = 3;            // Lokadresse (a<n> zum Aendern)
uint8_t  step = 2;            // 128-Fahrstufen-Wert: 2 = langsamste Stufe (0 = Halt, 1 = Notstopp)
const uint32_t PHASE_MS = 5000;

enum State { IDLE, FWD, REV } state = IDLE;
uint32_t phaseStart = 0;

// 128-Fahrstufen-Befehl mit freiem Schrittwert
dcc::Packet slow(int dir, uint8_t stepVal) {
  dcc::Packet p; uint8_t i;
  if (addr <= 127) { p.data[0] = addr; i = 1; }
  else { p.data[0] = 0xC0 | (addr >> 8); p.data[1] = addr & 0xFF; i = 2; }
  p.data[i++] = 0x3F;
  p.data[i++] = (dir >= 0 ? 0x80 : 0x00) | stepVal;
  p.len = i; return p;
}

void startTest() {
  dcc::trackPower(true);
  state = FWD; phaseStart = millis();
  Serial.printf("START: Adresse %u, Stufe %u, 5 s vorwaerts\n", addr, step);
}

void stopAll() {
  state = IDLE;
  Serial.println("STOP");
}

void handleLine(String s) {
  s.trim(); if (!s.length()) return;
  int v = s.substring(1).toInt();
  switch (s[0]) {
    case 'g': startTest(); break;                       // Test starten
    case 'x': stopAll(); break;                         // Halt
    case 'a': addr = constrain(v, 0, 10239); Serial.printf("Adresse %u\n", addr); break;
    case 'b': addr = 0; Serial.println("Broadcast (Adresse 0): alle Decoder"); startTest(); break;
    case 'm': step = constrain(v, 2, 127);   Serial.printf("Stufe %u\n", step); break;
    case 'o': dcc::trackPower(false); stopAll(); Serial.println("Gleis AUS"); break;
    default:  Serial.println("g Test | b Broadcast-Test | x Halt | a<n> Adresse | m<2-127> Stufe | o Gleis aus");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
  dcc::begin();
  Serial.println("g Test starten | x Halt | a<n> Adresse | m<2-127> Stufe | o Gleis aus");
  Serial.println("Auto-Start in 5 s ...");
  delay(5000);
  startTest();
}

void loop() {
  if (Serial.available()) handleLine(Serial.readStringUntil('\n'));

  uint32_t t = millis() - phaseStart;
  if (state == FWD && t >= PHASE_MS) { state = REV; phaseStart = millis(); Serial.println("5 s rueckwaerts"); }
  else if (state == REV && t >= PHASE_MS) { state = IDLE; Serial.println("Fertig, Lok steht (g = nochmal)"); }

  if (dcc::wantsPacket()) {
    static uint8_t n = 0;
    uint8_t k = n++ % 4;
    if (k == 3) { dcc::submit(dcc::idle()); }
    else if (k == 1 && addr != 0) { dcc::submit(dcc::functions(addr, 1, 0)); }   // F0 (Licht) an
    else switch (state) {
      case FWD:  dcc::submit(slow(+1, step)); break;
      case REV:  dcc::submit(slow(-1, step)); break;
      default:   dcc::submit(slow(+1, 0));    break;   // Halt
    }
  }
}
