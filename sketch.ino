/*
  Smart Water Tank + Climate Monitor & Remote Pump Control (ESP32 <-> Blynk IoT)
  Final Stable Edition: Non-blocking Auto-Reconnect + Wokwi Speed Optimization

  Virtual Pins (Datastreams) on Blynk:
    V0 -> Water Level (%)          [Double, 0..100]   (ESP32 -> Blynk)
    V1 -> Temperature (C)          [Double, -40..80]  (ESP32 -> Blynk)
    V2 -> Humidity (%)             [Double, 0..100]   (ESP32 -> Blynk)
    V3 -> Light (%)                [Double, 0..100]   (ESP32 -> Blynk)
    V4 -> Alarm Status (0/1)       [Integer, 0..1]    (ESP32 -> Blynk)
    V5 -> Water Pump Switch (0/1)  [Integer, 0..1]    (Blynk <-> ESP32)
    V6 -> Auto Mode Switch (0/1)   [Integer, 0..1]    (Blynk -> ESP32)
    V7 -> Mute Alarm Switch (0/1)  [Integer, 0..1]    (Blynk -> ESP32)
*/

// ---------- 1) Blynk Credentials (MUST be before #include <BlynkSimpleEsp32.h>) ----------
#define BLYNK_TEMPLATE_ID   "TMPL29FNpZx1Q"
#define BLYNK_TEMPLATE_NAME "Smart Water Tank"
#define BLYNK_AUTH_TOKEN    "FTXxaLexY5SS8OtILD1Sbx-ZGwwFc5jk"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "DHT.h"

// ---------- 2) WiFi (Wokwi's simulated WiFi, no password) ----------
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";

// ---------- 3) Pin Definitions ----------
#define TRIG_PIN       5
#define ECHO_PIN       18
#define DHT_PIN        15
#define LDR_PIN        34     // ADC1 input-only (safe with WiFi)
#define LED_GREEN      25
#define LED_YELLOW     26
#define LED_RED        27
#define BUZZER_PIN     14
#define PUMP_RELAY_PIN 13     // Active-LOW Relay on Wokwi + Blue Pump LED

#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);   // obj for calling

// ---------- 4) Tank & Timing Settings ----------
const float TANK_HEIGHT_CM = 200.0;
const float LOW_LEVEL      = 20.0;   // < 20%  -> RED LED + Alarm (+ Auto Pump ON)
const float MID_LEVEL      = 60.0;   // 20-60% -> YELLOW LED, >= 60% -> GREEN LED
const float FULL_LEVEL     = 80.0;   // >= 80% -> Auto Pump OFF (Hysteresis)
const float HIGH_TEMP      = 40.0;   // > 40 C -> Temperature Alarm

const unsigned long UPDATE_INTERVAL = 1000;  // 1s simulated -> keeps Blynk alive even if Wokwi slows down
const unsigned long BLYNK_RETRY_MS  = 3000;  // Auto-retry Blynk every 3s if dropped
const unsigned long WIFI_RETRY_MS   = 10000; // Auto-retry WiFi every 10s if dropped

unsigned long lastUpdate   = 0;  //stored reading of last time of update or retry connection
unsigned long lastBlynkTry = 0;
unsigned long lastWiFiTry  = 0;

// ---------- 5) Control State Variables ----------
bool autoMode       = true;   // V6: true = Auto pump control, false = Manual
bool pumpState      = false;  // V5: Current pump state (ON/OFF)
bool muteAlarm      = false;  // V7: true = Silences buzzer remotely
float lastValidLevel = 50.0;  // save last read 

// Helper: Apply pump state to Active-LOW Relay + sync switch back to Blynk
void setPump(bool on, bool syncToBlynk) {
  pumpState = on;
  digitalWrite(PUMP_RELAY_PIN, pumpState ? LOW : HIGH);  // Active-LOW on Wokwi relay
  if (syncToBlynk && Blynk.connected()) {
    Blynk.virtualWrite(V5, pumpState ? 1 : 0);
  }
}

// ---------- 6) Blynk Remote Control Handlers (Blynk -> ESP32) ----------
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V5, V6, V7);
}

BLYNK_WRITE(V5) {
  int val = param.asInt();
  if (autoMode) {
    autoMode = false;
    Blynk.virtualWrite(V6, 0);
  }
  setPump(val == 1, false);
  Serial.printf("[Blynk] Manual Pump -> %s (Auto Mode OFF)\n", pumpState ? "ON" : "OFF");
}

BLYNK_WRITE(V6) {
  autoMode = (param.asInt() == 1);
  Serial.printf("[Blynk] Auto Mode -> %s\n", autoMode ? "ON" : "OFF");
}

BLYNK_WRITE(V7) {
  muteAlarm = (param.asInt() == 1);
  if (muteAlarm) {
    noTone(BUZZER_PIN);
  }
  Serial.printf("[Blynk] Alarm Mute -> %s\n", muteAlarm ? "MUTED" : "UNMUTED");
}

// ---------- 7) Sensor Reading ----------
float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 15000);  // 15 ms timeout (covers up to ~257 cm)
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}

void readAndSendData() {
  // 1) Distance & Water Level (%)
  float dist = readDistanceCm();
  float level = lastValidLevel;
  if (dist >= 0) {
    level = (TANK_HEIGHT_CM - dist) / TANK_HEIGHT_CM * 100.0;
    level = constrain(level, 0.0, 100.0);
    lastValidLevel = level;
  }

  // 2) DHT22 (Temperature & Humidity)
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();

  // 3) LDR (Inverted: 0% = Dark, 100% = Bright)
  int ldrRaw  = analogRead(LDR_PIN);
  float light = (1.0 - (ldrRaw / 4095.0)) * 100.0;
  light = constrain(light, 0.0, 100.0);

  // 4) Local LEDs
  digitalWrite(LED_GREEN,  level >= MID_LEVEL);
  digitalWrite(LED_YELLOW, level >= LOW_LEVEL && level < MID_LEVEL);
  digitalWrite(LED_RED,    level < LOW_LEVEL);

  // 5) Automatic Pump Control with Hysteresis
  if (autoMode) {
    if (level < LOW_LEVEL && !pumpState) {
      setPump(true, true);
    } else if (level >= FULL_LEVEL && pumpState) {
      setPump(false, true);
    }
  }

  // 6) Local Alarm (Short 300 ms beep so it's audible without being painful)
  bool alarm = (level < LOW_LEVEL) || (!isnan(temp) && temp > HIGH_TEMP);
  if (alarm && !muteAlarm) {
    tone(BUZZER_PIN, 1000, 300);
  } else {
    noTone(BUZZER_PIN);
  }

  Serial.printf("Dist=%.1fcm | Level=%.0f%% | Temp=%.1fC | Hum=%.0f%% | Light=%.0f%% | Pump=%s | Auto=%d | Alarm=%d\n",
                dist, level, temp, hum, light, pumpState ? "ON" : "OFF", autoMode, alarm);

  // 7) Push live readings to Blynk Cloud (also keeps connection alive!)
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, level);
    if (!isnan(temp)) Blynk.virtualWrite(V1, temp);
    if (!isnan(hum))  Blynk.virtualWrite(V2, hum);
    Blynk.virtualWrite(V3, light);
    Blynk.virtualWrite(V4, alarm ? 1 : 0);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  digitalWrite(PUMP_RELAY_PIN, HIGH);  // Active-LOW: HIGH = Pump OFF at startup

  dht.begin();

  // Connect WiFi (channel 6 = fastest on Wokwi)
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(250);
    Serial.print(".");
    tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nWiFi offline -> will auto-retry in background.");
  }

  // Always configure Blynk unconditionally so it never tries 0.0.0.0
  Blynk.config(BLYNK_AUTH_TOKEN, "blynk.cloud", 80);
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.connect(3000);
  }

  readAndSendData();
}

void loop() {
  // 1) Non-blocking WiFi & Blynk keepalive + automatic reconnection
  if (WiFi.status() == WL_CONNECTED) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (millis() - lastBlynkTry >= BLYNK_RETRY_MS) {
      lastBlynkTry = millis();
      Serial.println("Reconnecting to Blynk...");
      Blynk.connect(1500);  // every 3s blynk try to return
    }
  } else if (millis() - lastWiFiTry >= WIFI_RETRY_MS) {
    lastWiFiTry = millis();
    Serial.println("Reconnecting to WiFi...");
    WiFi.begin(WIFI_SSID, WIFI_PASS, 6);  // if wifi drop, try reconnect every 10 sec
  }

  // 2) Periodic sensor read & Blynk update
  if (millis() - lastUpdate >= UPDATE_INTERVAL) {
    lastUpdate = millis();
    readAndSendData(); 
  }

  // 3) 50ms yield keeps Wokwi simulation fast & prevents 30s timeout drops
  delay(50);
}
