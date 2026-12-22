#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "esp_camera.h"
#include "esp_http_server.h"
#include "img_converters.h"

#include "config.h"

bool cameraReady = false;
bool flashState = false;
bool mdnsStarted = false;
unsigned long lastWifiRetryMs = 0;

namespace {
constexpr const char* kStreamContentType = "multipart/x-mixed-replace;boundary=123456789000000000000987654321";
constexpr const char* kStreamBoundary = "\r\n--123456789000000000000987654321\r\n";
constexpr const char* kStreamPart = "Content-Type: image/jpeg\r\nContent-Length: %u\r\nX-Timestamp: %d.%06d\r\n\r\n";

httpd_handle_t httpCtrl = nullptr;
httpd_handle_t httpStream = nullptr;
}

esp_err_t indexHandler(httpd_req_t* req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    String html = "<html><body style='background:#080b10;color:#e2e8f0;font-family:sans-serif;padding:20px'>"
                  "<h2>ARES-1 Optical Feed (AI-Thinker ESP32-CAM)</h2>"
                  "<p>Stream URL: <code>http://" + WiFi.localIP().toString() + ":81/stream</code></p>"
                  "<img src='http://" + WiFi.localIP().toString() + ":81/stream' style='max-width:100%;border-radius:10px'/>"
                  "</body></html>";
    return httpd_resp_send(req, html.c_str(), html.length());
}

esp_err_t statusHandler(httpd_req_t* req) {
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    String json = "{\"ip\":\"" + WiFi.localIP().toString() + "\",\"rssi\":" + String(WiFi.RSSI()) +
                  ",\"camera\":" + String(cameraReady ? "true" : "false") +
                  ",\"flash\":" + String(flashState ? "true" : "false") + "}";
    return httpd_resp_send(req, json.c_str(), json.length());
}

esp_err_t ledHandler(httpd_req_t* req) {
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

    char query[32] = {0};
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char val[8] = {0};
        if (httpd_query_key_value(query, "state", val, sizeof(val)) == ESP_OK) {
            flashState = (atoi(val) != 0);
        } else {
            flashState = !flashState;
        }
    } else {
        flashState = !flashState;
    }

    digitalWrite(CAM_FLASH_LED_PIN, flashState ? HIGH : LOW);
    String json = "{\"flash\":" + String(flashState ? "true" : "false") + "}";
    return httpd_resp_send(req, json.c_str(), json.length());
}

esp_err_t captureHandler(httpd_req_t* req) {
    if (!cameraReady) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Camera init failed");
    }
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Capture failed");
    }
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    esp_err_t res = httpd_resp_send(req, reinterpret_cast<const char*>(fb->buf), fb->len);
    esp_camera_fb_return(fb);
    return res;
}

esp_err_t streamHandler(httpd_req_t* req) {
    if (!cameraReady) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Camera init failed");
    }
    camera_fb_t* fb = nullptr;
    esp_err_t res = ESP_OK;
    size_t jpgBufLen = 0;
    uint8_t* jpgBuf = nullptr;
    char partBuf[128];

    res = httpd_resp_set_type(req, kStreamContentType);
    if (res != ESP_OK) return res;

    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "X-Framerate", "25");

    while (true) {
        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("[CAM] Frame capture failed");
            res = ESP_FAIL;
            break;
        }

        struct timeval timestamp = fb->timestamp;
        if (fb->format != PIXFORMAT_JPEG) {
            bool converted = frame2jpg(fb, 80, &jpgBuf, &jpgBufLen);
            esp_camera_fb_return(fb);
            fb = nullptr;
            if (!converted) {
                Serial.println("[CAM] JPEG compression failed");
                res = ESP_FAIL;
                break;
            }
        } else {
            jpgBufLen = fb->len;
            jpgBuf = fb->buf;
        }

        res = httpd_resp_send_chunk(req, kStreamBoundary, strlen(kStreamBoundary));
        if (res == ESP_OK) {
            size_t hlen = snprintf(partBuf, sizeof(partBuf), kStreamPart,
                                   static_cast<unsigned>(jpgBufLen),
                                   static_cast<int>(timestamp.tv_sec),
                                   static_cast<int>(timestamp.tv_usec));
            res = httpd_resp_send_chunk(req, partBuf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, reinterpret_cast<const char*>(jpgBuf), jpgBufLen);
        }

        if (fb) {
            esp_camera_fb_return(fb);
            fb = nullptr;
            jpgBuf = nullptr;
        } else if (jpgBuf) {
            free(jpgBuf);
            jpgBuf = nullptr;
        }

        if (res != ESP_OK) break;
    }

    return res;
}

bool initCamera() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;
    config.grab_mode = CAMERA_GRAB_LATEST;

    if (psramFound()) {
        config.frame_size = FRAMESIZE_VGA;
        config.jpeg_quality = 12;
        config.fb_count = 2;
        config.fb_location = CAMERA_FB_IN_PSRAM;
    } else {
        config.frame_size = FRAMESIZE_QVGA;
        config.jpeg_quality = 14;
        config.fb_count = 1;
        config.fb_location = CAMERA_FB_IN_DRAM;
    }

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("[CAM] Init failed: 0x%x\n", err);
        return false;
    }

    sensor_t* s = esp_camera_sensor_get();
    if (s) {
        s->set_vflip(s, 0);
        s->set_hmirror(s, 0);
    }
    return true;
}

void startServers() {
    httpd_config_t ctrlCfg = HTTPD_DEFAULT_CONFIG();
    ctrlCfg.server_port = 80;
    ctrlCfg.ctrl_port = 32768;

    httpd_uri_t indexUri = {"/", HTTP_GET, indexHandler, nullptr};
    httpd_uri_t statusUri = {"/status", HTTP_GET, statusHandler, nullptr};
    httpd_uri_t ledUri = {"/led", HTTP_GET, ledHandler, nullptr};
    httpd_uri_t captureUri = {"/capture", HTTP_GET, captureHandler, nullptr};

    if (httpd_start(&httpCtrl, &ctrlCfg) == ESP_OK) {
        httpd_register_uri_handler(httpCtrl, &indexUri);
        httpd_register_uri_handler(httpCtrl, &statusUri);
        httpd_register_uri_handler(httpCtrl, &ledUri);
        httpd_register_uri_handler(httpCtrl, &captureUri);
    }

    httpd_config_t streamCfg = HTTPD_DEFAULT_CONFIG();
    streamCfg.server_port = 81;
    streamCfg.ctrl_port = 32769;

    httpd_uri_t streamUri = {"/stream", HTTP_GET, streamHandler, nullptr};
    if (httpd_start(&httpStream, &streamCfg) == ESP_OK) {
        httpd_register_uri_handler(httpStream, &streamUri);
    }
}

void setup() {
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
    Serial.begin(115200);
    delay(200);
    Serial.println("\n=== ARES-1 ESP32-CAM Booting ===");

    pinMode(CAM_FLASH_LED_PIN, OUTPUT);
    digitalWrite(CAM_FLASH_LED_PIN, LOW);

    cameraReady = initCamera();
    if (!cameraReady) {
        Serial.println("[CAM] Camera init failed; continuing Wi-Fi for diagnostics");
    }

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.config(IPAddress(CAM_STATIC_IP), IPAddress(CAM_GATEWAY_IP), IPAddress(CAM_SUBNET_MASK));
    WiFi.begin(AP_SSID, AP_PASS);
    Serial.printf("[WiFi] Connecting to AP %s", AP_SSID);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
        delay(350);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\n[WiFi] Connected! Stream: http://%s:81/stream\n",
                      WiFi.localIP().toString().c_str());
        if (MDNS.begin(MDNS_HOSTNAME)) {
            MDNS.addService("http", "tcp", 80);
            mdnsStarted = true;
            Serial.printf("[mDNS] http://%s.local:81/stream\n", MDNS_HOSTNAME);
        }
    } else {
        Serial.println("\n[WiFi] AP not ready yet; will keep retrying in loop.");
    }

    startServers();
    Serial.println("[CAM] MJPEG Stream Server Ready");
}

void loop() {
    unsigned long now = millis();
    if (WiFi.status() != WL_CONNECTED && (now - lastWifiRetryMs >= 4000)) {
        lastWifiRetryMs = now;
        WiFi.disconnect();
        WiFi.begin(AP_SSID, AP_PASS);
    } else if (WiFi.status() == WL_CONNECTED && !mdnsStarted) {
        if (MDNS.begin(MDNS_HOSTNAME)) {
            MDNS.addService("http", "tcp", 80);
            mdnsStarted = true;
            Serial.printf("\n[WiFi] Connected! Stream: http://%s:81/stream\n",
                          WiFi.localIP().toString().c_str());
        }
    }
    delay(250);
}
