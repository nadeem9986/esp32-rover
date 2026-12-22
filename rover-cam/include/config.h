#pragma once

// ============================================================================
// AI-Thinker ESP32-CAM Configuration (Live Stream Only)
// ============================================================================

// Connect to ESP32 Dev Module Access Point ("ARES-1") with static IP 192.168.4.50
#define AP_SSID         "ARES-1"
#define AP_PASS         "YOUR_AP_PASSWORD"  // Must match rover-controller AP_PASS
#define CAM_STATIC_IP   192, 168, 4, 50
#define CAM_GATEWAY_IP  192, 168, 4, 1
#define CAM_SUBNET_MASK 255, 255, 255, 0

// mDNS Hostname -> http://rovercam.local:81/stream (or http://192.168.4.50:81/stream)
#define MDNS_HOSTNAME   "rovercam"

// AI-Thinker ESP32-CAM Pinout
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define CAM_FLASH_LED_PIN  4
