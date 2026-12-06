// Lok-Suchlauf: alle 10 s eine andere Einstellung, Lok faehrt vorwaerts.
// Adresse, Befehlsformat (128/28/14 Fahrstufen) und Tempo werden durchprobiert.
// DCC an L6203: IO13 = IN1, IO12 = IN2
#include <Arduino.h>
#define DCC_PIN_A  13
#define DCC_PIN_B  12
#define DCC_PIN_EN -1
#include "dcc.h"

struct Test { uint16_t addr; uint8_t mode; uint8_t val; };   // mode: 128, 28 oder 14; val = Fahrstufe
const Test tests[] = {
  {0, 128, 60}, {0, 28, 14}, {0, 14, 8},        // Broadcast, alle Formate
  {3, 128, 60}, {3, 28, 14}, {3, 14, 8},        // Adresse 3 (Werkseinstellung)
  {3, 128, 80}, {3, 128, 2},                    // Adresse 3 schneller und langsamste Stufe
  {1, 128, 60}, {2, 128, 60}, {4, 128, 60}, {5, 128, 60},
  {6, 128, 60}, {7, 128, 60}, {8, 128, 60}, {9, 128, 60}, {10, 128, 60},
};
const int N = sizeof(tests) / sizeof(tests[0]);
const uint32_t STEP_MS = 10000;

int cur = -1;
uint32_t stepStart = 0;
bool running = true;

dcc::Packet makeSpeed(const Test& t, int dir) {
  dcc::Packet p; uint8_t i;
  if (t.addr <= 127) { p.data[0] = t.addr; i = 1; }
  else { p.data[0] = 0xC0 | (t.addr >> 8); p.data[1] = t.addr & 0xFF; i = 2; }
  if (t.mode == 128) {
    p.data[i++] = 0x3F;
    p.data[i++] = (dir >= 0 ? 0x80 : 0x00) | t.val;                       // 2..127
  } else if (t.mode == 28) {
    uint8_t m = t.val + 3;                                                 // Fahrstufe 1..28
    p.data[i++] = 0x40 | (dir >= 0 ? 0x20 : 0) | ((m & 1) << 4) | (m >> 1);
  } else {
    p.data[i++] = 0x40 | (dir >= 0 ? 0x20 : 0) | (t.val + 1);              // Fahrstufe 1..14
  }
  p.len = i; return p;
}

void nextStep() {
  cur = (cur + 1) % N;
  stepStart = millis();
  const Test& t = tests[cur];
  Serial.printf("SCHRITT %d/%d | Adresse %u | %u Fahrstufen | Stufe %u | t=%lu ms\n",
                cur + 1, N, t.addr, t.mode, t.val, (unsigned long)millis());
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
  dcc::begin();
  Serial.println("Suchlauf: alle 10 s neue Einstellung. x = Halt");
  delay(3000);
  dcc::trackPower(true);
  nextStep();
}

void loop() {
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n'); s.trim();
    if (s == "x") { running = false; Serial.println("HALT"); }
    if (s == "g") { running = true; cur = -1; nextStep(); }
  }
  if (running && millis() - stepStart >= STEP_MS) nextStep();

  if (dcc::wantsPacket()) {
    static uint8_t n = 0;
    uint8_t k = n++ % 4;
    const Test& t = tests[cur];
    if (!running) dcc::submit(makeSpeed({3, 128, 0}, +1));
    else if (k == 3) dcc::submit(dcc::idle());
    else if (k == 1 && t.addr != 0) dcc::submit(dcc::functions(t.addr, 1, 0));
    else dcc::submit(makeSpeed(t, +1));
  }
}
