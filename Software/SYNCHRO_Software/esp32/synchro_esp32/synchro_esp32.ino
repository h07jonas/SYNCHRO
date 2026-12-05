// SYNCHRO / RAILMASTER – ESP32-Firmware
// Empfängt JSON-Befehle der Web-App per WebSocket (Port 81) und erzeugt daraus das DCC-Gleissignal.
//
// Benötigte Bibliotheken (Arduino Library Manager):
//   - "WebSockets" von Markus Sattler (Links2004)
//   - "ArduinoJson" von Benoit Blanchon (v7)
// Board: "ESP32 Dev Module", Arduino-ESP32 Core 3.x

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
// DCC-Pins:
//   klassischer ESP32 (Lok-Test mit L6203): IN1 = IO13, IN2 = IO12, kein Enable-Pin
//   ESP32-S3 (SYNCHRO-Zentrale): IO4 / IO5 (Standard aus dcc.h)
#if CONFIG_IDF_TARGET_ESP32
  #define DCC_PIN_A  13
  #define DCC_PIN_B  12
  #define DCC_PIN_EN -1
#endif
#include "dcc.h"

// ── WLAN ───────────────────────────────────────────────────
// Leer lassen = ESP32 spannt ein eigenes WLAN "SYNCHRO" auf (IP 192.168.4.1)
const char* WIFI_SSID = "WN-1CF2A0";
const char* WIFI_PASS = "gvpu2xhk49";
const char* AP_SSID   = "SYNCHRO";
const char* AP_PASS   = "synchro123";     // mind. 8 Zeichen
const int   AP_CHANNEL = 6;
const char* MDNS_NAME = "synchro";        // erreichbar auch als synchro.local

const char* FW_VERSION = "0.1";
const uint32_t WATCHDOG_MS = 3000;        // nichts vom Browser → alle Loks stoppen

WebSocketsServer ws(81);

struct Loco { uint16_t addr; uint8_t speed; int8_t dir; uint32_t fn; bool used; };
const int MAX_LOCOS = 16;
Loco locos[MAX_LOCOS];

bool trackOn = false;
bool estopActive = false;
uint32_t lastRx = 0;

// Einmal-Pakete (Geschwindigkeitswechsel, CV) haben Vorrang vor dem Dauer-Refresh
const int QMAX = 16;
dcc::Packet q[QMAX]; int qHead = 0, qTail = 0;
void enqueue(const dcc::Packet& p) { int n = (qTail + 1) % QMAX; if (n != qHead) { q[qTail] = p; qTail = n; } }

Loco* findLoco(uint16_t addr, bool create) {
  for (auto& l : locos) if (l.used && l.addr == addr) return &l;
  if (!create) return nullptr;
  for (auto& l : locos) if (!l.used) { l = {addr, 0, 1, 0, true}; return &l; }
  return nullptr;
}

const uint8_t USB_CLIENT = 255;           // Pseudo-Client: Befehle per USB-Kabel (JSON-Zeilen)
bool usbSeen = false;

void sendTo(uint8_t client, String s) {
  if (client == USB_CLIENT) Serial.println(s); else ws.sendTXT(client, s);
}

void broadcastStatus() {
  JsonDocument d; d["t"] = "status"; d["power"] = trackOn; d["estop"] = estopActive;
  String s; serializeJson(d, s); ws.broadcastTXT(s);
  if (usbSeen) Serial.println(s);
}

uint32_t powerOnAt = 0;
const uint32_t SOFTSTART_MS = 1500;       // nach Gleis-EIN erst nur Idle-Pakete (Einschalttest: sanft loest den Latch nicht aus)

void setPower(bool on) {
  if (on && !trackOn) powerOnAt = millis();
  trackOn = on;
  dcc::trackPower(on);
}

void stopAll(bool emergency) {
  for (auto& l : locos) if (l.used) {
    l.speed = 0;
    enqueue(dcc::speed(l.addr, 0, l.dir, emergency));
  }
}

void handle(uint8_t client, const JsonDocument& d) {
  const char* t = d["t"] | "";
  if (!strcmp(t, "hello")) {
    JsonDocument r; r["t"] = "hello"; r["fw"] = FW_VERSION; r["power"] = trackOn;
    String s; serializeJson(r, s); sendTo(client, s);
  } else if (!strcmp(t, "ping")) {
    // lastRx wurde schon aktualisiert
  } else if (!strcmp(t, "power")) {
    bool on = d["on"] | false;
    if (!on) stopAll(false);
    setPower(on); estopActive = !on && estopActive; broadcastStatus();
  } else if (!strcmp(t, "estop")) {
    estopActive = true; stopAll(true); broadcastStatus();
  } else if (!strcmp(t, "loco")) {
    uint16_t addr = d["addr"] | 0;
    if (addr < 1 || addr > 10239) return;
    Loco* l = findLoco(addr, true);
    if (!l) return;
    l->speed = constrain((int)(d["speed"] | 0), 0, 100);
    l->dir   = ((int)(d["dir"] | 1)) < 0 ? -1 : 1;
    uint32_t fn = 0;
    for (JsonVariantConst v : d["fn"].as<JsonArrayConst>()) { int n = v | -1; if (n >= 0 && n <= 28) fn |= (1UL << n); }
    l->fn = fn;
    estopActive = false;
    enqueue(dcc::speed(addr, l->speed, l->dir));
  } else if (!strcmp(t, "cv")) {
    uint16_t addr = d["addr"] | 0, cv = d["cv"] | 0; int val = d["val"] | -1;
    if (addr >= 1 && cv >= 1 && cv <= 1024 && val >= 0 && val <= 255) enqueue(dcc::cvWrite(addr, cv, val));
  }
}

void onWs(uint8_t client, WStype_t type, uint8_t* payload, size_t len) {
  if (type == WStype_CONNECTED) {
    Serial.printf("Browser %u verbunden\n", client);
    lastRx = millis();
  } else if (type == WStype_DISCONNECTED) {
    Serial.printf("Browser %u getrennt\n", client);
    if (ws.connectedClients() == 0) stopAll(false);       // Verbindung weg → Loks anhalten
  } else if (type == WStype_TEXT) {
    lastRx = millis();
    JsonDocument d;
    if (!deserializeJson(d, payload, len)) handle(client, d);
  }
}

bool isSta = false;

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\nSYNCHRO-Firmware %s | Chip %s | DCC-Pins A=%d B=%d EN=%d\n",
                FW_VERSION, ESP.getChipModel(), DCC_PIN_A, DCC_PIN_B, DCC_PIN_EN);
  dcc::begin();

  // 1) Heim-/Schul-WLAN, falls eingetragen und erreichbar
  if (strlen(WIFI_SSID) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(250);
    isSta = WiFi.status() == WL_CONNECTED;
  }
  // 2) sonst eigenes WLAN aufspannen
  if (!isSta) {
    WiFi.mode(WIFI_AP);
    bool ok = WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL);
    Serial.printf("WLAN \"%s\" (Passwort %s, Kanal %d): %s\n", AP_SSID, AP_PASS, AP_CHANNEL, ok ? "OK" : "FEHLER");
  }
  WiFi.setSleep(false);                       // geringere Latenz
  Serial.print("IP: "); Serial.println(isSta ? WiFi.localIP() : WiFi.softAPIP());

  if (MDNS.begin(MDNS_NAME)) Serial.printf("Name: %s.local\n", MDNS_NAME);

  ws.begin(); ws.onEvent(onWs);
  lastRx = millis();
}

void loop() {
  ws.loop();

  // USB: JSON-Zeilen von der Web-App (Web Serial)
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      line.trim();
      if (line.length() && line[0] == '{') {
        lastRx = millis(); usbSeen = true;
        JsonDocument d;
        if (!deserializeJson(d, line)) handle(USB_CLIENT, d);
      }
      line = "";
    } else if (line.length() < 400) line += c;
  }

  // Lebenszeichen auf der seriellen Konsole (hilft bei der Fehlersuche)
  static uint32_t lastLog = 0;
  if (millis() - lastLog > 5000) {
    lastLog = millis();
    Serial.printf("[%lus] %s | Browser verbunden: %d | Gleis: %s\n", millis() / 1000,
                  isSta ? "STA" : "AP", ws.connectedClients(), trackOn ? "AN" : "AUS");
  }

  // Watchdog: Browser meldet sich nicht mehr → Loks anhalten (einmalig)
  static bool wdFired = false;
  if (ws.connectedClients() > 0 || usbSeen) {
    if (millis() - lastRx > WATCHDOG_MS) { if (!wdFired) { stopAll(false); wdFired = true; } }
    else wdFired = false;
  }

  // Nächstes DCC-Paket nachliefern, sobald die ISR bereit ist
  if (dcc::wantsPacket()) {
    if (trackOn && millis() - powerOnAt < SOFTSTART_MS) { dcc::submit(dcc::idle()); return; }
    static int rr = 0, step = 0;
    if (qHead != qTail) { dcc::submit(q[qHead]); qHead = (qHead + 1) % QMAX; return; }
    for (int tries = 0; tries < MAX_LOCOS; tries++) {
      rr = (rr + 1) % MAX_LOCOS;
      if (!locos[rr].used) continue;
      Loco& l = locos[rr];
      if (step == 0) dcc::submit(dcc::speed(l.addr, l.speed, l.dir));
      else dcc::submit(dcc::functions(l.addr, l.fn, step - 1));
      if (++step > 5) step = 0;
      return;
    }
    dcc::submit(dcc::idle());
  }
}
