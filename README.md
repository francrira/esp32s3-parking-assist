# ESP32-S3 Parking Assist & Sensor Hub

Firmware for an ESP32-S3 that reads six sensors, drives three kinds of outputs, shows live data on an OLED,
and serves a Wi-Fi dashboard with a JSON API. Built with PlatformIO and the Arduino framework.

<!-- Add a photo of the setup here: docs/setup.jpg -->

## What it does

- **Parking assist:** an ultrasonic sensor measures distance and sorts it into zones (> 10 cm, 10–5, 5–3, ≤ 3 cm).
  Each zone sets the speaker's **beep rate and pitch** (PWM via the ESP32 LEDC peripheral) and an LED pattern with its own
  blink rate on an I2C 8-LED module.
- **Sound detection:** the microphone signal is sampled as peak-to-peak amplitude, median-of-3 filtered and compared to an
  **adaptive noise floor** (minimum of the last 20 samples). A loud event (absolute *or* relative threshold) fires a buzzer pulse.
  The OLED shows a 64-sample level history graph.
- **Environment:** DHT11 temperature/humidity. The CCS811 gives eCO2/TVOC, **compensated with the DHT11 readings**. The CCS811 is
  optional, and the firmware keeps running without it.
- **Room light:** photoresistor module digital output with a 5-sample stability filter.
- **Local UI:** 128×64 OLED with four pages (climate, distance, joystick, microphone graph), switched by a debounced joystick button.
- **Web:** connects to Wi-Fi as a station and falls back to its own access point after 12 s. Serves a dashboard at `/` and live
  data at `/api/status`.

## Architecture

```
main.cpp        setup + cooperative, non-blocking loop (millis() scheduling, no delay())
app_state.h     one AppState struct shared by all modules (sensor values, timers, UI state)
sensors.cpp     DHT11, ultrasonic, joystick, microphone DSP, photoresistor, CCS811
actuators.cpp   speaker (LEDC PWM tones), buzzer pulse, I2C LED module (address auto-detect)
display_ui.cpp  SSD1306 pages + mic history graph
web_server.cpp  Wi-Fi STA/AP, HTTP routes, JSON serialisation
web_page.cpp    dashboard HTML/JS (polls /api/status)
config_pins.h   pin map and I2C addresses
```

Each module has its own update period (e.g. distance 80 ms, joystick 100 ms, display 120 ms, DHT 2.5 s, CCS811 1 s) and returns
immediately when it has nothing to do, so the web server and UI stay responsive.

## Hardware

| Part | Interface | ESP32-S3 pin(s) |
|---|---|---|
| ESP32-S3-DevKitC-1 (WROOM N8R8) | – | – |
| SSD1306 OLED 128×64 | I2C (0x3C) | SDA 8, SCL 9 |
| CCS811 air-quality sensor | I2C (0x5A) | SDA 8, SCL 9 |
| 8-LED module, I/O-expander based (kit B37) | I2C (auto-detected 0x20–0x27 / 0x38–0x3F) | SDA 8, SCL 9 |
| Ultrasonic distance sensor (HC-SR04 type) | TRIG / ECHO (ECHO through a level shifter) | 5 / 18 |
| DHT11 | 1-wire protocol | 4 |
| Analog joystick + button | ADC + digital | X 1, Y 2, button 11 |
| Microphone module | ADC (analog out) | 3 |
| Passive speaker (kit B26) | LEDC PWM | 13 |
| Active buzzer (kit B27) | digital | 12 |
| Photoresistor module (kit B30) | digital out | 6 |

ADC: 12-bit, 11 dB attenuation (full 0–3.3 V range).

## JSON API

`GET /api/status`

```json
{"dist_cm":7.4,"zone":"WARN_10_5","temp_c":22.0,"hum_pct":41,"joy_x":2010,"joy_y":1987,"joy_btn":false,
 "beep_on":true,"b37_addr":"0x20","room_light":"BRIGHT","eco2_ppm":412,"tvoc_ppb":1}
```

Missing readings are `null`.

## Build & flash

1. Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI).
2. Copy `src/config_wifi.example.h` to `src/config_wifi.h` and enter your Wi-Fi details (this file is git-ignored).
3. Build, flash and open the serial monitor:
   ```sh
   pio run -t upload
   pio device monitor
   ```
   At boot the firmware prints an I2C scan and the IP address of the dashboard.

## Limitations and next steps

- `pulseIn()` (up to 30 ms) and the microphone sampling (~50 ms) still block briefly. Next step: move sampling into a
  FreeRTOS task or timer-driven ADC reads.
- The JSON is built by hand. ArduinoJson would be more robust.
- Possible additions: CCS811 values on the web dashboard, OTA updates, a calibration mode for the sound thresholds.
