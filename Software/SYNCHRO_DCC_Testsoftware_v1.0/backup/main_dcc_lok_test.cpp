// Lok-Test: DCC an L6203 (IO13 = IN1, IO12 = IN2, von dcc.h automatisch invertiert zu IO13)
#include <Arduino.h>
#define DCC_PIN_A  13
#define DCC_PIN_B  12
#define DCC_PIN_EN -1
#include "dcc.h"

uint16_t addr  = 3;      // Adresse der Lok (DH10C-3: laut meinem Wissen ab Werk 3, bitte im Datenblatt prüfen)
uint8_t  pct   = 0;      // Geschwindigkeit 0..100 %
int      dir   = 1;      // 1 vorwärts, -1 rückwärts
bool     light = true;   // F0

void help() {
  Serial.println("e = Gleis EIN | x = Gleis AUS | a<n> Adresse | s<0-100> Tempo | q Stop");
  Serial.println("f vorwaerts | r rueckwaerts | l Licht an/aus | h Hilfe");
}

void handleLine(String s) {
  s.trim(); if (!s.length()) return;
  int v = s.substring(1).toInt();
  switch (s[0]) {
    case 'e': dcc::trackPower(true);  break;
    case 'x': pct = 0; dcc::trackPower(false); break;
    case 'a': addr = constrain(v, 1, 10239); break;
    case 's': pct  = constrain(v, 0, 100);   break;
    case 'q': pct = 0; break;
    case 'f': dir = 1;  break;
    case 'r': dir = -1; break;
    case 'l': light = !light; break;
    default:  help(); return;
  }
  Serial.printf("Adresse %u | Tempo %u%% | %s | Licht %s\n", addr, pct, dir > 0 ? "vor" : "rueck", light ? "an" : "aus");
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
  dcc::begin();            // Gleis bleibt AUS bis "e"
  help();
}

void loop() {
  if (Serial.available()) handleLine(Serial.readStringUntil('\n'));
  if (dcc::wantsPacket()) {
    static uint8_t step = 0;
    switch (step++ % 4) {
      case 0: case 2: dcc::submit(dcc::speed(addr, pct, dir)); break;
      case 1:         dcc::submit(dcc::functions(addr, light ? 1 : 0, 0)); break;
      default:        dcc::submit(dcc::idle());
    }
  }
}
