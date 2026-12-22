# ARES-1 Mars Rover (`esp32-rover`)

A dual-ESP32 Mars Rover project with a **Native Material 3 Android App**, featuring **4-wire power-capped tank drive** (L298N), **live MJPEG video streaming** (AI-Thinker ESP32-CAM), **Flash LED control**, and **offline Google ML Kit Face + Mood & Object Labeling**.

## Repository Structure

- **`rover-controller/`** — PlatformIO firmware for the **38-pin ESP32 Dev Module**:
  - Hosts the `ARES-1` Wi-Fi Access Point (`192.168.4.1`).
  - Drives the L298N via 4-wire `2 kHz` PWM (`IN1..IN4`, keep `ENA`/`ENB` jumpers ON) with a `600 ms` safety watchdog.
  - Serves a fallback web UI on port `80` and real-time WebSocket controls on port `81`.
- **`rover-cam/`** — PlatformIO firmware for the **AI-Thinker ESP32-CAM**:
  - Connects to `ARES-1` with static IP `192.168.4.50`.
  - Streams MJPEG on `:81/stream` and provides `/status`, `/capture`, and `/led` (Flash `GPIO 4`) on port `80`.
- **`rover-app/`** — Native **Android Material 3** controller app (Java, Gradle 8.5, OkHttp, Google ML Kit Face Detection & Image Labeling).
- **`releases/ARES1-Rover.apk`** — Pre-built Android APK ready to install.

---

## Wiring Guide (4-Wire L298N + 5V Buck Converter)

> **Important:** Keep **`ENA`**, **`ENB`**, and **`5V-EN`** jumpers **ON** on the L298N.

| L298N Pin | ESP32 Dev GPIO | Function |
|---|---|---|
| `IN1` | `G13` | Left track direction 1 |
| `IN2` | `G14` | Left track direction 2 |
| `IN3` | `G26` | Right track direction 1 |
| `IN4` | `G27` | Right track direction 2 |

### Power (2S 18650 Pack)
- **2S Battery (`7.4V–8.4V`)** → directly to **L298N `12V` & `GND`** (leave L298N `5V` empty).
- **2S Battery** → **Buck Converter (`5.0V–5.1V`)** → **ESP32 Dev (`V5` & `GND`)** and **ESP32-CAM (`5V` & `GND`)**.
- Share a **common ground** across Battery `−`, L298N `GND`, Buck `OUT−`, ESP32 Dev `GND`, and ESP32-CAM `GND`.

---

## Setup & Flashing

1. Set your AP password in **both** config files (`AP_PASS`, minimum 8 characters):
   - `rover-controller/include/config.h`
   - `rover-cam/include/config.h`
2. Flash **ESP32 Dev Module**:
   ```powershell
   cd rover-controller
   python -m platformio run -t upload
   ```
3. Flash **AI-Thinker ESP32-CAM** (bridge `IO0` to `GND` during upload, then remove and press `RST`):
   ```powershell
   cd rover-cam
   python -m platformio run -t upload
   ```
4. Install `releases/ARES1-Rover.apk` on Android, connect Wi-Fi to `ARES-1`, and open the app!
