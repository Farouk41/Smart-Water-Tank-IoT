# Smart Water Tank & Climate Monitor (ESP32 + Blynk IoT)

A two-way IoT smart water tank and room climate monitoring system built on **ESP32** and simulated on **[Wokwi](https://www.google.com/search?q=https://wokwi.com/projects/482029958175264769)**, connected live to **[Blynk IoT](https://www.blynk.io/platform/blynk-platform-overview)** for real-time telemetry and remote control from web and mobile apps.

**[Try the Live Simulation on Wokwi](https://www.google.com/search?q=https://wokwi.com/projects/482029958175264769)**

## Features

* **Real-Time Water Level Monitoring:** Measures tank water level (%) using an `HC-SR04` ultrasonic sensor with local Green (`>= 60%`), Yellow (`20%–59%`), and Red (`< 20%`) LED indicators.
* **Room Climate & Light Sensing:** Tracks temperature and humidity (`DHT22`) and ambient light intensity (`LDR`, calibrated `0%` dark to `100%` bright) to detect open covers or lights left on.
* **Automatic Pump Control with Hysteresis:** Automatically switches the water pump (`Relay Module` + Blue indicator LED) **ON** below `20%` and **OFF** at `>= 80%` to prevent rapid relay chatter.
* **Two-Way Remote Control (Blynk IoT):** Toggle the water pump manually, switch between Auto and Manual modes, and remotely mute the buzzer alarm from the Blynk Web Console or mobile app.
* **Offline Safety & Auto-Reconnect:** Local LEDs, alarm, and automatic pump control continue working even if Wi-Fi drops, while non-blocking reconnection restores cloud sync automatically.

## Hardware & Pinout

| Component | ESP32 Pin | Role |
| :--- | :--- | :--- |
| `HC-SR04` (Ultrasonic) | `TRIG → GPIO 5`, `ECHO → GPIO 18`, `VCC → 5V` | Water level distance measurement |
| `DHT22` (Temp & Humidity) | `SDA → GPIO 15`, `VCC → 3V3` | Room temperature and humidity |
| `LDR Module` (Light) | `AO → GPIO 34` (`ADC1`), `VCC → 3V3` | Ambient light intensity (`0–100%`) |
| `3 LEDs` + `220Ω` Resistors | `GPIO 25` (Green), `GPIO 26` (Yellow), `GPIO 27` (Red) | Local water level status |
| `Passive Buzzer` | `GPIO 14` | Audible alarm (`tone()` at `1000 Hz`) |
| `Relay Module` + `Blue LED` | `IN → GPIO 13`, `COM → 3V3`, `NO → 220Ω → Blue LED` | Water pump switch (Active-LOW on Wokwi) |

> **Real Hardware Note:** When building this circuit with physical components, add a `1kΩ / 2kΩ` voltage divider on `HC-SR04 ECHO` to step its `5V` output down to `3.3V` for the ESP32.

## Blynk Virtual Pins (`Datastreams`)

| Pin | Name | Type | Range | Direction | Widget |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `V0` | Water Level | Double | `0 – 100` | ESP32 → Blynk | Gauge / Chart |
| `V1` | Temperature | Double | `-40 – 80` | ESP32 → Blynk | Gauge |
| `V2` | Humidity | Double | `0 – 100` | ESP32 → Blynk | Gauge |
| `V3` | Light | Double | `0 – 100` | ESP32 → Blynk | Label / Value Display |
| `V4` | Alarm Status | Integer | `0 – 1` | ESP32 → Blynk | LED |
| `V5` | Water Pump | Integer | `0 – 1` | Two-Way | Switch |
| `V6` | Auto Mode | Integer | `0 – 1` (default `1`) | Blynk → ESP32 | Switch |
| `V7` | Mute Alarm | Integer | `0 – 1` (default `0`) | Blynk → ESP32 | Switch |

## Quick Setup

1. **Configure Blynk:** Create a free account on [Blynk.Console](https://blynk.cloud/), create a template (`ESP32`, `WiFi`), add Datastreams `V0`–`V7` from the table above, build your Web/Mobile Dashboard, and create a new Device from the template to get your credentials.
2. **Add Your Credentials:** In `sketch.ino`, replace the top 3 macros with your own device values (never commit your real `BLYNK_AUTH_TOKEN` to a public repository):
   ```cpp
   #define BLYNK_TEMPLATE_ID   "PUT_YOUR_TEMPLATE_ID_HERE"
   #define BLYNK_TEMPLATE_NAME "Smart Water Tank"
   #define BLYNK_AUTH_TOKEN    "PUT_YOUR_AUTH_TOKEN_HERE"
   ```
3. **Run on Wokwi:** Open a new [Wokwi ESP32 project](https://wokwi.com/projects/new/esp32), paste `sketch.ino`, `diagram.json`, and `libraries.txt` (`DHT sensor library` and `Blynk`), and press **Run**.

## Repository Files

* `sketch.ino` — ESP32 firmware with sensor logic, hysteresis pump control, and Blynk IoT integration.
* `diagram.json` — Wokwi circuit schematic and wiring definition.
* `libraries.txt` — Required Arduino libraries for Wokwi (`DHT sensor library`, `Blynk`).
* `IoT_Project_Explanation_Blynk_AR.pdf` — Complete Arabic technical documentation and setup guide.
