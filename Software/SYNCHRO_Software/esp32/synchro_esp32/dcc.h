// DCC-Signalerzeugung für ESP32 (Arduino-ESP32 Core 3.x) – läuft auf ESP32, S2, S3, C3, C6.
//
// Ausgang: zwei komplementäre Pins (A/B) für die H-Brücke bzw. die Treiber-ICs der SYNCHRO-Zentrale.
// Pins werden automatisch nach Chip gewählt. Überschreiben: vor #include "dcc.h" definieren
// (oder oben in synchro_esp32.ino).
//
//   Klassischer ESP32 (DevKit)      : A=25, B=26, EN=27
//   ESP32-S3 / S2 / C3 / C6 (Zentrale): A=4,  B=5,  EN=-1 (kein Enable-Pin; "Gleis aus" = beide Pins LOW)
#pragma once
#include <Arduino.h>

#ifndef DCC_PIN_A
  #if CONFIG_IDF_TARGET_ESP32
    #define DCC_PIN_A   25
    #define DCC_PIN_B   26
    #define DCC_PIN_EN  27     // HIGH = Gleis an, -1 = kein Enable-Pin
  #else
    #define DCC_PIN_A   4      // SYNCHRO-Zentrale: IO4 → Z_Out_DCC_Signal_A
    #define DCC_PIN_B   5      // SYNCHRO-Zentrale: IO5 → Z_Out_DCC_Signal_B
    #define DCC_PIN_EN  -1
  #endif
#endif

namespace dcc {

struct Packet { uint8_t data[6]; uint8_t len; };

// ── ISR-Seite ──────────────────────────────────────────────
// Ein Timer-Tick = 58 µs = Halbbit einer "1". Eine "0" dauert 2 Ticks pro Halbbit (116 µs, laut NMRA erlaubt).
static hw_timer_t* timer = nullptr;
static volatile uint8_t bits[96];
static volatile uint8_t bitCount = 0, bitIdx = 0, phase = 0, curBit = 1, hold = 0;
static volatile uint8_t nextBits[96];
static volatile uint8_t nextCount = 0;
static volatile bool    nextReady = false;
static volatile bool    outputOn = false;

static void IRAM_ATTR onTick() {
  if (hold) { hold--; return; }
  bool level;
  if (phase == 0) {                          // Beginn eines neuen Bits
    if (bitIdx >= bitCount) {                // Paket zu Ende → nächstes übernehmen (sonst wiederholen)
      if (nextReady) {
        for (uint8_t i = 0; i < nextCount; i++) bits[i] = nextBits[i];
        bitCount = nextCount; nextReady = false;
      }
      bitIdx = 0;
    }
    curBit = bitCount ? bits[bitIdx++] : 1;
    level = true; phase = 1;
  } else {
    level = false; phase = 0;
  }
  if (outputOn) { digitalWrite(DCC_PIN_A, level); digitalWrite(DCC_PIN_B, !level); }
  else          { digitalWrite(DCC_PIN_A, LOW);   digitalWrite(DCC_PIN_B, LOW); }
  hold = curBit ? 0 : 1;
}

// ── Paket → Bitstrom ───────────────────────────────────────
static uint8_t buildBits(const Packet& p, volatile uint8_t* out) {
  uint8_t n = 0, x = 0;
  for (int i = 0; i < 14; i++) out[n++] = 1;               // Präambel
  for (uint8_t b = 0; b < p.len; b++) {
    out[n++] = 0;                                           // Trennbit
    for (int k = 7; k >= 0; k--) out[n++] = (p.data[b] >> k) & 1;
    x ^= p.data[b];
  }
  out[n++] = 0;
  for (int k = 7; k >= 0; k--) out[n++] = (x >> k) & 1;     // Prüfbyte
  out[n++] = 1;                                             // Endbit
  return n;
}

// true, wenn die ISR bereit für das nächste Paket ist
inline bool wantsPacket() { return !nextReady; }

inline void submit(const Packet& p) {
  nextCount = buildBits(p, nextBits);
  nextReady = true;
}

inline void trackPower(bool on) {
  outputOn = on;
  if (DCC_PIN_EN >= 0) digitalWrite(DCC_PIN_EN, on ? HIGH : LOW);
}

inline void begin() {
  pinMode(DCC_PIN_A, OUTPUT); pinMode(DCC_PIN_B, OUTPUT);
  digitalWrite(DCC_PIN_A, LOW); digitalWrite(DCC_PIN_B, LOW);
  if (DCC_PIN_EN >= 0) { pinMode(DCC_PIN_EN, OUTPUT); digitalWrite(DCC_PIN_EN, LOW); }
  Packet idle = {{0xFF, 0x00}, 2};
  bitCount = buildBits(idle, bits);
  timer = timerBegin(1000000);                              // 1 MHz
  timerAttachInterrupt(timer, &onTick);
  timerAlarm(timer, 58, true, 0);                           // alle 58 µs
}

// ── Paketbau ───────────────────────────────────────────────
static uint8_t putAddr(Packet& p, uint16_t addr) {
  if (addr <= 127) { p.data[0] = addr; return 1; }
  p.data[0] = 0xC0 | (addr >> 8); p.data[1] = addr & 0xFF; return 2;
}

// pct 0..100, dir +1/-1, estop → Schrittwert 1
inline Packet speed(uint16_t addr, uint8_t pct, int dir, bool estop = false) {
  Packet p; uint8_t i = putAddr(p, addr);
  uint8_t step = estop ? 1 : (pct == 0 ? 0 : 2 + (uint8_t)((pct * 125 + 50) / 100));   // 128 Fahrstufen: 2..127
  p.data[i++] = 0x3F;
  p.data[i++] = (dir >= 0 ? 0x80 : 0x00) | step;
  p.len = i; return p;
}

// Gruppe 0: F0-F4, 1: F5-F8, 2: F9-F12, 3: F13-F20, 4: F21-F28
inline Packet functions(uint16_t addr, uint32_t fn, uint8_t group) {
  Packet p; uint8_t i = putAddr(p, addr);
  auto b = [&](int n) { return (uint8_t)((fn >> n) & 1); };
  switch (group) {
    case 0: p.data[i++] = 0x80 | (b(0) << 4) | (b(4) << 3) | (b(3) << 2) | (b(2) << 1) | b(1); break;
    case 1: p.data[i++] = 0xB0 | (b(8) << 3) | (b(7) << 2) | (b(6) << 1) | b(5); break;
    case 2: p.data[i++] = 0xA0 | (b(12) << 3) | (b(11) << 2) | (b(10) << 1) | b(9); break;
    case 3: p.data[i++] = 0xDE; p.data[i++] = (fn >> 13) & 0xFF; break;
    default: p.data[i++] = 0xDF; p.data[i++] = (fn >> 21) & 0xFF; break;
  }
  p.len = i; return p;
}

// CV schreiben im Betrieb (POM), cv 1..1024
inline Packet cvWrite(uint16_t addr, uint16_t cv, uint8_t val) {
  Packet p; uint8_t i = putAddr(p, addr);
  p.data[i++] = 0xEC | (((cv - 1) >> 8) & 0x03);
  p.data[i++] = (cv - 1) & 0xFF;
  p.data[i++] = val;
  p.len = i; return p;
}

inline Packet idle() { Packet p = {{0xFF, 0x00}, 2}; return p; }

}  // namespace dcc
