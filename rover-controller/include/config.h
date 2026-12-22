#pragma once

// ============================================================================
// Mars Rover Controller Configuration (ESP32 Dev Module - 38-Pin)
// ============================================================================

// Wi-Fi Access Point Mode (ESP32 Dev Module hosts ARES-1 Wi-Fi at 192.168.4.1)
#define AP_SSID         "ARES-1"
#define AP_PASS         "YOUR_AP_PASSWORD"  // Set an 8+ char password before flashing

// mDNS Hostname -> http://ares1.local (or http://192.168.4.1)
#define MDNS_HOSTNAME   "ares1"

// Default ESP32-CAM stream URL (static IP on ARES-1 AP, outside DHCP range)
#define DEFAULT_CAM_URL "http://192.168.4.50:81/stream"

// ============================================================================
// L298N Motor Driver Pinout (4-Wire Digital Tank Drive - Keep ENA/ENB Jumpers ON)
// ============================================================================
// Left Track (Motor A)
#define PIN_L298N_IN1   13   // Direction 1 (Left)
#define PIN_L298N_IN2   14   // Direction 2 (Left)

// Right Track (Motor B)
#define PIN_L298N_IN3   26   // Direction 1 (Right)
#define PIN_L298N_IN4   27   // Direction 2 (Right)

// Software polarity calibration
#define INVERT_LEFT_MOTOR   false
#define INVERT_RIGHT_MOTOR  false

// Constant power/speed cap (4-wire PWM on IN1..IN4, keep ENA/ENB jumpers ON)
// 195 / 255 (~76% power) gives snappy speed while preventing voltage sag
#define MOTOR_PWM_FREQ      2000
#define MOTOR_PWM_RES       8
#define MOTOR_CONST_DUTY    195

// ============================================================================
// Safety & Telemetry
// ============================================================================
#define COMMAND_TIMEOUT_MS   600    // Stop motors if no command received in 600ms
#define TELEMETRY_INTERVAL_MS 250   // Telemetry push interval
