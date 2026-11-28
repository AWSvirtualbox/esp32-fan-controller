#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <math.h>
#include "webpage.h"

// ================= HARDWARE CONFIG =================
constexpr uint8_t  FAN_PWM_PIN   = 26;   // Connect to LR7843 "PWM" pin
constexpr uint8_t  PWM_CHANNEL   = 0;
constexpr uint8_t  PWM_RES_BITS  = 8;    // Duty range: 0 - 255
constexpr uint32_t KICKSTART_MS  = 350;  // Full-power spin-up burst

// ================= WIFI AP CONFIG ==================
// Works anywhere with zero router setup. Connect phone/laptop to this Wi-Fi.
constexpr const char* AP_SSID = "ESP32-FanCtrl";
constexpr const char* AP_PASS = "fancontrol";  // Min 8 chars

WebServer server(80);

// ================= RUNTIME STATE ===================
bool     powerOn         = false;
int      targetPercent   = 50;
int      actualPercent   = 0;
uint32_t pwmFreq         = 200;          // 200 Hz sweet spot for PC817 + 2-wire BLDC
bool     kickstartOn     = true;
bool     kickstartActive = false;
uint32_t kickstartUntil  = 0;
bool     breezeMode      = false;
uint32_t timerEndMs      = 0;
uint8_t  lastDuty        = 0;
bool     pwmInitialized  = false;

// Compiles cleanly on both Arduino-ESP32 v2.x (PlatformIO default) and v3.x
void setupPwm(uint32_t freqHz) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  if (pwmInitialized) {
    ledcDetach(FAN_PWM_PIN);
  }
  ledcAttach(FAN_PWM_PIN, freqHz, PWM_RES_BITS);
#else
  ledcSetup(PWM_CHANNEL, freqHz, PWM_RES_BITS);
  ledcAttachPin(FAN_PWM_PIN, PWM_CHANNEL);
#endif
  pwmInitialized = true;
}

void writePwmDuty(uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(FAN_PWM_PIN, duty);
#else
  ledcWrite(PWM_CHANNEL, duty);
#endif
}

void triggerKickstartIfNeeded() {
  if (kickstartOn && powerOn && lastDuty == 0 && targetPercent > 0 && targetPercent < 80) {
    kickstartActive = true;
    kickstartUntil  = millis() + KICKSTART_MS;
  }
}

void updateFanOutput() {
  uint32_t now = millis();

  // Check auto-off timer
  if (timerEndMs > 0 && (int32_t)(now - timerEndMs) >= 0) {
    powerOn    = false;
    timerEndMs = 0;
  }

  if (!powerOn || targetPercent <= 0) {
    kickstartActive = false;
    actualPercent   = 0;
    if (lastDuty != 0) {
      writePwmDuty(0);
      lastDuty = 0;
    }
    return;
  }

  if (kickstartActive) {
    if ((int32_t)(now - kickstartUntil) < 0) {
      actualPercent = 100;
    } else {
      kickstartActive = false;
    }
  }

  if (!kickstartActive) {
    if (breezeMode) {
      // Smooth 12-second sine wave around the chosen target speed
      float wave = sinf(now / 2000.0f);
      int low  = max(35, targetPercent - 20);
      int high = min(100, targetPercent + 20);
      actualPercent = (int)roundf((low + high) * 0.5f + wave * ((high - low) * 0.5f));
    } else {
      actualPercent = targetPercent;
    }
  }

  uint8_t duty = (uint8_t)map(constrain(actualPercent, 0, 100), 0, 100, 0, 255);
  if (duty != lastDuty) {
    writePwmDuty(duty);
    lastDuty = duty;
  }
}

String buildStatusJson() {
  uint32_t now = millis();
  uint32_t timerRemSec = 0;
  if (timerEndMs > 0 && (int32_t)(timerEndMs - now) > 0) {
    timerRemSec = (timerEndMs - now) / 1000;
  }
  float estVolts = powerOn ? (12.0f * actualPercent / 100.0f) : 0.0f;

  String json = "{";
  json += "\"power\":"           + String(powerOn ? "true" : "false") + ",";
  json += "\"speed\":"           + String(targetPercent) + ",";
  json += "\"actualSpeed\":"     + String(actualPercent) + ",";
  json += "\"freq\":"            + String(pwmFreq) + ",";
  json += "\"kickstart\":"       + String(kickstartOn ? "true" : "false") + ",";
  json += "\"kickstartActive\":" + String(kickstartActive ? "true" : "false") + ",";
  json += "\"breeze\":"          + String(breezeMode ? "true" : "false") + ",";
  json += "\"timerRemSec\":"     + String(timerRemSec) + ",";
  json += "\"uptimeSec\":"       + String(now / 1000) + ",";
  json += "\"estVolts\":"        + String(estVolts, 2);
  json += "}";
  return json;
}

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  server.send(200, "application/json", buildStatusJson());
}

void handleSet() {
  if (server.hasArg("power")) {
    bool nextPower = server.arg("power").toInt() != 0;
    if (nextPower && targetPercent == 0) targetPercent = 50;
    powerOn = nextPower;
    triggerKickstartIfNeeded();
  }
  if (server.hasArg("speed")) {
    targetPercent = constrain(server.arg("speed").toInt(), 0, 100);
    triggerKickstartIfNeeded();
  }
  if (server.hasArg("freq")) {
    uint32_t f = constrain(server.arg("freq").toInt(), 50, 2000);
    if (f != pwmFreq) {
      pwmFreq = f;
      setupPwm(pwmFreq);
      writePwmDuty(lastDuty);
    }
  }
  if (server.hasArg("kickstart")) {
    kickstartOn = server.arg("kickstart").toInt() != 0;
  }
  if (server.hasArg("breeze")) {
    breezeMode = server.arg("breeze").toInt() != 0;
  }
  if (server.hasArg("timer")) {
    int mins = server.arg("timer").toInt();
    if (mins <= 0) {
      timerEndMs = 0;
    } else {
      timerEndMs = millis() + (uint32_t)mins * 60000UL;
      if (!powerOn) {
        powerOn = true;
        if (targetPercent == 0) targetPercent = 50;
        triggerKickstartIfNeeded();
      }
    }
  }

  updateFanOutput();
  server.send(200, "application/json", buildStatusJson());
}

void setup() {
  Serial.begin(115200);
  delay(200);

  setupPwm(pwmFreq);
  writePwmDuty(0);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  MDNS.begin("fanctrl");

  server.on("/", handleRoot);
  server.on("/api/status", handleStatus);
  server.on("/api/set", handleSet);
  server.begin();

  Serial.println("\n=== ESP32 Smart Fan Controller Ready ===");
  Serial.print("Wi-Fi SSID : "); Serial.println(AP_SSID);
  Serial.print("Password   : "); Serial.println(AP_PASS);
  Serial.print("Open URL   : http://"); Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  updateFanOutput();
}