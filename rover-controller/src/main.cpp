#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

#include "config.h"
#include "web_ui.h"
#include "motor_driver.h"
#include "safety.h"

MotorDriver motors;
WebServer httpServer(80);
WebSocketsServer wsServer(81);

unsigned long lastDriveCmdMs = 0;
unsigned long lastTelemetryMs = 0;
bool motorsActive = false;
bool apInsecure = false;   // true when AP_PASS is the shipped default or too short

void handleRoot() {
    String html = FPSTR(WEB_UI_HTML);
    html.replace("__DEFAULT_CAM_URL__", DEFAULT_CAM_URL);
    httpServer.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    httpServer.sendHeader("Pragma", "no-cache");
    httpServer.send(200, "text/html", html);
}

void handleStatus() {
    String json = "{";
    json += "\"ip\":\"" + WiFi.softAPIP().toString() + "\",";
    json += "\"clients\":" + String(WiFi.softAPgetStationNum()) + ",";
    json += "\"left\":" + String(motors.leftDir()) + ",";
    json += "\"right\":" + String(motors.rightDir()) + ",";
    json += "\"uptime_ms\":" + String(millis()) + ",";
    json += "\"ap_insecure\":" + String(apInsecure ? "true" : "false");
    json += "}";
    httpServer.send(200, "application/json", json);
}

void broadcastTelemetry() {
    String msg = "T:" + String(motors.leftDir()) + "," +
                 String(motors.rightDir()) + "," +
                 String(WiFi.softAPgetStationNum());
    wsServer.broadcastTXT(msg);
}

void handleWsCommand(const String& cmd) {
    if (cmd.startsWith("D:")) {
        int comma = cmd.indexOf(',', 2);
        if (comma > 2) {
            int left = cmd.substring(2, comma).toInt();
            int right = cmd.substring(comma + 1).toInt();
            motors.setTracks(left, right);
            lastDriveCmdMs = millis();
            motorsActive = (motors.leftDir() != 0 || motors.rightDir() != 0);
            broadcastTelemetry();
        }
    } else if (cmd == "X") {
        motors.stop();
        motorsActive = false;
        broadcastTelemetry();
    } else if (cmd == "P") {
        lastDriveCmdMs = millis();
    }
}

void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_DISCONNECTED:
            Serial.printf("[WS] Client #%u disconnected -> stopping motors\n", num);
            motors.stop();
            motorsActive = false;
            break;
        case WStype_CONNECTED:
            Serial.printf("[WS] Client #%u connected\n", num);
            broadcastTelemetry();
            break;
        case WStype_TEXT: {
            String cmd;
            cmd.reserve(length);
            for (size_t i = 0; i < length; ++i) {
                cmd += static_cast<char>(payload[i]);
            }
            handleWsCommand(cmd);
            break;
        }
        default:
            break;
    }
}

void startAccessPoint() {
    // Check the password before the AP comes up: the shipped default lets anyone in range
    // drive the rover, and anything under 8 characters means WiFi.softAP() never starts.
    const rover::ApPasswordStatus passStatus = rover::checkApPassword(AP_PASS);
    apInsecure = (passStatus != rover::ApPasswordStatus::ok);
    if (apInsecure) {
        Serial.printf("[AP] WARNING: %s. Set AP_PASS in include/config.h.\n",
                      rover::apPasswordStatusText(passStatus));
    }

    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
    WiFi.softAP(AP_SSID, AP_PASS, 1, 0, 4);

    // The password is deliberately not printed: the serial log is often captured or shared.
    Serial.printf("[AP] SSID: %s | IP: %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

    if (MDNS.begin(MDNS_HOSTNAME)) {
        MDNS.addService("http", "tcp", 80);
        MDNS.addService("ws", "tcp", 81);
        Serial.printf("[mDNS] http://%s.local\n", MDNS_HOSTNAME);
    }
}

void setup() {
    motors.begin();
    Serial.begin(115200);
    delay(200);
    Serial.println("\n=== ARES-1 Mars Rover Controller Booting (AP Mode) ===");

    startAccessPoint();

    httpServer.on("/", HTTP_GET, handleRoot);
    httpServer.on("/api/status", HTTP_GET, handleStatus);
    httpServer.begin();

    wsServer.begin();
    wsServer.onEvent(onWsEvent);

    Serial.println("[HTTP] Server ready on port 80, WebSocket on port 81");
}

void loop() {
    httpServer.handleClient();
    wsServer.loop();

    unsigned long now = millis();

    // Watchdog failsafe: halt rover if drive heartbeat lapses
    if (motorsActive && (now - lastDriveCmdMs > COMMAND_TIMEOUT_MS)) {
        motors.stop();
        motorsActive = false;
        broadcastTelemetry();
    }

    // Periodic telemetry push
    if (now - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
        lastTelemetryMs = now;
        if (wsServer.connectedClients() > 0) {
            broadcastTelemetry();
        }
    }
}
