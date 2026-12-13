# Smart Water Tank & Climate Monitor (ESP32 + Blynk IoT)

A two-way IoT smart water tank and room climate monitoring system built on **ESP32** and simulated on [Wokwi](https://www.google.com/search?q=https://wokwi.com/projects/482029958175264769), connected live to [**Blynk IoT**](https://www.blynk.io/platform/blynk-platform-overview) for real-time telemetry and remote control from web and mobile apps.

[Try the Live Simulation on Wokwi](https://www.google.com/search?q=https://wokwi.com/projects/482029958175264769)

## Live Preview

### Blynk IoT Cloud Dashboard (Web Console)


### Wokwi ESP32 Simulation & Wiring




## Features

* **Real-Time Water Level Monitoring:** Measures tank water level (%) using an `HC-SR04` ultrasonic sensor with local Green (`>= 60%`), Yellow (`20%–59%`), and Red (`< 20%`) LED indicators.
* **Room Climate & Light Sensing:** Tracks temperature and humidity (`DHT22`) and ambient light intensity (`LDR`, calibrated `0%` dark to `100%` bright) to detect open covers or lights left on.
* **Automatic Pump Control with Hysteresis:** Automatically switches the water pump (`Relay Module` + Blue indicator LED) **ON** below `20%` and **OFF** at `>= 80%` to prevent rapid relay chatter.
* **Two-Way Remote Control (Blynk IoT):** Toggle the water pump manually, switch between Auto and Manual modes, and remotely mute the buzzer alarm from the Blynk Web Console or mobile app.
* **Offline Safety & Auto-Reconnect:** Local LEDs, alarm, and automatic pump control continue working even if Wi-Fi drops, while non-blocking `millis()` reconnection restores cloud sync automatically.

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

## Blynk IoT Server & Cloud Configuration

Because Blynk is a cloud-hosted IoT platform (`blynk.cloud`), the dashboard and server interface live in your Blynk Console rather than as exported source files. Use the specifications below to recreate the exact server template and dashboard in under 2 minutes.

### 1. Template Settings
* **Template Name:** `Smart Water Tank`
* **Hardware:** `ESP32`
* **Connection Type:** `WiFi`
* **Server Endpoint (used in `sketch.ino`):** `blynk.cloud` (Port `80`, non-blocking reconnect)

### 2. Virtual Pins (`Datastreams`)

| Pin | Name | Data Type | Min – Max | Default | Direction | Dashboard Widget |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `V0` | Water Level | Double | `0 – 100` | `0` | ESP32 → Blynk | Gauge |
| `V1` | Temperature | Double | `-40 – 80` | `0` | ESP32 → Blynk | Gauge |
| `V2` | Humidity | Double | `0 – 100` | `0` | ESP32 → Blynk | Gauge |
| `V3` | Light | Double | `0 – 100` | `0` | ESP32 → Blynk | Label / Value Display |
| `V4` | Alarm Status | Integer | `0 – 1` | `0` | ESP32 → Blynk | LED |
| `V5` | Water Pump | Integer | `0 – 1` | `0` | Two-Way (`ESP32 ↔ Blynk`) | Switch |
| `V6` | Auto Mode | Integer | `0 – 1` | `1` | Blynk → ESP32 | Switch |
| `V7` | Mute Alarm | Integer | `0 – 1` | `0` | Blynk → ESP32 | Switch |

### 3. Control Behavior Summary
* **Auto Mode (`V6 = 1`):** Automatically turns the pump **ON** when `Water Level < 20%` and **OFF** when `Water Level >= 80%` (hysteresis).
* **Manual Mode (`V6 = 0`):** Lets you toggle `Water Pump (V5)` directly from the Web Dashboard or the [Blynk IoT Mobile App](https://play.google.com/store/apps/details?id=cloud.blynk).
* **Alarm & Mute (`V4`, `V7`):** When `Water Level < 20%`, `Alarm Status (V4)` lights up and the buzzer sounds; toggling `Mute Alarm (V7)` silences the buzzer while keeping the visual alert active.

## Quick Setup

1. **Configure Blynk Server:** Sign in to [Blynk.Console](https://blynk.cloud/), create a new Template (`ESP32`, `WiFi`), add Datastreams `V0`–`V7` from the table above, drag the matching widgets onto the **Web Dashboard** (and **Mobile App**), then create a **Device** from the template to get your credentials.
2. **Add Your Credentials:** Open `sketch.ino` and replace the top 3 macros with your own device credentials *(never commit your real `BLYNK_AUTH_TOKEN` to a public repository)*:

   ```cpp
   #define BLYNK_TEMPLATE_ID   "PUT_YOUR_TEMPLATE_ID_HERE"
   #define BLYNK_TEMPLATE_NAME "Smart Water Tank"
   #define BLYNK_AUTH_TOKEN    "PUT_YOUR_AUTH_TOKEN_HERE"
   ```

3. **Run on Wokwi:** Open a new [Wokwi ESP32 project](https://wokwi.com/projects/new/esp32), upload `sketch.ino`, `diagram.json`, and `libraries.txt`, and click **Run**.

## Repository Structure

```text
.
├── README.md
├── sketch.ino                  # ESP32 firmware (sensors, hysteresis pump control, Blynk IoT sync)
├── diagram.json                # Wokwi circuit schematic and wiring definition
├── libraries.txt               # Required Arduino libraries (DHT sensor library, Blynk)
└── assets/
    ├── blynk_dashboard.png     # Blynk Web Console live dashboard screenshot
    ├── wokwi_simulation.png    # Wokwi live simulation & serial monitor screenshot
    └── wiring_map.png          # Annotated ESP32 pinout & wiring diagram
```