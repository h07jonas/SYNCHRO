// Signaltest: 1 Hz Rechteck, 3.3 V
// IO13 = Signal (IN1), IO12 = invertiert (IN2), IO2 = Onboard-LED
#include <Arduino.h>

const uint8_t PIN_A = 13;
const uint8_t PIN_B = 12;
const uint8_t PIN_LED = 2;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_A, OUTPUT);
  pinMode(PIN_B, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  Serial.println("1 Hz Test: IO13 Signal, IO12 invertiert, IO2 LED");
}

void loop() {
  static bool state = false;
  state = !state;
  digitalWrite(PIN_A, state);
  digitalWrite(PIN_B, !state);
  digitalWrite(PIN_LED, state);
  Serial.printf("IO13=%d IO12=%d\n", state, !state);
  delay(500);   // 500 ms HIGH + 500 ms LOW = 1 Hz
}
